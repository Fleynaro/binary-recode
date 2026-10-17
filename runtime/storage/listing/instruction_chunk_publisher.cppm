// Module purpose: This module streams bounded instruction scopes into immutable object packs and resolves their
// versioned publication events back into validated logical chunks. The event frame owns semantic identity and order;
// the object store owns canonical chunk bytes before any durable event may point at them.
export module recode.runtime.storage.listing.instruction_chunk_publisher;

import std;

import recode.core;
import recode.core.events.code;
import recode.observability.telemetry;
import recode.runtime.storage.listing.instruction_chunk;
import recode.runtime.storage.objects.identity;
import recode.runtime.storage.objects.store;

export namespace recode::runtime::storage::listing {

namespace core = recode::core;
namespace events = recode::core::events;
namespace objects = recode::runtime::storage::objects;

/// Stores one bounded record extension containing the exact legacy listing snapshot until lazy decoding is available.
inline constexpr std::uint16_t instruction_chunk_listing_snapshot_extension{
    std::to_underlying(InstructionChunkExtensionKind::compatibility_projection_snapshot)};
/// Versioned object namespace separating canonical listing chunks from other project objects.
inline constexpr std::string_view instruction_chunk_object_namespace{"instruction-chunk"};
/// Schema version of the immutable listing chunk object.
inline constexpr std::uint32_t instruction_chunk_object_schema{1U};
/// Stable producer identity for chunks derived from historical ListingStateChanged events.
inline constexpr std::string_view legacy_listing_migration_producer{"legacy-listing-migration-v1"};
/// Stable candidate identity for the selected view exposed by the old address-keyed listing model.
inline constexpr std::string_view legacy_listing_migration_candidate{"legacy-selected-v1"};
/// Prefix that marks a decoder fingerprint as a legacy snapshot migration rather than a live decoder build.
inline constexpr std::string_view legacy_listing_migration_decoder_prefix{"legacy-state-migration-v1:"};

/// Names the exact scope owner used by producer replacement and missing-scope invalidation.
struct ListingChunkScopeOwner final {
    /// Address space that scopes the owner's instruction offsets.
    std::string address_space;
    /// Image or module identity whose bytes define the scope.
    std::string module_id;
    /// Stable producer identity responsible for replacement.
    std::string producer_id;
    /// Stable decode candidate identity within this producer.
    std::string candidate_identity;

