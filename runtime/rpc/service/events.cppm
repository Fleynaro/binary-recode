// Module purpose: Validates project event-history requests and maps durable history pages into bounded RPC DTOs.
// Search, filters, snapshot cursors, and selected-event inspection stay on the backend so the Webview never scans
// loaded pages as a substitute for project-wide history.
export module recode.runtime.rpc.service.events;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.observability.telemetry;
import std;

export namespace recode::runtime::rpc::service {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;
using recode::runtime::api::ProjectFacade;
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::RpcError;
using recode::runtime::rpc::object;

/// Owns event-history RPC validation and JSON presentation for one open project facade.
class EventsRpcService final {
public:
    /// Validates filters and returns one bounded page from the full durable project history.
    /// @param params Search, facet, snapshot, time, and cursor values from the frontend request.
    /// @param project Open project facade whose indexed history is queried; callers must hold the RPC request lock.
    /// @return Newest-first event summaries and a snapshot-bound exclusive sequence cursor.
    [[nodiscard]] static JsonValue list(const JsonValue& params, const std::shared_ptr<ProjectFacade>& project) {
        telemetry::Span span{"rpc.events.list", telemetry::current_operation_id(), telemetry::SpanKind::server, "rpc"};
        if (!project)
            throw RpcError{-32001, "Open a project before reading its event history."};
        if (!params.is_object())
            throw RpcError{-32602, "Event history parameters must be an object."};

        core::events::EventHistoryFilter filter;
        filter.query = optional_text(params, "query", 256U);
        // Reject a termless query at the RPC boundary so malformed user input is reported as invalid params.
        if (!filter.query.empty() &&
            std::ranges::none_of(filter.query, [](char raw) {
                const auto character = static_cast<unsigned char>(raw);
                return std::isalnum(character) != 0 || character == '_' || character >= 0x80U;
            }))
            throw RpcError{-32602, "Event search must contain at least one letter or number."};
        filter.kind = optional_text(params, "kind", 128U);
        filter.source_service = optional_text(params, "source", 128U);
        filter.target_kind = optional_text(params, "targetKind", 128U);
        filter.target_id = optional_text(params, "targetId", 256U);
        filter.operation_id = optional_text(params, "operationId", 256U);
        filter.from_milliseconds = optional_unsigned(params, "fromMilliseconds");
        filter.to_milliseconds = optional_unsigned(params, "toMilliseconds");
        filter.snapshot_sequence = optional_unsigned(params, "snapshotSequence");
        filter.before_sequence = optional_unsigned(params, "beforeSequence");
        filter.page_size = optional_page_size(params);
        if (filter.from_milliseconds && filter.to_milliseconds &&
            *filter.from_milliseconds >= *filter.to_milliseconds)
            throw RpcError{-32602, "The event time range must end after it starts."};
        if (filter.before_sequence && !filter.snapshot_sequence)
            throw RpcError{-32602, "An event page cursor requires its original snapshot sequence."};
        span.attribute("recode.events.page_size", static_cast<std::int64_t>(filter.page_size));
        span.attribute("recode.events.has_search", !filter.query.empty());
        span.attribute("recode.events.active_filter_count", static_cast<std::int64_t>(
            (!filter.kind.empty()) + (!filter.source_service.empty()) + (!filter.target_kind.empty()) +
            (!filter.target_id.empty()) + filter.from_milliseconds.has_value() + filter.to_milliseconds.has_value() +
            (!filter.operation_id.empty())));

        auto page = project->event_history_page(filter);
        if (!page) {
            span.fail("The indexed project event history could not be queried");
            telemetry::log(telemetry::Severity::error, "rpc", "Project event history page read failed",
                           std::array{telemetry::Field{"rpc.method", std::string{"events/list"}},
                                      telemetry::Field{"recode.error.category", std::string{"history_query"}}});
            throw RpcError{-32001, "Could not read the project event history: " + page.error().message};
        }
        JsonValue::Array items;
        items.reserve(page->items.size());
        for (const auto& item : page->items)
            items.push_back(summary_json(item));
        span.attribute("recode.events.result_count", static_cast<std::int64_t>(items.size()));
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "rpc", "Project event history page read",
                       std::array{telemetry::Field{"rpc.method", std::string{"events/list"}},
                                  telemetry::Field{"recode.result.category", std::string{"ok"}},
                                  telemetry::Field{"recode.events.result_count", static_cast<std::int64_t>(items.size())},
                                  telemetry::Field{"recode.events.page_size", static_cast<std::int64_t>(filter.page_size)},
                                  telemetry::Field{"recode.events.has_search", !filter.query.empty()}});
        return object({{"items", std::move(items)},
                       {"snapshotSequence", std::to_string(page->snapshot_sequence)},
                       {"nextSequence", page->next_sequence ? JsonValue{std::to_string(*page->next_sequence)}
                                                           : JsonValue{nullptr}},
                       {"pageSize", static_cast<std::int64_t>(filter.page_size)}});
    }

