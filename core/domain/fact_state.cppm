// Module purpose: This module gives durable project facts explicit knowledge and selection states so replay can tell
// an unknown fact from an unavailable fact or a deliberate empty value without inventing reverse-engineering data.
export module recode.core.fact_state;

import std;

export namespace recode::core {

/// Describes what a persisted fact says about its value; deletion is represented by a tombstone event.
enum class FactState : std::uint8_t {
    unknown,     ///< No producer has established whether a value exists.
    unavailable, ///< A producer assessed the fact but could not retrieve it from available inputs.
    empty,       ///< The fact was assessed and is deliberately or semantically empty.
    present,     ///< The fact was assessed and has a value, including a false boolean value.
};

/// Distinguishes a retained alternative from a value explicitly chosen by a user or an authoritative policy.
enum class CandidateSelectionState : std::uint8_t {
    candidate, ///< Keep this interpretation available without claiming it is the selected interpretation.
    selected,  ///< This interpretation was explicitly selected for the current project view.
};

} // namespace recode::core