    /// Orders scope owners for deterministic maps and output.
    /// @param left First address-space, module, producer, and candidate identity.
    /// @param right Second address-space, module, producer, and candidate identity.
    /// @return Lexicographic order over all ownership components.
    friend auto operator<=>(const ListingChunkScopeOwner&, const ListingChunkScopeOwner&) = default;
};

/// Carries the validated event identity and optional immutable object reference for one listing scope transition.
struct ListingChunkEventMetadata final {
    /// Scope ownership identity used to apply replacements and invalidation.
    ListingChunkScopeOwner owner;
    /// Inclusive aligned address-scope start.
    std::uint64_t scope_start{};
    /// Inclusive aligned address-scope end.
    std::uint64_t scope_end_inclusive{};
    /// Pinned original input digest recorded when this scope was produced.
    std::string input_digest;
    /// Versioned decoder/adapter identity recorded when this scope was produced.
    std::string decoder_fingerprint;
    /// Explicit replacement or additive-candidate contract.
    events::ListingChunkReplacementSemantics semantics{events::ListingChunkReplacementSemantics::replace_producer_scope};
    /// Deterministic event publication or invalidation identity.
    std::string publication_identity;
    /// Number of candidate records represented by a publication event; zero for invalidation.
    std::uint32_t entry_count{};
    /// Immutable object address; absent only for an invalidation event.
    std::optional<objects::ObjectReference> object;
};

namespace publisher_detail {

/// Exposes immutable canonical bytes through `istream` without copying a complete chunk into a second buffer.
class ByteSpanStreamBuffer final : public std::streambuf {
public:
    /// Binds a borrowed stream buffer to one immutable byte span.
    /// @param bytes Canonical object bytes that outlive the stream used by ObjectStore.
    explicit ByteSpanStreamBuffer(std::span<const std::byte> bytes) {
        auto* begin = const_cast<char*>(reinterpret_cast<const char*>(bytes.data()));
        setg(begin, begin, begin + static_cast<std::ptrdiff_t>(bytes.size()));
    }
};

/// Parses one required decimal event field without accepting signs, whitespace, or trailing text.
/// @param fields Escaped field map owned by the event payload.
/// @param name Required unsigned decimal field name.
/// @return Parsed value, or a corruption diagnostic when the field is absent or malformed.
[[nodiscard]] core::Result<std::uint64_t> require_u64(const std::map<std::string, std::string>& fields,
                                                      std::string_view name) {
    const auto found = fields.find(std::string{name});
    if (found == fields.end() || found->second.empty())
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Listing chunk event is missing field " + std::string{name}));
    std::uint64_t value{};
    const auto [end, error] = std::from_chars(found->second.data(), found->second.data() + found->second.size(), value);
    if (error != std::errc{} || end != found->second.data() + found->second.size())
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Listing chunk event contains an invalid number"));
    return value;
}

/// Validates a canonical SHA-256 field before it is used as semantic or physical object identity.
/// @param value Candidate lowercase SHA-256 field.
/// @return True only for exactly 64 lowercase hexadecimal characters.
[[nodiscard]] bool valid_sha256(std::string_view value) noexcept {
    return value.size() == 64U && std::ranges::all_of(value, [](char byte) {
               return (byte >= '0' && byte <= '9') || (byte >= 'a' && byte <= 'f');
           });
}

} // namespace publisher_detail

/// Publishes one already bounded scope object and then returns its durable event draft.
/// @param store Project object store that atomically publishes and verifies the chunk bytes.
/// @param project Project whose scope is being materialized.
/// @param header Address, module, producer, candidate, input, decoder, and aligned scope identity.
/// @param instructions Instructions selected for this scope; caller retains only a bounded scope at a time.
/// @param semantics Replacement behavior recorded in the resulting event.
/// @param correlation Operation identity shared with the surrounding load or analysis work.
/// @return Event draft referencing the verified immutable object, or a validation, codec, or storage error.
[[nodiscard]] core::Result<core::events::EventDraft>
publish_instruction_chunk(objects::ObjectStore& store, const core::ProjectId& project,
                           const InstructionChunkHeader& header, std::span<const core::Instruction> instructions,
                           events::ListingChunkReplacementSemantics semantics,
                           const core::CorrelationId& correlation) {
    telemetry::Span span{"storage.listing_chunk.publish", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "storage"};
    span.attribute("recode.storage.listing.record_count", static_cast<std::int64_t>(instructions.size()));
    // Centralize error recording so every validation or storage failure leaves a bounded stage result.
    auto fail = [&span](const core::Error& error, std::string_view stage)
        -> core::Result<core::events::EventDraft> {
        span.fail(error, stage);
        return std::unexpected(error);
    };
    // Reject invalid or oversized spans before allocating the wire-record copy, keeping even rejected calls bounded.
    if (instructions.empty())
        return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                      "Listing chunk publication requires at least one instruction"),
                    "validate_record_count");
    if (instructions.size() > instruction_chunk_maximum_record_count)
        return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                      "Listing chunk publication exceeds the 256 KiB scope record capacity"),
                    "validate_record_count");
    std::vector<InstructionChunkRecord> records;
    records.reserve(instructions.size());
    for (const auto& instruction : instructions) {
        if (instruction.key.address.space.name() != header.address_space.name() ||
            instruction.key.address.offset < header.scope_start ||
            instruction.key.address.offset > header.scope_end_inclusive || instruction.length == 0U ||
            instruction.length > std::numeric_limits<std::uint32_t>::max()) {
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "Instruction does not fit the requested listing chunk scope"),
                        "validate_instruction");
        }
        const auto snapshot = events::listing_state_payload(instruction);
        InstructionChunkRecord record;
        record.address_offset = instruction.key.address.offset;
        record.length = static_cast<std::uint32_t>(instruction.length);
        record.provenance = instruction.provenance.empty() ? header.producer_id : instruction.provenance;
        // All-ones masks are the format default; keeping them implicit avoids rejecting ordinary decoder output.
        if (!instruction.instruction_mask.empty() &&
            !std::ranges::all_of(instruction.instruction_mask, [](std::uint8_t byte) { return byte == 0xffU; }))
            record.instruction_mask_override = instruction.instruction_mask;
        std::vector<std::byte> encoded_snapshot;
        encoded_snapshot.reserve(snapshot.size());
        for (const auto value : snapshot)
            encoded_snapshot.push_back(static_cast<std::byte>(static_cast<unsigned char>(value)));
        record.extensions.emplace_back(instruction_chunk_listing_snapshot_extension, std::move(encoded_snapshot));
        records.push_back(std::move(record));
    }
    auto chunk = InstructionChunk::create(header, {}, std::move(records));
    if (!chunk)
        return fail(chunk.error(), "validate_chunk");
    auto bytes = chunk->serialize();
    if (!bytes)
        return fail(bytes.error(), "serialize_chunk");
    publisher_detail::ByteSpanStreamBuffer buffer{*bytes};
    std::istream input{&buffer};
    auto stored = store.write_stream(instruction_chunk_object_namespace, instruction_chunk_object_schema, input);
    if (!stored)
        return fail(stored.error(), "publish_object");
    // The canonical object is already atomically published and verified before its reference becomes event data.
    auto event = events::listing_chunk_published(
        project, header.address_space.name(), header.module_id, header.scope_start, header.scope_end_inclusive,
        header.candidate_identity, header.producer_id, header.input_digest, header.decoder_fingerprint,
        stored->reference.object_id.value(), stored->reference.object_namespace, stored->reference.schema_version,
        stored->reference.byte_length, static_cast<std::uint32_t>(chunk->records().size()), semantics, correlation);
    span.attribute("recode.storage.listing.byte_length", static_cast<std::int64_t>(stored->reference.byte_length));
    span.attribute("recode.storage.object.reused_existing", stored->reused_existing);
    span.result(stored->reused_existing ? "object_reused" : "object_published");
    return event;
}

