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

/// Summarizes a logical bulk operation committed through several individually atomic event frames.
struct ChunkedCommitSummary {
    /// Project revision immediately before the first chunk.
    Revision previous_revision;
    /// Project revision produced by the last successful chunk.
    Revision committed_revision;
    /// Number of committed event identities, including idempotent rows returned by successful chunks.
    std::size_t committed_event_count{};
    /// Number of bounded physical frames successfully published by this operation.
    std::size_t chunk_count{};
};

/// Owns an ordered read stream of committed project events.
struct EventStream {
    /// Committed event envelopes with every retained payload verified and hydrated before the stream is returned.
    std::vector<events::EventEnvelope> events;
};

/// Identifies one committed event-history prefix without materializing its envelopes.
///
/// Full recovery derives this identity from validated event frames. A matching SQLite checkpoint may reuse the
/// previously committed identity on ordinary open; unused frame bodies are then checksum-verified when selected.
struct EventHistoryPosition final {
    /// Project whose committed history prefix is described.
    ProjectId project;
    /// Global sequence at the end of the selected prefix; zero denotes the empty history.
    Revision revision;
    /// Event at the end of a non-empty prefix; the empty history has no event identity.
    std::optional<EventId> last_event_id;
    /// Persisted SHA-256 chain over canonical committed events through the selected revision.
    std::string prefix_identity;
};

/// Identifies an event-history entry found through a durable SQLite idempotency index.
struct EventIdempotencyMatch final {
    /// Exact idempotency key selected from the indexed history row.
    std::string idempotency_key;
    /// Stable identity of the authoritative event-log envelope.
    EventId event_id;
    /// Global sequence of the event used to recover its physical log frame.
    Revision revision;
};

/// Supplies bounded event-history lookups from the already-open SQLite projection.
///
/// A project session uses this interface to avoid rebuilding project-sized event-ID and idempotency maps in RAM.
/// The authoritative log remains responsible for frame checksums, event decoding, and corruption recovery.
class IEventLogIndex {
public:
    /// Releases the shared event-index boundary without owning its SQLite connection.
    virtual ~IEventLogIndex() = default;

    /// Reads the most recent durable history identity for one project.
    /// @param project Project identity whose checkpoint is selected.
    /// @return The persisted history head, an empty optional when no checkpoint exists, or a storage diagnostic.
    [[nodiscard]] virtual Result<std::optional<EventHistoryPosition>> event_history_head(
        const ProjectId& project) const = 0;

    /// Resolves a bounded set of stable event IDs to their global log sequence.
    /// @param project Project identity that scopes every requested event.
    /// @param event_ids Stable event IDs; the returned optionals preserve this exact input order.
    /// @return One optional sequence per input ID, or a storage diagnostic.
    [[nodiscard]] virtual Result<std::vector<std::optional<Revision>>> event_sequences(
        const ProjectId& project, std::span<const EventId> event_ids) const = 0;

    /// Resolves a bounded set of idempotency keys using the projection's persistent B-tree index.
    /// @param project Project identity that scopes the producer keys.
    /// @param idempotency_keys Non-empty candidate keys; duplicates are permitted and results are deduplicated.
    /// @return At most the earliest history match for each requested key, or a storage diagnostic.
    [[nodiscard]] virtual Result<std::vector<EventIdempotencyMatch>> event_idempotency_matches(
        const ProjectId& project, std::span<const std::string_view> idempotency_keys) const = 0;
};

