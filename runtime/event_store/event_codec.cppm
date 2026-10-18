// Module purpose: This module encodes and decodes typed event envelopes deterministically so committed project changes
// can survive restart and replay.
export module recode.runtime.event_store.codec;

import std;
import recode.core;
import recode.core.events.event;
import recode.core.diagnostics;
import recode.runtime.storage.format_versions;

export namespace recode::runtime::event_store {

namespace core = recode::core;
namespace format_versions = recode::runtime::storage::format_versions;

/// Encodes and decodes deterministic length-delimited event envelopes.
class EventCodec final {
public:
    /// Encodes an envelope without relying on C++ object layout.
    /// @param event Committed event envelope to encode, apply, or inspect.
    [[nodiscard]] static std::string encode(const core::events::EventEnvelope& event) {
        if (event.payload_reference)
            return encode_payload_reference(event);
        std::string payload;
        append_string(payload, event.event_id.value());
        append_u64(payload, event.global_sequence);
        append_string(payload, event.project.value());
        append_string(payload, event.aggregate_kind);
        append_string(payload, event.aggregate_id);
        append_string(payload, event.event_type);
        append_u32(payload, event.schema_version);
        append_u64(payload, event.created_at);
        append_string(payload, event.correlation.value());
        append_string(payload, event.causation ? event.causation->value() : std::string{});
        append_string(payload, event.source_service);
        append_string(payload, event.idempotency_key);
        append_string(payload, event.payload);
        return payload;
    }

    /// Decodes one complete payload and validates all length boundaries.
    /// @param payload The payload input used to identify or retrieve the requested value.
    [[nodiscard]] static core::Result<core::events::EventEnvelope> decode(std::string_view payload) {
        if (payload.starts_with(payload_reference_magic_))
            return decode_payload_reference(payload);
        Reader reader{payload};
        auto event_id = reader.string();
        auto sequence = reader.u64();
        auto project = reader.string();
        auto aggregate_kind = reader.string();
        auto aggregate_id = reader.string();
        auto event_type = reader.string();
        auto schema = reader.u32();
        auto created_at = reader.u64();
        auto correlation = reader.string();
        auto causation = reader.string();
        auto source = reader.string();
        auto idempotency = reader.string();
        auto body = reader.string();
        if (!event_id || !sequence || !project || !aggregate_kind || !aggregate_id || !event_type || !schema ||
            !created_at || !correlation || !causation || !source || !idempotency || !body || !reader.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Event payload is truncated or has trailing bytes",
                                                     "Rebuild the projection from complete event frames."));
        core::events::EventEnvelope result;
        result.event_id = core::EventId{std::move(*event_id)};
        result.global_sequence = *sequence;
        result.project = core::ProjectId{std::move(*project)};
        result.aggregate_kind = std::move(*aggregate_kind);
        result.aggregate_id = std::move(*aggregate_id);
        result.event_type = std::move(*event_type);
        result.schema_version = *schema;
        result.created_at = *created_at;
        result.correlation = core::CorrelationId{std::move(*correlation)};
        if (!causation->empty())
            result.causation = core::CausationId{std::move(*causation)};
        result.source_service = std::move(*source);
        result.idempotency_key = std::move(*idempotency);
        result.payload = std::move(*body);
        result.payload_length = result.payload.size();
        result.checksum = core::events::checksum(payload);
        return result;
    }

private:
    /// Encodes an external-payload envelope while leaving the existing inline envelope bytes unchanged.
    /// @param event Committed event carrying both the retained reference and the hydrated payload for this process.
    /// @return Versioned envelope bytes containing the verified content address and original byte count.
    [[nodiscard]] static std::string encode_payload_reference(const core::events::EventEnvelope& event) {
        std::string payload{payload_reference_magic_};
        append_string(payload, event.event_id.value());
        append_u64(payload, event.global_sequence);
        append_string(payload, event.project.value());
        append_string(payload, event.aggregate_kind);
        append_string(payload, event.aggregate_id);
        append_string(payload, event.event_type);
        append_u32(payload, event.schema_version);
        append_u64(payload, event.created_at);
        append_string(payload, event.correlation.value());
        append_string(payload, event.causation ? event.causation->value() : std::string{});
        append_string(payload, event.source_service);
        append_string(payload, event.idempotency_key);
        append_u64(payload, event.payload_reference->byte_length);
        append_string(payload, event.payload_reference->sha256);
        return payload;
    }