/// Parses and validates the bounded semantic identity carried by one chunk publication or invalidation event.
/// @param event Committed or drafted envelope whose type and producer bind the payload fields.
/// @return Validated version-one scope transition and its object reference when published.
[[nodiscard]] core::Result<ListingChunkEventMetadata>
decode_listing_chunk_event(const core::events::EventEnvelope& event) {
    if ((event.event_type != "ListingChunkPublished" && event.event_type != "ListingChunkUnpublished") ||
        event.schema_version != 1U || event.aggregate_kind != "listing_scope")
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Unsupported listing chunk event envelope"));
    const auto fields = core::events::decode_fields(event.payload);
    // Require every semantic field before constructing an owner key or resolving an object address.
    const auto required = [&fields](std::string_view name) -> core::Result<std::string> {
        const auto found = fields.find(std::string{name});
        if (found == fields.end() || found->second.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Listing chunk event is missing field " + std::string{name}));
        return found->second;
    };
    const auto version = publisher_detail::require_u64(fields, "version");
    const auto start = publisher_detail::require_u64(fields, "scope_start");
    const auto end = publisher_detail::require_u64(fields, "scope_end");
    const auto semantics = required("replacement_semantics");
    const auto space = required("space");
    const auto module = required("module_id");
    const auto candidate = required("candidate_id");
    const auto producer = required("producer_id");
    const auto input = required("input_digest");
    const auto decoder = required("decoder_fingerprint");
    const auto publication = required("publication_id");
    if (!version || !start || !end || !semantics || !space || !module || !candidate || !producer || !input ||
        !decoder || !publication || *version != 1U || space->empty() || module->empty() || candidate->empty() ||
        producer->empty() || *producer != event.source_service || !publisher_detail::valid_sha256(*input) ||
        !publisher_detail::valid_sha256(decoder->size() >= 64U ? std::string_view{*decoder}.substr(decoder->size() - 64U)
                                                               : std::string_view{}) ||
        !publisher_detail::valid_sha256(*publication) || *start % instruction_chunk_scope_size != 0U ||
        *start > std::numeric_limits<std::uint64_t>::max() - (instruction_chunk_scope_size - 1U) ||
        *end != *start + instruction_chunk_scope_size - 1U ||
        (*semantics != "replace_producer_scope" && *semantics != "add_candidate"))
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Listing chunk event identity or aligned scope is malformed"));
    ListingChunkEventMetadata result;
    result.owner = ListingChunkScopeOwner{*space, *module, *producer, *candidate};
    result.scope_start = *start;
    result.scope_end_inclusive = *end;
    result.input_digest = *input;
    result.decoder_fingerprint = *decoder;
    result.semantics = *semantics == "add_candidate" ? events::ListingChunkReplacementSemantics::add_candidate
                                                      : events::ListingChunkReplacementSemantics::replace_producer_scope;
    result.publication_identity = *publication;
    if (event.event_type == "ListingChunkPublished") {
        const auto object_id = required("object_id");
        const auto object_namespace = required("object_namespace");
        const auto object_schema = publisher_detail::require_u64(fields, "object_schema");
        const auto object_length = publisher_detail::require_u64(fields, "object_byte_length");
        const auto entry_count = publisher_detail::require_u64(fields, "entry_count");
        if (!object_id || !object_namespace || !object_schema || !object_length || !entry_count ||
            !publisher_detail::valid_sha256(*object_id) || *object_namespace != instruction_chunk_object_namespace ||
            *object_schema != instruction_chunk_object_schema || *object_length == 0U ||
            *object_length > instruction_chunk_maximum_serialized_bytes || *entry_count == 0U ||
            *entry_count > instruction_chunk_maximum_record_count)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Listing chunk object reference or count is malformed"));
        result.object = objects::ObjectReference{objects::ObjectId{*object_id}, *object_namespace,
                                                 static_cast<std::uint32_t>(*object_schema), *object_length};
        result.entry_count = static_cast<std::uint32_t>(*entry_count);
    }
    return result;
}

/// Reads, verifies, and deserializes the object referenced by a listing publication event.
/// @param store Project-local immutable object store used by event publication.
/// @param event Committed listing chunk publication that identifies the expected object.
/// @return A validated chunk whose full header and candidate count match the event, or an integrity diagnostic.
[[nodiscard]] core::Result<InstructionChunk>
load_instruction_chunk(objects::ObjectStore& store, const core::events::EventEnvelope& event) {
    telemetry::Span span{"storage.listing_chunk.load", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "storage"};
    auto metadata = decode_listing_chunk_event(event);
    if (!metadata)
        return std::unexpected(metadata.error());
    if (!metadata->object)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Listing chunk invalidation has no object to load"));
    const auto verified = store.verify(*metadata->object);
    if (!verified)
        return std::unexpected(verified.error());
    auto bytes = store.read_range(*metadata->object, 0U, metadata->object->byte_length);
    if (!bytes)
        return std::unexpected(bytes.error());
    const auto byte_span = std::span{reinterpret_cast<const std::byte*>(bytes->data()), bytes->size()};
    auto chunk = InstructionChunk::deserialize(byte_span);
    if (!chunk)
        return std::unexpected(chunk.error());
    const auto& header = chunk->header();
    if (header.address_space.name() != metadata->owner.address_space || header.module_id != metadata->owner.module_id ||
        header.producer_id != metadata->owner.producer_id ||
        header.candidate_identity != metadata->owner.candidate_identity || header.scope_start != metadata->scope_start ||
        header.scope_end_inclusive != metadata->scope_end_inclusive || header.input_digest != metadata->input_digest ||
        header.decoder_fingerprint != metadata->decoder_fingerprint || chunk->records().size() != metadata->entry_count)
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Listing chunk object header disagrees with its publication event"));
    for (const auto& record : chunk->records()) {
        const auto extension = std::ranges::find(record.extensions, instruction_chunk_listing_snapshot_extension,
                                                  &std::pair<std::uint16_t, std::vector<std::byte>>::first);
        if (extension == record.extensions.end())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Listing chunk record has no compatibility snapshot extension"));
    }
    span.attribute("recode.storage.listing.record_count", static_cast<std::int64_t>(chunk->records().size()));
    span.attribute("recode.storage.listing.byte_length", static_cast<std::int64_t>(metadata->object->byte_length));
    span.result("verified");
    return chunk;
}

/// Returns the exact compatibility listing payload attached to one chunk record.
/// @param record Validated record from a version-one chunk object.
/// @return Bounded non-owning payload view, or an event-corruption diagnostic if the required extension is absent.
[[nodiscard]] core::Result<std::string_view> listing_snapshot_payload(const InstructionChunkRecord& record) {
    const auto extension = std::ranges::find(record.extensions, instruction_chunk_listing_snapshot_extension,
                                              &std::pair<std::uint16_t, std::vector<std::byte>>::first);
    if (extension == record.extensions.end())
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Listing chunk record has no compatibility snapshot extension"));
    return std::string_view{reinterpret_cast<const char*>(extension->second.data()), extension->second.size()};
}

/// Decodes one exact legacy listing snapshot retained in a chunk record.
/// @param payload Escaped fields from the record's required compatibility extension.
/// @param provenance Producer provenance recorded for this particular candidate.
/// @return Query-compatible instruction state, or a corruption diagnostic for malformed facts.
[[nodiscard]] core::Result<core::Instruction> decode_listing_snapshot(std::string_view payload,
                                                                      std::string_view provenance) {
    const auto fields = core::events::decode_fields(payload);
    const auto required = [&fields](std::string_view name) -> core::Result<std::string> {
        const auto found = fields.find(std::string{name});
        if (found == fields.end())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Listing snapshot is missing field " + std::string{name}));
        return found->second;
    };
    const auto number = [&fields](std::string_view name, std::uint64_t fallback = 0U) -> core::Result<std::uint64_t> {
        const auto found = fields.find(std::string{name});
        if (found == fields.end())
            return fallback;
        std::uint64_t value{};
        const auto [end, error] = std::from_chars(found->second.data(), found->second.data() + found->second.size(), value);
        if (error != std::errc{} || end != found->second.data() + found->second.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Listing snapshot contains an invalid decimal field"));
        return value;
    };
    const auto id = required("id");
    const auto space = required("space");
    const auto address = number("address");
    const auto length = number("length");
    const auto mnemonic = required("mnemonic");
    const auto assembly = required("assembly");
    if (!id || !space || !address || !length || !mnemonic || !assembly || space->empty() || id->empty() ||
        *length == 0U || *length > instruction_chunk_maximum_instruction_length)
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Listing snapshot identity or instruction length is invalid"));
    core::Instruction instruction;
    instruction.key = core::InstructionKey{core::EntityId{*id}, core::Address{core::AddressSpaceId{*space}, *address}};
    instruction.length = static_cast<std::size_t>(*length);
    instruction.mnemonic = *mnemonic;
    instruction.assembly = *assembly;
    instruction.provenance = std::string{provenance};
    if (fields.contains("bytes")) {
        const auto& encoded = fields.at("bytes");
        if (encoded.size() % 2U != 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Listing snapshot contains an odd-length byte field"));
        std::vector<std::uint8_t> bytes;
        bytes.reserve(encoded.size() / 2U);
        const auto digit = [](char value) -> std::optional<std::uint8_t> {
            if (value >= '0' && value <= '9')
                return static_cast<std::uint8_t>(value - '0');
            if (value >= 'a' && value <= 'f')
                return static_cast<std::uint8_t>(value - 'a' + 10);
            if (value >= 'A' && value <= 'F')
                return static_cast<std::uint8_t>(value - 'A' + 10);
            return std::nullopt;
        };
        for (std::size_t offset{}; offset < encoded.size(); offset += 2U) {
            const auto high = digit(encoded[offset]);
            const auto low = digit(encoded[offset + 1U]);
            if (!high || !low)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Listing snapshot contains invalid hexadecimal bytes"));
            bytes.push_back(static_cast<std::uint8_t>((*high << 4U) | *low));
        }
        instruction.bytes = core::Bytes{std::move(bytes)};
    }
    if (fields.contains("instruction_mask")) {
        const auto& encoded = fields.at("instruction_mask");
        if (encoded.size() % 2U != 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Listing snapshot mask has an odd number of hexadecimal digits"));
        for (std::size_t offset{}; offset < encoded.size(); offset += 2U) {
            const auto digit = [](char value) -> std::optional<std::uint8_t> {
                if (value >= '0' && value <= '9')
                    return static_cast<std::uint8_t>(value - '0');
                if (value >= 'a' && value <= 'f')
                    return static_cast<std::uint8_t>(value - 'a' + 10);
                if (value >= 'A' && value <= 'F')
                    return static_cast<std::uint8_t>(value - 'A' + 10);
                return std::nullopt;
            };
            const auto high = digit(encoded[offset]);
            const auto low = digit(encoded[offset + 1U]);
            if (!high || !low)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Listing snapshot mask contains invalid hexadecimal bytes"));
            instruction.instruction_mask.push_back(static_cast<std::uint8_t>((*high << 4U) | *low));
        }
    }
    if (fields.contains("operands") && !fields.at("operands").empty()) {
        const auto split = [](std::string_view value, char delimiter) {
            std::vector<std::string_view> parts;
            while (true) {
                const auto position = value.find(delimiter);
                parts.push_back(value.substr(0U, position));
                if (position == std::string_view::npos)
                    return parts;
                value.remove_prefix(position + 1U);
            }
        };
        try {
            for (const auto operand_text : split(fields.at("operands"), ';')) {
                const auto first = operand_text.find(':');
                const auto second = first == std::string_view::npos ? std::string_view::npos
                                                                     : operand_text.find(':', first + 1U);
                if (first == std::string_view::npos || second == std::string_view::npos)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Listing snapshot operand is malformed"));
                core::InstructionOperand operand;
                operand.kind = static_cast<core::OperandKind>(std::stoul(std::string{operand_text.substr(0U, first)}));
                const auto scalar = operand_text.substr(first + 1U, second - first - 1U);
                if (scalar != "_")
                    operand.scalar = core::Scalar{std::stoull(std::string{scalar}), 64U, false,
                                                  operand.kind == core::OperandKind::address, false};
                const auto objects_text = operand_text.substr(second + 1U);
                if (!objects_text.empty())
                    for (const auto object_text : split(objects_text, ',')) {
                        const auto object = split(object_text, ':');
                        if (object.size() != 5U)
                            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                     "Listing snapshot operand object is malformed"));
                        operand.objects.push_back(core::OperandObject{
                            static_cast<core::OperandObject::Kind>(std::stoul(std::string{object[0]})),
                            std::stoll(std::string{object[1]}), object[2] == "1", object[3] == "1", object[4] == "1"});
                    }
                instruction.operands.push_back(std::move(operand));
            }
        } catch (const std::exception&) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Listing snapshot contains invalid operand numbers"));
        }
    }
    if (fields.contains("flow_kind")) {
        const auto flow_kind = number("flow_kind");
        if (!flow_kind || *flow_kind > std::to_underlying(core::FlowKind::return_op))
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Listing snapshot flow kind is invalid"));
        instruction.flow.kind = static_cast<core::FlowKind>(*flow_kind);
    }
    instruction.flow.has_fallthrough = fields.contains("flow_fallthrough") && fields.at("flow_fallthrough") == "1";
    instruction.flow.terminal = fields.contains("flow_terminal") && fields.at("flow_terminal") == "1";
    if (fields.contains("flow_target") && !fields.at("flow_target").empty()) {
        const auto target = number("flow_target");
        if (!target)
            return std::unexpected(target.error());
        instruction.flow.target = core::Address{instruction.key.address.space, *target};
    }
    instruction.pcode.instruction = instruction.key.address;
    return instruction;
}

} // namespace recode::runtime::storage::listing