/// Maximum number of envelopes allowed in one atomic physical event-log frame.
/// Large one-shot migration imports use this bounded ceiling to publish one log/projection transaction.
inline constexpr std::size_t maximum_event_batch_event_count{16'384U};

/// Maximum number of envelopes returned by one indexed multi-event lookup.
inline constexpr std::size_t maximum_event_read_batch_event_count{4096U};

/// Maximum source payload bytes staged by one atomic physical event-log frame.
inline constexpr std::uint64_t maximum_event_batch_input_bytes{64U * 1024U * 1024U};

/// Maximum encoded bytes written for one new v2 frame, including event metadata and length prefixes.
inline constexpr std::uint64_t maximum_event_batch_encoded_bytes{128U * 1024U * 1024U};

/// Target event count used when a logical bulk operation publishes bounded atomic chunks.
inline constexpr std::size_t target_event_chunk_count{1024U};

/// Target source payload bytes used when a logical bulk operation publishes bounded atomic chunks.
inline constexpr std::uint64_t target_event_chunk_input_bytes{8U * 1024U * 1024U};

/// Estimates the source bytes one event draft can contribute to a bounded staging operation.
/// @param draft Event content used to select a safe chunk boundary before envelope encoding begins.
/// @return A saturating byte estimate that includes payload, metadata strings, and framing overhead.
[[nodiscard]] inline std::uint64_t estimate_event_draft_storage_bytes(const events::EventDraft& draft) noexcept {
    // Reserve the generated event ID, scalar fields, and length prefixes before adding caller-owned string bytes.
    auto total = std::uint64_t{128U};
    // Saturation keeps untrusted metadata sizes from wrapping below the configured chunk and frame budgets.
    const auto add = [&total](std::size_t size) {
        const auto bytes = static_cast<std::uint64_t>(size);
        if (bytes > std::numeric_limits<std::uint64_t>::max() - total)
            total = std::numeric_limits<std::uint64_t>::max();
        else
            total += bytes;
    };
    add(draft.project.value().size());
    add(draft.aggregate_kind.size());
    add(draft.aggregate_id.size());
    add(draft.event_type.size());
    add(draft.correlation.value().size());
    if (draft.causation)
        add(draft.causation->value().size());
    add(draft.source_service.size());
    add(draft.idempotency_key.size());
    add(draft.payload.size());
    return total;
}

/// Receives one ordered, bounded slice of hydrated committed events during sequential history traversal.
using EventBatchVisitor = std::function<Result<void>(std::span<const events::EventEnvelope>)>;

/// Receives a bounded project batch with the exact verified log position at its final event.
using EventPositionedBatchVisitor =
    std::function<Result<void>(std::span<const events::EventEnvelope>, const EventHistoryPosition&)>;

/// Supplies bounded event batches to a consumer without materializing the complete history.
using EventHistoryReader = std::function<Result<void>(const EventBatchVisitor&)>;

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

    /// Loads one committed event by stable identity from authoritative storage.
    /// @param project Project identity that scopes this lookup.
    /// @param event_id Stable event identity selected by a history consumer.
    /// @return The fully hydrated event, an empty optional when the project has no such event, or an integrity/I/O error.
    [[nodiscard]] virtual Result<std::optional<events::EventEnvelope>>
    read_event(const ProjectId& project, const EventId& event_id) const = 0;

    /// Loads a bounded set of committed events by stable identity under one read operation.
    /// Missing identities, identities owned by another project, or corrupted frames fail the whole batch because
    /// callers use this contract to materialize rows already selected by an authoritative projection index.
    /// @param project Project identity that scopes every requested record.
    /// @param event_ids Stable event identities selected from a bounded index page, in the required result order.
    /// @return Fully hydrated events in the same order, or an argument, history, payload, or integrity diagnostic.
    [[nodiscard]] virtual Result<std::vector<events::EventEnvelope>>
    read_events(const ProjectId& project, std::span<const EventId> event_ids) const = 0;

    /// Visits committed events from a revision in bounded, sequence-ordered batches.
    /// @param project Project identity that scopes this operation.
    /// @param from Inclusive global sequence from which to begin traversal.
    /// @param maximum_batch_events Upper bound for each callback span; implementations may use a smaller bound.
    /// @param visitor Consumer that must finish before the next batch is read; the span is valid only during callback.
    /// @return Success after traversal and every callback, or the first history, payload, or consumer error.
    [[nodiscard]] virtual Result<void> for_each_batch(const ProjectId& project, Revision from,
                                                       std::size_t maximum_batch_events,
                                                       const EventBatchVisitor& visitor) const = 0;

    /// Visits committed events with the exact event-log position for each delivered batch.
    /// @param project Project identity that scopes this operation.
    /// @param from Inclusive global sequence from which to begin traversal.
    /// @param maximum_batch_events Upper bound for each callback span; implementations may use a smaller bound.
    /// @param visitor Consumer that must finish before the next batch is read; both arguments are callback-scoped.
    /// @return Success after traversal and every callback, or the first history, payload, or consumer error.
    [[nodiscard]] virtual Result<void>
    for_each_batch_with_position(const ProjectId& project, Revision from, std::size_t maximum_batch_events,
                                 const EventPositionedBatchVisitor& visitor) const = 0;

    /// Returns the last committed project revision.
    /// @param project Project identity that scopes this operation.
    [[nodiscard]] virtual Result<Revision> last_revision(const ProjectId& project) const = 0;

    /// Returns the durable identity of one exact committed prefix for checkpoint validation.
    /// @param project Project identity that scopes this history position.
    /// @param revision Exact global sequence at the end of the requested prefix; zero selects the empty prefix.
    /// @return The matching project prefix, empty when the sequence is not a committed project boundary, or an
    /// integrity/I/O diagnostic. A current SQLite checkpoint may supply its previously committed prefix identity
    /// without rereading every frame; selected frames and all full-recovery frames still require checksum validation.
    [[nodiscard]] virtual Result<std::optional<EventHistoryPosition>>
    history_position(const ProjectId& project, Revision revision) const = 0;

    /// Flushes durable bytes according to the store policy.
    [[nodiscard]] virtual Result<void> flush() = 0;

    /// Closes files and releases store resources.
    virtual void close() noexcept = 0;
};

} // namespace recode::core::contracts
