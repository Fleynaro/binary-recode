// Module purpose: This module declares the durable event-history boundary. It keeps shared callers independent of
// runtime infrastructure so implementations can be composed or replaced without changing the core interface.
export module recode.core.contracts.event_store;

import std;
import recode.core.events.event;
import recode.core.identifiers;
import recode.core.diagnostics;

export namespace recode::core::contracts {

/// Reports identities and committed envelopes from one append operation.
struct AppendResult {
    /// Project revision immediately before the append.
    Revision previous_revision;
    /// Project revision produced by the successful commit.
    Revision committed_revision;
    /// Committed event batch with complete payload bytes resolved for immediate projection application.
    events::EventBatch batch;
};

/// Owns an ordered read stream of committed project events.
struct EventStream {
    /// Committed event envelopes with every retained payload verified and hydrated before the stream is returned.
    std::vector<events::EventEnvelope> events;
};

/// Persists append-only project history and performs torn-tail recovery.
class IEventStore {
public:
    /// Releases an event store through its contract.
    virtual ~IEventStore() = default;

    /// Appends uncommitted drafts as one logical batch and assigns event identities/sequences.
    /// A successful result identifies the whole committed batch; a failed append must never expose a committed prefix.
    /// If storage rollback cannot be confirmed, callers must recover the store and retry with the same idempotency
    /// keys before claiming whether the batch committed.
    /// @param project Project identity that scopes this operation.
    /// @param drafts Event drafts to append and apply in one commit.
    [[nodiscard]] virtual Result<AppendResult> append(const ProjectId& project,
                                                      std::span<const events::EventDraft> drafts) = 0;

    /// Reads events from a revision, inclusive.
    /// @param project Project identity that scopes this operation.
    /// @param from Address or replay position from which to begin the operation.
    [[nodiscard]] virtual Result<EventStream> read(const ProjectId& project, Revision from) const = 0;

    /// Returns the last committed project revision.
    /// @param project Project identity that scopes this operation.
    [[nodiscard]] virtual Result<Revision> last_revision(const ProjectId& project) const = 0;

    /// Flushes durable bytes according to the store policy.
    [[nodiscard]] virtual Result<void> flush() = 0;

    /// Closes files and releases store resources.
    virtual void close() noexcept = 0;
};

} // namespace recode::core::contracts
