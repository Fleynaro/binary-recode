export module recode.core.events.function;

import std;
import recode.core.events.event;
import recode.core.function;
import recode.core.identifiers;

export namespace recode::core::events {

/// Creates a function snapshot upsert event with either stable snapshot or command-scoped deduplication.
/// @param project Project that owns the function snapshot.
/// @param function Current function state serialized into the event payload.
/// @param correlation Trace identifier associated with the command or analysis operation.
/// @param source Name of the producer responsible for the snapshot.
/// @param idempotency_key Optional unique command ID; an empty value uses the stable snapshot key.
/// @return Durable function-state event draft for append-only event storage.
[[nodiscard]] inline EventDraft function_state_changed(const ProjectId& project, const FunctionSnapshot& function,
                                                       const CorrelationId& correlation,
                                                       std::string source = "analysis",
                                                       std::string idempotency_key = {}) {
    std::string end = "0";
    if (!function.body.ranges().empty()) {
        // CFG decoding can insert a backward branch target before the entry
        // range; the event end is the maximum body endpoint, not the first
        // range's endpoint.
        const auto maximum = std::ranges::max_element(function.body.ranges(), [](const auto& left, const auto& right) {
            return left.end.offset < right.end.offset;
        });
        end = std::to_string(maximum->end.offset);
    }
    std::map<std::string, std::string> fields{{"id", function.key.entity.value()},
                                              {"space", function.key.entry.space.name()},
                                              {"entry", std::to_string(function.key.entry.offset)},
                                              {"name", function.name},
                                              {"end", end},
                                              {"status", function.analysis_status},
                                              {"no_return", function.no_return ? "1" : "0"},
                                              {"has_signature", function.signature ? "1" : "0"}};
    if (function.signature) {
        fields.emplace("signature.return_type", function.signature->return_type.value());
        fields.emplace("signature.calling_convention", function.signature->calling_convention.name);
        fields.emplace("signature.variadic", function.signature->variadic ? "1" : "0");
        fields.emplace("signature.no_return", function.signature->no_return ? "1" : "0");
        fields.emplace("signature.source", function.signature->source);
        fields.emplace("signature.parameter_count", std::to_string(function.signature->parameters.size()));
        for (std::size_t index = 0; index < function.signature->parameters.size(); ++index) {
            const auto prefix = "signature.parameter." + std::to_string(index) + ".";
            const auto& parameter = function.signature->parameters[index];
            fields.emplace(prefix + "name", parameter.name);
            fields.emplace(prefix + "type", parameter.type.value());
            fields.emplace(prefix + "ordinal", std::to_string(parameter.ordinal));
        }
    }
    if (idempotency_key.empty()) {
        // A changed termination contract must not be deduplicated against an older function snapshot.
        const bool no_return = function.no_return || (function.signature && function.signature->no_return);
        idempotency_key = "function-" + function.key.entity.value() + "-" + function.name + "-" + source +
                          "-noreturn-" + (no_return ? "1" : "0");
    }
    return EventDraft{project,      "function", function.key.entity.value(), "FunctionStateChanged", 1, correlation,
                      std::nullopt, source,     std::move(idempotency_key),  encode_fields(fields)};
}

} // namespace recode::core::events
