// Module purpose: This module stores durable runtime task metadata in a SQLite sidecar that is independent from the
// rebuildable project projection. It owns queue definitions, pre-append dispatch gates, pending-task coalescing, and
// atomic task claims so runtime handlers can execute expensive work without losing it across process failure.
export module recode.runtime.task_queue.sqlite_store;

import std;
import recode.core;
import recode.observability.telemetry;
import recode.runtime.storage.sqlite_connection;

namespace task_queue_detail {

namespace core = recode::core;

/// Converts an unsigned decimal value stored by SQLite text affinity without accepting partial or negative values.
/// @param text Complete decimal representation read from a runtime sidecar row.
/// @param label Field name used to produce a bounded storage diagnostic.
/// @return Parsed unsigned value, or a storage error if the row is malformed.
[[nodiscard]] core::Result<std::uint64_t> parse_u64(std::string_view text, std::string_view label) {
    std::uint64_t value{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size())
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Runtime task database contains an invalid " + std::string(label)));
    return value;
}

/// Converts a signed decimal value stored by SQLite without accepting partial text.
/// @param text Complete decimal representation read from a runtime sidecar row.
/// @param label Field name used to produce a bounded storage diagnostic.
/// @return Parsed signed value, or a storage error if the row is malformed.
[[nodiscard]] core::Result<std::int64_t> parse_i64(std::string_view text, std::string_view label) {
    std::int64_t value{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size())
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Runtime task database contains an invalid " + std::string(label)));
    return value;
}

/// Returns the current Unix time in milliseconds for durable queue and lease timestamps.
/// @return Nonnegative system-clock milliseconds, or zero if the platform clock predates the Unix epoch.
[[nodiscard]] std::int64_t now_milliseconds() noexcept {
    const auto elapsed = std::chrono::system_clock::now().time_since_epoch();
    const auto count = std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();
    return std::max<std::int64_t>(0, count);
}

/// Owns one SQLite transaction and rolls it back unless the caller commits successfully.
/// The connection remains shared with the queue store, while the store mutex prevents interleaved transactions.
class Transaction final {
public:
    /// Starts an immediate write transaction so cross-process claims and pending coalescing serialize.
    /// @param connection Open runtime sidecar connection that outlives the transaction.
    /// @return Active transaction, or the SQLite begin error.
    [[nodiscard]] static core::Result<Transaction> begin(
        std::shared_ptr<recode::runtime::storage::SqliteConnection> connection) {
        if (const auto begun = connection->execute("BEGIN IMMEDIATE;"); !begun)
            return std::unexpected(begun.error());
        return Transaction{std::move(connection)};
    }

    /// Rolls back an uncommitted transaction so an early error cannot expose half a task transition.
    ~Transaction() {
        rollback();
    }

    /// Transfers ownership of the active transaction without duplicating rollback responsibility.
    /// @param other Transaction whose connection and active state are transferred.
    Transaction(Transaction&& other) noexcept
        : connection_(std::move(other.connection_)), active_(std::exchange(other.active_, false)) {}

    /// Prevents copying a transaction and issuing duplicate commits or rollbacks.
    Transaction(const Transaction&) = delete;

    /// Prevents copying a transaction and issuing duplicate commits or rollbacks.
    Transaction& operator=(const Transaction&) = delete;

    /// Commits the transaction and disables destructor rollback.
    /// @return Success or the SQLite commit error; a failed commit remains eligible for rollback.
    [[nodiscard]] core::Result<void> commit() {
        if (!active_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Runtime task transaction is no longer active"));
        if (const auto committed = connection_->execute("COMMIT;"); !committed)
            return std::unexpected(committed.error());
        active_ = false;
        return {};
    }

private:
    /// Takes ownership of the connection used by the active transaction.
    /// @param connection Open SQLite connection that owns the transaction.
    explicit Transaction(std::shared_ptr<recode::runtime::storage::SqliteConnection> connection)
        : connection_(std::move(connection)) {}

    /// Rolls back an active transaction without throwing during stack unwinding.
    void rollback() noexcept {
        if (active_ && connection_)
            static_cast<void>(connection_->execute("ROLLBACK;"));
        active_ = false;
    }

    /// Connection on which the transaction was opened.
    std::shared_ptr<recode::runtime::storage::SqliteConnection> connection_;
    /// Whether destruction still owns rollback responsibility.
    bool active_{true};
};

} // namespace task_queue_detail

export namespace recode::runtime::task_queue {

namespace core = recode::core;
namespace storage = recode::runtime::storage;
namespace telemetry = recode::observability::telemetry;

/// Describes a durable queue item using only serializable values, never a process pointer or captured callback.
struct TaskRequest final {
    /// Stable queue name used for independent concurrency configuration.
    std::string queue_name;
    /// Stable handler kind registered by the runtime when the project opens.
    std::string task_kind;
    /// Resource key used to coalesce pending work while preserving a new request behind running work.
    std::string deduplication_key;
    /// Optional stable function identity for function-scoped work.
    std::string function_identity;
    /// Versioned JSON payload consumed by the registered task handler.
    std::string payload_json{"{}"};
    /// Requested source fingerprint; a pending row may be advanced to a newer fingerprint.
    std::string input_fingerprint;
    /// Desired project revision captured by the request.
    std::uint64_t requested_revision{};
    /// Lower numeric values are selected first within one queue.
    std::int32_t priority{};
    /// Optional pre-append batch whose dispatch gate must be released before this task is claimable.
    std::optional<std::int64_t> gate_batch_id;
};

/// Returns the durable identity and coalescing outcome of a task submission.
struct EnqueueResult final {
    /// SQLite-generated task identity that remains stable across process restarts.
    std::int64_t task_id{};
    /// True when the request reused an existing pending row.
    bool coalesced{};
};

/// Stores the observable durable portion of one task row without loading its result payload.
struct TaskRecord final {
    /// SQLite-generated stable task identity.
    std::int64_t task_id{};
    /// Queue name that applies the concurrency policy.
    std::string queue_name;
    /// Handler kind that selects the runtime operation.
    std::string task_kind;
    /// Resource identity used to find pending work; running generations always receive successors.
    std::string deduplication_key;
    /// Optional function entity identity associated with this task.
    std::string function_identity;
    /// Versioned serialized handler input.
    std::string payload_json;
    /// Input fingerprint requested for generation-fenced publication.
    std::string input_fingerprint;
    /// Project revision whose inputs the handler should observe.
    std::uint64_t requested_revision{};
    /// State name stored by the queue state machine.
    std::string status;
    /// Number of durable claims made for this task.
    std::uint32_t attempt_count{};
    /// Current process owner when the task is running.
    std::string lease_owner;
    /// Expiry time for the current lease in Unix milliseconds.
    std::int64_t lease_expires_at_ms{};
    /// Optional pre-append batch that gates this task from dispatch.
    std::optional<std::int64_t> gate_batch_id;
    /// Unix time in milliseconds when this durable task first entered its queue.
    std::int64_t created_at_ms{};
    /// Unix time in milliseconds when this task last changed state or requested generation.
    std::int64_t updated_at_ms{};
    /// Unix time in milliseconds when a worker first claimed this task; zero means never claimed.
    std::int64_t started_at_ms{};
    /// Unix time in milliseconds when this task reached a terminal state; zero means it is nonterminal.
    std::int64_t completed_at_ms{};
    /// Compact durable result or terminal disposition, never a source/graph payload.
    std::string result_key;
    /// Bounded diagnostic retained for queue inspection, with binary/request data excluded by handlers.
    std::string last_error;
    /// Per-task correlation identity retained so one history row opens only its own telemetry operation.
    std::string operation_id;
    /// W3C parent context captured at task creation and restored by the dispatcher before execution.
    std::string traceparent;
};

/// Keeps only bounded fields needed to render one task-history page row.
struct TaskPageRecord final {
    /// SQLite-generated stable task identity.
    std::int64_t task_id{};
    /// Queue name that applies the concurrency policy.
    std::string queue_name;
    /// Handler kind that selects the runtime operation.
    std::string task_kind;
    /// Resource identity used to find pending work.
    std::string deduplication_key;
    /// Optional function entity identity associated with this task.
    std::string function_identity;
    /// Input fingerprint requested for generation-fenced publication.
    std::string input_fingerprint;
    /// Project revision whose inputs the handler should observe.
    std::uint64_t requested_revision{};
    /// State name stored by the queue state machine.
    std::string status;
    /// Number of durable claims made for this task.
    std::uint32_t attempt_count{};
    /// Expiry time for the current lease in Unix milliseconds.
    std::int64_t lease_expires_at_ms{};
    /// Unix time in milliseconds when this durable task first entered its queue.
    std::int64_t created_at_ms{};
    /// Unix time in milliseconds when this task last changed state or requested generation.
    std::int64_t updated_at_ms{};
    /// Unix time in milliseconds when a worker first claimed this task; zero means never claimed.
    std::int64_t started_at_ms{};
    /// Unix time in milliseconds when this task reached a terminal state; zero means it is nonterminal.
    std::int64_t completed_at_ms{};
    /// Compact durable result or terminal disposition, never a source/graph payload.
    std::string result_key;
    /// Bounded diagnostic retained for queue inspection.
    std::string last_error;
    /// Per-task correlation identity retained so one history row opens only its own telemetry operation.
    std::string operation_id;
};

/// Aggregates task counts without returning a project-sized task list.
struct QueueCounts final {
    /// Monotonic queue-scoped change number advanced by durable task row inserts, updates, and deletes.
    std::uint64_t revision{};
    /// Pending tasks, including tasks whose pre-append gate is still closed.
    std::uint64_t pending{};
    /// Currently leased task rows.
    std::uint64_t running{};
    /// Tasks waiting for retry backoff.
    std::uint64_t retry_wait{};
    /// Successfully published tasks retained in history.
    std::uint64_t completed{};
    /// Terminal failures retained for inspection.
    std::uint64_t failed{};
    /// User- or project-cancelled tasks retained in history.
    std::uint64_t cancelled{};
    /// Stale task generations prevented from publishing after a newer request arrived.
    std::uint64_t superseded{};
};

/// Reports the durable dispatch policy selected for one queue lane.
struct QueueConfiguration final {
    /// Maximum number of simultaneous claims the store permits for this lane.
    std::uint32_t concurrency_limit{1};
    /// Whether the lane accepts new claims while disabled work remains durably queued.
    bool enabled{};
};

/// Owns the durable queue schema and SQL state transitions in the runtime sidecar.
/// The sidecar is independent of projection.sqlite, and all public write sequences use an immediate transaction.
class SqliteTaskQueue final {
public:
    /// Opens or creates the runtime sidecar and applies the queue component's versioned schema.
    /// @param path Project-local runtime SQLite sidecar path.
    /// @return Shared queue store, or a diagnostic that leaves project history and projection untouched.
    [[nodiscard]] static core::Result<std::shared_ptr<SqliteTaskQueue>> open(const std::filesystem::path& path) {
        std::error_code filesystem_error;
        const bool existing_file = std::filesystem::exists(path, filesystem_error);
        if (filesystem_error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to inspect the runtime task sidecar",
                                                     "Verify that the project directory and SQLite file are readable."));
        if (existing_file) {
            // Reject an unrelated SQLite file before opening a writable connection can switch its journal mode.
            auto probe = storage::SqliteConnection::open_readonly(path);
            if (!probe)
                return std::unexpected(probe.error());
            if (const auto identity = (*probe)->verify_runtime_sidecar_identity(); !identity)
                return std::unexpected(identity.error());
        }
        auto connection = storage::SqliteConnection::open(path);
        if (!connection)
            return std::unexpected(connection.error());
        if (const auto identity = (*connection)->ensure_runtime_sidecar_identity(); !identity)
            return std::unexpected(identity.error());
        auto queue = std::shared_ptr<SqliteTaskQueue>(new SqliteTaskQueue(std::move(*connection)));
        if (const auto initialized = queue->initialize_schema(); !initialized)
            return std::unexpected(initialized.error());
        return queue;
    }