    /// Returns filter options derived from every indexed event, independent of the current loaded page.
    /// @param project Open project facade whose complete history supplies the available facet values.
    /// @return Sorted event kind, source, and target kind values or a backend error.
    [[nodiscard]] static JsonValue facets(const std::shared_ptr<ProjectFacade>& project) {
        telemetry::Span span{"rpc.events.facets", telemetry::current_operation_id(), telemetry::SpanKind::server, "rpc"};
        if (!project)
            throw RpcError{-32001, "Open a project before reading its event filters."};
        auto facets = project->event_history_facets();
        if (!facets) {
            span.fail("The indexed project event filters could not be queried");
            telemetry::log(telemetry::Severity::error, "rpc", "Project event-history facets read failed",
                           std::array{telemetry::Field{"rpc.method", std::string{"events/facets"}},
                                      telemetry::Field{"recode.error.category", std::string{"history_facet_query"}}});
            throw RpcError{-32001, "Could not read project event filters: " + facets.error().message};
        }
        span.attribute("recode.events.kind_count", static_cast<std::int64_t>(facets->kinds.size()));
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "rpc", "Project event-history facets read",
                       std::array{telemetry::Field{"rpc.method", std::string{"events/facets"}},
                                  telemetry::Field{"recode.result.category", std::string{"ok"}},
                                  telemetry::Field{"recode.events.kind_count", static_cast<std::int64_t>(facets->kinds.size())},
                                  telemetry::Field{"recode.events.source_count", static_cast<std::int64_t>(facets->sources.size())},
                                  telemetry::Field{"recode.events.target_kind_count",
                                                   static_cast<std::int64_t>(facets->target_kinds.size())}});
        return object({{"kinds", strings_json(facets->kinds)},
                       {"sources", strings_json(facets->sources)},
                       {"targetKinds", strings_json(facets->target_kinds)}});
    }

    /// Loads technical provenance and a bounded canonical payload for the selected event.
    /// @param params Event identity and snapshot from the selected list item.
    /// @param project Open project facade whose event was selected.
    /// @return One inspector detail object, or JSON null when the selection is outside its snapshot.
    [[nodiscard]] static JsonValue get(const JsonValue& params, const std::shared_ptr<ProjectFacade>& project) {
        telemetry::Span span{"rpc.events.get", telemetry::current_operation_id(), telemetry::SpanKind::server, "rpc"};
        if (!project)
            throw RpcError{-32001, "Open a project before inspecting its event history."};
        if (!params.is_object())
            throw RpcError{-32602, "Event detail parameters must be an object."};
        const auto event_id = required_text(params, "eventId", 256U);
        const auto snapshot = required_unsigned(params, "snapshotSequence");
        auto detail = project->event_history_detail(event_id, snapshot);
        if (!detail) {
            span.fail("The selected event could not be loaded");
            telemetry::log(telemetry::Severity::error, "rpc", "Selected project event detail read failed",
                           std::array{telemetry::Field{"rpc.method", std::string{"events/get"}},
                                      telemetry::Field{"recode.error.category", std::string{"history_detail_query"}}});
            throw RpcError{-32001, "Could not inspect the selected event: " + detail.error().message};
        }
        if (!*detail) {
            span.result("stale_selection");
            telemetry::log(telemetry::Severity::info, "rpc", "Project event inspector selection is outside its snapshot",
                           std::array{telemetry::Field{"rpc.method", std::string{"events/get"}},
                                      telemetry::Field{"recode.result.category", std::string{"stale_selection"}}});
            return nullptr;
        }
        JsonValue::Array fields;
        fields.reserve((**detail).fields.size());
        for (const auto& field : (**detail).fields)
            fields.push_back(object({{"key", field.key}, {"value", field.value}}));
        const bool payload_complete = (**detail).payload.size() == (**detail).summary.payload_length;
        const bool payload_is_text = (**detail).payload_encoding == "recode-fields-v1";
        const auto raw_payload = payload_is_text ? (**detail).payload : base64_encode((**detail).payload);
        // Record only size metadata; the selected event bytes belong in the RPC result, never telemetry.
        const auto payload_bytes = static_cast<std::int64_t>(std::min<std::uint64_t>(
            (**detail).summary.payload_length,
            static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.events.payload_bytes", payload_bytes);
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "rpc", "Selected project event detail read",
                       std::array{telemetry::Field{"rpc.method", std::string{"events/get"}},
                                  telemetry::Field{"recode.result.category", std::string{"ok"}},
                                  telemetry::Field{"recode.events.field_count", static_cast<std::int64_t>(fields.size())},
                                  telemetry::Field{"recode.events.payload_bytes", payload_bytes}});
        return object({{"summary", summary_json((**detail).summary)},
                       {"eventId", (**detail).summary.event_id},
                       {"sequence", std::to_string((**detail).summary.global_sequence)},
                       {"occurredAtMilliseconds", std::to_string((**detail).summary.created_at)},
                       {"aggregateKind", (**detail).summary.aggregate_kind},
                       {"aggregateId", (**detail).summary.aggregate_id},
                       {"eventType", (**detail).summary.event_type},
                       {"schemaVersion", static_cast<std::int64_t>((**detail).summary.schema_version)},
                       {"correlationId", (**detail).summary.correlation_id},
                       {"causationId", (**detail).summary.causation_id
                                            ? JsonValue{*(**detail).summary.causation_id}
                                            : JsonValue{nullptr}},
                       {"source", (**detail).summary.source_service},
                       {"idempotencyKey", (**detail).summary.idempotency_key},
                       {"payloadBytes", std::to_string((**detail).summary.payload_length)},
                       {"checksum", static_cast<std::int64_t>((**detail).summary.checksum)},
                       {"payloadEncoding", (**detail).payload_encoding},
                       {"payloadTransferEncoding", payload_is_text ? "utf8" : "base64"},
                       {"detailsAvailability", (**detail).details_availability},
                       {"fields", std::move(fields)},
                       {"rawPayload", raw_payload},
                       {"payloadComplete", payload_complete}});
    }

private:
    /// Reads one optional bounded string parameter without coercing other JSON value types.
    /// @param params Request object containing the value.
    /// @param name Parameter key used by the event-history contract.
    /// @param maximum_bytes Maximum UTF-8 byte count permitted at the RPC boundary.
    /// @return Empty when omitted or the validated caller string.
    [[nodiscard]] static std::string optional_text(const JsonValue& params, std::string_view name,
                                                   std::size_t maximum_bytes) {
        const auto* value = params.find(name);
        if (value == nullptr)
            return {};
        if (!value->is_string() || value->string().size() > maximum_bytes)
            throw RpcError{-32602, "Event parameter '" + std::string{name} + "' must be a bounded string."};
        return value->string();
    }

    /// Reads a required non-empty bounded string parameter.
    /// @param params Request object containing the value.
    /// @param name Parameter key used by the event-history contract.
    /// @param maximum_bytes Maximum UTF-8 byte count permitted at the RPC boundary.
    /// @return The validated value or a JSON-RPC invalid-params error.
    [[nodiscard]] static std::string required_text(const JsonValue& params, std::string_view name,
                                                   std::size_t maximum_bytes) {
        auto value = optional_text(params, name, maximum_bytes);
        if (value.empty())
            throw RpcError{-32602, "Event parameter '" + std::string{name} + "' is required."};
        return value;
    }

    /// Parses an optional lossless unsigned sequence or timestamp represented as decimal text.
    /// @param params Request object containing the value.
    /// @param name Parameter key used by the event-history contract.
    /// @return Omitted value or exact uint64 metadata; malformed decimals become invalid-params errors.
    [[nodiscard]] static std::optional<std::uint64_t> optional_unsigned(const JsonValue& params,
                                                                        std::string_view name) {
        const auto* value = params.find(name);
        if (value == nullptr)
            return std::nullopt;
        if (!value->is_string() || value->string().empty())
            throw RpcError{-32602, "Event parameter '" + std::string{name} + "' must be decimal text."};
        std::uint64_t parsed{};
        const auto& text = value->string();
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), parsed);
        if (error != std::errc{} || end != text.data() + text.size())
            throw RpcError{-32602, "Event parameter '" + std::string{name} + "' is outside the unsigned range."};
        return parsed;
    }

    /// Requires one lossless unsigned decimal RPC parameter.
    /// @param params Request object containing the value.
    /// @param name Parameter key used by the event-history contract.
    /// @return Exact uint64 metadata or an invalid-params error.
    [[nodiscard]] static std::uint64_t required_unsigned(const JsonValue& params, std::string_view name) {
        const auto value = optional_unsigned(params, name);
        if (!value)
            throw RpcError{-32602, "Event parameter '" + std::string{name} + "' is required."};
        return *value;
    }

    /// Enforces a small page size so every RPC response has predictable memory and wire bounds.
    /// @param params Request object containing an optional numeric pageSize value.
    /// @return Requested count between one and one hundred, defaulting to fifty.
    [[nodiscard]] static std::uint32_t optional_page_size(const JsonValue& params) {
        const auto* value = params.find("pageSize");
        if (value == nullptr)
            return 50U;
        const auto* integer = std::get_if<std::int64_t>(&value->storage());
        if (integer == nullptr || *integer < 1 || *integer > 100)
            throw RpcError{-32602, "Event pageSize must be an integer from 1 through 100."};
        return static_cast<std::uint32_t>(*integer);
    }

    /// Creates the client-facing bounded summary with opaque identities kept in the inspector.
    /// @param summary Durable metadata and readable presentation selected from the history index.
    /// @return One typed JSON list row with sequence and timestamp encoded losslessly as text.
    [[nodiscard]] static JsonValue summary_json(const core::events::EventHistorySummary& summary) {
        return object({{"eventId", summary.event_id},
                       {"sequence", std::to_string(summary.global_sequence)},
                       {"occurredAtMilliseconds", std::to_string(summary.created_at)},
                       {"kind", summary.event_type},
                       {"aggregateKind", summary.aggregate_kind},
                       {"title", summary.title},
                       {"summary", summary.summary},
                       {"description", summary.description},
                       {"source", summary.source_service},
                       {"operationId", summary.operation_id ? JsonValue{*summary.operation_id} : JsonValue{nullptr}},
                       {"payloadBytes", std::to_string(summary.payload_length)}});
    }

    /// Converts sorted backend facet strings into JSON array values.
    /// @param values Stable distinct strings selected from the full event history.
    /// @return JSON array preserving backend sort order.
    [[nodiscard]] static JsonValue strings_json(const std::vector<std::string>& values) {
        JsonValue::Array result;
        result.reserve(values.size());
        for (const auto& value : values)
            result.emplace_back(value);
        return result;
    }

    /// Encodes bounded opaque event bytes for JSON transport without claiming that they are valid UTF-8 text.
    /// @param bytes Canonical payload prefix retained by the inspector read.
    /// @return Standard padded RFC 4648 Base64 suitable for a JSON string.
    [[nodiscard]] static std::string base64_encode(std::string_view bytes) {
        static constexpr std::string_view alphabet{
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"};
        std::string encoded;
        encoded.reserve(((bytes.size() + 2U) / 3U) * 4U);
        for (std::size_t offset = 0; offset < bytes.size(); offset += 3U) {
            const auto first = static_cast<unsigned char>(bytes[offset]);
            const auto second = offset + 1U < bytes.size() ? static_cast<unsigned char>(bytes[offset + 1U]) : 0U;
            const auto third = offset + 2U < bytes.size() ? static_cast<unsigned char>(bytes[offset + 2U]) : 0U;
            const std::uint32_t block = (static_cast<std::uint32_t>(first) << 16U) |
                                        (static_cast<std::uint32_t>(second) << 8U) | third;
            encoded.push_back(alphabet[(block >> 18U) & 0x3fU]);
            encoded.push_back(alphabet[(block >> 12U) & 0x3fU]);
            encoded.push_back(offset + 1U < bytes.size() ? alphabet[(block >> 6U) & 0x3fU] : '=');
            encoded.push_back(offset + 2U < bytes.size() ? alphabet[block & 0x3fU] : '=');
        }
        return encoded;
    }
};

} // namespace recode::runtime::rpc::service
