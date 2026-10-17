// Module purpose: This module applies committed event envelopes to projections in order, rebuilding current project
// views from durable history.
export module recode.runtime.event_store.replay;

import std;
import recode.core;
import recode.core.contracts.event_store;
import recode.core.contracts.projection;

export namespace recode::runtime::event_store {

namespace core = recode::core;

/// Rebuilds a projection directly from committed event history.
/// @param store Event store from which the selected project history is read.
/// @param projection Projection that receives committed event state.
/// @param project Project identity that scopes this operation.
[[nodiscard]] inline core::Result<void>
replay(core::contracts::IEventStore& store, core::contracts::IProjection& projection, const core::ProjectId& project) {
    const core::contracts::EventHistoryReader read_history = [&](const core::contracts::EventBatchVisitor& visitor) {
        return store.for_each_batch(project, core::Revision{1U}, core::contracts::target_event_chunk_count, visitor);
    };
    return projection.rebuild_stream(read_history);
}

} // namespace recode::runtime::event_store
