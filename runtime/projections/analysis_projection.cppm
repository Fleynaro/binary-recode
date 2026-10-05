// Module purpose: This module materializes analyzer run status from committed events so clients can query analysis
// lifecycle independently from transient workers.
export module recode.runtime.projections.analysis;

import std;
import recode.core;
import recode.core.events.event;

export namespace recode::runtime::projections {

namespace core = recode::core;

/// Tracks analysis-run lifecycle records separately from software-model rows.
class AnalysisProjection final {
public:
    /// Records one committed analysis lifecycle event.
    /// @param event Committed event envelope to encode, apply, or inspect.
    void apply(const core::events::EventEnvelope& event) {
        if (event.event_type == "AnalysisRunStateChanged")
            runs_[event.aggregate_id] = core::events::decode_fields(event.payload)["status"];
    }

    /// Returns the last known status of an analysis run.
    /// @param run Analysis run identity selected for execution.
    [[nodiscard]] std::optional<std::string> status(std::string_view run) const {
        const auto iterator = runs_.find(std::string(run));
        return iterator == runs_.end() ? std::nullopt : std::optional{iterator->second};
    }

private:
    /// Latest analysis run identity indexed by project identity.
    std::map<std::string, std::string> runs_;
};

} // namespace recode::runtime::projections
