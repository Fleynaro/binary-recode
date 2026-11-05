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
import recode.runtime.storage.format_versions;

export namespace recode::runtime::storage::listing {

namespace core = recode::core;
namespace events = recode::core::events;
namespace objects = recode::runtime::storage::objects;
namespace format_versions = recode::runtime::storage::format_versions;

/// Stores one bounded record extension containing exact typed listing facts for the current query reader.
inline constexpr std::uint16_t instruction_chunk_listing_snapshot_extension{
    std::to_underlying(InstructionChunkExtensionKind::listing_projection_snapshot)};
/// Compact projection-only flow facts avoid parsing every instruction's JSON listing snapshot during replay.
inline constexpr std::uint16_t instruction_chunk_listing_flow_extension{
    std::to_underlying(InstructionChunkExtensionKind::listing_flow_projection_snapshot)};
/// Versioned object namespace separating canonical listing chunks from other project objects.
inline constexpr std::string_view instruction_chunk_object_namespace{"instruction-chunk"};
/// Schema version of the immutable listing chunk object.
inline constexpr std::uint32_t instruction_chunk_object_schema{format_versions::instruction_chunk_object_schema};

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
    /// The sole supported scope publication contract.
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

/// Holds the compact subset of listing flow needed to derive direct call/jump reference rows.
struct ListingChunkFlowSnapshot final {
    /// Decoded architectural flow classification recorded by the source instruction.
    core::FlowKind kind{core::FlowKind::none};
    /// Direct flow destination, absent for instructions without a direct destination.
    std::optional<core::Address> target;
};

/// Encodes one versioned compact direct-flow snapshot stored beside the full listing JSON snapshot.
/// @param instruction Source instruction whose exact decoder flow is retained.
/// @return Compact extension for a direct call/jump target, empty when no direct edge is projected, or an error.
[[nodiscard]] core::Result<std::optional<std::vector<std::byte>>> encode_listing_flow_projection_snapshot(
    const core::Instruction& instruction) {
    const auto kind = instruction.flow.kind;
    if (std::to_underlying(kind) > std::to_underlying(core::FlowKind::return_op))
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument, "Listing flow kind is outside its compact wire range"));
    const bool direct_flow = kind == core::FlowKind::branch || kind == core::FlowKind::conditional_branch ||
                             kind == core::FlowKind::conditional_call || kind == core::FlowKind::call;
    if (!direct_flow || !instruction.flow.target)
        return std::optional<std::vector<std::byte>>{};
    const auto target_space = instruction.flow.target->space.name();
    if (target_space.empty() || target_space.size() > std::numeric_limits<std::uint16_t>::max())
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "Listing flow target address space is empty or exceeds its compact wire bound"));
    std::vector<std::byte> payload;
    payload.reserve(5U + sizeof(std::uint64_t) + target_space.size());
    payload.push_back(std::byte{1U});
    payload.push_back(static_cast<std::byte>(std::to_underlying(kind)));
    payload.push_back(std::byte{1U});
    for (std::size_t index{}; index < sizeof(std::uint64_t); ++index) {
        const auto shift = static_cast<unsigned>(index * 8U);
        payload.push_back(static_cast<std::byte>((instruction.flow.target->offset >> shift) & 0xffU));
    }
    const auto encoded_space_size = static_cast<std::uint16_t>(target_space.size());
    payload.push_back(static_cast<std::byte>(encoded_space_size & 0xffU));
    payload.push_back(static_cast<std::byte>((encoded_space_size >> 8U) & 0xffU));
    for (const auto value : target_space)
        payload.push_back(static_cast<std::byte>(static_cast<unsigned char>(value)));
    return std::optional<std::vector<std::byte>>{std::move(payload)};
}