    /// Decodes the tagged external-payload envelope and validates its digest vocabulary and declared length.
    /// @param payload Complete envelope bytes beginning with the payload-reference schema marker.
    /// @return Event metadata with an unresolved retained-payload reference, or a corruption diagnostic.
    [[nodiscard]] static core::Result<core::events::EventEnvelope> decode_payload_reference(std::string_view payload) {
        Reader reader{payload.substr(payload_reference_magic_.size())};
        auto event_id = reader.string();
        auto sequence = reader.u64();
        auto project = reader.string();
        auto aggregate_kind = reader.string();
        auto aggregate_id = reader.string();
        auto event_type = reader.string();
        auto schema = reader.u32();
        auto created_at = reader.u64();
        auto correlation = reader.string();
        auto causation = reader.string();
        auto source = reader.string();
        auto idempotency = reader.string();
        auto byte_length = reader.u64();
        auto digest = reader.string();
        if (!event_id || !sequence || !project || !aggregate_kind || !aggregate_id || !event_type || !schema ||
            !created_at || !correlation || !causation || !source || !idempotency || !byte_length || !digest ||
            !reader.empty())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::event_corrupt,
                                  "Retained-payload event reference is truncated or has trailing bytes"));
        if (*byte_length == 0U || *byte_length > maximum_referenced_payload_bytes_ || digest->size() != 64U ||
            !std::ranges::all_of(*digest, [](char character) {
                return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f');
            }))
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::event_corrupt,
                                  "Retained-payload event reference has an invalid digest or unsupported byte length"));

        core::events::EventEnvelope result;
        result.event_id = core::EventId{std::move(*event_id)};
        result.global_sequence = *sequence;
        result.project = core::ProjectId{std::move(*project)};
        result.aggregate_kind = std::move(*aggregate_kind);
        result.aggregate_id = std::move(*aggregate_id);
        result.event_type = std::move(*event_type);
        result.schema_version = *schema;
        result.created_at = *created_at;
        result.correlation = core::CorrelationId{std::move(*correlation)};
        if (!causation->empty())
            result.causation = core::CausationId{std::move(*causation)};
        result.source_service = std::move(*source);
        result.idempotency_key = std::move(*idempotency);
        result.payload_length = *byte_length;
        result.payload_reference = core::events::RetainedPayloadRef{std::move(*digest), *byte_length};
        result.checksum = core::events::checksum(payload);
        return result;
    }

    /// Appends a little-endian unsigned 32-bit value.
    /// @param output Output destination or value produced by the operation.
    /// @param value Unsigned 32-bit value to append in little-endian order.
    static void append_u32(std::string& output, std::uint32_t value) {
        for (std::size_t index = 0; index < sizeof(value); ++index)
            output.push_back(static_cast<char>((value >> (index * 8)) & 0xffU));
    }

    /// Appends a little-endian unsigned 64-bit value.
    /// @param output Output destination or value produced by the operation.
    /// @param value Unsigned 64-bit value to append in little-endian order.
    static void append_u64(std::string& output, std::uint64_t value) {
        for (std::size_t index = 0; index < sizeof(value); ++index)
            output.push_back(static_cast<char>((value >> (index * 8)) & 0xffU));
    }

    /// Appends a bounded length-prefixed string.
    /// @param output Output destination or value produced by the operation.
    /// @param value Text to encode as a length-prefixed event field.
    static void append_string(std::string& output, std::string_view value) {
        append_u64(output, value.size());
        output.append(value);
    }

    /// Reads little-endian values and strings while preserving truncation errors.
    class Reader final {
    public:
        /// Creates a reader over one complete encoded envelope.
        /// @param value Encoded event envelope to parse.
        explicit Reader(std::string_view value) : value_(value) {}

        /// Reads an unsigned 32-bit value.
        [[nodiscard]] std::optional<std::uint32_t> u32() {
            if (remaining() < sizeof(std::uint32_t))
                return std::nullopt;
            std::uint32_t result{};
            for (std::size_t index = 0; index < sizeof(result); ++index)
                result |= static_cast<std::uint32_t>(static_cast<std::uint8_t>(value_[offset_++])) << (index * 8);
            return result;
        }

        /// Reads an unsigned 64-bit value.
        [[nodiscard]] std::optional<std::uint64_t> u64() {
            if (remaining() < sizeof(std::uint64_t))
                return std::nullopt;
            std::uint64_t result{};
            for (std::size_t index = 0; index < sizeof(result); ++index)
                result |= static_cast<std::uint64_t>(static_cast<std::uint8_t>(value_[offset_++])) << (index * 8);
            return result;
        }

        /// Reads one length-delimited string.
        [[nodiscard]] std::optional<std::string> string() {
            const auto length = u64();
            if (!length || *length > remaining())
                return std::nullopt;
            std::string result(value_.substr(offset_, static_cast<std::size_t>(*length)));
            offset_ += static_cast<std::size_t>(*length);
            return result;
        }

        /// Reports whether all encoded bytes were consumed.
        [[nodiscard]] bool empty() const noexcept {
            return offset_ == value_.size();
        }

    private:
        /// Returns bytes not yet consumed by the reader.
        [[nodiscard]] std::size_t remaining() const noexcept {
            return value_.size() - offset_;
        }

        /// Encoded event envelope being read by this parser.
        std::string_view value_;
        /// Byte offset within the associated address space or buffer.
        std::size_t offset_{};
    };

    /// Prefix reserved for the active external-payload envelope; inline length fields cannot equal this tag.
    static constexpr std::string_view payload_reference_magic_{format_versions::retained_payload_reference_magic};
    /// Bounds a decoded external length before the runtime attempts retained-file allocation.
    static constexpr std::uint64_t maximum_referenced_payload_bytes_{64U * 1024U * 1024U};
};

} // namespace recode::runtime::event_store
