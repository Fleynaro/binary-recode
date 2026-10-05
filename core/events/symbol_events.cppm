// Module purpose: This module creates typed, replayable event payloads for symbol creation and update changes. Keeping
// the event schema in core allows durable history to rebuild projections without calling feature services.
export module recode.core.events.symbol;

import std;
import recode.core.events.event;
import recode.core.identifiers;
import recode.core.symbol;

export namespace recode::core::events {

/// Creates a symbol upsert event with source-priority information.
/// @param project Project identity that scopes this operation.
/// @param symbol Symbol state to persist in the project event stream.
/// @param correlation Correlation identity used to associate this request with its result.
[[nodiscard]] inline EventDraft symbol_state_changed(const ProjectId& project, const Symbol& symbol,
                                                     const CorrelationId& correlation) {
    return EventDraft{project,
                      "symbol",
                      symbol.id.value(),
                      "SymbolStateChanged",
                      1,
                      correlation,
                      std::nullopt,
                      "symbol",
                      "symbol-" + symbol.id.value(),
                      encode_fields({{"id", symbol.id.value()},
                                     {"address", symbol.address ? std::to_string(symbol.address->offset) : ""},
                                     {"name", symbol.name},
                                     {"namespace", symbol.namespace_name},
                                     {"priority", std::to_string(symbol.source_priority)}})};
}

} // namespace recode::core::events