/// Reads the optional compact flow snapshot while preserving old chunks that predate this extension.
/// @param record Decoded listing boundary and extension set.
/// @param source_space Address space used when the target-space string was elided as equal to the source.
/// @return Snapshot when present, empty optional for a legacy JSON-only chunk, or an integrity diagnostic.
[[nodiscard]] core::Result<std::optional<ListingChunkFlowSnapshot>> decode_listing_flow_projection_snapshot(
    const InstructionChunkRecord& record, std::string_view source_space) {
    const auto extension = std::ranges::find(record.extensions, instruction_chunk_listing_flow_extension,
                                              &std::pair<std::uint16_t, std::vector<std::byte>>::first);
    if (extension == record.extensions.end())
        return std::optional<ListingChunkFlowSnapshot>{};
    const auto& bytes = extension->second;
    if (bytes.size() < 5U || std::to_integer<std::uint8_t>(bytes[0]) != 1U)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "Listing chunk compact flow snapshot has an invalid version or length"));
    const auto kind_value = std::to_integer<std::uint8_t>(bytes[1]);
    if (kind_value > std::to_underlying(core::FlowKind::return_op))
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "Listing chunk compact flow snapshot has an unsupported flow kind"));
    const auto target_present = std::to_integer<std::uint8_t>(bytes[2]);
    if (target_present > 1U)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "Listing chunk compact flow snapshot has an invalid target flag"));
    std::size_t position{3U};
    std::uint64_t target_offset{};
    if (target_present != 0U) {
        if (bytes.size() < position + sizeof(target_offset) + sizeof(std::uint16_t))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Listing chunk compact flow target is truncated"));
        for (std::size_t index{}; index < sizeof(target_offset); ++index)
            target_offset |= static_cast<std::uint64_t>(std::to_integer<std::uint8_t>(bytes[position + index]))
                             << static_cast<unsigned>(index * 8U);
        position += sizeof(target_offset);
    }
    if (bytes.size() < position + sizeof(std::uint16_t))
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "Listing chunk compact flow target-space length is truncated"));
    const auto target_space_size = static_cast<std::size_t>(std::to_integer<std::uint8_t>(bytes[position])) |
                                   (static_cast<std::size_t>(std::to_integer<std::uint8_t>(bytes[position + 1U])) << 8U);
    position += sizeof(std::uint16_t);
    if (bytes.size() != position + target_space_size || (target_present == 0U && target_space_size != 0U))
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "Listing chunk compact flow target-space payload is malformed"));
    ListingChunkFlowSnapshot result;
    result.kind = static_cast<core::FlowKind>(kind_value);
    if (target_present != 0U) {
        const auto target_space = target_space_size == 0U
                                      ? source_space
                                      : std::string_view{reinterpret_cast<const char*>(bytes.data() + position),
                                                         target_space_size};
        if (target_space.empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Listing chunk compact flow target has no address space"));
        result.target = core::Address{core::AddressSpaceId{std::string{target_space}}, target_offset};
    }
    return std::optional<ListingChunkFlowSnapshot>{std::move(result)};
}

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
                                      "Listing chunk publication exceeds the 16 KiB scope record capacity"),
                    "validate_record_count");
    auto chunk_header = header;
    chunk_header.feature_flags |= instruction_chunk_feature_compact_flow_projection;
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
        const auto compact_flow = encode_listing_flow_projection_snapshot(instruction);
        if (!compact_flow)
            return fail(compact_flow.error(), "encode_flow_projection_snapshot");
        if (*compact_flow)
            record.extensions.emplace_back(instruction_chunk_listing_flow_extension, std::move(**compact_flow));
        records.push_back(std::move(record));
    }
    auto chunk = InstructionChunk::create(std::move(chunk_header), {}, std::move(records));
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
/// @return Validated active-version scope transition and its object reference when published.
[[nodiscard]] core::Result<ListingChunkEventMetadata>
decode_listing_chunk_event(const core::events::EventEnvelope& event) {
    if ((event.event_type != "ListingChunkPublished" && event.event_type != "ListingChunkUnpublished") ||
        !events::validate_active_event_schema(event.event_type, event.schema_version) ||
        event.aggregate_kind != "listing_scope")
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
        !decoder || !publication || *version != event.schema_version || space->empty() || module->empty() || candidate->empty() ||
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
    // Normalize old additive publications as ordinary scope replacement during event decoding. New publishers only
    // emit replace_producer_scope, so candidate accumulation is never part of the live Listing model.
    result.semantics = events::ListingChunkReplacementSemantics::replace_producer_scope;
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
    // The full-range read verifies the complete content digest during segment decoding, so a separate verify pass
    // would reread and decode every immutable byte before the caller immediately reads the same object again.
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
                                                     "Listing chunk record has no typed listing snapshot extension"));
    }
    span.attribute("recode.storage.listing.record_count", static_cast<std::int64_t>(chunk->records().size()));
    span.attribute("recode.storage.listing.byte_length", static_cast<std::int64_t>(metadata->object->byte_length));
    span.result("verified");
    return chunk;
}

/// Returns the exact typed listing payload attached to one chunk record.
/// @param record Validated record from a version-two chunk object.
/// @return Bounded non-owning payload view, or an event-corruption diagnostic if the required snapshot is absent.
[[nodiscard]] core::Result<std::string_view> listing_snapshot_payload(const InstructionChunkRecord& record) {
    const auto extension = std::ranges::find(record.extensions, instruction_chunk_listing_snapshot_extension,
                                              &std::pair<std::uint16_t, std::vector<std::byte>>::first);
    if (extension == record.extensions.end())
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Listing chunk record has no typed listing snapshot extension"));
    return std::string_view{reinterpret_cast<const char*>(extension->second.data()), extension->second.size()};
}

/// Decodes one exact listing snapshot retained in a chunk record.
/// @param payload Escaped fields from the record's required typed listing snapshot extension.
/// @param provenance Producer provenance recorded for this particular candidate.
/// @return Query-compatible instruction state, or a corruption diagnostic for malformed facts.
[[nodiscard]] core::Result<core::Instruction> decode_listing_snapshot(std::string_view payload,
                                                                      std::string_view provenance) {
    return core::events::decode_listing_state_payload(payload, provenance);
}

} // namespace recode::runtime::storage::listing