    /// Inserts or updates a queue concurrency policy without disturbing active leases.
    /// @param queue_name Stable queue identifier used by task rows.
    /// @param concurrency_limit Maximum number of simultaneously claimed tasks, which must be positive.
    /// @return Success or a validation/storage diagnostic.
    [[nodiscard]] core::Result<void> configure_queue(std::string_view queue_name, std::uint32_t concurrency_limit) {
        if (queue_name.empty() || concurrency_limit == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Task queue name and positive concurrency limit are required"));
        const std::array<std::string, 2> values{std::string(queue_name), std::to_string(concurrency_limit)};
        const auto written = connection_->execute_cached(
            "INSERT INTO runtime_queues(queue_name, concurrency_limit, enabled) VALUES(?, ?, 1) "
            "ON CONFLICT(queue_name) DO UPDATE SET concurrency_limit=excluded.concurrency_limit, enabled=1;",
            values);
        if (!written)
            return std::unexpected(written.error());
        return {};
    }

    /// Registers a live runtime session so other openers preserve its gated mutation batches.
    /// @param session_id Unique process/session identity shared by batches and dispatcher heartbeats.
    /// @return Success after an active heartbeat row is durable, or a validation/storage diagnostic.
    [[nodiscard]] core::Result<void> register_session(std::string_view session_id) {
        if (session_id.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Runtime session registration requires a stable identity"));
        std::scoped_lock lock{mutex_};
        const auto registered = connection_->execute_cached(
            "INSERT INTO queue_sessions(session_id,heartbeat_at_ms,active) VALUES(?,?,1) "
            "ON CONFLICT(session_id) DO UPDATE SET heartbeat_at_ms=excluded.heartbeat_at_ms,active=1;",
            std::array<std::string, 2>{std::string(session_id),
                                       std::to_string(task_queue_detail::now_milliseconds())});
        if (!registered)
            return std::unexpected(registered.error());
        return {};
    }

    /// Refreshes one active runtime-session lease while recovery or task execution remains alive.
    /// @param session_id Registered session identity whose heartbeat is renewed.
    /// @return Success only when the session remains registered and active.
    [[nodiscard]] core::Result<void> heartbeat_session(std::string_view session_id) {
        if (session_id.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Runtime session heartbeat requires an identity"));
        std::scoped_lock lock{mutex_};
        const auto updated = connection_->execute_cached(
            "UPDATE queue_sessions SET heartbeat_at_ms=? WHERE session_id=? AND active=1;",
            std::array<std::string, 2>{std::to_string(task_queue_detail::now_milliseconds()),
                                       std::string(session_id)});
        if (!updated)
            return std::unexpected(updated.error());
        if (*updated != 1)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Runtime session heartbeat no longer owns an active row"));
        return {};
    }

    /// Marks a closed session inactive while retaining its batch history for recovery by the next opener.
    /// @param session_id Registered session identity that has stopped dispatch and project mutations.
    /// @return Success or a sidecar state-transition error.
    [[nodiscard]] core::Result<void> close_session(std::string_view session_id) {
        if (session_id.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Runtime session close requires an identity"));
        std::scoped_lock lock{mutex_};
        const auto updated = connection_->execute_cached(
            "UPDATE queue_sessions SET heartbeat_at_ms=?,active=0 WHERE session_id=?;",
            std::array<std::string, 2>{std::to_string(task_queue_detail::now_milliseconds()),
                                       std::string(session_id)});
        if (!updated)
            return std::unexpected(updated.error());
        return {};
    }

    /// Creates a closed dispatch gate before the corresponding project event is appended.
    /// @param session_id Runtime session that owns the pre-append mutation batch.
    /// @param target_revision Expected event revision after the mutation is appended.
    /// @return Durable gate identity or the sidecar write error.
    [[nodiscard]] core::Result<std::int64_t> create_gated_batch(std::string_view session_id,
                                                                std::uint64_t target_revision) {
        if (session_id.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A task dispatch gate requires a runtime session identity"));
        std::scoped_lock lock{mutex_};
        auto transaction = task_queue_detail::Transaction::begin(connection_);
        if (!transaction)
            return std::unexpected(transaction.error());
        const std::array<std::string, 3> values{std::string(session_id), std::to_string(target_revision),
                                                std::to_string(task_queue_detail::now_milliseconds())};
        const auto inserted = connection_->execute_cached(
            "INSERT INTO queue_batches(session_id, target_revision, state, created_at_ms) VALUES(?, ?, 'gated', ?);",
            values);
        if (!inserted)
            return std::unexpected(inserted.error());
        const auto batch_id = connection_->scalar_u64("SELECT last_insert_rowid();");
        if (!batch_id || *batch_id > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
            return std::unexpected(batch_id ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                                 "Task batch identity exceeds the supported range")
                                            : batch_id.error());
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        return static_cast<std::int64_t>(*batch_id);
    }

    /// Atomically coalesces pending work and inserts a successor whenever its matching generation is already running.
    /// @param requests Serializable task descriptions for one page of impacted functions.
    /// @return One durable identity per input request, including coalesced requests, or a rolled-back page error.
    [[nodiscard]] core::Result<std::vector<EnqueueResult>> enqueue_page(std::span<const TaskRequest> requests) {
        if (requests.empty())
            return std::vector<EnqueueResult>{};
        std::scoped_lock lock{mutex_};
        auto transaction = task_queue_detail::Transaction::begin(connection_);
        if (!transaction)
            return std::unexpected(transaction.error());
        telemetry::Span span{"task_queue.enqueue_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "task_queue"};
        span.attribute("recode.task_queue.page_size", static_cast<std::int64_t>(requests.size()));
        std::vector<EnqueueResult> results;
        results.reserve(requests.size());
        for (const auto& request : requests) {
            if (request.queue_name.empty() || request.task_kind.empty() || request.deduplication_key.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Task queue, kind, and deduplication key are required"));
            if (request.requested_revision > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Task revision exceeds SQLite's signed integer range"));
            const std::array<std::string, 2> queue_values{request.queue_name, "1"};
            if (const auto ensured = connection_->execute_cached(
                    "INSERT OR IGNORE INTO runtime_queues(queue_name, concurrency_limit, enabled) VALUES(?, ?, 1);",
                    queue_values);
                !ensured)
                return std::unexpected(ensured.error());

            const std::array<std::string, 3> find_values{request.queue_name, request.task_kind,
                                                          request.deduplication_key};
            const auto pending = connection_->query_text_rows(
                "SELECT task_id FROM runtime_tasks WHERE queue_name=? AND task_kind=? AND deduplication_key=? "
                "AND status='pending' LIMIT 1;",
                find_values);
            if (!pending)
                return std::unexpected(pending.error());
            const auto gate_text = request.gate_batch_id ? std::to_string(*request.gate_batch_id) : std::string{};
            if (!pending->empty()) {
                const auto task_id = task_queue_detail::parse_i64(pending->front().front(), "pending task identity");
                if (!task_id)
                    return std::unexpected(task_id.error());
                const auto requested_revision = std::to_string(request.requested_revision);
                const std::array<std::string, 11> update_values{
                    requested_revision, request.payload_json, requested_revision, request.input_fingerprint,
                    requested_revision, std::to_string(request.priority), gate_text, requested_revision, gate_text,
                    std::to_string(task_queue_detail::now_milliseconds()), std::to_string(*task_id)};
                // A pending row may already belong to a released earlier mutation. Rebind it to the newest gate so
                // coalescing cannot make newer work visible before its own event reaches the projection. Revision
                // comparisons also keep a stale background scan from downgrading a newer pending successor.
                const auto updated = connection_->execute_cached(
                    "UPDATE runtime_tasks SET payload_json=CASE WHEN requested_revision<=CAST(? AS INTEGER) THEN ? "
                    "ELSE payload_json END, "
                    "input_fingerprint=CASE WHEN requested_revision<=CAST(? AS INTEGER) THEN ? ELSE input_fingerprint "
                    "END,requested_revision=MAX(requested_revision,CAST(? AS INTEGER)),"
                    "priority=MIN(priority,CAST(? AS INTEGER)), "
                    "gate_batch_id=CASE WHEN ?<>'' AND requested_revision<=CAST(? AS INTEGER) THEN ? ELSE gate_batch_id END, "
                    "updated_at_ms=? WHERE task_id=? "
                    "AND status='pending';",
                    update_values);
                if (!updated)
                    return std::unexpected(updated.error());
                results.push_back(EnqueueResult{*task_id, true});
                continue;
            }

            // A request arriving after claim is a distinct successor even when its inputs are byte-for-byte equal;
            // only pending work is replaceable, so an executing generation can never consume a newer request.
            // Each durable row owns a separate trace root so one task's viewer link cannot expand to every sibling
            // created by the same bulk request. The saved parent lets delayed execution continue this task trace.
            const auto parent_operation_id = telemetry::current_operation_id();
            const auto operation_id = telemetry::make_operation_id();
            const auto task_root = telemetry::create_root_context(operation_id);
            telemetry::Span created_span{"task_queue.task.enqueued", operation_id, telemetry::SpanKind::internal,
                                         "task_queue", &task_root};
            created_span.attribute("recode.task.kind", request.task_kind);
            created_span.attribute("recode.task_queue.name", request.queue_name);
            if (!parent_operation_id.empty())
                created_span.attribute("recode.task_queue.enqueue_operation_id", parent_operation_id.value());
            const auto traceparent = telemetry::capture_context(operation_id).traceparent();
            const auto now = std::to_string(task_queue_detail::now_milliseconds());
            const std::array<std::string, 13> insert_values{
                request.queue_name, request.task_kind, request.deduplication_key, request.function_identity,
                request.payload_json, request.input_fingerprint, std::to_string(request.requested_revision),
                std::to_string(request.priority), gate_text, now, now, operation_id.value(), traceparent};
            const auto inserted = connection_->execute_cached(
                "INSERT INTO runtime_tasks(queue_name, task_kind, deduplication_key, function_identity, payload_json, "
                "input_fingerprint, requested_revision, status, priority, gate_batch_id, created_at_ms, updated_at_ms, "
                "operation_id, traceparent) "
                "VALUES(?, ?, ?, ?, ?, ?, ?, 'pending', ?, NULLIF(?, ''), ?, ?, ?, ?);",
                insert_values);
            if (!inserted)
                return std::unexpected(inserted.error());
            const auto task_id = connection_->scalar_u64("SELECT last_insert_rowid();");
            if (!task_id || *task_id > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                return std::unexpected(task_id ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                                    "Task identity exceeds the supported range")
                                               : task_id.error());
            created_span.attribute("recode.task.id", static_cast<std::int64_t>(*task_id));
            created_span.result("created");
            results.push_back(EnqueueResult{static_cast<std::int64_t>(*task_id), false});
        }
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        span.result("enqueued");
        return results;
    }

    /// Opens the dispatch gate only after the associated event append and projection are known to be safe.
    /// @param batch_id Durable pre-append task batch to release.
    /// @return Success or the SQLite state-transition error.
    [[nodiscard]] core::Result<void> release_batch(std::int64_t batch_id) {
        std::scoped_lock lock{mutex_};
        const std::array<std::string, 2> values{std::to_string(task_queue_detail::now_milliseconds()),
                                                std::to_string(batch_id)};
        const auto released = connection_->execute_cached(
            "UPDATE queue_batches SET state='released', released_at_ms=? WHERE batch_id=? AND state='gated';", values);
        if (!released)
            return std::unexpected(released.error());
        return {};
    }

    /// Releases gates only when their session owner is closed or its heartbeat is stale after projection recovery.
    /// @param recovering_session_id Current session whose event-log/projection recovery completed before this call.
    /// @param stale_after Minimum heartbeat age before a missing owner is treated as abandoned.
    /// @return Number of gate rows released, or a validation/storage diagnostic.
    [[nodiscard]] core::Result<std::uint64_t>
    release_recovered_batches(std::string_view recovering_session_id,
                              std::chrono::milliseconds stale_after = std::chrono::minutes{2}) {
        if (recovering_session_id.empty() || stale_after < std::chrono::milliseconds::zero())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Gate recovery requires a session and nonnegative staleness window"));
        std::scoped_lock lock{mutex_};
        auto transaction = task_queue_detail::Transaction::begin(connection_);
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto now = task_queue_detail::now_milliseconds();
        const auto stale_window = std::max<std::int64_t>(0, stale_after.count());
        const auto cutoff = now < std::numeric_limits<std::int64_t>::min() + stale_window
                                ? std::numeric_limits<std::int64_t>::min()
                                : now - stale_window;
        const std::array<std::string, 3> values{std::to_string(now), std::string(recovering_session_id),
                                                std::to_string(cutoff)};
        const auto released = connection_->execute_cached(
            "UPDATE queue_batches SET state='released', released_at_ms=? WHERE state='gated' AND session_id<>? "
            "AND NOT EXISTS(SELECT 1 FROM queue_sessions s WHERE s.session_id=queue_batches.session_id "
            "AND s.active=1 AND s.heartbeat_at_ms>=?);",
            values);
        if (!released)
            return std::unexpected(released.error());
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        return static_cast<std::uint64_t>(*released);
    }

    /// Promotes due retries and claims the next eligible task while enforcing lane concurrency in one transaction.
    /// @param queue_name Queue whose priority-ordered task should be claimed.
    /// @param lease_owner Unique process/worker token recorded for recovery and completion checks.
    /// @param lease_duration Duration before an abandoned claim can be retried.
    /// @return Claimed task, an empty optional when the queue has no available work, or a storage error.
    [[nodiscard]] core::Result<std::optional<TaskRecord>>
    claim_next(std::string_view queue_name, std::string_view lease_owner, std::chrono::milliseconds lease_duration) {
        if (queue_name.empty() || lease_owner.empty() || lease_duration <= std::chrono::milliseconds::zero())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Queue name, lease owner, and positive lease duration are required"));
        std::scoped_lock lock{mutex_};
        const std::array<std::string, 2> readiness_values{
            std::to_string(task_queue_detail::now_milliseconds()), std::string(queue_name)};
        const auto readiness = connection_->query_text_rows(
            "SELECT q.enabled, q.concurrency_limit, "
            "(SELECT count(*) FROM runtime_tasks running WHERE running.queue_name=q.queue_name "
            "AND running.status='running'), "
            "EXISTS(SELECT 1 FROM runtime_tasks pending WHERE pending.queue_name=q.queue_name "
            "AND pending.status='pending' AND (pending.gate_batch_id IS NULL OR EXISTS("
            "SELECT 1 FROM queue_batches b WHERE b.batch_id=pending.gate_batch_id AND b.state='released'))), "
            "EXISTS(SELECT 1 FROM runtime_tasks retry WHERE retry.queue_name=q.queue_name "
            "AND retry.status='retry_wait' AND retry.retry_at_ms<=?) "
            "FROM runtime_queues q WHERE q.queue_name=?;",
            readiness_values);
        if (!readiness)
            return std::unexpected(readiness.error());
        if (readiness->empty())
            return std::optional<TaskRecord>{};
        if (readiness->front().size() != 5U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Runtime task queue readiness row has an invalid shape"));
        const auto& ready = readiness->front();
        if (ready[0] != "1")
            return std::optional<TaskRecord>{};
        const auto concurrency = task_queue_detail::parse_u64(ready[1], "queue concurrency");
        const auto running = task_queue_detail::parse_u64(ready[2], "running task count");
        if (!running || !concurrency)
            return std::unexpected(!running ? running.error() : concurrency.error());
        const bool has_pending = ready[3] == "1";
        const bool has_due_retry = ready[4] == "1";
        // Empty and saturated polls stay read-only. A due retry still takes the transaction even at capacity so its
        // durable pending/superseded transition is recorded with the same timing as before.
        if (!has_pending && !has_due_retry)
            return std::optional<TaskRecord>{};
        if (*running >= *concurrency && !has_due_retry)
            return std::optional<TaskRecord>{};

        auto transaction = task_queue_detail::Transaction::begin(connection_);
        if (!transaction)
            return std::unexpected(transaction.error());
        const std::array<std::string, 1> queue_values{std::string(queue_name)};
        const auto limits = connection_->query_text_rows(
            "SELECT concurrency_limit, enabled FROM runtime_queues WHERE queue_name=?;", queue_values);
        if (!limits)
            return std::unexpected(limits.error());
        if (limits->empty() || limits->front().size() != 2U || limits->front()[1] != "1") {
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return std::optional<TaskRecord>{};
        }
        // Keep retry promotion and task selection in one serialized operation so worker slots do not contend for two
        // separate queue locks before any slot can claim newly eligible work.
        const auto promoted = promote_due_retries_locked(queue_name);
        if (!promoted)
            return std::unexpected(promoted.error());
        const auto running_after_promotion = connection_->scalar_u64(
            "SELECT count(*) FROM runtime_tasks WHERE queue_name=? AND status='running';", queue_values);
        const auto concurrency_after_promotion =
            task_queue_detail::parse_u64(limits->front()[0], "queue concurrency");
        if (!running_after_promotion || !concurrency_after_promotion)
            return std::unexpected(!running_after_promotion ? running_after_promotion.error()
                                                            : concurrency_after_promotion.error());
        if (*running_after_promotion >= *concurrency_after_promotion) {
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return std::optional<TaskRecord>{};
        }
        const auto candidate = connection_->query_text_rows(
            "SELECT task_id FROM runtime_tasks t WHERE t.queue_name=? AND t.status='pending' AND "
            "(t.gate_batch_id IS NULL OR EXISTS(SELECT 1 FROM queue_batches b WHERE b.batch_id=t.gate_batch_id "
            "AND b.state='released')) ORDER BY t.priority ASC, t.task_id ASC LIMIT 1;",
            queue_values);
        if (!candidate)
            return std::unexpected(candidate.error());
        if (candidate->empty()) {
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return std::optional<TaskRecord>{};
        }
        const auto task_id = task_queue_detail::parse_i64(candidate->front().front(), "task identity");
        if (!task_id)
            return std::unexpected(task_id.error());
        const auto now = task_queue_detail::now_milliseconds();
        const std::array<std::string, 5> claim_values{
            std::string(lease_owner), std::to_string(now + lease_duration.count()), std::to_string(now),
            std::to_string(now), std::to_string(*task_id)};
        const auto claimed = connection_->execute_cached(
            "UPDATE runtime_tasks SET status='running', attempt_count=attempt_count+1, lease_owner=?, "
            "lease_expires_at_ms=?, started_at_ms=COALESCE(started_at_ms, ?), updated_at_ms=? "
            "WHERE task_id=? AND status='pending';",
            claim_values);
        if (!claimed)
            return std::unexpected(claimed.error());
        if (*claimed != 1) {
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return std::optional<TaskRecord>{};
        }
        auto record = read_task_locked(*task_id);
        if (!record)
            return std::unexpected(record.error());
        if (record->operation_id.empty()) {
            // Pre-correlation rows acquire an execution identity at first claim; completed legacy history remains
            // explicitly unlinked because its original enqueue context cannot be reconstructed safely.
            record->operation_id = telemetry::make_operation_id().value();
            const std::array<std::string, 2> correlation_values{record->operation_id, std::to_string(*task_id)};
            if (const auto correlated = connection_->execute_cached(
                    "UPDATE runtime_tasks SET operation_id=? WHERE task_id=? AND operation_id='';",
                    correlation_values);
                !correlated)
                return std::unexpected(correlated.error());
        }
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        return std::optional<TaskRecord>{std::move(*record)};
    }

    /// Marks a claimed task complete after its handler has durably published output.
    /// @param task_id Claimed task identity.
    /// @param lease_owner Owner token that must still match the active lease.
    /// @param result_key Bounded opaque key for the durable output artifact, not the artifact contents.
    /// @return Success only when exactly the caller's running lease was completed.
    [[nodiscard]] core::Result<void> complete(std::int64_t task_id, std::string_view lease_owner,
                                              std::string_view result_key) {
        std::scoped_lock lock{mutex_};
        const auto now = std::to_string(task_queue_detail::now_milliseconds());
        const std::array<std::string, 5> values{std::string(result_key), now, now, std::to_string(task_id),
                                                std::string(lease_owner)};
        const auto completed = connection_->execute_cached(
            "UPDATE runtime_tasks SET status='completed', result_key=?, completed_at_ms=?, updated_at_ms=?, "
            "lease_owner=NULL, lease_expires_at_ms=NULL, last_error='' WHERE task_id=? AND status='running' "
            "AND lease_owner=?;",
            values);
        if (!completed)
            return std::unexpected(completed.error());
        if (*completed != 1)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Task completion no longer owns the running lease"));
        return {};
    }

    /// Records a bounded failure and selects retry or terminal failure from the durable attempt count.
    /// @param task_id Claimed task identity.
    /// @param lease_owner Owner token that must still match the active lease.
    /// @param error_message Sanitized diagnostic text, capped before persistence.
    /// @param retryable Whether a later attempt may succeed without changing the task input.
    /// @param maximum_attempts Maximum durable claim count before failure becomes terminal.
    /// @param retry_delay Delay before the task becomes eligible again.
    /// @return Success or the SQLite state-transition error.
    [[nodiscard]] core::Result<void> fail(std::int64_t task_id, std::string_view lease_owner,
                                          std::string_view error_message, bool retryable,
                                          std::uint32_t maximum_attempts, std::chrono::milliseconds retry_delay) {
        std::scoped_lock lock{mutex_};
        constexpr std::size_t maximum_error_bytes = 2048U;
        const std::string bounded_error{error_message.substr(0U, maximum_error_bytes)};
        const auto attempts = connection_->scalar_u64(
            "SELECT attempt_count FROM runtime_tasks WHERE task_id=? AND status='running' AND lease_owner=?;",
            std::array<std::string, 2>{std::to_string(task_id), std::string(lease_owner)});
        if (!attempts)
            return std::unexpected(attempts.error());
        if (*attempts == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Task failure no longer owns a running lease"));
        const bool retry = retryable && *attempts < maximum_attempts;
        const auto now = task_queue_detail::now_milliseconds();
        const auto status = retry ? "retry_wait" : "failed";
        const auto retry_at = retry ? now + std::max<std::int64_t>(0, retry_delay.count()) : 0;
        const std::array<std::string, 6> values{status, std::to_string(retry_at), bounded_error,
                                                std::to_string(now), std::to_string(task_id),
                                                std::string(lease_owner)};
        const auto failed = connection_->execute_cached(
            "UPDATE runtime_tasks SET status=?, retry_at_ms=NULLIF(?, '0'), last_error=?, updated_at_ms=?, "
            "lease_owner=NULL, lease_expires_at_ms=NULL WHERE task_id=? AND status='running' AND lease_owner=?;",
            values);
        if (!failed)
            return std::unexpected(failed.error());
        if (*failed != 1)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Task failure no longer owns the running lease"));
        return {};
    }

    /// Moves due retries back to pending so they participate in ordinary bounded dispatch.
    /// @return Number of retry rows made eligible, or the SQLite update error.
    [[nodiscard]] core::Result<std::uint64_t> promote_due_retries() {
        std::scoped_lock lock{mutex_};
        auto transaction = task_queue_detail::Transaction::begin(connection_);
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto promoted = promote_due_retries_locked(std::nullopt);
        if (!promoted)
            return std::unexpected(promoted.error());
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        return *promoted;
    }

    /// Returns expired running tasks to pending after their previous process lease has elapsed.
    /// @return Number of abandoned tasks made eligible, or the SQLite update error.
    [[nodiscard]] core::Result<std::uint64_t> recover_expired_leases() {
        std::scoped_lock lock{mutex_};
        const auto now_value = task_queue_detail::now_milliseconds();
        const auto now = std::to_string(now_value);
        auto transaction = task_queue_detail::Transaction::begin(connection_);
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto superseded = connection_->execute_cached(
            "UPDATE runtime_tasks AS stale SET status='superseded', completed_at_ms=?, updated_at_ms=?, "
            "result_key='superseded', lease_owner=NULL, lease_expires_at_ms=NULL "
            "WHERE stale.status='running' AND stale.lease_expires_at_ms<=? AND EXISTS("
            "SELECT 1 FROM runtime_tasks AS successor WHERE successor.queue_name=stale.queue_name "
            "AND successor.task_kind=stale.task_kind AND successor.deduplication_key=stale.deduplication_key "
            "AND successor.status='pending' AND successor.task_id>stale.task_id);",
            std::array<std::string, 3>{now, now, now});
        if (!superseded)
            return std::unexpected(superseded.error());
        const auto requeued = connection_->execute_cached(
            "UPDATE runtime_tasks AS stale SET status='pending', updated_at_ms=?, lease_owner=NULL, "
            "lease_expires_at_ms=NULL WHERE stale.status='running' AND stale.lease_expires_at_ms<=? "
            "AND NOT EXISTS(SELECT 1 FROM runtime_tasks AS successor WHERE successor.queue_name=stale.queue_name "
            "AND successor.task_kind=stale.task_kind AND successor.deduplication_key=stale.deduplication_key "
            "AND successor.status='pending' AND successor.task_id>stale.task_id);",
            std::array<std::string, 2>{now, now});
        if (!requeued)
            return std::unexpected(requeued.error());
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        return static_cast<std::uint64_t>(*superseded + *requeued);
    }

    /// Returns work leased by a closed or heartbeat-stale project session to the pending queue.
    /// @param recovering_session_id Current session that has completed event-log and projection recovery.
    /// @param stale_after Maximum age of a prior session heartbeat before its lease is considered abandoned.
    /// @return Number of recovered tasks, or a validation/storage diagnostic.
    [[nodiscard]] core::Result<std::uint64_t>
    recover_abandoned_leases(std::string_view recovering_session_id,
                             std::chrono::milliseconds stale_after = std::chrono::minutes{2}) {
        if (recovering_session_id.empty() || stale_after < std::chrono::milliseconds::zero())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Task lease recovery requires a session and nonnegative staleness window"));
        std::scoped_lock lock{mutex_};
        const auto now_value = task_queue_detail::now_milliseconds();
        const auto stale_window = std::max<std::int64_t>(0, stale_after.count());
        const auto cutoff = now_value < std::numeric_limits<std::int64_t>::min() + stale_window
                                ? std::numeric_limits<std::int64_t>::min()
                                : now_value - stale_window;
        const auto now = std::to_string(now_value);
        const auto cutoff_text = std::to_string(cutoff);
        auto transaction = task_queue_detail::Transaction::begin(connection_);
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto superseded = connection_->execute_cached(
            "UPDATE runtime_tasks AS stale SET status='superseded', completed_at_ms=?, updated_at_ms=?, "
            "result_key='superseded', lease_owner=NULL, lease_expires_at_ms=NULL "
            "WHERE stale.status='running' AND stale.lease_owner IS NOT NULL AND stale.lease_owner<>? "
            "AND NOT EXISTS(SELECT 1 FROM queue_sessions s WHERE s.session_id=stale.lease_owner "
            "AND s.active=1 AND s.heartbeat_at_ms>=?) AND EXISTS(SELECT 1 FROM runtime_tasks AS successor "
            "WHERE successor.queue_name=stale.queue_name AND successor.task_kind=stale.task_kind "
            "AND successor.deduplication_key=stale.deduplication_key AND successor.status='pending' "
            "AND successor.task_id>stale.task_id);",
            std::array<std::string, 4>{now, now, std::string{recovering_session_id}, cutoff_text});
        if (!superseded)
            return std::unexpected(superseded.error());
        const auto requeued = connection_->execute_cached(
            "UPDATE runtime_tasks AS stale SET status='pending', updated_at_ms=?, lease_owner=NULL, "
            "lease_expires_at_ms=NULL WHERE stale.status='running' AND stale.lease_owner IS NOT NULL "
            "AND stale.lease_owner<>? AND NOT EXISTS(SELECT 1 FROM queue_sessions s "
            "WHERE s.session_id=stale.lease_owner AND s.active=1 AND s.heartbeat_at_ms>=?) "
            "AND NOT EXISTS(SELECT 1 FROM runtime_tasks AS successor WHERE successor.queue_name=stale.queue_name "
            "AND successor.task_kind=stale.task_kind AND successor.deduplication_key=stale.deduplication_key "
            "AND successor.status='pending' AND successor.task_id>stale.task_id);",
            std::array<std::string, 3>{now, std::string{recovering_session_id}, cutoff_text});
        if (!requeued)
            return std::unexpected(requeued.error());
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        return static_cast<std::uint64_t>(*superseded + *requeued);
    }

    /// Returns aggregate counts for queue visualization without loading task payloads.
    /// @param queue_name Queue whose task states should be summarized.
    /// @return Count snapshot, or a storage diagnostic.
    [[nodiscard]] core::Result<QueueCounts> counts(std::string_view queue_name) const {
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT status, count(*) FROM runtime_tasks WHERE queue_name=? GROUP BY status;",
            std::array<std::string, 1>{std::string(queue_name)});
        if (!rows)
            return std::unexpected(rows.error());
        QueueCounts counts;
        for (const auto& row : *rows) {
            if (row.size() != 2U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Runtime task count row has an invalid shape"));
            const auto value = task_queue_detail::parse_u64(row[1], "task count");
            if (!value)
                return std::unexpected(value.error());
            if (row[0] == "pending")
                counts.pending = *value;
            else if (row[0] == "running")
                counts.running = *value;
            else if (row[0] == "retry_wait")
                counts.retry_wait = *value;
            else if (row[0] == "completed")
                counts.completed = *value;
            else if (row[0] == "failed")
                counts.failed = *value;
            else if (row[0] == "cancelled")
                counts.cancelled = *value;
            else if (row[0] == "superseded")
                counts.superseded = *value;
        }
        const auto revision = connection_->query_text_rows(
            "SELECT revision FROM runtime_queues WHERE queue_name=?;",
            std::array<std::string, 1>{std::string(queue_name)});
        if (!revision)
            return std::unexpected(revision.error());
        if (revision->size() != 1U || revision->front().size() != 1U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Runtime queue revision is unavailable"));
        const auto parsed_revision = task_queue_detail::parse_u64(revision->front().front(), "queue revision");
        if (!parsed_revision)
            return std::unexpected(parsed_revision.error());
        counts.revision = *parsed_revision;
        return counts;
    }

    /// Reads the persisted lane policy for queue status and operations views.
    /// @param queue_name Stable queue name configured by the owning project runtime.
    /// @return Effective concurrency and enabled state, or a storage diagnostic for missing or malformed policy.
    [[nodiscard]] core::Result<QueueConfiguration> configuration(std::string_view queue_name) const {
        if (queue_name.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Queue configuration lookup requires a queue name"));
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT concurrency_limit,enabled FROM runtime_queues WHERE queue_name=?;",
            std::array<std::string, 1>{std::string(queue_name)});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() != 1U || rows->front().size() != 2U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Configured runtime queue was not found"));
        const auto concurrency = task_queue_detail::parse_u64(rows->front()[0], "queue concurrency");
        if (!concurrency || *concurrency == 0U || *concurrency > std::numeric_limits<std::uint32_t>::max() ||
            (rows->front()[1] != "0" && rows->front()[1] != "1"))
            return std::unexpected(concurrency ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                                   "Runtime queue configuration is malformed")
                                               : concurrency.error());
        return QueueConfiguration{static_cast<std::uint32_t>(*concurrency), rows->front()[1] == "1"};
    }

    /// Lists one keyset page of task metadata; RPC serializers must omit the internal handler payload.
    /// @param queue_name Queue to inspect.
    /// @param after_task_id Exclusive descending cursor from the previous page; zero starts at the newest task.
    /// @param limit Maximum row count, bounded to prevent unbounded RPC materialization.
    /// @param status Optional exact lifecycle state applied before paging.
    /// @param function_identity Optional literal function-identity prefix applied before paging.
    /// @param search_text Optional literal metadata substring matched through the durable trigram index.
    /// @return Ordered task page or a validation/storage diagnostic.
    [[nodiscard]] core::Result<std::vector<TaskPageRecord>> list(std::string_view queue_name,
                                                                 std::int64_t after_task_id, std::uint32_t limit,
                                                                 std::optional<std::string_view> status = std::nullopt,
                                                                 std::optional<std::string_view> function_identity =
                                                                     std::nullopt,
                                                                 std::optional<std::string_view> search_text =
                                                                     std::nullopt) const {
        if (queue_name.empty() || after_task_id < 0 || limit == 0U || limit > 500U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Task page requires a queue, nonnegative cursor, and limit 1..500"));
        if (status && !std::ranges::contains(std::array<std::string_view, 7>{
                                                 "pending", "running", "retry_wait", "completed", "failed",
                                                 "cancelled", "superseded"},
                                             *status))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Task page status filter is unsupported"));
        if (function_identity && function_identity->empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Task page function filter cannot be empty"));
        if (search_text && search_text->size() > 256U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Task history search cannot exceed 256 UTF-8 bytes"));
        std::scoped_lock lock{mutex_};
        const std::string cursor_text = after_task_id == 0 ? std::string{} : std::to_string(after_task_id);
        const std::string status_text = status ? std::string(*status) : std::string{};
        std::string function_text;
        if (function_identity) {
            function_text.reserve(function_identity->size() + 1U);
            for (const char value : *function_identity) {
                // Keep user-entered prefix characters literal so SQL LIKE cannot broaden the queue filter.
                if (value == '%' || value == '_' || value == '\\')
                    function_text.push_back('\\');
                function_text.push_back(value);
            }
            function_text.push_back('%');
        }
        std::vector<std::string> ordered_parameters{std::string(queue_name), cursor_text,
                                                    std::to_string(after_task_id), status_text, status_text,
                                                    function_text, function_text};
        std::string sql{"SELECT t.task_id,t.queue_name,t.task_kind,t.deduplication_key,t.function_identity,"
                        "t.input_fingerprint,t.requested_revision,t.status,t.attempt_count,"
                        "COALESCE(t.lease_expires_at_ms,0),t.created_at_ms,t.updated_at_ms,"
                        "COALESCE(t.started_at_ms,0),COALESCE(t.completed_at_ms,0),t.result_key,t.last_error,"
                        "t.operation_id FROM runtime_tasks t"};
        if (search_text && !search_text->empty()) {
            // FTS5 trigram postings narrow long-history searches before SQLite applies filters and keyset paging.
            sql += " JOIN runtime_task_search_fts search ON search.rowid=t.task_id";
            std::string candidate_pattern{"%"};
            candidate_pattern.append(*search_text);
            candidate_pattern.push_back('%');
            std::string exact_pattern{"%"};
            exact_pattern.reserve(search_text->size() + 2U);
            for (const char value : *search_text) {
                if (value == '%' || value == '_' || value == '\\')
                    exact_pattern.push_back('\\');
                exact_pattern.push_back(value);
            }
            exact_pattern.push_back('%');
            ordered_parameters.push_back(std::move(candidate_pattern));
            ordered_parameters.push_back(std::move(exact_pattern));
        }
        sql += " WHERE t.queue_name=?";
        sql += " AND (?='' OR t.task_id<?) AND (?='' OR t.status=?) "
               "AND (?='' OR t.function_identity LIKE ? ESCAPE '\\')";
        if (search_text && !search_text->empty())
            sql += " AND search.search_text LIKE ? AND search.search_text LIKE ? ESCAPE '\\'";
        sql += " ORDER BY t.task_id DESC LIMIT ?;";
        ordered_parameters.push_back(std::to_string(limit));
        const auto rows = connection_->query_text_rows(sql, ordered_parameters);
        if (!rows)
            return std::unexpected(rows.error());
        std::vector<TaskPageRecord> records;
        records.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 17U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Runtime task page row has an invalid shape"));
            const auto task_id = task_queue_detail::parse_i64(row[0], "task identity");
            const auto revision = task_queue_detail::parse_u64(row[6], "requested revision");
            const auto attempts = task_queue_detail::parse_u64(row[8], "attempt count");
            const auto lease_expiry = task_queue_detail::parse_i64(row[9], "lease expiry");
            const auto created_at = task_queue_detail::parse_i64(row[10], "task creation time");
            const auto updated_at = task_queue_detail::parse_i64(row[11], "task update time");
            const auto started_at = task_queue_detail::parse_i64(row[12], "task start time");
            const auto completed_at = task_queue_detail::parse_i64(row[13], "task completion time");
            if (!task_id || !revision || !attempts || !lease_expiry || !created_at || !updated_at || !started_at ||
                !completed_at)
                return std::unexpected(!task_id ? task_id.error() : !revision ? revision.error()
                                                : !attempts ? attempts.error()
                                                : !lease_expiry ? lease_expiry.error()
                                                : !created_at ? created_at.error()
                                                : !updated_at ? updated_at.error()
                                                : !started_at ? started_at.error()
                                                              : completed_at.error());
            if (*attempts > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Runtime task attempt count exceeds its supported range"));
            records.push_back(TaskPageRecord{*task_id,
                                             row[1],
                                             row[2],
                                             row[3],
                                             row[4],
                                             row[5],
                                             *revision,
                                             row[7],
                                             static_cast<std::uint32_t>(*attempts),
                                             *lease_expiry,
                                             *created_at,
                                             *updated_at,
                                             *started_at,
                                             *completed_at,
                                             row[14],
                                             row[15],
                                             row[16]});
        }
        return records;
    }

    /// Reads one task's current lifecycle row so synchronous callers can observe durable worker outcomes.
    /// @param task_id Stable queue identity returned by enqueue or a history page.
    /// @return Current task metadata, or a validation/storage error when the identity is unavailable.
    [[nodiscard]] core::Result<TaskRecord> read_task(std::int64_t task_id) const {
        if (task_id <= 0)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Task identity must be positive"));
        std::scoped_lock lock{mutex_};
        return read_task_locked(task_id);
    }

private:
    /// Takes ownership of the open sidecar connection until the final queue reference is destroyed.
    /// @param connection Open SQLite connection configured with WAL and FULL durability.
    explicit SqliteTaskQueue(std::shared_ptr<storage::SqliteConnection> connection)
        : connection_(std::move(connection)) {}

    /// Settles due retries under the caller's queue lock and transaction, superseding stale retries with newer work.
    /// @param queue_name Optional queue lane to promote; an empty value recovers due retries across all lanes.
    /// @return Number of retry rows made eligible; stale retries are marked superseded and excluded from this count.
    [[nodiscard]] core::Result<std::uint64_t>
    promote_due_retries_locked(std::optional<std::string_view> queue_name) {
        const auto now = std::to_string(task_queue_detail::now_milliseconds());
        // A request arriving while an older handler is running is stored as a pending successor. If that handler
        // later fails, its retry must not collide with the successor's partial unique index or run stale inputs.
        if (queue_name) {
            const std::array<std::string, 4> supersede_values{now, now, std::string(*queue_name), now};
            const auto superseded = connection_->execute_cached(
                "UPDATE runtime_tasks AS retry SET status='superseded', retry_at_ms=NULL, completed_at_ms=?, "
                "updated_at_ms=?, result_key='superseded' WHERE retry.queue_name=? AND retry.status='retry_wait' "
                "AND retry.retry_at_ms<=? AND EXISTS(SELECT 1 FROM runtime_tasks AS successor "
                "WHERE successor.queue_name=retry.queue_name AND successor.task_kind=retry.task_kind "
                "AND successor.deduplication_key=retry.deduplication_key AND successor.status='pending' "
                "AND successor.task_id>retry.task_id);",
                supersede_values);
            if (!superseded)
                return std::unexpected(superseded.error());
            const std::array<std::string, 3> values{now, std::string(*queue_name), now};
            const auto promoted = connection_->execute_cached(
                "UPDATE runtime_tasks SET status='pending', retry_at_ms=NULL, updated_at_ms=? "
                "WHERE queue_name=? AND status='retry_wait' AND retry_at_ms<=? AND NOT EXISTS("
                "SELECT 1 FROM runtime_tasks AS successor WHERE successor.queue_name=runtime_tasks.queue_name "
                "AND successor.task_kind=runtime_tasks.task_kind "
                "AND successor.deduplication_key=runtime_tasks.deduplication_key AND successor.status='pending' "
                "AND successor.task_id>runtime_tasks.task_id);",
                values);
            if (!promoted)
                return std::unexpected(promoted.error());
            return static_cast<std::uint64_t>(*promoted);
        }
        const std::array<std::string, 2> supersede_values{now, now};
        const auto superseded = connection_->execute_cached(
            "UPDATE runtime_tasks AS retry SET status='superseded', retry_at_ms=NULL, completed_at_ms=?, "
            "updated_at_ms=?, result_key='superseded' WHERE retry.status='retry_wait' AND retry.retry_at_ms<=? "
            "AND EXISTS(SELECT 1 FROM runtime_tasks AS successor WHERE successor.queue_name=retry.queue_name "
            "AND successor.task_kind=retry.task_kind AND successor.deduplication_key=retry.deduplication_key "
            "AND successor.status='pending' AND successor.task_id>retry.task_id);",
            std::array<std::string, 3>{now, now, now});
        if (!superseded)
            return std::unexpected(superseded.error());
        const std::array<std::string, 2> values{now, now};
        const auto promoted = connection_->execute_cached(
            "UPDATE runtime_tasks SET status='pending', retry_at_ms=NULL, updated_at_ms=? "
            "WHERE status='retry_wait' AND retry_at_ms<=? AND NOT EXISTS("
            "SELECT 1 FROM runtime_tasks AS successor WHERE successor.queue_name=runtime_tasks.queue_name "
            "AND successor.task_kind=runtime_tasks.task_kind "
            "AND successor.deduplication_key=runtime_tasks.deduplication_key AND successor.status='pending' "
            "AND successor.task_id>runtime_tasks.task_id);",
            values);
        if (!promoted)
            return std::unexpected(promoted.error());
        return static_cast<std::uint64_t>(*promoted);
    }

    /// Creates the queue schema and records an independent component version in the shared runtime sidecar.
    /// @return Success or a schema, migration, or SQLite diagnostic.
    [[nodiscard]] core::Result<void> initialize_schema() {
        if (const auto schema = connection_->execute(
                "CREATE TABLE IF NOT EXISTS runtime_schema_versions("
                "component TEXT PRIMARY KEY, version INTEGER NOT NULL);"
                "CREATE TABLE IF NOT EXISTS runtime_queues("
                "queue_name TEXT PRIMARY KEY, concurrency_limit INTEGER NOT NULL CHECK(concurrency_limit>0), "
                "enabled INTEGER NOT NULL CHECK(enabled IN (0,1)));"
                "CREATE TABLE IF NOT EXISTS queue_batches("
                "batch_id INTEGER PRIMARY KEY AUTOINCREMENT, session_id TEXT NOT NULL, "
                "target_revision INTEGER NOT NULL, state TEXT NOT NULL CHECK(state IN ('gated','released')), "
                "created_at_ms INTEGER NOT NULL, released_at_ms INTEGER);"
                "CREATE INDEX IF NOT EXISTS queue_batches_state ON queue_batches(state, batch_id);"
                "CREATE TABLE IF NOT EXISTS queue_sessions("
                "session_id TEXT PRIMARY KEY, heartbeat_at_ms INTEGER NOT NULL, active INTEGER NOT NULL "
                "CHECK(active IN (0,1)));"
                "CREATE TABLE IF NOT EXISTS runtime_tasks("
                "task_id INTEGER PRIMARY KEY AUTOINCREMENT, queue_name TEXT NOT NULL REFERENCES runtime_queues(queue_name), "
                "task_kind TEXT NOT NULL, deduplication_key TEXT NOT NULL, function_identity TEXT NOT NULL DEFAULT '', "
                "payload_json TEXT NOT NULL, input_fingerprint TEXT NOT NULL DEFAULT '', requested_revision INTEGER NOT NULL, "
                "status TEXT NOT NULL CHECK(status IN ('pending','running','retry_wait','completed','failed','cancelled','superseded')), "
                "priority INTEGER NOT NULL DEFAULT 100, gate_batch_id INTEGER REFERENCES queue_batches(batch_id), "
                "attempt_count INTEGER NOT NULL DEFAULT 0, lease_owner TEXT, lease_expires_at_ms INTEGER, retry_at_ms INTEGER, "
                "created_at_ms INTEGER NOT NULL, updated_at_ms INTEGER NOT NULL, started_at_ms INTEGER, completed_at_ms INTEGER, "
                "result_key TEXT NOT NULL DEFAULT '', last_error TEXT NOT NULL DEFAULT '', "
                "operation_id TEXT NOT NULL DEFAULT '', traceparent TEXT NOT NULL DEFAULT '');"
                "CREATE UNIQUE INDEX IF NOT EXISTS runtime_tasks_one_pending_resource "
                "ON runtime_tasks(queue_name, task_kind, deduplication_key) WHERE status='pending';"
                "CREATE INDEX IF NOT EXISTS runtime_tasks_dispatch "
                "ON runtime_tasks(queue_name, status, priority, task_id);"
                "CREATE INDEX IF NOT EXISTS runtime_tasks_retry "
                "ON runtime_tasks(queue_name, status, retry_at_ms, task_id);"
                "CREATE INDEX IF NOT EXISTS runtime_tasks_lease ON runtime_tasks(status, lease_expires_at_ms);"
                "CREATE INDEX IF NOT EXISTS runtime_tasks_function_history "
                "ON runtime_tasks(queue_name,function_identity,task_id);"
                "CREATE VIRTUAL TABLE IF NOT EXISTS runtime_task_search_fts USING "
                "fts5(search_text,tokenize='trigram',detail=none);"
                "CREATE TRIGGER IF NOT EXISTS runtime_task_search_insert AFTER INSERT ON runtime_tasks BEGIN "
                "INSERT INTO runtime_task_search_fts(rowid,search_text) VALUES(NEW.task_id,"
                "CAST(NEW.task_id AS TEXT)||' '||NEW.queue_name||' '||NEW.task_kind||' '||NEW.deduplication_key||' '||"
                "NEW.function_identity||' '||NEW.status||' '||NEW.result_key||' '||NEW.last_error); END;"
                "CREATE TRIGGER IF NOT EXISTS runtime_task_search_update AFTER UPDATE ON runtime_tasks BEGIN "
                "DELETE FROM runtime_task_search_fts WHERE rowid=OLD.task_id;"
                "INSERT INTO runtime_task_search_fts(rowid,search_text) VALUES(NEW.task_id,"
                "CAST(NEW.task_id AS TEXT)||' '||NEW.queue_name||' '||NEW.task_kind||' '||NEW.deduplication_key||' '||"
                "NEW.function_identity||' '||NEW.status||' '||NEW.result_key||' '||NEW.last_error); END;"
                "CREATE TRIGGER IF NOT EXISTS runtime_task_search_delete AFTER DELETE ON runtime_tasks BEGIN "
                "DELETE FROM runtime_task_search_fts WHERE rowid=OLD.task_id; END;");
            !schema)
            return std::unexpected(schema.error());
        const auto task_columns = connection_->query_text_rows("PRAGMA table_info(runtime_tasks);");
        if (!task_columns)
            return std::unexpected(task_columns.error());
        const bool has_operation_id = std::ranges::any_of(*task_columns, [](const auto& column) {
            return column.size() > 1U && column[1] == "operation_id";
        });
        if (!has_operation_id) {
            // Existing durable rows have no creation trace; the empty default lets later execution add one safely.
            if (const auto migrated = connection_->execute(
                    "ALTER TABLE runtime_tasks ADD COLUMN operation_id TEXT NOT NULL DEFAULT '';");
                !migrated)
                return std::unexpected(migrated.error());
        }
        const bool has_traceparent = std::ranges::any_of(*task_columns, [](const auto& column) {
            return column.size() > 1U && column[1] == "traceparent";
        });
        if (!has_traceparent) {
            if (const auto migrated = connection_->execute(
                    "ALTER TABLE runtime_tasks ADD COLUMN traceparent TEXT NOT NULL DEFAULT '';");
                !migrated)
                return std::unexpected(migrated.error());
        }
        const auto queue_columns = connection_->query_text_rows("PRAGMA table_info(runtime_queues);");
        if (!queue_columns)
            return std::unexpected(queue_columns.error());
        const bool has_revision = std::ranges::any_of(*queue_columns, [](const auto& column) {
            return column.size() > 1U && column[1] == "revision";
        });
        if (!has_revision) {
            // Existing v1 queues have durable rows but no revision counter; adding a default preserves their history.
            if (const auto migrated = connection_->execute(
                    "ALTER TABLE runtime_queues ADD COLUMN revision INTEGER NOT NULL DEFAULT 0 CHECK(revision>=0);");
                !migrated)
                return std::unexpected(migrated.error());
        }
        if (const auto triggers = connection_->execute(
                "CREATE TRIGGER IF NOT EXISTS runtime_tasks_revision_insert AFTER INSERT ON runtime_tasks BEGIN "
                "UPDATE runtime_queues SET revision=revision+1 WHERE queue_name=NEW.queue_name; END;"
                "CREATE TRIGGER IF NOT EXISTS runtime_tasks_revision_update AFTER UPDATE ON runtime_tasks BEGIN "
                "UPDATE runtime_queues SET revision=revision+1 WHERE queue_name=NEW.queue_name; END;"
                "CREATE TRIGGER IF NOT EXISTS runtime_tasks_revision_delete AFTER DELETE ON runtime_tasks BEGIN "
                "UPDATE runtime_queues SET revision=revision+1 WHERE queue_name=OLD.queue_name; END;");
            !triggers)
            return std::unexpected(triggers.error());
        const auto version = connection_->query_text_rows(
            "SELECT version FROM runtime_schema_versions WHERE component='task_queue';");
        if (!version)
            return std::unexpected(version.error());
        std::uint64_t stored_version{};
        if (version->empty()) {
            if (const auto recorded = connection_->execute_cached(
                    "INSERT INTO runtime_schema_versions(component, version) VALUES('task_queue', '4');");
                !recorded)
                return std::unexpected(recorded.error());
            stored_version = 4U;
        } else {
            const auto stored = task_queue_detail::parse_u64(version->front().front(), "task queue schema version");
            if (!stored)
                return std::unexpected(stored.error());
            stored_version = *stored;
        }
        if (stored_version == 1U) {
            if (const auto upgraded = connection_->execute_cached(
                    "UPDATE runtime_schema_versions SET version='2' WHERE component='task_queue';");
                !upgraded)
                return std::unexpected(upgraded.error());
            stored_version = 2U;
        }
        if (stored_version == 2U) {
            // Publish the rebuild and schema marker atomically so another process never observes a partial search index.
            const auto migrated = connection_->execute(
                "BEGIN IMMEDIATE;"
                "DELETE FROM runtime_task_search_fts;"
                "INSERT INTO runtime_task_search_fts(rowid,search_text) "
                "SELECT task_id,CAST(task_id AS TEXT)||' '||queue_name||' '||task_kind||' '||deduplication_key||' '||"
                "function_identity||' '||status||' '||result_key||' '||last_error FROM runtime_tasks;"
                "UPDATE runtime_schema_versions SET version='4' WHERE component='task_queue';"
                "COMMIT;");
            if (!migrated) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                return std::unexpected(migrated.error());
            }
            return {};
        }
        if (stored_version == 3U) {
            if (const auto upgraded = connection_->execute_cached(
                    "UPDATE runtime_schema_versions SET version='4' WHERE component='task_queue';");
                !upgraded)
                return std::unexpected(upgraded.error());
            stored_version = 4U;
        }
        if (stored_version != 4U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "Runtime task queue database schema is not supported",
                "Back up the project and use a backend version that supports this queue schema."));
        return {};
    }

    /// Reads a complete task row while the caller already owns the store mutex or write transaction.
    /// @param task_id Stable SQLite task identity to load.
    /// @return Task row, or an error if it is absent or malformed.
    [[nodiscard]] core::Result<TaskRecord> read_task_locked(std::int64_t task_id) const {
        const auto rows = connection_->query_text_rows(
            "SELECT task_id, queue_name, task_kind, deduplication_key, function_identity, payload_json, "
            "input_fingerprint, requested_revision, status, attempt_count, COALESCE(lease_owner, ''), "
            "COALESCE(lease_expires_at_ms, 0), COALESCE(gate_batch_id, 0), created_at_ms, updated_at_ms, "
            "COALESCE(started_at_ms, 0), COALESCE(completed_at_ms, 0), result_key, last_error, operation_id, traceparent "
            "FROM runtime_tasks WHERE task_id=?;",
            std::array<std::string, 1>{std::to_string(task_id)});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() != 1U || rows->front().size() != 21U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Runtime task does not exist or has an invalid row shape"));
        const auto row_id = task_queue_detail::parse_i64(rows->front()[0], "task identity");
        const auto revision = task_queue_detail::parse_u64(rows->front()[7], "requested revision");
        const auto attempts = task_queue_detail::parse_u64(rows->front()[9], "attempt count");
        const auto lease_expiry = task_queue_detail::parse_i64(rows->front()[11], "lease expiry");
        const auto batch_id = task_queue_detail::parse_i64(rows->front()[12], "batch identity");
        const auto created_at = task_queue_detail::parse_i64(rows->front()[13], "task creation time");
        const auto updated_at = task_queue_detail::parse_i64(rows->front()[14], "task update time");
        const auto started_at = task_queue_detail::parse_i64(rows->front()[15], "task start time");
        const auto completed_at = task_queue_detail::parse_i64(rows->front()[16], "task completion time");
        if (!row_id || !revision || !attempts || !lease_expiry || !batch_id || !created_at || !updated_at ||
            !started_at || !completed_at)
            return std::unexpected(!row_id ? row_id.error() : !revision ? revision.error()
                                            : !attempts ? attempts.error()
                                            : !lease_expiry ? lease_expiry.error()
                                            : !batch_id ? batch_id.error()
                                            : !created_at ? created_at.error()
                                            : !updated_at ? updated_at.error()
                                            : !started_at ? started_at.error()
                                                          : completed_at.error());
        if (*attempts > std::numeric_limits<std::uint32_t>::max())
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Runtime task attempt count exceeds its supported range"));
        TaskRecord record{*row_id,
                          rows->front()[1],
                          rows->front()[2],
                          rows->front()[3],
                          rows->front()[4],
                          rows->front()[5],
                          rows->front()[6],
                          *revision,
                          rows->front()[8],
                          static_cast<std::uint32_t>(*attempts),
                          rows->front()[10],
                          *lease_expiry,
                          *batch_id == 0 ? std::nullopt : std::optional<std::int64_t>{*batch_id},
                          *created_at,
                          *updated_at,
                          *started_at,
                          *completed_at,
                          rows->front()[17],
                          rows->front()[18],
                          rows->front()[19],
                          rows->front()[20]};
        return record;
    }

    /// Serializes queue operations that require multiple SQL statements on this connection.
    mutable std::mutex mutex_;
    /// Shared durable SQLite sidecar connection, physically separate from the disposable projection.
    std::shared_ptr<storage::SqliteConnection> connection_;
};

} // namespace recode::runtime::task_queue
