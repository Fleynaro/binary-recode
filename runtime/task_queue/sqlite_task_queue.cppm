// Module purpose: This module stores durable runtime task metadata in a SQLite sidecar that is independent from the
// rebuildable project projection. It owns queue definitions, pre-append dispatch gates, pending-task coalescing, and
// atomic task claims so runtime handlers can execute expensive work without losing it across process failure.
export module recode.runtime.task_queue.sqlite_store;

import std;
import recode.core;
import recode.core.digest;
import recode.observability.telemetry;
import recode.runtime.storage.sqlite_connection;

namespace task_queue_detail {

struct CreatedRun final {
    std::int64_t run_id{};
    std::string operation_id;
    std::string traceparent;
};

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

/// Builds a stable task identity hash from explicit request parameters without including mutable execution inputs.
/// @param queue_name Queue lane that owns the logical operation.
/// @param task_kind Registered handler kind that defines the operation's meaning.
/// @param parameters_json Canonical JSON for explicit task parameters, or the resource key when omitted.
/// @param fallback_key Stable resource key used by legacy callers with no separate parameter object.
/// @return SHA-256 identity that is independent of project revision, input fingerprint, priority, and trace context.
[[nodiscard]] std::string parameters_hash(std::string_view queue_name, std::string_view task_kind,
                                          std::string_view parameters_json, std::string_view fallback_key) {
    const auto parameters = parameters_json.empty() ? fallback_key : parameters_json;
    std::string material{"runtime-task-identity-v1;"};
    const auto append_component = [&material](std::string_view component) {
        material.append(std::to_string(component.size()));
        material.push_back(':');
        material.append(component);
        material.push_back(';');
    };
    append_component(queue_name);
    append_component(task_kind);
    append_component(parameters);
    return core::sha256_digest_hex(material);
}

/// Resolves a compact execution-input identity without changing the stable task+parameters identity.
/// @param input_fingerprint Provider-computed fingerprint of mutable project/global inputs, when available.
/// @param payload_json Versioned execution payload, separate from stable task parameters.
/// @return Nonempty stable input fingerprint for run de-duplication and stale-work detection.
[[nodiscard]] std::string execution_input_fingerprint(std::string_view input_fingerprint,
                                                      std::string_view payload_json) {
    std::string material{"runtime-task-input-v1;"};
    material.append(std::to_string(input_fingerprint.size()));
    material.push_back(':');
    material.append(input_fingerprint);
    material.push_back(';');
    material.append(std::to_string(payload_json.size()));
    material.push_back(':');
    material.append(payload_json);
    return core::sha256_digest_hex(material);
}

/// Compares source regeneration payloads without treating downstream scheduling tokens as source inputs.
/// These fields control companion admission/recovery; the generated source is still determined by its file,
/// project revision, and overlay identity.
[[nodiscard]] bool same_source_file_inputs(std::string_view left, std::string_view right) {
    const auto normalize = [](std::string_view payload) {
        std::string normalized{payload};
        for (const auto key : {std::string_view{"sourceCacheGenerationId"},
                               std::string_view{"companionForcedGenerationId"},
                               std::string_view{"companionPriority"},
                               std::string_view{"deferCompanionDependencyRefresh"}}) {
            std::string marker;
            marker.reserve(key.size() + 3U);
            marker.push_back('"');
            marker.append(key);
            marker.append("\":");
            const auto marker_position = normalized.find(marker);
            if (marker_position == std::string::npos)
                continue;
            auto value_begin = marker_position + marker.size();
            while (value_begin < normalized.size() &&
                   (normalized[value_begin] == ' ' || normalized[value_begin] == '\t' ||
                    normalized[value_begin] == '\r' || normalized[value_begin] == '\n'))
                ++value_begin;
            if (key == "deferCompanionDependencyRefresh") {
                if (std::string_view{normalized}.substr(value_begin).starts_with("true"))
                    normalized.replace(value_begin, 4U, "false");
            } else {
                auto value_end = value_begin;
                while (value_end < normalized.size() && normalized[value_end] >= '0' && normalized[value_end] <= '9')
                    ++value_end;
                if (value_end > value_begin)
                    normalized.replace(value_begin, value_end - value_begin, "0");
            }
        }
        return normalized;
    };
    return normalize(left) == normalize(right);
}

/// Compares MASM section inputs while excluding the forced-regeneration token from payload semantics.
/// Full regeneration uses restart policy to force completed work; a later ordinary refresh must still coalesce.
[[nodiscard]] bool same_masm_section_inputs(std::string_view left, std::string_view right) {
    const auto normalize = [](std::string_view payload) {
        std::string normalized{payload};
        constexpr std::string_view key{"\"regenerationGeneration\":"};
        const auto marker_position = normalized.find(key);
        if (marker_position == std::string::npos)
            return normalized;
        auto value_begin = marker_position + key.size();
        while (value_begin < normalized.size() &&
               (normalized[value_begin] == ' ' || normalized[value_begin] == '\t' ||
                normalized[value_begin] == '\r' || normalized[value_begin] == '\n'))
            ++value_begin;
        auto value_end = value_begin;
        while (value_end < normalized.size() && normalized[value_end] >= '0' && normalized[value_end] <= '9')
            ++value_end;
        if (value_end > value_begin)
            normalized.replace(value_begin, value_end - value_begin, "0");
        return normalized;
    };
    return normalize(left) == normalize(right);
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
    /// Resource key used for legacy request resolution and human-readable task targeting.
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
    /// Canonical explicit task parameters; mutable project/global inputs belong in payload_json or input_fingerprint.
    /// Neither mutable field participates in the stable task identity; both are incorporated into run input tracking.
    std::string parameters_json;
    /// Optional generic parent identity; decompile_function work is globally claimable and ignores this link.
    std::optional<std::int64_t> parent_task_id;
    /// True for a durable coordinator task that can yield and be claimed repeatedly until its work is complete.
    bool persistent{};
    /// Explicit restart request; it creates a new run under the same logical task identity.
    bool restart_if_terminal{};
    /// When set, `restart_if_terminal` retries failed/cancelled/superseded work but treats completed output as satisfied.
    bool retry_failed_terminal_only{};
    /// Optional execution payload used when a user restarts this stable logical task.
    std::string restart_payload_json;
    /// Human-readable display/search title persisted separately from the stable task identity.
    std::string task_name;
    /// Positive estimate used by bounded worker claim budgets; current tasks default to one work unit.
    std::uint32_t estimated_work_units{1U};
};

/// Result of checking whether a reserved batch member may begin handler execution.
enum class TaskClaimStart : std::uint8_t { started, skipped };

/// Returns the work-unit budget for one worker slot and task kind.
/// Decompilation estimates one work unit per line of the latest completed native source, with a minimum of one.
/// Source-file regeneration estimates one work unit per 64 KiB of previous output, also with a minimum of one.
/// Keep source batches smaller: dispatchers execute claimed members serially, so a large reservation hides pending
/// work as running and holds a worker slot behind a long batch tail.
[[nodiscard]] inline constexpr std::uint32_t task_work_unit_budget(std::string_view task_kind) noexcept {
    if (task_kind == "decompile_function")
        return 100U;
    if (task_kind == "regenerate_source_file")
        return 4U;
    if (task_kind == "regenerate_masm_companion")
        return 4U;
    return 1U;
}

/// Returns the durable identity and coalescing outcome of a task submission.
struct EnqueueResult final {
    /// SQLite-generated task identity that remains stable across process restarts.
    std::int64_t task_id{};
    /// True when the request reused an existing stable logical task row, regardless of its lifecycle state.
    bool coalesced{};
    /// True when this request created a new execution run under the logical task row.
    bool new_run{};
};

/// Stores the observable durable portion of one task row without loading its result payload.
struct TaskRecord final {
    /// SQLite-generated stable task identity.
    std::int64_t task_id{};
    /// Queue name that applies the concurrency policy.
    std::string queue_name;
    /// Handler kind that selects the runtime operation.
    std::string task_kind;
    /// Resource identity used for compatibility and fallback task identity when explicit params are omitted.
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
    /// Identity of the active logical execution; independent from the stable task ID.
    std::int64_t active_run_id{};
    /// Identity of the newest requested logical execution, possibly waiting behind an older active run.
    std::int64_t current_run_id{};
    /// Stable hash of handler kind plus canonical explicit parameters, excluding mutable inputs.
    std::string parameters_hash;
    /// Canonical explicit request parameters used to resolve this stable task identity.
    std::string parameters_json;
    /// Optional parent task that controls child dispatch and lifecycle.
    std::optional<std::int64_t> parent_task_id;
    /// Whether this task is designed to persist across bounded worker claims.
    bool persistent{};
    /// Whether ordinary dispatch is currently paused for this logical task.
    bool paused{};
    /// Whether an active run should enter paused state when its current bounded handler step returns.
    bool pause_requested{};
    /// Bounded completed-work estimate maintained by persistent coordinator tasks.
    std::uint64_t progress_completed{};
    /// Bounded total-work estimate maintained by persistent coordinator tasks.
    std::uint64_t progress_total{};
    /// Estimated cost stored on the current run and used by weighted worker admission.
    std::uint32_t estimated_work_units{1U};
};

/// One same-kind group reserved atomically for a worker slot.
struct TaskClaimBatch final {
    /// Durable identity used to heartbeat, start, release, and recover this worker reservation.
    std::int64_t batch_id{};
    /// Handler kind shared by every claimed task in this batch.
    std::string task_kind;
    /// Work-unit budget applied when selecting the batch.
    std::uint32_t work_unit_budget{};
    /// Total estimated work units reserved by this batch; a single oversized task may exceed the budget.
    std::uint32_t work_units{};
    /// Bounded task set executed serially by the owning worker slot.
    std::vector<TaskRecord> tasks;
    /// Candidate rows returned by the bounded selector before applying the work-unit budget.
    std::uint32_t candidate_count{};
    /// Total time spent in the claim operation, including lock wait and transaction work, in microseconds.
    std::int64_t claim_elapsed_us{};
    /// Time waiting for the store mutex before the claim could begin, in microseconds.
    std::int64_t mutex_wait_us{};
    /// Time spent on the lane-readiness query, in microseconds.
    std::int64_t readiness_query_us{};
    /// Time spent selecting ordered candidates, in microseconds.
    std::int64_t candidate_query_us{};
    /// Time from transaction begin through commit, in microseconds.
    std::int64_t transaction_elapsed_us{};
    /// True when the claim transaction also marked every reserved member started.
    bool members_started_inline{};
};

/// One successful task settlement grouped into a single bounded SQLite transaction.
struct TaskCompletion final {
    /// Stable logical task identity.
    std::int64_t task_id{};
    /// Execution generation captured by the worker when it started the task.
    std::int64_t run_id{};
    /// Compact result stored with the durable task history.
    std::string result_key;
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
    /// Identity of the active logical execution; independent from the stable task ID.
    std::int64_t active_run_id{};
    /// Identity of the newest requested logical execution, possibly waiting behind an older active run.
    std::int64_t current_run_id{};
    /// Stable hash of handler kind plus canonical explicit parameters.
    std::string parameters_hash;
    /// Canonical explicit request parameters used to resolve this stable task identity.
    std::string parameters_json;
    /// Optional parent task controlling child dispatch.
    std::optional<std::int64_t> parent_task_id;
    /// Persistent coordinator marker and bounded progress counters.
    bool persistent{};
    /// Whether ordinary dispatch is currently paused for this logical task.
    bool paused{};
    /// Whether an active run should pause when its current bounded handler step yields.
    bool pause_requested{};
    /// Completed work units reported by a persistent coordinator.
    std::uint64_t progress_completed{};
    /// Total work units known to a persistent coordinator, or zero until known.
    std::uint64_t progress_total{};
    /// Human-readable title stored at task admission and included in the SQLite search index.
    std::string task_name;
    /// Lifecycle state of the newest logical run referenced by current_run_id.
    std::string last_run_status;
    /// Unix time in milliseconds when the newest logical run was first claimed by a worker.
    std::int64_t last_run_started_at_ms{};
    /// Unix time in milliseconds when the newest logical run reached a terminal state.
    std::int64_t last_run_completed_at_ms{};
};

/// Represents one bounded execution history entry beneath a stable logical task row.
struct TaskRunRecord final {
    /// Monotonic execution identity used to reject output from stale runs.
    std::int64_t run_id{};
    /// Stable logical task owning this run.
    std::int64_t task_id{};
    /// Lifecycle state of this execution, separate from the permanent task's identity.
    std::string status;
    /// Durable claim count for retries within this execution.
    std::uint32_t attempt_count{};
    /// Input fingerprint captured for this execution, excluding explicit task parameters.
    std::string input_fingerprint;
    /// Project revision visible when the execution was requested.
    std::uint64_t requested_revision{};
    /// Creation timestamp for this execution record.
    std::int64_t created_at_ms{};
    /// First claim timestamp for this execution.
    std::int64_t started_at_ms{};
    /// Terminal timestamp for this execution, or zero while active.
    std::int64_t completed_at_ms{};
    /// Compact output disposition and bounded diagnostic for history inspection.
    std::string result_key;
    /// Bounded error associated with this execution, if any.
    std::string last_error;
    /// Operation identity for tracing this execution independently from later task runs.
    std::string operation_id;
};

/// User-visible lifecycle actions supported by a durable logical task.
enum class TaskControlAction : std::uint8_t { pause, resume, stop, restart };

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
    /// Retry-wait source-refresh coordinators, which can safely yield to dependency coverage reconciliation.
    std::uint64_t source_refresh_retry_wait{};
    /// Successfully published tasks retained in history.
    std::uint64_t completed{};
    /// Terminal failures retained for inspection.
    std::uint64_t failed{};
    /// User- or project-cancelled tasks retained in history.
    std::uint64_t cancelled{};
    /// Stale task generations prevented from publishing after a newer request arrived.
    std::uint64_t superseded{};
    /// Logical tasks paused by their lifecycle controller.
    std::uint64_t paused{};
    /// Durable worker reservations, counted independently from the number of running task rows.
    std::uint64_t active_workers{};

    /// Active work excluding source-refresh coordinators that yielded while waiting for a fresh dependency index.
    /// @return Active decompilation/file work and all non-yielded coordinator work.
    [[nodiscard]] constexpr std::uint64_t active_excluding_source_refresh_retries() const noexcept {
        return pending + running + (retry_wait - source_refresh_retry_wait) + paused;
    }
};

/// Summarizes one bounded parent's children without loading their function task rows.
struct TaskChildCounts final {
    /// Function identities admitted but not yet claimed or completed.
    std::uint64_t pending{};
    /// Function identities currently owned by a worker lease.
    std::uint64_t running{};
    /// Function identities waiting for their retry deadline.
    std::uint64_t retry_wait{};
    /// Function identities yielded at a paused coordinator boundary.
    std::uint64_t paused{};
    /// Function identities whose newest stable task row completed successfully.
    std::uint64_t completed{};
    /// Function identities whose newest stable task row failed terminally.
    std::uint64_t failed{};
    /// Function identities whose newest stable task row was cancelled.
    std::uint64_t cancelled{};
    /// Function identities whose newest stable task row was superseded.
    std::uint64_t superseded{};

    /// Counts work that a page coordinator must continue waiting for, including a directly paused function.
    /// @return Number of requested rows that have not reached a terminal queue state.
    [[nodiscard]] constexpr std::uint64_t active() const noexcept { return pending + running + retry_wait + paused; }

    /// Counts every recognized lifecycle state so coordinators can detect a missing global function row.
    /// @return Number of requested rows represented by this summary.
    [[nodiscard]] constexpr std::uint64_t total() const noexcept {
        return pending + running + retry_wait + paused + completed + failed + cancelled + superseded;
    }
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

    /// Atomically resolves stable task identities and creates execution runs only when inputs advance or restart is explicit.
    /// @param requests Serializable task descriptions for one page of impacted functions.
    /// @return One stable task identity per input request, including whether a new run was created.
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
            if (request.queue_name.empty() || request.task_kind.empty() || request.deduplication_key.empty() ||
                request.estimated_work_units == 0U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Task queue, kind, key, and positive work estimate are required"));
            if (request.requested_revision > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Task revision exceeds SQLite's signed integer range"));
            if (request.task_name.size() > 4096U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Task name cannot exceed 4096 UTF-8 bytes"));
            auto task_name = request.task_name.empty()
                                 ? request.task_kind == "decompile_function"
                                       ? "Decompile function " + request.function_identity
                                       : request.task_kind
                                 : request.task_name;
            if (task_name.size() > 4096U)
                task_name = request.task_kind;
            const std::array<std::string, 2> queue_values{request.queue_name, "1"};
            if (const auto ensured = connection_->execute_cached(
                    "INSERT OR IGNORE INTO runtime_queues(queue_name, concurrency_limit, enabled) VALUES(?, ?, 1);",
                    queue_values);
                !ensured)
                return std::unexpected(ensured.error());

            const std::string canonical_parameters = request.parameters_json.empty()
                                                         ? request.deduplication_key
                                                         : request.parameters_json;
            const auto identity_hash = task_queue_detail::parameters_hash(
                request.queue_name, request.task_kind, request.parameters_json, request.deduplication_key);
            const std::array<std::string, 3> identity_values{request.queue_name, request.task_kind, identity_hash};
            auto existing = connection_->query_text_rows(
                "SELECT task_id,parameters_hash,parameters_json,payload_json,input_fingerprint,requested_revision,"
                "status,paused,COALESCE(current_run_id,0),COALESCE(active_run_id,0) "
                "FROM runtime_tasks WHERE queue_name=? AND task_kind=? AND parameters_hash=? "
                "ORDER BY task_id DESC LIMIT 1;",
                identity_values);
            if (!existing)
                return std::unexpected(existing.error());
            // Adopt the newest pre-upgrade row on demand. This avoids a project-open scan of historical tasks.
            if (existing->empty() && request.parameters_json.empty()) {
                existing = connection_->query_text_rows(
                    "SELECT task_id,parameters_hash,parameters_json,payload_json,input_fingerprint,requested_revision,"
                    "status,paused,COALESCE(current_run_id,0),COALESCE(active_run_id,0) "
                    "FROM runtime_tasks WHERE queue_name=? AND task_kind=? AND deduplication_key=? "
                    "AND parameters_hash='' ORDER BY task_id DESC LIMIT 1;",
                    std::array<std::string, 3>{request.queue_name, request.task_kind, request.deduplication_key});
                if (!existing)
                    return std::unexpected(existing.error());
            }
            const auto gate_text = request.gate_batch_id ? std::to_string(*request.gate_batch_id) : std::string{};
            if (!existing->empty()) {
                const auto& row = existing->front();
                if (row.size() != 10U)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                             "Stable task identity query returned an invalid row"));
                const auto task_id = task_queue_detail::parse_i64(row[0], "stable task identity");
                const auto old_revision = task_queue_detail::parse_u64(row[5], "task input revision");
                const auto current_run = task_queue_detail::parse_i64(row[8], "current task run identity");
                const auto active_run = task_queue_detail::parse_i64(row[9], "active task run identity");
                if (!task_id || !old_revision || !current_run || !active_run)
                    return std::unexpected(!task_id ? task_id.error() : !old_revision ? old_revision.error()
                                                : !current_run ? current_run.error() : active_run.error());
                const bool stale_request = request.requested_revision < *old_revision;
                // A persistent coordinator mutates its payload as a durable cursor. That cursor is
                // execution state, not an input change; only a changed project fingerprint/revision
                // may advance its run. Ordinary tasks with no explicit input fingerprint use their
                // payload as the input snapshot.
                const bool matching_function_content = request.task_kind == "decompile_function" &&
                                                        !request.input_fingerprint.empty() &&
                                                        request.input_fingerprint == row[4];
                const bool matching_source_file_inputs = request.task_kind == "regenerate_source_file" &&
                                                         task_queue_detail::same_source_file_inputs(request.payload_json,
                                                                                                    row[3]);
                const bool matching_masm_section_inputs =
                    (request.task_kind == "regenerate_masm_data_section" ||
                     request.task_kind == "regenerate_masm_data_section_part" ||
                     request.task_kind == "refresh_masm_data_section_inventory") &&
                    task_queue_detail::same_masm_section_inputs(request.payload_json, row[3]);
                const bool changed_inputs = !stale_request &&
                                            (request.input_fingerprint != row[4] ||
                                             (request.requested_revision != *old_revision &&
                                              !matching_function_content) ||
                                             (!request.persistent && request.task_kind != "regenerate_masm_companion" &&
                                              !(matching_source_file_inputs || matching_masm_section_inputs ||
                                                request.payload_json == row[3])));
                // Shared function page replay retries failed terminal work but treats completed output as satisfied.
                // Other task kinds keep the generic explicit-restart behavior used by coordinator controls.
                const bool failed_terminal = row[6] == "failed" || row[6] == "cancelled" || row[6] == "superseded";
                const bool terminal = failed_terminal || row[6] == "completed";
                const bool force_restart = request.restart_if_terminal &&
                                           (request.retry_failed_terminal_only ? failed_terminal : terminal);
                const bool needs_new_run = force_restart || changed_inputs ||
                                           (*current_run == 0 && (row[6] == "pending" || row[6] == "retry_wait"));
                const bool is_active = row[6] == "running" && *active_run != 0;
                const bool is_paused = row[7] == "1";
                const auto old_run = *current_run;
                std::optional<task_queue_detail::CreatedRun> created_run;
                std::string next_run_status{"pending"};
                if (needs_new_run) {
                    next_run_status = is_paused && !force_restart ? "paused" : "pending";
                    const bool old_run_is_nonterminal = row[6] == "pending" || row[6] == "retry_wait" ||
                                                        row[6] == "paused" || row[6] == "running";
                    if (old_run_is_nonterminal && old_run > 0) {
                        if (const auto superseded = update_run_locked(old_run, "superseded", "superseded"); !superseded)
                            return std::unexpected(superseded.error());
                    }
                    const auto run = create_run_locked(*task_id, request, identity_hash, next_run_status);
                    if (!run)
                        return std::unexpected(run.error());
                    created_run = *run;
                }
                const auto requested_revision = std::to_string(request.requested_revision);
                const auto now = std::to_string(task_queue_detail::now_milliseconds());
                const bool apply_input = !stale_request && (changed_inputs || force_restart);
                const auto next_payload = apply_input ? request.payload_json : row[3];
                const auto next_fingerprint = apply_input ? request.input_fingerprint : row[4];
                const auto next_revision = apply_input ? requested_revision : std::to_string(*old_revision);
                const auto next_task_status = created_run ? (is_active ? std::string{"running"} : std::string{"pending"})
                                                          : row[6];
                const auto next_paused = created_run && force_restart ? std::string{"0"} : row[7];
                const auto next_operation_id = created_run ? created_run->operation_id : std::string{};
                const auto next_traceparent = created_run ? created_run->traceparent : std::string{};
                const auto updated = connection_->execute_cached(
                    "UPDATE runtime_tasks SET parameters_hash=?,parameters_json=?, "
                    "payload_json=CASE WHEN requested_revision<=CAST(? AS INTEGER) THEN ? ELSE payload_json END, "
                    "restart_payload_json=CASE WHEN ?<>'' THEN ? ELSE restart_payload_json END, "
                    "input_fingerprint=CASE WHEN requested_revision<=CAST(? AS INTEGER) THEN ? ELSE input_fingerprint END, "
                    "requested_revision=MAX(requested_revision,CAST(? AS INTEGER)),priority=CASE WHEN ?<>'' "
                    "THEN CAST(? AS INTEGER) ELSE MIN(priority,CAST(? AS INTEGER)) END, "
                    "gate_batch_id=CASE WHEN ?<>'' AND requested_revision<=CAST(? AS INTEGER) THEN ? ELSE gate_batch_id END, "
                    "current_run_id=?,paused=?,task_name=?,parent_task_id=CASE WHEN task_kind='decompile_function' THEN NULL "
                    "ELSE COALESCE(NULLIF(?,''),CASE WHEN "
                    "runtime_tasks.parent_task_id IS NOT NULL AND EXISTS(SELECT 1 FROM runtime_tasks parent "
                    "WHERE parent.task_id=runtime_tasks.parent_task_id AND parent.status IN "
                    "('cancelled','failed','superseded')) THEN NULL ELSE runtime_tasks.parent_task_id END) END,"
                    "persistent=MAX(persistent,?), "
                    "operation_id=CASE WHEN ?<>'' THEN ? ELSE operation_id END, "
                    "traceparent=CASE WHEN ?<>'' THEN ? ELSE traceparent END,updated_at_ms=?,status=? WHERE task_id=?;",
                    std::array<std::string, 27>{
                        identity_hash, canonical_parameters, requested_revision, next_payload,
                        request.restart_payload_json, request.restart_payload_json,
                        requested_revision, next_fingerprint, next_revision,
                        created_run ? std::string{"1"} : std::string{}, std::to_string(request.priority),
                        std::to_string(request.priority),
                        gate_text, requested_revision, gate_text,
                        created_run ? std::to_string(created_run->run_id) : std::to_string(*current_run),
                        next_paused, task_name,
                        request.parent_task_id ? std::to_string(*request.parent_task_id) : std::string{},
                        request.persistent ? std::string{"1"} : std::string{"0"},
                        next_operation_id, next_operation_id, next_traceparent, next_traceparent,
                        now, next_task_status, std::to_string(*task_id)});
                if (!updated)
                    return std::unexpected(updated.error());
                if (created_run) {
                    const auto linked = connection_->execute_cached(
                        "UPDATE runtime_tasks SET current_run_id=?,operation_id=?,traceparent=? WHERE task_id=?;",
                        std::array<std::string, 4>{std::to_string(created_run->run_id), created_run->operation_id,
                                                  created_run->traceparent, std::to_string(*task_id)});
                    if (!linked)
                        return std::unexpected(linked.error());
                } else if (!is_active && *current_run > 0) {
                    const auto estimated = connection_->execute_cached(
                        "UPDATE runtime_task_runs SET estimated_work_units=? WHERE run_id=? "
                        "AND status IN ('pending','retry_wait','paused');",
                        std::array<std::string, 2>{std::to_string(request.estimated_work_units),
                                                   std::to_string(*current_run)});
                    if (!estimated)
                        return std::unexpected(estimated.error());
                }
                results.push_back(EnqueueResult{*task_id, true, created_run.has_value()});
                continue;
            }

            // Create one stable logical row only when no task with this queue/kind/explicit-params identity exists.
            // Changed execution input advances its run on the existing row above, even while an older run is active.
            // Each new logical task owns a trace root; each later run receives its own operation identity.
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
            const std::array<std::string, 20> insert_values{
                request.queue_name, request.task_kind, request.deduplication_key, request.function_identity,
                request.payload_json, request.input_fingerprint, std::to_string(request.requested_revision),
                std::to_string(request.priority), gate_text, now, now, operation_id.value(), traceparent,
                identity_hash, canonical_parameters, request.payload_json,
                request.task_kind == "decompile_function"
                    ? std::string{}
                    : request.parent_task_id ? std::to_string(*request.parent_task_id) : std::string{},
                request.persistent ? std::string{"1"} : std::string{"0"}, request.restart_payload_json, task_name};
            const auto inserted = connection_->execute_cached(
                "INSERT INTO runtime_tasks(queue_name, task_kind, deduplication_key, function_identity, payload_json, "
                "input_fingerprint, requested_revision, status, priority, gate_batch_id, created_at_ms, updated_at_ms, "
                "operation_id, traceparent,parameters_hash,parameters_json,initial_payload_json,parent_task_id,persistent,"
                "restart_payload_json,task_name) "
                "VALUES(?, ?, ?, ?, ?, ?, ?, 'pending', ?, NULLIF(?, ''), ?, ?, ?, ?, ?, ?, ?, NULLIF(?,''), ?, ?, ?);",
                insert_values);
            if (!inserted)
                return std::unexpected(inserted.error());
            const auto task_id = connection_->scalar_u64("SELECT last_insert_rowid();");
            if (!task_id || *task_id > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                return std::unexpected(task_id ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                                    "Task identity exceeds the supported range")
                                               : task_id.error());
            const auto stable_task_id = static_cast<std::int64_t>(*task_id);
            const auto created_run = create_run_locked(stable_task_id, request, identity_hash);
            if (!created_run)
                return std::unexpected(created_run.error());
            const auto run_linked = connection_->execute_cached(
                "UPDATE runtime_tasks SET current_run_id=?,active_run_id=0,operation_id=?,traceparent=? WHERE task_id=?;",
                std::array<std::string, 4>{std::to_string(created_run->run_id), created_run->operation_id,
                                           created_run->traceparent, std::to_string(stable_task_id)});
            if (!run_linked)
                return std::unexpected(run_linked.error());
            created_span.attribute("recode.task.id", stable_task_id);
            created_span.attribute("recode.task.run_id", created_run->run_id);
            created_span.result("created");
            results.push_back(EnqueueResult{stable_task_id, false, true});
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
        // Older function rows may still carry a coordinator link. Treat that link as historical metadata in both
        // the cheap readiness probe and the transactional candidate query so legacy children remain globally claimable.
        const auto readiness = connection_->query_text_rows(
            "SELECT q.enabled, q.concurrency_limit, "
            "(SELECT count(*) FROM runtime_task_claim_batches b WHERE b.queue_name=q.queue_name)+"
            "(SELECT count(*) FROM runtime_tasks running WHERE running.queue_name=q.queue_name "
            "AND running.status='running' AND NOT EXISTS(SELECT 1 FROM runtime_task_claim_batch_members m "
            "WHERE m.task_id=running.task_id)), "
            "EXISTS(SELECT 1 FROM runtime_tasks pending WHERE pending.queue_name=q.queue_name "
            "AND pending.status='pending' AND pending.paused=0 AND NOT EXISTS(SELECT 1 "
            "FROM runtime_task_claim_batch_members m WHERE m.task_id=pending.task_id) AND "
            "(pending.task_kind='decompile_function' OR pending.parent_task_id IS NULL OR EXISTS(SELECT 1 FROM runtime_tasks parent "
            "WHERE parent.task_id=pending.parent_task_id AND parent.paused=0 AND parent.pause_requested=0 "
            "AND parent.status NOT IN ('cancelled','failed','superseded'))) AND "
            "(pending.gate_batch_id IS NULL OR EXISTS("
            "SELECT 1 FROM queue_batches b WHERE b.batch_id=pending.gate_batch_id AND b.state='released'))), "
            "EXISTS(SELECT 1 FROM runtime_tasks retry WHERE retry.queue_name=q.queue_name "
            "AND retry.status='retry_wait' AND retry.paused=0 AND NOT EXISTS(SELECT 1 "
            "FROM runtime_task_claim_batch_members m WHERE m.task_id=retry.task_id) AND retry.retry_at_ms<=? "
            "AND (retry.task_kind='decompile_function' OR retry.parent_task_id IS NULL OR EXISTS(SELECT 1 FROM runtime_tasks parent "
            "WHERE parent.task_id=retry.parent_task_id AND parent.paused=0 AND parent.pause_requested=0 "
            "AND parent.status NOT IN ('cancelled','failed','superseded')))) "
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
        const auto running_after_promotion = active_worker_slots_locked(queue_name);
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
            "t.paused=0 AND NOT EXISTS(SELECT 1 FROM runtime_task_claim_batch_members m WHERE m.task_id=t.task_id) AND "
            "(t.task_kind='decompile_function' OR t.parent_task_id IS NULL OR EXISTS(SELECT 1 FROM runtime_tasks parent "
            "WHERE parent.task_id=t.parent_task_id AND parent.paused=0 AND parent.pause_requested=0 "
            "AND parent.status NOT IN ('cancelled','failed','superseded'))) AND "
            "(t.gate_batch_id IS NULL OR EXISTS(SELECT 1 FROM queue_batches b WHERE b.batch_id=t.gate_batch_id "
            "AND b.state='released')) ORDER BY t.priority ASC,t.updated_at_ms ASC,t.attempt_count ASC,t.task_id ASC "
            "LIMIT 1;",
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
        auto before_claim = read_task_locked(*task_id);
        if (!before_claim)
            return std::unexpected(before_claim.error());
        if (before_claim->current_run_id == 0) {
            const TaskRequest legacy_request{
                .queue_name = before_claim->queue_name,
                .task_kind = before_claim->task_kind,
                .deduplication_key = before_claim->deduplication_key,
                .function_identity = before_claim->function_identity,
                .payload_json = before_claim->payload_json,
                .input_fingerprint = before_claim->input_fingerprint,
                .requested_revision = before_claim->requested_revision,
                .priority = 0,
                .gate_batch_id = std::nullopt,
                .parameters_json = before_claim->parameters_json,
                .parent_task_id = before_claim->parent_task_id,
                .persistent = before_claim->persistent,
                .estimated_work_units = before_claim->estimated_work_units};
            const auto legacy_hash = before_claim->parameters_hash.empty()
                                         ? task_queue_detail::parameters_hash(before_claim->queue_name,
                                                                             before_claim->task_kind,
                                                                             before_claim->parameters_json,
                                                                             before_claim->deduplication_key)
                                         : before_claim->parameters_hash;
            const auto run = create_run_locked(*task_id, legacy_request, legacy_hash, "running");
            if (!run)
                return std::unexpected(run.error());
            const auto linked = connection_->execute_cached(
                "UPDATE runtime_tasks SET parameters_hash=?,parameters_json=CASE WHEN parameters_json='' THEN ? "
                "ELSE parameters_json END,current_run_id=?,operation_id=?,traceparent=? WHERE task_id=?;",
                std::array<std::string, 6>{legacy_hash,
                                           before_claim->parameters_json.empty() ? before_claim->deduplication_key
                                                                                 : before_claim->parameters_json,
                                           std::to_string(run->run_id), run->operation_id, run->traceparent,
                                           std::to_string(*task_id)});
            if (!linked)
                return std::unexpected(linked.error());
        }
        const auto now = task_queue_detail::now_milliseconds();
        const std::array<std::string, 5> claim_values{
            std::string(lease_owner), std::to_string(now + lease_duration.count()), std::to_string(now),
            std::to_string(now), std::to_string(*task_id)};
        const auto claimed = connection_->execute_cached(
            "UPDATE runtime_tasks SET status='running', attempt_count=attempt_count+1, lease_owner=?, "
            "lease_expires_at_ms=?, started_at_ms=COALESCE(started_at_ms, ?), updated_at_ms=?, "
            "active_run_id=current_run_id WHERE task_id=? AND status='pending' AND paused=0;",
            claim_values);
        if (!claimed)
            return std::unexpected(claimed.error());
        if (*claimed != 1) {
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return std::optional<TaskRecord>{};
        }
        const auto run_started = connection_->execute_cached(
            "UPDATE runtime_task_runs SET status='running',attempt_count=attempt_count+1,"
            "started_at_ms=COALESCE(started_at_ms,?),updated_at_ms=? WHERE run_id=("
            "SELECT current_run_id FROM runtime_tasks WHERE task_id=?);",
            std::array<std::string, 3>{std::to_string(now), std::to_string(now), std::to_string(*task_id)});
        if (!run_started)
            return std::unexpected(run_started.error());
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

    /// Atomically reserves a bounded same-kind task batch for one worker slot.
    /// Selection follows priority and fair requeue order, then stops at a kind boundary or work-unit budget.
    [[nodiscard]] core::Result<std::optional<TaskClaimBatch>>
    claim_next_batch(std::string_view queue_name, std::string_view session_id, std::string_view lease_owner,
                     std::size_t worker_slot, std::chrono::milliseconds lease_duration,
                     bool start_members_inline = false) {
        if (queue_name.empty() || session_id.empty() || lease_owner.empty() ||
            lease_duration <= std::chrono::milliseconds::zero())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Queue, session, lease owner, and positive lease duration are required for a task batch"));
        const auto claim_started = std::chrono::steady_clock::now();
        constexpr std::uint32_t maximum_claim_work_units = 50U;
        constexpr std::uint32_t maximum_claim_task_count = 50U;
        const auto mutex_wait_started = std::chrono::steady_clock::now();
        std::scoped_lock lock{mutex_};
        const auto mutex_acquired = std::chrono::steady_clock::now();
        const auto mutex_wait_us = std::chrono::duration_cast<std::chrono::microseconds>(mutex_acquired -
                                                                                          mutex_wait_started)
                                       .count();
        const auto now_value = task_queue_detail::now_milliseconds();
        const std::array<std::string, 2> readiness_values{std::to_string(now_value), std::string(queue_name)};
        const auto readiness_query_started = std::chrono::steady_clock::now();
        const auto readiness = connection_->query_text_rows(
            "SELECT q.enabled,q.concurrency_limit,"
            "(SELECT count(*) FROM runtime_task_claim_batches b WHERE b.queue_name=q.queue_name)+"
            "(SELECT count(*) FROM runtime_tasks running WHERE running.queue_name=q.queue_name "
            "AND running.status='running' AND NOT EXISTS(SELECT 1 FROM runtime_task_claim_batch_members m "
            "WHERE m.task_id=running.task_id)),"
            "EXISTS(SELECT 1 FROM runtime_tasks pending WHERE pending.queue_name=q.queue_name "
            "AND pending.status='pending' AND pending.paused=0 AND NOT EXISTS(SELECT 1 "
            "FROM runtime_task_claim_batch_members m WHERE m.task_id=pending.task_id) AND "
            "(pending.task_kind='decompile_function' OR pending.parent_task_id IS NULL OR EXISTS("
            "SELECT 1 FROM runtime_tasks parent WHERE parent.task_id=pending.parent_task_id "
            "AND parent.paused=0 AND parent.pause_requested=0 "
            "AND parent.status NOT IN ('cancelled','failed','superseded'))) AND "
            "(pending.gate_batch_id IS NULL OR EXISTS(SELECT 1 FROM queue_batches g "
            "WHERE g.batch_id=pending.gate_batch_id AND g.state='released'))),"
            "EXISTS(SELECT 1 FROM runtime_tasks retry WHERE retry.queue_name=q.queue_name "
            "AND retry.status='retry_wait' AND retry.paused=0 AND NOT EXISTS(SELECT 1 "
            "FROM runtime_task_claim_batch_members m WHERE m.task_id=retry.task_id) AND retry.retry_at_ms<=? AND "
            "(retry.task_kind='decompile_function' OR retry.parent_task_id IS NULL OR EXISTS("
            "SELECT 1 FROM runtime_tasks parent WHERE parent.task_id=retry.parent_task_id "
            "AND parent.paused=0 AND parent.pause_requested=0 "
            "AND parent.status NOT IN ('cancelled','failed','superseded')))) "
            "FROM runtime_queues q WHERE q.queue_name=?;",
            readiness_values);
        const auto readiness_query_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                            std::chrono::steady_clock::now() - readiness_query_started)
                                            .count();
        if (!readiness)
            return std::unexpected(readiness.error());
        if (readiness->empty())
            return std::optional<TaskClaimBatch>{};
        if (readiness->front().size() != 5U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Runtime task batch readiness row has an invalid shape"));
        const auto& ready = readiness->front();
        if (ready[0] != "1")
            return std::optional<TaskClaimBatch>{};
        const auto concurrency = task_queue_detail::parse_u64(ready[1], "queue concurrency");
        const auto active_slots = task_queue_detail::parse_u64(ready[2], "active worker slots");
        if (!concurrency || !active_slots)
            return std::unexpected(!concurrency ? concurrency.error() : active_slots.error());
        const bool has_pending = ready[3] == "1";
        const bool has_due_retry = ready[4] == "1";
        if ((!has_pending && !has_due_retry) || (*active_slots >= *concurrency && !has_due_retry))
            return std::optional<TaskClaimBatch>{};

        const auto transaction_started = std::chrono::steady_clock::now();
        auto transaction = task_queue_detail::Transaction::begin(connection_);
        if (!transaction)
            return std::unexpected(transaction.error());
        const std::array<std::string, 1> queue_values{std::string(queue_name)};
        const auto limits = connection_->query_text_rows(
            "SELECT concurrency_limit,enabled FROM runtime_queues WHERE queue_name=?;", queue_values);
        if (!limits)
            return std::unexpected(limits.error());
        if (limits->empty() || limits->front().size() != 2U || limits->front()[1] != "1") {
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return std::optional<TaskClaimBatch>{};
        }
        const auto promoted = promote_due_retries_locked(queue_name);
        if (!promoted)
            return std::unexpected(promoted.error());
        const auto running_slots = active_worker_slots_locked(queue_name);
        const auto concurrency_after_promotion = task_queue_detail::parse_u64(limits->front()[0], "queue concurrency");
        if (!running_slots || !concurrency_after_promotion)
            return std::unexpected(!running_slots ? running_slots.error() : concurrency_after_promotion.error());
        if (*running_slots >= *concurrency_after_promotion) {
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return std::optional<TaskClaimBatch>{};
        }

        // At least one unit is charged per task. Keep both the candidate working set and the eventual claim
        // explicitly capped at fifty tasks even if future estimates or task kinds change.
        const auto candidate_query_started = std::chrono::steady_clock::now();
        const std::array<std::string, 2> candidate_values{std::string(queue_name),
                                                          std::to_string(maximum_claim_task_count)};
        const auto candidates = connection_->query_text_rows(
            "SELECT t.task_id,t.task_kind,COALESCE(r.estimated_work_units,1),t.current_run_id "
            "FROM runtime_tasks t LEFT JOIN runtime_task_runs r ON r.run_id=t.current_run_id "
            "WHERE t.queue_name=? AND t.status='pending' AND t.paused=0 AND NOT EXISTS("
            "SELECT 1 FROM runtime_task_claim_batch_members m WHERE m.task_id=t.task_id) AND "
            "(t.task_kind='decompile_function' OR t.parent_task_id IS NULL OR EXISTS("
            "SELECT 1 FROM runtime_tasks parent WHERE parent.task_id=t.parent_task_id AND parent.paused=0 "
            "AND parent.pause_requested=0 AND parent.status NOT IN ('cancelled','failed','superseded'))) AND "
            "(t.gate_batch_id IS NULL OR EXISTS(SELECT 1 FROM queue_batches g "
            "WHERE g.batch_id=t.gate_batch_id AND g.state='released')) "
            "ORDER BY t.priority ASC,t.updated_at_ms ASC,t.attempt_count ASC,t.task_id ASC LIMIT ?;",
            candidate_values);
        const auto candidate_query_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                            std::chrono::steady_clock::now() - candidate_query_started)
                                            .count();
        if (!candidates)
            return std::unexpected(candidates.error());
        if (candidates->empty()) {
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return std::optional<TaskClaimBatch>{};
        }
        if (candidates->front().size() != 4U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Runtime task batch candidate row has an invalid shape"));
        const auto kind = candidates->front()[1];
        const auto candidate_count = static_cast<std::uint32_t>(candidates->size());
        const auto work_unit_budget = task_work_unit_budget(kind);
        // Independently generated MASM section parts must occupy separate dispatcher slots. The ordinary
        // same-kind batch path executes members serially on one worker, which would otherwise collapse a whole
        // section's part fan-out back into sequential work despite the queue's configured concurrency.
        const auto maximum_tasks_for_batch = kind == "regenerate_masm_data_section_part"
                                                 ? 1U
                                                 : maximum_claim_task_count;
        std::vector<std::int64_t> task_ids;
        std::vector<std::int64_t> current_run_ids;
        task_ids.reserve(std::min<std::size_t>(work_unit_budget, candidates->size()));
        current_run_ids.reserve(std::min<std::size_t>(work_unit_budget, candidates->size()));
        std::uint64_t total_work_units{};
        for (const auto& row : *candidates) {
            if (row.size() != 4U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Runtime task batch candidate row has an invalid shape"));
            if (row[1] != kind)
                break;
            const auto candidate_id = task_queue_detail::parse_i64(row[0], "task identity");
            const auto work_units = task_queue_detail::parse_u64(row[2], "estimated task work units");
            const auto current_run_id = task_queue_detail::parse_i64(row[3], "current task run identity");
            if (!candidate_id || !work_units || !current_run_id || *work_units == 0U ||
                *work_units > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(!candidate_id ? candidate_id.error()
                                            : !work_units ? work_units.error()
                                            : !current_run_id ? current_run_id.error()
                                                          : core::Error::make(
                                                                core::DiagnosticCode::projection_failure,
                                                                "Task work estimate is outside the supported range"));
            if (!task_ids.empty() && total_work_units + *work_units > work_unit_budget)
                break;
            task_ids.push_back(*candidate_id);
            current_run_ids.push_back(*current_run_id);
            total_work_units += *work_units;
            if (task_ids.size() >= maximum_tasks_for_batch)
                break;
            if (total_work_units >= work_unit_budget)
                break;
        }
        if (task_ids.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Task batch selection produced no claimable member"));

        // Old sidecars can still contain pending rows without a run record; link those few rows on demand.
        for (std::size_t index = 0U; index < task_ids.size(); ++index) {
            const auto task_id = task_ids[index];
            if (current_run_ids[index] != 0)
                continue;
            const auto task = read_task_locked(task_id);
            if (!task)
                return std::unexpected(task.error());
            const TaskRequest legacy_request{
                .queue_name = task->queue_name,
                .task_kind = task->task_kind,
                .deduplication_key = task->deduplication_key,
                .function_identity = task->function_identity,
                .payload_json = task->payload_json,
                .input_fingerprint = task->input_fingerprint,
                .requested_revision = task->requested_revision,
                .priority = 0,
                .gate_batch_id = std::nullopt,
                .parameters_json = task->parameters_json,
                .parent_task_id = task->parent_task_id,
                .persistent = task->persistent,
                .estimated_work_units = task->estimated_work_units};
            const auto legacy_hash = task->parameters_hash.empty()
                                         ? task_queue_detail::parameters_hash(task->queue_name, task->task_kind,
                                                                             task->parameters_json,
                                                                             task->deduplication_key)
                                         : task->parameters_hash;
            const auto run = create_run_locked(task_id, legacy_request, legacy_hash);
            if (!run)
                return std::unexpected(run.error());
            const auto linked = connection_->execute_cached(
                "UPDATE runtime_tasks SET parameters_hash=?,parameters_json=CASE WHEN parameters_json='' THEN ? "
                "ELSE parameters_json END,current_run_id=?,operation_id=?,traceparent=? WHERE task_id=?;",
                std::array<std::string, 6>{legacy_hash,
                                           task->parameters_json.empty() ? task->deduplication_key
                                                                         : task->parameters_json,
                                           std::to_string(run->run_id), run->operation_id, run->traceparent,
                                           std::to_string(task_id)});
            if (!linked)
                return std::unexpected(linked.error());
        }

        const auto now = task_queue_detail::now_milliseconds();
        const auto lease_expiry = now + lease_duration.count();
        const auto inserted = connection_->execute_cached(
            "INSERT INTO runtime_task_claim_batches(queue_name,task_kind,session_id,lease_owner,worker_slot,"
            "work_unit_budget,work_units,lease_expires_at_ms,created_at_ms) VALUES(?,?,?,?,?,?,?,?,?);",
            std::array<std::string, 9>{std::string(queue_name), kind, std::string(session_id), std::string(lease_owner),
                                       std::to_string(worker_slot), std::to_string(work_unit_budget),
                                       std::to_string(total_work_units), std::to_string(lease_expiry),
                                       std::to_string(now)});
        if (!inserted)
            return std::unexpected(inserted.error());
        const auto batch_id_value = connection_->scalar_u64("SELECT last_insert_rowid();");
        if (!batch_id_value || *batch_id_value == 0U ||
            *batch_id_value > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
            return std::unexpected(batch_id_value ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                                       "Task claim batch identity is out of range")
                                                  : batch_id_value.error());
        const auto batch_id = static_cast<std::int64_t>(*batch_id_value);
        std::string member_placeholders;
        std::vector<std::string> member_values;
        member_values.reserve(task_ids.size() * 2U);
        for (const auto task_id : task_ids) {
            member_placeholders += member_placeholders.empty() ? "(?,?)" : ",(?,?)";
            member_values.push_back(std::to_string(batch_id));
            member_values.push_back(std::to_string(task_id));
        }
        const auto members = connection_->execute_cached(
            "INSERT INTO runtime_task_claim_batch_members(batch_id,task_id) VALUES " + member_placeholders + ";",
            member_values);
        if (!members)
            return std::unexpected(members.error());
        if (*members != static_cast<std::int64_t>(task_ids.size()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Task batch membership changed before atomic claim"));
        std::string placeholders;
        std::vector<std::string> claim_values{std::string(lease_owner), std::to_string(lease_expiry),
                                              std::to_string(now)};
        for (const auto task_id : task_ids) {
            placeholders += placeholders.empty() ? "?" : ",?";
            claim_values.push_back(std::to_string(task_id));
        }
        const auto claimed = connection_->execute_cached(
            "UPDATE runtime_tasks SET status='running',lease_owner=?,lease_expires_at_ms=?,"
            "updated_at_ms=?,active_run_id=current_run_id,"
            "attempt_count=attempt_count+1 WHERE status='pending' AND paused=0 AND task_id IN (" + placeholders + ");",
            claim_values);
        if (!claimed)
            return std::unexpected(claimed.error());
        if (*claimed != static_cast<std::int64_t>(task_ids.size()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Task batch candidates changed before atomic claim"));
        const auto run_started = connection_->execute_cached(
            "UPDATE runtime_task_runs SET status='running',attempt_count=attempt_count+1,updated_at_ms=? "
            "WHERE run_id IN (SELECT t.active_run_id FROM runtime_tasks t JOIN runtime_task_claim_batch_members m "
            "ON m.task_id=t.task_id WHERE m.batch_id=?);",
            std::array<std::string, 2>{std::to_string(now), std::to_string(batch_id)});
        if (!run_started)
            return std::unexpected(run_started.error());
        if (*run_started != static_cast<std::int64_t>(task_ids.size()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Task batch did not link every active run"));
        if (start_members_inline) {
            // Claim and start under the same mutex/transaction. The dispatcher is the sole owner of this reservation,
            // so the previous separate start transition only added another serialized SQLite round trip.
            const auto started_runs = connection_->execute_cached(
                "UPDATE runtime_task_runs SET started_at_ms=COALESCE(started_at_ms,?),updated_at_ms=? "
                "WHERE run_id IN (SELECT t.active_run_id FROM runtime_tasks t JOIN runtime_task_claim_batch_members m "
                "ON m.task_id=t.task_id WHERE m.batch_id=?) AND status='running';",
                std::array<std::string, 3>{std::to_string(now), std::to_string(now), std::to_string(batch_id)});
            if (!started_runs)
                return std::unexpected(started_runs.error());
            if (*started_runs != static_cast<std::int64_t>(task_ids.size()))
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "A task run in the inline start group is no longer startable"));
            const auto started_members = connection_->execute_cached(
                "UPDATE runtime_task_claim_batch_members SET started_at_ms=COALESCE(started_at_ms,?) "
                "WHERE batch_id=?;",
                std::array<std::string, 2>{std::to_string(now), std::to_string(batch_id)});
            if (!started_members)
                return std::unexpected(started_members.error());
            if (*started_members != static_cast<std::int64_t>(task_ids.size()))
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "A task batch member disappeared before its inline start"));
            const auto started_tasks = connection_->execute_cached(
                "UPDATE runtime_tasks SET started_at_ms=COALESCE(started_at_ms,?),updated_at_ms=? "
                "WHERE task_id IN (SELECT task_id FROM runtime_task_claim_batch_members WHERE batch_id=?) "
                "AND status='running' AND active_run_id=current_run_id AND lease_owner=?;",
                std::array<std::string, 4>{std::to_string(now), std::to_string(now), std::to_string(batch_id),
                                           std::string(lease_owner)});
            if (!started_tasks)
                return std::unexpected(started_tasks.error());
            if (*started_tasks != static_cast<std::int64_t>(task_ids.size()))
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "A claimed task lost ownership before its inline start"));
        }
        auto tasks = read_claim_batch_locked(batch_id);
        if (!tasks)
            return std::unexpected(tasks.error());
        for (auto& task : *tasks) {
            if (task.operation_id.empty()) {
                task.operation_id = telemetry::make_operation_id().value();
                if (const auto correlated = connection_->execute_cached(
                        "UPDATE runtime_tasks SET operation_id=? WHERE task_id=? AND operation_id='';",
                        std::array<std::string, 2>{task.operation_id, std::to_string(task.task_id)});
                    !correlated)
                    return std::unexpected(correlated.error());
            }
        }
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        const auto claim_finished = std::chrono::steady_clock::now();
        const auto claim_elapsed_us =
            std::chrono::duration_cast<std::chrono::microseconds>(claim_finished - claim_started).count();
        const auto transaction_elapsed_us =
            std::chrono::duration_cast<std::chrono::microseconds>(claim_finished - transaction_started).count();
        return std::optional<TaskClaimBatch>{TaskClaimBatch{batch_id, kind, work_unit_budget,
                                                             static_cast<std::uint32_t>(total_work_units),
                                                             std::move(*tasks), candidate_count, claim_elapsed_us,
                                                             mutex_wait_us, readiness_query_us, candidate_query_us,
                                                             transaction_elapsed_us, start_members_inline}};
    }

    /// Starts one reserved item immediately before handler execution, correcting a request that changed in the meantime.
    [[nodiscard]] core::Result<TaskClaimStart> start_claimed_batch_task(std::int64_t batch_id,
                                                                        const TaskRecord& task,
                                                                        std::string_view lease_owner) {
        if (batch_id <= 0 || task.task_id <= 0 || task.active_run_id <= 0 || lease_owner.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Starting a batch task requires its batch, task, run, and lease"));
        std::scoped_lock lock{mutex_};
        auto transaction = task_queue_detail::Transaction::begin(connection_);
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto ownership = connection_->query_text_rows(
            "SELECT t.current_run_id,t.active_run_id,t.paused,t.pause_requested,COALESCE(m.started_at_ms,0) "
            "FROM runtime_tasks t JOIN runtime_task_runs r ON r.run_id=t.active_run_id "
            "JOIN runtime_task_claim_batch_members m ON m.task_id=t.task_id "
            "WHERE t.task_id=? AND m.batch_id=? AND t.status='running' AND t.lease_owner=?;",
            std::array<std::string, 3>{std::to_string(task.task_id), std::to_string(batch_id),
                                       std::string(lease_owner)});
        if (!ownership)
            return std::unexpected(ownership.error());
        if (ownership->empty()) {
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return TaskClaimStart::skipped;
        }
        if (ownership->front().size() != 5U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Task batch start ownership row has an invalid shape"));
        const auto current_run = task_queue_detail::parse_i64(ownership->front()[0], "current task run identity");
        const auto active_run = task_queue_detail::parse_i64(ownership->front()[1], "active task run identity");
        if (!current_run || !active_run)
            return std::unexpected(!current_run ? current_run.error() : active_run.error());
        if (*active_run != task.active_run_id) {
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return TaskClaimStart::skipped;
        }
        const auto now = std::to_string(task_queue_detail::now_milliseconds());
        const auto run_id = task.active_run_id;
        if (*current_run != run_id || ownership->front()[2] == "1" || ownership->front()[3] == "1") {
            const bool superseded = *current_run != run_id;
            const bool pause = !superseded && (ownership->front()[2] == "1" || ownership->front()[3] == "1");
            const auto settled = connection_->execute_cached(
                "UPDATE runtime_task_runs SET attempt_count=CASE WHEN (SELECT m.started_at_ms "
                "FROM runtime_task_claim_batch_members m WHERE m.task_id=runtime_task_runs.task_id) IS NULL "
                "THEN MAX(0,attempt_count-1) ELSE attempt_count END,"
                "status=?,result_key=?,last_error='',updated_at_ms=?,completed_at_ms=CASE "
                "WHEN ? IN ('paused','superseded') THEN ? ELSE completed_at_ms END WHERE run_id=?;",
                std::array<std::string, 6>{superseded ? "superseded" : "paused",
                                           superseded ? "superseded" : "paused", now,
                                           superseded ? "superseded" : "paused", now, std::to_string(run_id)});
            if (!settled)
                return std::unexpected(settled.error());
            const auto released = connection_->execute_cached(
                "UPDATE runtime_tasks SET attempt_count=CASE WHEN (SELECT started_at_ms "
                "FROM runtime_task_claim_batch_members WHERE task_id=runtime_tasks.task_id) IS NULL "
                "THEN MAX(0,attempt_count-1) ELSE attempt_count END,status='pending',paused=?,"
                "pause_requested=0,active_run_id=0,lease_owner=NULL,lease_expires_at_ms=NULL,retry_at_ms=NULL,"
                "result_key=?,last_error='',updated_at_ms=? WHERE task_id=? AND status='running' "
                "AND active_run_id=? AND lease_owner=? AND EXISTS(SELECT 1 FROM runtime_task_claim_batch_members "
                "WHERE task_id=runtime_tasks.task_id AND batch_id=?);",
                std::array<std::string, 7>{pause ? "1" : "0", superseded ? "superseded" : "paused", now,
                                           std::to_string(task.task_id), std::to_string(run_id),
                                           std::string(lease_owner), std::to_string(batch_id)});
            if (!released)
                return std::unexpected(released.error());
            if (*released != 1)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Skipped batch task lost its active lease"));
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return TaskClaimStart::skipped;
        }
        const auto started_run = connection_->execute_cached(
            "UPDATE runtime_task_runs SET started_at_ms=COALESCE(started_at_ms,?),updated_at_ms=? "
            "WHERE run_id=? AND status='running';",
            std::array<std::string, 3>{now, now, std::to_string(run_id)});
        if (!started_run)
            return std::unexpected(started_run.error());
        if (*started_run != 1)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Task run is no longer startable"));
        const auto started_member = connection_->execute_cached(
            "UPDATE runtime_task_claim_batch_members SET started_at_ms=COALESCE(started_at_ms,?) "
            "WHERE task_id=? AND batch_id=?;",
            std::array<std::string, 3>{now, std::to_string(task.task_id), std::to_string(batch_id)});
        if (!started_member)
            return std::unexpected(started_member.error());
        if (*started_member != 1)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Task batch member disappeared before starting"));
        const auto started_task = connection_->execute_cached(
            "UPDATE runtime_tasks SET started_at_ms=COALESCE(started_at_ms,?),updated_at_ms=? "
            "WHERE task_id=? AND status='running' AND active_run_id=? AND lease_owner=? "
            "AND EXISTS(SELECT 1 FROM runtime_task_claim_batch_members WHERE task_id=runtime_tasks.task_id "
            "AND batch_id=?);",
            std::array<std::string, 6>{now, now, std::to_string(task.task_id), std::to_string(run_id),
                                       std::string(lease_owner), std::to_string(batch_id)});
        if (!started_task)
            return std::unexpected(started_task.error());
        if (*started_task != 1)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Task batch member lost ownership before starting"));
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        return TaskClaimStart::started;
    }

    /// Starts a bounded reserved worker batch in one SQLite transaction.
    /// The dispatcher checks for newly requested pauses between short handler groups.
    [[nodiscard]] core::Result<std::vector<TaskClaimStart>>
    start_claimed_batch_tasks(std::int64_t batch_id, std::span<const TaskRecord> tasks,
                              std::string_view lease_owner) {
        constexpr std::size_t maximum_group_size{50U};
        if (batch_id <= 0 || tasks.empty() || tasks.size() > maximum_group_size || lease_owner.empty() ||
            std::ranges::any_of(tasks, [](const auto& task) { return task.task_id <= 0 || task.active_run_id <= 0; }))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Starting a task batch requires 1..50 claimed tasks, active runs, and a lease owner"));
        std::unordered_set<std::int64_t> unique_ids;
        unique_ids.reserve(tasks.size());
        for (const auto& task : tasks)
            if (!unique_ids.insert(task.task_id).second)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "A task-start group cannot contain duplicate task identities"));

        telemetry::Span span{"task_queue.sqlite.start_batch", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.task_queue.batch_id", batch_id);
        span.attribute("recode.task_queue.batch_member_count", static_cast<std::int64_t>(tasks.size()));
        const auto mutex_wait_started = std::chrono::steady_clock::now();
        std::scoped_lock lock{mutex_};
        const auto mutex_acquired = std::chrono::steady_clock::now();
        auto transaction = task_queue_detail::Transaction::begin(connection_);
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto transaction_started = std::chrono::steady_clock::now();

        std::string placeholders;
        std::vector<std::string> query_values;
        query_values.reserve(tasks.size() + 2U);
        for (const auto& task : tasks) {
            placeholders += placeholders.empty() ? "?" : ",?";
            query_values.push_back(std::to_string(task.task_id));
        }
        query_values.push_back(std::to_string(batch_id));
        query_values.emplace_back(lease_owner);
        const auto ownership = connection_->query_text_rows(
            "SELECT t.task_id,t.current_run_id,t.active_run_id,t.paused,t.pause_requested "
            "FROM runtime_tasks t JOIN runtime_task_runs r ON r.run_id=t.active_run_id "
            "JOIN runtime_task_claim_batch_members m ON m.task_id=t.task_id "
            "WHERE t.task_id IN (" + placeholders + ") AND m.batch_id=? AND t.status='running' AND t.lease_owner=?;",
            query_values);
        if (!ownership)
            return std::unexpected(ownership.error());
        std::unordered_map<std::int64_t, std::array<std::string, 4>> state_by_task;
        state_by_task.reserve(ownership->size());
        for (const auto& row : *ownership) {
            if (row.size() != 5U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Task batch start group returned an invalid ownership row"));
            const auto task_id = task_queue_detail::parse_i64(row[0], "task identity");
            if (!task_id)
                return std::unexpected(task_id.error());
            state_by_task.emplace(*task_id, std::array<std::string, 4>{row[1], row[2], row[3], row[4]});
        }

        std::vector<const TaskRecord*> started_tasks;
        std::vector<const TaskRecord*> skipped_tasks;
        std::vector<TaskClaimStart> results(tasks.size(), TaskClaimStart::skipped);
        started_tasks.reserve(tasks.size());
        skipped_tasks.reserve(tasks.size());
        for (std::size_t index{}; index < tasks.size(); ++index) {
            const auto& task = tasks[index];
            const auto state = state_by_task.find(task.task_id);
            if (state == state_by_task.end())
                continue;
            const auto current_run = task_queue_detail::parse_i64(state->second[0], "current task run identity");
            const auto active_run = task_queue_detail::parse_i64(state->second[1], "active task run identity");
            if (!current_run || !active_run)
                return std::unexpected(!current_run ? current_run.error() : active_run.error());
            if (*active_run != task.active_run_id)
                continue;
            if (*current_run != task.active_run_id || state->second[2] == "1" || state->second[3] == "1")
                skipped_tasks.push_back(&task);
            else {
                started_tasks.push_back(&task);
                results[index] = TaskClaimStart::started;
            }
        }

        const auto make_id_values = [](std::span<const TaskRecord* const> selected) {
            std::vector<std::string> values;
            values.reserve(selected.size());
            for (const auto* task : selected)
                values.push_back(std::to_string(task->task_id));
            return values;
        };
        const auto make_placeholders = [](std::size_t count) {
            std::string value;
            for (std::size_t index{}; index < count; ++index)
                value += index == 0U ? "?" : ",?";
            return value;
        };
        const auto now = std::to_string(task_queue_detail::now_milliseconds());
        if (!skipped_tasks.empty()) {
            const auto skip_ids = make_id_values(skipped_tasks);
            const auto skip_marks = make_placeholders(skip_ids.size());
            const auto settled_runs = connection_->execute_cached(
                "UPDATE runtime_task_runs SET attempt_count=CASE WHEN COALESCE((SELECT m.started_at_ms "
                "FROM runtime_task_claim_batch_members m WHERE m.task_id=runtime_task_runs.task_id),0)=0 "
                "THEN MAX(0,attempt_count-1) ELSE attempt_count END,status=CASE WHEN run_id<>(SELECT current_run_id "
                "FROM runtime_tasks WHERE active_run_id=runtime_task_runs.run_id) THEN 'superseded' ELSE 'paused' END,"
                "result_key=CASE WHEN run_id<>(SELECT current_run_id FROM runtime_tasks WHERE "
                "active_run_id=runtime_task_runs.run_id) THEN 'superseded' ELSE 'paused' END,last_error='',updated_at_ms=?,"
                "completed_at_ms=? WHERE run_id IN (SELECT active_run_id FROM runtime_tasks WHERE task_id IN (" +
                    skip_marks + ") AND status='running' AND active_run_id>0);",
                [&] {
                    auto values = std::vector<std::string>{now, now};
                    values.insert(values.end(), skip_ids.begin(), skip_ids.end());
                    return values;
                }());
            if (!settled_runs)
                return std::unexpected(settled_runs.error());
            if (*settled_runs != static_cast<std::int64_t>(skipped_tasks.size()))
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "A skipped task group lost an active run"));
            const auto released = connection_->execute_cached(
                "UPDATE runtime_tasks SET attempt_count=CASE WHEN COALESCE((SELECT started_at_ms "
                "FROM runtime_task_claim_batch_members WHERE task_id=runtime_tasks.task_id),0)=0 "
                "THEN MAX(0,attempt_count-1) ELSE attempt_count END,status='pending',paused=CASE WHEN "
                "current_run_id=active_run_id AND (paused=1 OR pause_requested=1) THEN 1 ELSE 0 END,pause_requested=0,"
                "active_run_id=0,lease_owner=NULL,lease_expires_at_ms=NULL,retry_at_ms=NULL,result_key=CASE WHEN "
                "current_run_id<>active_run_id THEN 'superseded' ELSE 'paused' END,last_error='',updated_at_ms=? "
                "WHERE task_id IN (" + skip_marks + ") AND status='running' AND lease_owner=?;",
                [&] {
                    auto values = skip_ids;
                    values.push_back(now);
                    values.emplace_back(lease_owner);
                    return values;
                }());
            if (!released)
                return std::unexpected(released.error());
            if (*released != static_cast<std::int64_t>(skipped_tasks.size()))
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "A skipped task group lost its active lease"));
        }

        if (!started_tasks.empty()) {
            const auto start_ids = make_id_values(started_tasks);
            const auto start_marks = make_placeholders(start_ids.size());
            const auto started_runs = connection_->execute_cached(
                "UPDATE runtime_task_runs SET started_at_ms=COALESCE(started_at_ms,?),updated_at_ms=? "
                "WHERE run_id IN (SELECT active_run_id FROM runtime_tasks WHERE task_id IN (" + start_marks + ") "
                "AND status='running') AND status='running';",
                [&] {
                    auto values = std::vector<std::string>{now, now};
                    values.insert(values.end(), start_ids.begin(), start_ids.end());
                    return values;
                }());
            if (!started_runs)
                return std::unexpected(started_runs.error());
            if (*started_runs != static_cast<std::int64_t>(started_tasks.size()))
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "A task run in the start group is no longer startable"));
            auto member_values = std::vector<std::string>{now, std::to_string(batch_id)};
            member_values.insert(member_values.end(), start_ids.begin(), start_ids.end());
            const auto started_members = connection_->execute_cached(
                "UPDATE runtime_task_claim_batch_members SET started_at_ms=COALESCE(started_at_ms,?) "
                "WHERE batch_id=? AND task_id IN (" + start_marks + ");",
                member_values);
            if (!started_members)
                return std::unexpected(started_members.error());
            if (*started_members != static_cast<std::int64_t>(started_tasks.size()))
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "A task batch member disappeared before its group started"));
            auto task_values = std::vector<std::string>{now, now};
            task_values.insert(task_values.end(), start_ids.begin(), start_ids.end());
            task_values.emplace_back(lease_owner);
            task_values.push_back(std::to_string(batch_id));
            const auto started_rows = connection_->execute_cached(
                "UPDATE runtime_tasks SET started_at_ms=COALESCE(started_at_ms,?),updated_at_ms=? WHERE task_id IN (" +
                    start_marks + ") AND status='running' AND lease_owner=? AND EXISTS(SELECT 1 FROM "
                    "runtime_task_claim_batch_members WHERE task_id=runtime_tasks.task_id AND batch_id=?);",
                task_values);
            if (!started_rows)
                return std::unexpected(started_rows.error());
            if (*started_rows != static_cast<std::int64_t>(started_tasks.size()))
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "A task in the start group lost ownership before starting"));
        }

        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        const auto transaction_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                        std::chrono::steady_clock::now() - transaction_started)
                                        .count();
        span.attribute("recode.task_queue.started_count", static_cast<std::int64_t>(started_tasks.size()));
        span.attribute("recode.task_queue.skipped_count", static_cast<std::int64_t>(skipped_tasks.size()));
        span.attribute("recode.task_queue.mutex_wait_us", std::chrono::duration_cast<std::chrono::microseconds>(
                                                               mutex_acquired - mutex_wait_started)
                                                               .count());
        span.attribute("recode.task_queue.transaction_us", transaction_us);
        span.result("started");
        return results;
    }

    /// Checks whether an active member of a claimed batch received a pause request after the batch started.
    /// @param batch_id Durable reservation group currently processed by one worker.
    /// @param lease_owner Owner token that must still match every running member.
    /// @return True when at least one still-running member is paused or requests a pause.
    [[nodiscard]] core::Result<bool> claimed_batch_has_pause_request(std::int64_t batch_id,
                                                                     std::string_view lease_owner) const {
        if (batch_id <= 0 || lease_owner.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Pause polling requires a claimed batch and lease owner"));
        telemetry::Span span{"task_queue.sqlite.batch_pause_check", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.task_queue.batch_id", batch_id);
        const auto started_at = std::chrono::steady_clock::now();
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT 1 FROM runtime_task_claim_batch_members m JOIN runtime_tasks t ON t.task_id=m.task_id "
            "WHERE m.batch_id=? AND t.status='running' AND t.lease_owner=? "
            "AND (t.paused=1 OR t.pause_requested=1) LIMIT 1;",
            std::array<std::string, 2>{std::to_string(batch_id), std::string(lease_owner)});
        span.attribute("recode.task_queue.query_elapsed_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - started_at)
                           .count());
        if (!rows) {
            span.fail(rows.error(), "query_pause_request");
            return std::unexpected(rows.error());
        }
        const bool pause_requested = !rows->empty();
        span.attribute("recode.task_queue.pause_requested", pause_requested);
        span.result(pause_requested ? "pause_requested" : "continue");
        return pause_requested;
    }

    /// Releases a worker reservation and safely returns any unfinished members to the durable queue.
    [[nodiscard]] core::Result<void> release_claim_batch(std::int64_t batch_id, std::string_view lease_owner) {
        if (batch_id <= 0 || lease_owner.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Releasing a task batch requires its identity and owner"));
        std::scoped_lock lock{mutex_};
        auto transaction = task_queue_detail::Transaction::begin(connection_);
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto owner = connection_->query_text_rows(
            "SELECT batch_id FROM runtime_task_claim_batches WHERE batch_id=? AND lease_owner=?;",
            std::array<std::string, 2>{std::to_string(batch_id), std::string(lease_owner)});
        if (!owner)
            return std::unexpected(owner.error());
        if (owner->empty()) {
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return {};
        }
        const auto now = std::to_string(task_queue_detail::now_milliseconds());
        const auto runs = connection_->execute_cached(
            "UPDATE runtime_task_runs SET attempt_count=CASE WHEN (SELECT m.started_at_ms "
            "FROM runtime_task_claim_batch_members m WHERE m.task_id=runtime_task_runs.task_id) IS NULL "
            "THEN MAX(0,attempt_count-1) ELSE attempt_count END,"
            "status=CASE WHEN run_id<>(SELECT current_run_id FROM runtime_tasks WHERE active_run_id=runtime_task_runs.run_id) "
            "THEN 'superseded' WHEN (SELECT pause_requested=1 OR paused=1 FROM runtime_tasks "
            "WHERE active_run_id=runtime_task_runs.run_id) THEN 'paused' ELSE 'pending' END,"
            "result_key=CASE WHEN run_id<>(SELECT current_run_id FROM runtime_tasks WHERE active_run_id=runtime_task_runs.run_id) "
            "THEN 'superseded' WHEN (SELECT pause_requested=1 OR paused=1 FROM runtime_tasks "
            "WHERE active_run_id=runtime_task_runs.run_id) THEN 'paused' ELSE result_key END,"
            "last_error='',updated_at_ms=?,completed_at_ms=CASE WHEN run_id<>(SELECT current_run_id FROM runtime_tasks "
            "WHERE active_run_id=runtime_task_runs.run_id) OR (SELECT pause_requested=1 OR paused=1 "
            "FROM runtime_tasks WHERE active_run_id=runtime_task_runs.run_id) THEN ? ELSE NULL END "
            "WHERE run_id IN (SELECT t.active_run_id FROM runtime_tasks t "
            "JOIN runtime_task_claim_batch_members m ON m.task_id=t.task_id WHERE m.batch_id=? "
            "AND t.status='running' AND t.active_run_id>0);",
            std::array<std::string, 2>{now, std::to_string(batch_id)});
        if (!runs)
            return std::unexpected(runs.error());
        const auto stopped_unstarted_runs = connection_->execute_cached(
            "UPDATE runtime_task_runs SET attempt_count=MAX(0,attempt_count-1),updated_at_ms=? "
            "WHERE run_id IN (SELECT t.current_run_id FROM runtime_tasks t "
            "JOIN runtime_task_claim_batch_members m ON m.task_id=t.task_id WHERE m.batch_id=? "
            "AND t.status='cancelled' AND t.active_run_id=0 AND m.started_at_ms IS NULL AND t.current_run_id>0);",
            std::array<std::string, 2>{now, std::to_string(batch_id)});
        if (!stopped_unstarted_runs)
            return std::unexpected(stopped_unstarted_runs.error());
        const auto tasks = connection_->execute_cached(
            "UPDATE runtime_tasks AS t SET "
            "attempt_count=CASE WHEN ((t.status='running' AND t.active_run_id>0) OR "
            "(t.status='cancelled' AND t.active_run_id=0)) AND "
            "(SELECT m.started_at_ms FROM runtime_task_claim_batch_members m WHERE m.task_id=t.task_id) IS NULL "
            "THEN MAX(0,t.attempt_count-1) ELSE t.attempt_count END,"
            "status=CASE WHEN t.status='running' THEN 'pending' ELSE t.status END,"
            "paused=CASE WHEN t.status='running' AND t.current_run_id=t.active_run_id "
            "AND (t.pause_requested=1 OR t.paused=1) THEN 1 ELSE t.paused END,"
            "pause_requested=CASE WHEN t.status='running' THEN 0 ELSE t.pause_requested END,"
            "active_run_id=CASE WHEN t.status='running' THEN 0 ELSE t.active_run_id END,"
            "lease_owner=CASE WHEN t.status='running' THEN NULL ELSE t.lease_owner END,"
            "lease_expires_at_ms=CASE WHEN t.status='running' THEN NULL ELSE t.lease_expires_at_ms END,"
            "retry_at_ms=CASE WHEN t.status='running' THEN NULL ELSE t.retry_at_ms END,"
            "result_key=CASE WHEN t.status='running' AND t.current_run_id<>t.active_run_id "
            "THEN 'superseded' ELSE t.result_key END,"
            "completed_at_ms=CASE WHEN t.status='running' THEN NULL ELSE t.completed_at_ms END,"
            "updated_at_ms=? "
            "WHERE t.task_id IN (SELECT task_id FROM runtime_task_claim_batch_members WHERE batch_id=?);",
            std::array<std::string, 2>{now, std::to_string(batch_id)});
        if (!tasks)
            return std::unexpected(tasks.error());
        const auto deleted_members = connection_->execute_cached(
            "DELETE FROM runtime_task_claim_batch_members WHERE batch_id=?;",
            std::array<std::string, 1>{std::to_string(batch_id)});
        if (!deleted_members)
            return std::unexpected(deleted_members.error());
        const auto deleted = connection_->execute_cached(
            "DELETE FROM runtime_task_claim_batches WHERE batch_id=? AND lease_owner=?;",
            std::array<std::string, 2>{std::to_string(batch_id), std::string(lease_owner)});
        if (!deleted)
            return std::unexpected(deleted.error());
        if (*deleted != 1)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Task batch reservation changed before release"));
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        return {};
    }

    /// Renews active batch leases for one live session without touching each member task row.
    [[nodiscard]] core::Result<void> heartbeat_claim_batches(std::string_view session_id,
                                                              std::chrono::milliseconds lease_duration) {
        if (session_id.empty() || lease_duration <= std::chrono::milliseconds::zero())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Batch heartbeat requires a session and positive lease duration"));
        std::scoped_lock lock{mutex_};
        const auto expiry = task_queue_detail::now_milliseconds() + lease_duration.count();
        const auto updated = connection_->execute_cached(
            "UPDATE runtime_task_claim_batches SET lease_expires_at_ms=? WHERE session_id=?;",
            std::array<std::string, 2>{std::to_string(expiry), std::string(session_id)});
        if (!updated)
            return std::unexpected(updated.error());
        return {};
    }

    /// Marks a claimed task complete after its handler has durably published output.
    /// @param task_id Claimed task identity.
    /// @param lease_owner Owner token that must still match the active lease.
    /// @param result_key Bounded opaque key for the durable output artifact, not the artifact contents.
    /// @return Success only when exactly the caller's running lease was completed.
    [[nodiscard]] core::Result<void> complete(std::int64_t task_id, std::string_view lease_owner,
                                              std::string_view result_key) {
        const auto task = read_task(task_id);
        if (!task)
            return std::unexpected(task.error());
        const auto run_id = task->active_run_id > 0 ? task->active_run_id : task->current_run_id;
        return complete(task_id, run_id, lease_owner, result_key);
    }

    /// Completes one specific execution while preserving the permanent task row and rejecting stale generations.
    /// @param task_id Stable logical task identity.
    /// @param run_id Execution generation captured by the worker at claim time.
    /// @param lease_owner Owner token that must still match the active lease.
    /// @param result_key Bounded opaque key for the durable output artifact.
    /// @return Success after completion or safe supersession; otherwise a lease/storage diagnostic.
    [[nodiscard]] core::Result<void> complete(std::int64_t task_id, std::int64_t run_id,
                                              std::string_view lease_owner, std::string_view result_key) {
        if (task_id <= 0 || run_id <= 0 || lease_owner.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Task completion requires a task, run, and lease identity"));
        std::scoped_lock lock{mutex_};
        auto transaction = task_queue_detail::Transaction::begin(connection_);
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto ownership = connection_->query_text_rows(
            "SELECT current_run_id,active_run_id,paused,pause_requested FROM runtime_tasks "
            "WHERE task_id=? AND status='running' AND lease_owner=?;",
            std::array<std::string, 2>{std::to_string(task_id), std::string(lease_owner)});
        if (!ownership)
            return std::unexpected(ownership.error());
        if (ownership->size() != 1U || ownership->front().size() != 4U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Task completion no longer owns the running lease"));
        const auto current_run = task_queue_detail::parse_i64(ownership->front()[0], "current task run identity");
        const auto active_run = task_queue_detail::parse_i64(ownership->front()[1], "active task run identity");
        if (!current_run || !active_run)
            return std::unexpected(!current_run ? current_run.error() : active_run.error());
        if (*active_run != run_id)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Task completion belongs to an obsolete worker run"));
        const auto now = std::to_string(task_queue_detail::now_milliseconds());
        if (*current_run != run_id) {
            if (const auto superseded = update_run_locked(run_id, "superseded", "superseded"); !superseded)
                return std::unexpected(superseded.error());
            const auto released = connection_->execute_cached(
                "UPDATE runtime_tasks SET status='pending',active_run_id=0,lease_owner=NULL,lease_expires_at_ms=NULL,"
                "retry_at_ms=NULL,completed_at_ms=NULL,result_key='superseded',last_error='',updated_at_ms=? "
                "WHERE task_id=? AND status='running' AND lease_owner=? AND active_run_id=?;",
                std::array<std::string, 4>{now, std::to_string(task_id), std::string(lease_owner),
                                           std::to_string(run_id)});
            if (!released)
                return std::unexpected(released.error());
            if (*released != 1)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Stale task completion lost its active lease"));
        } else {
            const auto completed = connection_->execute_cached(
                "UPDATE runtime_tasks SET status='completed', result_key=?, completed_at_ms=?, updated_at_ms=?, "
                "active_run_id=0,lease_owner=NULL, lease_expires_at_ms=NULL, last_error='',pause_requested=0 "
                "WHERE task_id=? AND status='running' AND lease_owner=? AND active_run_id=? "
                "AND current_run_id=?;",
                std::array<std::string, 7>{std::string(result_key), now, now, std::to_string(task_id),
                                           std::string(lease_owner), std::to_string(run_id), std::to_string(run_id)});
            if (!completed)
                return std::unexpected(completed.error());
            if (*completed != 1)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Task completion no longer owns the current run"));
            if (const auto run_updated = update_run_locked(run_id, "completed", result_key); !run_updated)
                return std::unexpected(run_updated.error());
        }
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        return {};
    }

    /// Completes a bounded group of successful runs under one store lock and SQLite transaction.
    /// @param completions Task/run generations and compact results produced by one worker batch.
    /// @param lease_owner Owner token that must still match every running lease.
    /// @return Success only when every task still belongs to the caller; any conflict rolls back the entire group.
    [[nodiscard]] core::Result<void> complete_batch(std::span<const TaskCompletion> completions,
                                                    std::string_view lease_owner) {
        if (completions.empty())
            return {};
        constexpr std::size_t maximum_completion_batch_size{50U};
        if (completions.size() > maximum_completion_batch_size || lease_owner.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Task completion batch exceeds its bounded size"));
        std::unordered_map<std::int64_t, const TaskCompletion*> completion_by_task_id;
        completion_by_task_id.reserve(completions.size());
        for (const auto& completion : completions) {
            if (completion.task_id <= 0 || completion.run_id <= 0)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Task completion batch contains an invalid task run"));
            if (!completion_by_task_id.emplace(completion.task_id, std::addressof(completion)).second)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Task completion batch contains a duplicate task identity"));
        }

        telemetry::Span storage_span{"task_queue.sqlite.complete_batch", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "task_queue"};
        storage_span.attribute("recode.task_queue.completion_count", static_cast<std::int64_t>(completions.size()));
        const auto mutex_wait_started = std::chrono::steady_clock::now();
        std::unique_lock lock{mutex_, std::defer_lock};
        lock.lock();
        storage_span.attribute("recode.task_queue.mutex_wait_us",
                               std::chrono::duration_cast<std::chrono::microseconds>(
                                   std::chrono::steady_clock::now() - mutex_wait_started)
                                   .count());
        auto transaction = task_queue_detail::Transaction::begin(connection_);
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto transaction_started = std::chrono::steady_clock::now();
        const auto now = std::to_string(task_queue_detail::now_milliseconds());
        std::string completion_values;
        std::vector<std::string> completion_parameters;
        completion_values.reserve(completions.size() * 8U);
        completion_parameters.reserve(completions.size() * 3U + 4U);
        for (std::size_t index{}; index < completions.size(); ++index) {
            if (index != 0U)
                completion_values.push_back(',');
            completion_values += "(?,?,?)";
            const auto& completion = completions[index];
            completion_parameters.push_back(std::to_string(completion.task_id));
            completion_parameters.push_back(std::to_string(completion.run_id));
            completion_parameters.push_back(completion.result_key);
        }
        const std::string completion_cte = "WITH completion(task_id,run_id,result_key) AS (VALUES " +
                                           completion_values + ") ";
        auto ownership_parameters = completion_parameters;
        ownership_parameters.emplace_back(lease_owner);
        const auto ownership = connection_->query_text_rows(
            completion_cte +
                "SELECT c.task_id,t.current_run_id,t.active_run_id,r.status FROM completion c "
                "JOIN runtime_tasks t ON t.task_id=c.task_id "
                "JOIN runtime_task_runs r ON r.run_id=t.active_run_id "
                "WHERE t.status='running' AND t.lease_owner=?;",
            ownership_parameters);
        if (!ownership)
            return std::unexpected(ownership.error());
        if (ownership->size() != completions.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Task completion batch lost a running lease"));
        std::size_t current_run_count{};
        std::size_t superseded_run_count{};
        for (const auto& row : *ownership) {
            if (row.size() != 4U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Task completion batch returned an invalid ownership row"));
            const auto task_id = task_queue_detail::parse_i64(row[0], "task identity");
            const auto current_run = task_queue_detail::parse_i64(row[1], "current task run identity");
            const auto active_run = task_queue_detail::parse_i64(row[2], "active task run identity");
            if (!task_id || !current_run || !active_run)
                return std::unexpected(!task_id ? task_id.error() : !current_run ? current_run.error()
                                                                                : active_run.error());
            const auto completion = completion_by_task_id.find(*task_id);
            if (completion == completion_by_task_id.end() || completion->second->run_id != *active_run ||
                row[3] != "running")
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Task completion batch contains an obsolete worker run"));
            if (*current_run == *active_run)
                ++current_run_count;
            else
                ++superseded_run_count;
        }

        const auto make_update_parameters = [&] {
            auto values = completion_parameters;
            values.emplace_back(now);
            values.emplace_back(now);
            values.emplace_back(lease_owner);
            return values;
        };
        if (current_run_count != 0U) {
            const auto completed_runs = connection_->execute_cached(
                completion_cte +
                    "UPDATE runtime_task_runs SET status='completed',result_key=(SELECT c.result_key FROM completion c "
                    "WHERE c.run_id=runtime_task_runs.run_id),last_error='',updated_at_ms=?,"
                    "completed_at_ms=COALESCE(completed_at_ms,?) WHERE status='running' AND run_id IN "
                    "(SELECT c.run_id FROM completion c JOIN runtime_tasks t ON t.task_id=c.task_id "
                    "WHERE t.status='running' AND t.lease_owner=? AND t.active_run_id=c.run_id "
                    "AND t.current_run_id=c.run_id);",
                make_update_parameters());
            if (!completed_runs)
                return std::unexpected(completed_runs.error());
            if (*completed_runs != static_cast<std::int64_t>(current_run_count))
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Task completion batch could not update every current run"));
            const auto completed_tasks = connection_->execute_cached(
                completion_cte +
                    "UPDATE runtime_tasks SET status='completed',result_key=(SELECT c.result_key FROM completion c "
                    "WHERE c.task_id=runtime_tasks.task_id),completed_at_ms=?,updated_at_ms=?,active_run_id=0,"
                    "lease_owner=NULL,lease_expires_at_ms=NULL,last_error='',pause_requested=0 "
                    "WHERE status='running' AND lease_owner=? AND EXISTS(SELECT 1 FROM completion c "
                    "WHERE c.task_id=runtime_tasks.task_id AND c.run_id=runtime_tasks.active_run_id "
                    "AND c.run_id=runtime_tasks.current_run_id);",
                make_update_parameters());
            if (!completed_tasks)
                return std::unexpected(completed_tasks.error());
            if (*completed_tasks != static_cast<std::int64_t>(current_run_count))
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Task completion batch lost a current task row"));
        }
        if (superseded_run_count != 0U) {
            const auto superseded_runs = connection_->execute_cached(
                completion_cte +
                    "UPDATE runtime_task_runs SET status='superseded',result_key='superseded',last_error='',"
                    "updated_at_ms=?,completed_at_ms=COALESCE(completed_at_ms,?) WHERE status='running' AND run_id IN "
                    "(SELECT c.run_id FROM completion c JOIN runtime_tasks t ON t.task_id=c.task_id "
                    "WHERE t.status='running' AND t.lease_owner=? AND t.active_run_id=c.run_id "
                    "AND t.current_run_id<>c.run_id);",
                make_update_parameters());
            if (!superseded_runs)
                return std::unexpected(superseded_runs.error());
            if (*superseded_runs != static_cast<std::int64_t>(superseded_run_count))
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Task completion batch could not update every superseded run"));
            const auto released_tasks = connection_->execute_cached(
                completion_cte +
                    "UPDATE runtime_tasks SET status='pending',active_run_id=0,lease_owner=NULL,"
                    "lease_expires_at_ms=NULL,retry_at_ms=NULL,completed_at_ms=NULL,result_key='superseded',"
                    "last_error='',updated_at_ms=? WHERE status='running' AND lease_owner=? AND EXISTS "
                    "(SELECT 1 FROM completion c WHERE c.task_id=runtime_tasks.task_id "
                    "AND c.run_id=runtime_tasks.active_run_id AND c.run_id<>runtime_tasks.current_run_id);",
                [&] {
                    auto values = completion_parameters;
                    values.emplace_back(now);
                    values.emplace_back(lease_owner);
                    return values;
                }());
            if (!released_tasks)
                return std::unexpected(released_tasks.error());
            if (*released_tasks != static_cast<std::int64_t>(superseded_run_count))
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Task completion batch lost a superseded task row"));
        }
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        storage_span.attribute("recode.task_queue.transaction_us",
                               std::chrono::duration_cast<std::chrono::microseconds>(
                                   std::chrono::steady_clock::now() - transaction_started)
                                   .count());
        storage_span.result("completed");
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
        const auto task = read_task(task_id);
        if (!task)
            return std::unexpected(task.error());
        const auto run_id = task->active_run_id > 0 ? task->active_run_id : task->current_run_id;
        return fail(task_id, run_id, lease_owner, error_message, retryable, maximum_attempts, retry_delay);
    }

    /// Records failure for one specific run, retrying or terminalizing only if it is still the current generation.
    [[nodiscard]] core::Result<void> fail(std::int64_t task_id, std::int64_t run_id,
                                          std::string_view lease_owner, std::string_view error_message, bool retryable,
                                          std::uint32_t maximum_attempts, std::chrono::milliseconds retry_delay) {
        if (task_id <= 0 || run_id <= 0 || lease_owner.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Task failure requires a task, run, and lease identity"));
        std::scoped_lock lock{mutex_};
        auto transaction = task_queue_detail::Transaction::begin(connection_);
        if (!transaction)
            return std::unexpected(transaction.error());
        constexpr std::size_t maximum_error_bytes = 2048U;
        const std::string bounded_error{error_message.substr(0U, maximum_error_bytes)};
        const auto ownership = connection_->query_text_rows(
            "SELECT t.current_run_id,t.active_run_id,t.pause_requested,r.attempt_count FROM runtime_tasks t "
            "JOIN runtime_task_runs r ON r.run_id=t.active_run_id WHERE t.task_id=? AND t.status='running' "
            "AND t.lease_owner=?;",
            std::array<std::string, 2>{std::to_string(task_id), std::string(lease_owner)});
        if (!ownership)
            return std::unexpected(ownership.error());
        if (ownership->size() != 1U || ownership->front().size() != 4U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Task failure no longer owns a running lease"));
        const auto current_run = task_queue_detail::parse_i64(ownership->front()[0], "current task run identity");
        const auto active_run = task_queue_detail::parse_i64(ownership->front()[1], "active task run identity");
        const auto attempts = task_queue_detail::parse_u64(ownership->front()[3], "run attempt count");
        if (!current_run || !active_run || !attempts)
            return std::unexpected(!current_run ? current_run.error() : !active_run ? active_run.error()
                                                                                     : attempts.error());
        if (*active_run != run_id)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Task failure belongs to an obsolete worker run"));
        if (*current_run != run_id) {
            if (const auto superseded = update_run_locked(run_id, "superseded", "superseded"); !superseded)
                return std::unexpected(superseded.error());
            const auto released = connection_->execute_cached(
                "UPDATE runtime_tasks SET status='pending',active_run_id=0,lease_owner=NULL,lease_expires_at_ms=NULL,"
                "retry_at_ms=NULL,completed_at_ms=NULL,result_key='superseded',last_error='',updated_at_ms=? "
                "WHERE task_id=? AND status='running' AND lease_owner=? AND active_run_id=?;",
                std::array<std::string, 4>{std::to_string(task_queue_detail::now_milliseconds()),
                                           std::to_string(task_id), std::string(lease_owner), std::to_string(run_id)});
            if (!released)
                return std::unexpected(released.error());
            if (*released != 1)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Stale task failure lost its active lease"));
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return {};
        }
        if (ownership->front()[2] == "1") {
            const auto now = std::to_string(task_queue_detail::now_milliseconds());
            if (const auto paused = update_run_locked(run_id, "paused", "paused"); !paused)
                return std::unexpected(paused.error());
            const auto paused_task = connection_->execute_cached(
                "UPDATE runtime_tasks SET status='pending',paused=1,pause_requested=0,active_run_id=0,"
                "lease_owner=NULL,lease_expires_at_ms=NULL,retry_at_ms=NULL,updated_at_ms=? "
                "WHERE task_id=? AND active_run_id=? AND lease_owner=?;",
                std::array<std::string, 4>{now, std::to_string(task_id), std::to_string(run_id),
                                           std::string(lease_owner)});
            if (!paused_task)
                return std::unexpected(paused_task.error());
            if (*paused_task != 1)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Task pause request no longer owns the active run"));
            if (const auto committed = transaction->commit(); !committed)
                return std::unexpected(committed.error());
            return {};
        }
        const bool retry = retryable && *attempts < maximum_attempts;
        const auto now = task_queue_detail::now_milliseconds();
        const auto status = retry ? "retry_wait" : "failed";
        const auto retry_at = retry ? now + std::max<std::int64_t>(0, retry_delay.count()) : 0;
        const std::array<std::string, 7> values{status, std::to_string(retry_at), bounded_error,
                                                std::to_string(now), std::to_string(task_id),
                                                std::string(lease_owner), std::to_string(run_id)};
        const auto failed = connection_->execute_cached(
            "UPDATE runtime_tasks SET status=?, retry_at_ms=NULLIF(?, '0'), last_error=?, updated_at_ms=?, "
            "active_run_id=0,lease_owner=NULL, lease_expires_at_ms=NULL WHERE task_id=? AND status='running' "
            "AND lease_owner=? AND active_run_id=? AND current_run_id=?;",
            std::array<std::string, 8>{values[0], values[1], values[2], values[3], values[4], values[5],
                                       values[6], values[6]});
        if (!failed)
            return std::unexpected(failed.error());
        if (*failed != 1)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Task failure no longer owns the running lease"));
        if (const auto run_updated = update_run_locked(run_id, retry ? "retry_wait" : "failed",
                                                       retry ? "retry_wait" : "failed", bounded_error);
            !run_updated)
            return std::unexpected(run_updated.error());
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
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

    /// Returns expired running executions to pending after their previous process lease has elapsed.
    /// @return Number of abandoned tasks made eligible, or the SQLite update error.
    [[nodiscard]] core::Result<std::uint64_t> recover_expired_leases() {
        std::scoped_lock lock{mutex_};
        const auto now_value = task_queue_detail::now_milliseconds();
        const auto now = std::to_string(now_value);
        auto transaction = task_queue_detail::Transaction::begin(connection_);
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto batch_running = connection_->scalar_u64(
            "SELECT count(*) FROM runtime_tasks t JOIN runtime_task_claim_batch_members m ON m.task_id=t.task_id "
            "JOIN runtime_task_claim_batches b ON b.batch_id=m.batch_id "
            "WHERE t.status='running' AND b.lease_expires_at_ms<=?;",
            std::array<std::string, 1>{now});
        if (!batch_running)
            return std::unexpected(batch_running.error());
        const auto runs = connection_->execute_cached(
            "UPDATE runtime_task_runs SET status=CASE WHEN run_id<>(SELECT current_run_id FROM runtime_tasks "
            "WHERE task_id=runtime_task_runs.task_id) THEN 'superseded' WHEN (SELECT pause_requested FROM "
            "runtime_tasks WHERE task_id=runtime_task_runs.task_id)=1 THEN 'paused' ELSE 'pending' END,"
            "result_key=CASE WHEN run_id<>(SELECT current_run_id FROM runtime_tasks WHERE task_id=runtime_task_runs.task_id) "
            "THEN 'superseded' ELSE result_key END,updated_at_ms=?,completed_at_ms=CASE WHEN run_id<>(SELECT "
            "current_run_id FROM runtime_tasks WHERE task_id=runtime_task_runs.task_id) OR (SELECT pause_requested "
            "FROM runtime_tasks WHERE task_id=runtime_task_runs.task_id)=1 THEN ? ELSE NULL END WHERE run_id IN "
            "(SELECT active_run_id FROM runtime_tasks WHERE status='running' AND NOT EXISTS("
            "SELECT 1 FROM runtime_task_claim_batch_members m WHERE m.task_id=runtime_tasks.task_id) "
            "AND lease_expires_at_ms<=? AND active_run_id>0);",
            std::array<std::string, 3>{now, now, now});
        if (!runs)
            return std::unexpected(runs.error());
        const auto requeued = connection_->execute_cached(
            "UPDATE runtime_tasks SET status='pending',paused=CASE WHEN pause_requested=1 THEN 1 ELSE paused END,"
            "pause_requested=0,active_run_id=0,lease_owner=NULL,lease_expires_at_ms=NULL,retry_at_ms=NULL,"
            "updated_at_ms=? WHERE status='running' AND NOT EXISTS(SELECT 1 FROM runtime_task_claim_batch_members m "
            "WHERE m.task_id=runtime_tasks.task_id) AND lease_expires_at_ms<=?;",
            std::array<std::string, 2>{now, now});
        if (!requeued)
            return std::unexpected(requeued.error());
        const auto batch_runs = connection_->execute_cached(
            "UPDATE runtime_task_runs SET status=CASE WHEN run_id<>(SELECT current_run_id FROM runtime_tasks "
            "WHERE active_run_id=runtime_task_runs.run_id) THEN 'superseded' WHEN (SELECT pause_requested FROM runtime_tasks "
            "WHERE active_run_id=runtime_task_runs.run_id)=1 THEN 'paused' ELSE 'pending' END,"
            "attempt_count=CASE WHEN (SELECT started_at_ms FROM runtime_task_claim_batch_members "
            "WHERE task_id=runtime_task_runs.task_id) IS NULL "
            "THEN MAX(0,attempt_count-1) ELSE attempt_count END,"
            "result_key=CASE WHEN runtime_task_runs.run_id<>(SELECT current_run_id FROM runtime_tasks WHERE active_run_id=runtime_task_runs.run_id) "
            "THEN 'superseded' ELSE result_key END,updated_at_ms=?,completed_at_ms=CASE WHEN "
            "runtime_task_runs.run_id<>(SELECT current_run_id FROM runtime_tasks WHERE active_run_id=runtime_task_runs.run_id) "
            "OR (SELECT pause_requested FROM runtime_tasks WHERE active_run_id=runtime_task_runs.run_id)=1 THEN ? ELSE NULL END "
            "WHERE run_id IN (SELECT t.active_run_id FROM runtime_tasks t "
            "JOIN runtime_task_claim_batch_members m ON m.task_id=t.task_id "
            "JOIN runtime_task_claim_batches b ON b.batch_id=m.batch_id "
            "WHERE t.status='running' AND b.lease_expires_at_ms<=?);",
            std::array<std::string, 3>{now, now, now});
        if (!batch_runs)
            return std::unexpected(batch_runs.error());
        const auto stopped_unstarted_runs = connection_->execute_cached(
            "UPDATE runtime_task_runs SET attempt_count=MAX(0,attempt_count-1),updated_at_ms=? "
            "WHERE run_id IN (SELECT t.current_run_id FROM runtime_tasks t "
            "JOIN runtime_task_claim_batch_members m ON m.task_id=t.task_id "
            "JOIN runtime_task_claim_batches b ON b.batch_id=m.batch_id WHERE t.status='cancelled' "
            "AND t.active_run_id=0 AND m.started_at_ms IS NULL AND b.lease_expires_at_ms<=? AND t.current_run_id>0);",
            std::array<std::string, 2>{now, now});
        if (!stopped_unstarted_runs)
            return std::unexpected(stopped_unstarted_runs.error());
        const auto batch_tasks = connection_->execute_cached(
            "UPDATE runtime_tasks AS t SET status='pending',paused=CASE WHEN pause_requested=1 "
            "AND current_run_id=active_run_id THEN 1 ELSE paused END,"
            "attempt_count=CASE WHEN (SELECT m.started_at_ms FROM runtime_task_claim_batch_members m "
            "WHERE m.task_id=t.task_id) IS NULL THEN MAX(0,attempt_count-1) ELSE attempt_count END,"
            "pause_requested=0,active_run_id=0,lease_owner=NULL,lease_expires_at_ms=NULL,retry_at_ms=NULL,"
            "updated_at_ms=? WHERE status='running' AND task_id IN (SELECT m.task_id "
            "FROM runtime_task_claim_batch_members m JOIN runtime_task_claim_batches b ON b.batch_id=m.batch_id "
            "WHERE b.lease_expires_at_ms<=?);",
            std::array<std::string, 2>{now, now});
        if (!batch_tasks)
            return std::unexpected(batch_tasks.error());
        const auto clear_terminal_members = connection_->execute_cached(
            "UPDATE runtime_tasks SET attempt_count=CASE WHEN status='cancelled' AND "
            "(SELECT started_at_ms FROM runtime_task_claim_batch_members WHERE task_id=runtime_tasks.task_id) IS NULL "
            "THEN MAX(0,attempt_count-1) ELSE attempt_count END WHERE task_id IN "
            "(SELECT m.task_id FROM runtime_task_claim_batch_members m JOIN runtime_task_claim_batches b "
            "ON b.batch_id=m.batch_id WHERE b.lease_expires_at_ms<=? AND runtime_tasks.status='cancelled');",
            std::array<std::string, 1>{now});
        if (!clear_terminal_members)
            return std::unexpected(clear_terminal_members.error());
        const auto delete_members = connection_->execute_cached(
            "DELETE FROM runtime_task_claim_batch_members WHERE batch_id IN "
            "(SELECT batch_id FROM runtime_task_claim_batches WHERE lease_expires_at_ms<=?);",
            std::array<std::string, 1>{now});
        if (!delete_members)
            return std::unexpected(delete_members.error());
        const auto delete_batches = connection_->execute_cached(
            "DELETE FROM runtime_task_claim_batches WHERE lease_expires_at_ms<=?;",
            std::array<std::string, 1>{now});
        if (!delete_batches)
            return std::unexpected(delete_batches.error());
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        return static_cast<std::uint64_t>(*requeued) + static_cast<std::uint64_t>(*batch_tasks);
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
        const auto batch_running = connection_->scalar_u64(
            "SELECT count(*) FROM runtime_tasks t JOIN runtime_task_claim_batch_members m ON m.task_id=t.task_id "
            "JOIN runtime_task_claim_batches b ON b.batch_id=m.batch_id "
            "WHERE t.status='running' AND b.session_id<>? AND NOT EXISTS(SELECT 1 FROM queue_sessions s "
            "WHERE s.session_id=b.session_id AND s.active=1 AND s.heartbeat_at_ms>=?);",
            std::array<std::string, 2>{std::string{recovering_session_id}, cutoff_text});
        if (!batch_running)
            return std::unexpected(batch_running.error());
        const auto runs = connection_->execute_cached(
            "UPDATE runtime_task_runs SET status=CASE WHEN run_id<>(SELECT current_run_id FROM runtime_tasks "
            "WHERE task_id=runtime_task_runs.task_id) THEN 'superseded' WHEN (SELECT pause_requested FROM "
            "runtime_tasks WHERE task_id=runtime_task_runs.task_id)=1 THEN 'paused' ELSE 'pending' END,"
            "result_key=CASE WHEN run_id<>(SELECT current_run_id FROM runtime_tasks WHERE task_id=runtime_task_runs.task_id) "
            "THEN 'superseded' ELSE result_key END,updated_at_ms=?,completed_at_ms=CASE WHEN run_id<>(SELECT "
            "current_run_id FROM runtime_tasks WHERE task_id=runtime_task_runs.task_id) OR (SELECT pause_requested "
            "FROM runtime_tasks WHERE task_id=runtime_task_runs.task_id)=1 THEN ? ELSE NULL END WHERE run_id IN "
            "(SELECT active_run_id FROM runtime_tasks stale WHERE stale.status='running' AND NOT EXISTS("
            "SELECT 1 FROM runtime_task_claim_batch_members m WHERE m.task_id=stale.task_id) "
            "AND stale.lease_owner IS NOT NULL "
            "AND stale.lease_owner<>? AND NOT EXISTS(SELECT 1 FROM queue_sessions s WHERE s.session_id=stale.lease_owner "
            "AND s.active=1 AND s.heartbeat_at_ms>=?));",
            std::array<std::string, 4>{now, now, std::string{recovering_session_id}, cutoff_text});
        if (!runs)
            return std::unexpected(runs.error());
        const auto requeued = connection_->execute_cached(
            "UPDATE runtime_tasks AS stale SET status='pending',paused=CASE WHEN pause_requested=1 THEN 1 ELSE paused END,"
            "pause_requested=0,active_run_id=0,updated_at_ms=?,lease_owner=NULL,lease_expires_at_ms=NULL,retry_at_ms=NULL "
            "WHERE stale.status='running' AND NOT EXISTS(SELECT 1 FROM runtime_task_claim_batch_members m "
            "WHERE m.task_id=stale.task_id) AND stale.lease_owner IS NOT NULL "
            "AND stale.lease_owner<>? "
            "AND NOT EXISTS(SELECT 1 FROM queue_sessions s WHERE s.session_id=stale.lease_owner "
            "AND s.active=1 AND s.heartbeat_at_ms>=?);",
            std::array<std::string, 3>{now, std::string{recovering_session_id}, cutoff_text});
        if (!requeued)
            return std::unexpected(requeued.error());
        const auto batch_runs = connection_->execute_cached(
            "UPDATE runtime_task_runs SET status=CASE WHEN run_id<>(SELECT current_run_id FROM runtime_tasks "
            "WHERE active_run_id=runtime_task_runs.run_id) THEN 'superseded' WHEN (SELECT pause_requested FROM runtime_tasks "
            "WHERE active_run_id=runtime_task_runs.run_id)=1 THEN 'paused' ELSE 'pending' END,"
            "attempt_count=CASE WHEN (SELECT started_at_ms FROM runtime_task_claim_batch_members "
            "WHERE task_id=runtime_task_runs.task_id) IS NULL "
            "THEN MAX(0,attempt_count-1) ELSE attempt_count END,"
            "result_key=CASE WHEN runtime_task_runs.run_id<>(SELECT current_run_id FROM runtime_tasks WHERE active_run_id=runtime_task_runs.run_id) "
            "THEN 'superseded' ELSE result_key END,updated_at_ms=?,completed_at_ms=CASE WHEN "
            "runtime_task_runs.run_id<>(SELECT current_run_id FROM runtime_tasks WHERE active_run_id=runtime_task_runs.run_id) "
            "OR (SELECT pause_requested FROM runtime_tasks WHERE active_run_id=runtime_task_runs.run_id)=1 THEN ? ELSE NULL END "
            "WHERE run_id IN (SELECT t.active_run_id FROM runtime_tasks t "
            "JOIN runtime_task_claim_batch_members m ON m.task_id=t.task_id "
            "JOIN runtime_task_claim_batches b ON b.batch_id=m.batch_id WHERE t.status='running' AND b.session_id<>? AND NOT EXISTS("
            "SELECT 1 FROM queue_sessions s WHERE s.session_id=b.session_id AND s.active=1 AND s.heartbeat_at_ms>=?));",
            std::array<std::string, 4>{now, now, std::string{recovering_session_id}, cutoff_text});
        if (!batch_runs)
            return std::unexpected(batch_runs.error());
        const auto stopped_unstarted_runs = connection_->execute_cached(
            "UPDATE runtime_task_runs SET attempt_count=MAX(0,attempt_count-1),updated_at_ms=? "
            "WHERE run_id IN (SELECT t.current_run_id FROM runtime_tasks t "
            "JOIN runtime_task_claim_batch_members m ON m.task_id=t.task_id "
            "JOIN runtime_task_claim_batches b ON b.batch_id=m.batch_id WHERE t.status='cancelled' "
            "AND t.active_run_id=0 AND m.started_at_ms IS NULL AND t.current_run_id>0 AND b.session_id<>? AND NOT EXISTS("
            "SELECT 1 FROM queue_sessions s WHERE s.session_id=b.session_id AND s.active=1 AND s.heartbeat_at_ms>=?));",
            std::array<std::string, 3>{now, std::string{recovering_session_id}, cutoff_text});
        if (!stopped_unstarted_runs)
            return std::unexpected(stopped_unstarted_runs.error());
        const auto batch_tasks = connection_->execute_cached(
            "UPDATE runtime_tasks AS t SET status='pending',paused=CASE WHEN pause_requested=1 "
            "AND current_run_id=active_run_id THEN 1 ELSE paused END,"
            "attempt_count=CASE WHEN (SELECT m.started_at_ms FROM runtime_task_claim_batch_members m "
            "WHERE m.task_id=t.task_id) IS NULL THEN MAX(0,attempt_count-1) ELSE attempt_count END,"
            "pause_requested=0,active_run_id=0,lease_owner=NULL,lease_expires_at_ms=NULL,retry_at_ms=NULL,"
            "updated_at_ms=? WHERE status='running' AND task_id IN (SELECT m.task_id "
            "FROM runtime_task_claim_batch_members m JOIN runtime_task_claim_batches b ON b.batch_id=m.batch_id "
            "WHERE b.session_id<>? AND NOT EXISTS("
            "SELECT 1 FROM queue_sessions s WHERE s.session_id=b.session_id AND s.active=1 AND s.heartbeat_at_ms>=?));",
            std::array<std::string, 3>{now, std::string{recovering_session_id}, cutoff_text});
        if (!batch_tasks)
            return std::unexpected(batch_tasks.error());
        const auto clear_terminal_members = connection_->execute_cached(
            "UPDATE runtime_tasks SET attempt_count=CASE WHEN status='cancelled' AND "
            "(SELECT started_at_ms FROM runtime_task_claim_batch_members WHERE task_id=runtime_tasks.task_id) IS NULL "
            "THEN MAX(0,attempt_count-1) ELSE attempt_count END WHERE task_id IN "
            "(SELECT m.task_id FROM runtime_task_claim_batch_members m JOIN runtime_task_claim_batches b "
            "ON b.batch_id=m.batch_id WHERE b.session_id<>? AND NOT EXISTS("
            "SELECT 1 FROM queue_sessions s WHERE s.session_id=b.session_id AND s.active=1 AND s.heartbeat_at_ms>=?));",
            std::array<std::string, 2>{std::string{recovering_session_id}, cutoff_text});
        if (!clear_terminal_members)
            return std::unexpected(clear_terminal_members.error());
        const auto delete_members = connection_->execute_cached(
            "DELETE FROM runtime_task_claim_batch_members WHERE batch_id IN "
            "(SELECT b.batch_id FROM runtime_task_claim_batches b WHERE b.session_id<>? AND NOT EXISTS("
            "SELECT 1 FROM queue_sessions s WHERE s.session_id=b.session_id AND s.active=1 AND s.heartbeat_at_ms>=?));",
            std::array<std::string, 2>{std::string{recovering_session_id}, cutoff_text});
        if (!delete_members)
            return std::unexpected(delete_members.error());
        const auto delete_batches = connection_->execute_cached(
            "DELETE FROM runtime_task_claim_batches WHERE session_id<>? AND NOT EXISTS("
            "SELECT 1 FROM queue_sessions s WHERE s.session_id=runtime_task_claim_batches.session_id "
            "AND s.active=1 AND s.heartbeat_at_ms>=?);",
            std::array<std::string, 2>{std::string{recovering_session_id}, cutoff_text});
        if (!delete_batches)
            return std::unexpected(delete_batches.error());
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        return static_cast<std::uint64_t>(*requeued) + static_cast<std::uint64_t>(*batch_tasks);
    }

    /// Returns aggregate counts for queue visualization without loading task payloads.
    /// @param queue_name Queue whose task states should be summarized.
    /// @return Count snapshot, or a storage diagnostic.
    [[nodiscard]] core::Result<QueueCounts> counts(std::string_view queue_name) const {
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT pending_count,running_count,retry_wait_count,completed_count,failed_count,cancelled_count,"
            "superseded_count,paused_count,source_refresh_retry_wait_count,q.revision,"
            "(SELECT count(*) FROM runtime_task_claim_batches b WHERE b.queue_name=q.queue_name)+"
            "(SELECT count(*) FROM runtime_tasks t WHERE t.queue_name=q.queue_name AND t.status='running' "
            "AND NOT EXISTS(SELECT 1 FROM runtime_task_claim_batch_members m WHERE m.task_id=t.task_id)) "
            "FROM runtime_task_queue_counts c "
            "JOIN runtime_queues q ON q.queue_name=c.queue_name WHERE c.queue_name=?;",
            std::array<std::string, 1>{std::string(queue_name)});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() != 1U || rows->front().size() != 11U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Runtime task queue counts are unavailable"));
        QueueCounts counts;
        const std::array<std::string_view, 8> count_names{
            "pending task count", "running task count", "retry task count", "completed task count",
            "failed task count", "cancelled task count", "superseded task count", "paused task count"};
        const std::array<std::uint64_t*, 8> count_fields{
            &counts.pending, &counts.running, &counts.retry_wait, &counts.completed,
            &counts.failed, &counts.cancelled, &counts.superseded, &counts.paused};
        for (std::size_t index = 0U; index < count_fields.size(); ++index) {
            const auto value = task_queue_detail::parse_u64(rows->front()[index], count_names[index]);
            if (!value)
                return std::unexpected(value.error());
            *count_fields[index] = *value;
        }
        const auto source_refresh_retry_wait =
            task_queue_detail::parse_u64(rows->front()[8], "source-refresh retry task count");
        const auto parsed_revision = task_queue_detail::parse_u64(rows->front()[9], "queue revision");
        const auto active_workers = task_queue_detail::parse_u64(rows->front()[10], "active worker slots");
        if (!source_refresh_retry_wait)
            return std::unexpected(source_refresh_retry_wait.error());
        if (!parsed_revision || !active_workers)
            return std::unexpected(!parsed_revision ? parsed_revision.error() : active_workers.error());
        counts.source_refresh_retry_wait = *source_refresh_retry_wait;
        if (counts.source_refresh_retry_wait > counts.retry_wait)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Source-refresh retry count exceeds the queue retry count"));
        counts.revision = *parsed_revision;
        counts.active_workers = *active_workers;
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
    /// @param task_kind Optional exact handler kind applied before paging.
    /// @param function_identity Optional literal function-identity prefix applied before paging.
    /// @param search_text Optional literal metadata substring matched through the durable trigram index.
    /// @return Ordered task page or a validation/storage diagnostic.
    [[nodiscard]] core::Result<std::vector<TaskPageRecord>> list(std::string_view queue_name,
                                                                 std::int64_t after_task_id, std::uint32_t limit,
                                                                 std::optional<std::string_view> status = std::nullopt,
                                                                 std::optional<std::string_view> function_identity =
                                                                     std::nullopt,
                                                                 std::optional<std::string_view> search_text =
                                                                     std::nullopt,
                                                                 std::optional<std::string_view> task_kind =
                                                                     std::nullopt) const {
        if (queue_name.empty() || after_task_id < 0 || limit == 0U || limit > 500U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Task page requires a queue, nonnegative cursor, and limit 1..500"));
        if (status && !std::ranges::contains(std::array<std::string_view, 8>{
                                                 "pending", "running", "retry_wait", "completed", "failed",
                                                 "cancelled", "superseded", "paused"},
                                             *status))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Task page status filter is unsupported"));
        if (function_identity && function_identity->empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Task page function filter cannot be empty"));
        if (task_kind && (task_kind->empty() || task_kind->size() > 128U))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Task page kind filter must contain 1..128 bytes"));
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
        std::string sql;
        std::vector<std::string> search_parameters;
        sql += "SELECT t.task_id,t.queue_name,t.task_kind,t.deduplication_key,t.function_identity,"
               "t.input_fingerprint,t.requested_revision,"
               "CASE WHEN t.paused=1 AND t.status='pending' THEN 'paused' ELSE t.status END,t.attempt_count,"
               "COALESCE(active_batch.lease_expires_at_ms,t.lease_expires_at_ms,0),t.created_at_ms,t.updated_at_ms,"
               "COALESCE(t.started_at_ms,0),COALESCE(t.completed_at_ms,0),t.result_key,t.last_error,"
               "t.operation_id,COALESCE(t.active_run_id,0),COALESCE(t.current_run_id,0),"
               "t.parameters_hash,t.parameters_json,COALESCE(t.parent_task_id,0),t.persistent,t.paused,"
               "t.pause_requested,t.progress_completed,t.progress_total,t.task_name,COALESCE(latest_run.status,''),"
               "COALESCE(latest_run.started_at_ms,0),COALESCE(latest_run.completed_at_ms,0) FROM runtime_tasks t";
        // current_run_id identifies the newest logical run, and run_id is the table primary key, so this adds one
        // indexed lookup per bounded task-page row without scanning or sorting retained run history.
        sql += " LEFT JOIN runtime_task_claim_batch_members active_member ON active_member.task_id=t.task_id";
        sql += " LEFT JOIN runtime_task_claim_batches active_batch ON active_batch.batch_id=active_member.batch_id";
        sql += " LEFT JOIN runtime_task_runs latest_run ON latest_run.run_id=t.current_run_id";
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
            search_parameters.push_back(std::move(candidate_pattern));
            search_parameters.push_back(std::move(exact_pattern));
        }
        sql += " WHERE t.queue_name=?";
        sql += " AND (?='' OR t.task_id<?) AND (?='' OR "
               "(CASE WHEN t.paused=1 AND t.status='pending' THEN 'paused' ELSE t.status END)=?) "
               "AND (?='' OR t.function_identity LIKE ? ESCAPE '\\')";
        if (task_kind) {
            sql += " AND t.task_kind=?";
            ordered_parameters.emplace_back(*task_kind);
        }
        if (search_text && !search_text->empty()) {
            sql += " AND search.search_text LIKE ? AND search.search_text LIKE ? ESCAPE '\\'";
            ordered_parameters.insert(ordered_parameters.end(), search_parameters.begin(), search_parameters.end());
        }
        sql += " ORDER BY t.task_id DESC LIMIT ?;";
        ordered_parameters.push_back(std::to_string(limit));
        const auto rows = connection_->query_text_rows(sql, ordered_parameters);
        if (!rows)
            return std::unexpected(rows.error());
        std::vector<TaskPageRecord> records;
        records.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 31U)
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
            const auto active_run = task_queue_detail::parse_i64(row[17], "active run identity");
            const auto current_run = task_queue_detail::parse_i64(row[18], "current run identity");
            const auto parent_task = task_queue_detail::parse_i64(row[21], "parent task identity");
            const auto progress_completed = task_queue_detail::parse_u64(row[25], "completed task progress");
            const auto progress_total = task_queue_detail::parse_u64(row[26], "total task progress");
            const auto last_run_started_at = task_queue_detail::parse_i64(row[29], "latest task run start time");
            const auto last_run_completed_at =
                task_queue_detail::parse_i64(row[30], "latest task run completion time");
            if (!task_id || !revision || !attempts || !lease_expiry || !created_at || !updated_at || !started_at ||
                !completed_at || !active_run || !current_run || !parent_task || !progress_completed ||
                !progress_total || !last_run_started_at || !last_run_completed_at)
                return std::unexpected(!task_id ? task_id.error() : !revision ? revision.error()
                                                : !attempts ? attempts.error()
                                                : !lease_expiry ? lease_expiry.error()
                                                : !created_at ? created_at.error()
                                                : !updated_at ? updated_at.error()
                                                : !started_at ? started_at.error()
                                                : !completed_at ? completed_at.error()
                                                : !active_run ? active_run.error()
                                                : !current_run ? current_run.error()
                                                : !parent_task ? parent_task.error()
                                                : !progress_completed ? progress_completed.error()
                                                : !progress_total ? progress_total.error()
                                                : !last_run_started_at ? last_run_started_at.error()
                                                                       : last_run_completed_at.error());
            if (*attempts > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Runtime task attempt count exceeds its supported range"));
            if ((row[22] != "0" && row[22] != "1") || (row[23] != "0" && row[23] != "1") ||
                (row[24] != "0" && row[24] != "1"))
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Task page lifecycle flags are malformed"));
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
                                             row[16],
                                             *active_run,
                                             *current_run,
                                             row[19],
                                             row[20],
                                             *parent_task == 0 ? std::nullopt : std::optional<std::int64_t>{*parent_task},
                                             row[22] == "1",
                                             row[23] == "1",
                                             row[24] == "1",
                                             *progress_completed,
                                             *progress_total,
                                             row[27],
                                             row[28],
                                             *last_run_started_at,
                                             *last_run_completed_at});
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

    /// Resolves one stable task by queue, handler kind, and canonical explicit params.
    [[nodiscard]] core::Result<std::optional<TaskRecord>>
    find_task(std::string_view queue_name, std::string_view task_kind, std::string_view parameters_json,
              std::string_view fallback_key) const {
        if (queue_name.empty() || task_kind.empty() || (parameters_json.empty() && fallback_key.empty()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Stable task lookup requires a queue, kind, and params"));
        const auto hash = task_queue_detail::parameters_hash(queue_name, task_kind, parameters_json, fallback_key);
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT task_id FROM runtime_tasks WHERE queue_name=? AND task_kind=? AND parameters_hash=? "
            "ORDER BY task_id DESC LIMIT 1;",
            std::array<std::string, 3>{std::string(queue_name), std::string(task_kind), hash});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<TaskRecord>{};
        if (rows->size() != 1U || rows->front().size() != 1U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Stable task lookup returned an invalid row"));
        const auto task_id = task_queue_detail::parse_i64(rows->front().front(), "stable task identity");
        if (!task_id)
            return std::unexpected(task_id.error());
        auto task = read_task_locked(*task_id);
        if (!task)
            return std::unexpected(task.error());
        return std::optional<TaskRecord>{std::move(*task)};
    }

    /// Returns status counts for a task's indexed child set.
    [[nodiscard]] core::Result<TaskChildCounts> child_counts(std::int64_t parent_task_id) const {
        if (parent_task_id <= 0)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Child task summary requires a positive parent identity"));
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT status,COUNT(*) FROM runtime_tasks WHERE parent_task_id=? GROUP BY status;",
            std::array<std::string, 1>{std::to_string(parent_task_id)});
        if (!rows)
            return std::unexpected(rows.error());
        TaskChildCounts counts;
        for (const auto& row : *rows) {
            if (row.size() != 2U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Child task status query returned an invalid row"));
            const auto count = task_queue_detail::parse_u64(row[1], "child task count");
            if (!count)
                return std::unexpected(count.error());
            if (row[0] == "pending") counts.pending = *count;
            else if (row[0] == "running") counts.running = *count;
            else if (row[0] == "retry_wait") counts.retry_wait = *count;
            else if (row[0] == "paused") counts.paused = *count;
            else if (row[0] == "completed") counts.completed = *count;
            else if (row[0] == "failed") counts.failed = *count;
            else if (row[0] == "cancelled") counts.cancelled = *count;
            else if (row[0] == "superseded") counts.superseded = *count;
        }
        return counts;
    }

    /// Finds the oldest currently running function-task run for a coordinator's stable artifact-source watermark.
    /// The query is bounded by the active decompilation worker set through the queue/status index.
    /// @param excluded_task_id Optional task row omitted from the active-function set; zero excludes none.
    /// @return Smallest active function-task run ID, or zero when no function task is currently running.
    [[nodiscard]] core::Result<std::int64_t>
    minimum_running_function_run_id(std::int64_t excluded_task_id = 0) const {
        if (excluded_task_id < 0)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Running-function watermark exclusion cannot be negative"));
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT COALESCE(MIN(active_run_id),0) FROM runtime_tasks "
            "WHERE queue_name=? AND task_kind='decompile_function' AND status='running' AND task_id<>?;",
            std::array<std::string, 2>{"decompilation", std::to_string(excluded_task_id)});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() != 1U || rows->front().size() != 1U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Running-function watermark query returned an invalid row"));
        const auto run_id = task_queue_detail::parse_u64(rows->front().front(), "minimum running function run ID");
        if (!run_id)
            return std::unexpected(run_id.error());
        if (*run_id > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Running-function watermark exceeds the supported run-ID range"));
        return static_cast<std::int64_t>(*run_id);
    }

    /// Counts only children from one identity-keyset page, keeping coordinator synchronization bounded.
    [[nodiscard]] core::Result<TaskChildCounts> child_counts(std::int64_t parent_task_id,
                                                              std::string_view after_function_identity,
                                                              std::string_view through_function_identity) const {
        if (parent_task_id <= 0 || through_function_identity.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Child page summary requires a parent and end identity"));
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT status,COUNT(*) FROM runtime_tasks WHERE parent_task_id=? AND function_identity>? "
            "AND function_identity<=? GROUP BY status;",
            std::array<std::string, 3>{std::to_string(parent_task_id), std::string(after_function_identity),
                                       std::string(through_function_identity)});
        if (!rows)
            return std::unexpected(rows.error());
        TaskChildCounts counts;
        for (const auto& row : *rows) {
            if (row.size() != 2U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Child page status query returned an invalid row"));
            const auto count = task_queue_detail::parse_u64(row[1], "child page count");
            if (!count)
                return std::unexpected(count.error());
            if (row[0] == "pending") counts.pending = *count;
            else if (row[0] == "running") counts.running = *count;
            else if (row[0] == "retry_wait") counts.retry_wait = *count;
            else if (row[0] == "paused") counts.paused = *count;
            else if (row[0] == "completed") counts.completed = *count;
            else if (row[0] == "failed") counts.failed = *count;
            else if (row[0] == "cancelled") counts.cancelled = *count;
            else if (row[0] == "superseded") counts.superseded = *count;
        }
        return counts;
    }

    /// Summarizes the newest stable task row for each identity in a bounded function page.
    /// @param queue_name Queue lane containing the shared function tasks.
    /// @param function_identities Explicit page membership; this query never scans unrelated function rows.
    /// @return Lifecycle counts for the latest task per requested function, accumulated in bounded SQL batches.
    [[nodiscard]] core::Result<TaskChildCounts>
    function_page_counts(std::string_view queue_name, std::span<const std::string> function_identities) const {
        constexpr std::size_t maximum_query_identities{400U};
        constexpr std::size_t maximum_function_identity_bytes{4096U};
        if (queue_name.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Function page summary requires a queue name"));
        for (const auto& identity : function_identities)
            if (identity.empty() || identity.size() > maximum_function_identity_bytes)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Function page summary contains an invalid identity"));
        TaskChildCounts total;
        if (function_identities.empty())
            return total;

        telemetry::Span span{"task_queue.sqlite.function_page_counts", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "task_queue"};
        span.attribute("recode.task_queue.identity_count", static_cast<std::int64_t>(function_identities.size()));
        span.attribute("recode.task_queue.query_identity_limit", static_cast<std::int64_t>(maximum_query_identities));
        const auto mutex_wait_started = std::chrono::steady_clock::now();
        std::scoped_lock lock{mutex_};
        span.attribute("recode.task_queue.mutex_wait_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - mutex_wait_started)
                           .count());
        std::int64_t query_count{};
        std::int64_t query_elapsed_us{};
        for (std::size_t offset{}; offset < function_identities.size(); offset += maximum_query_identities) {
            const auto count = std::min(maximum_query_identities, function_identities.size() - offset);
            std::string sql{"WITH requested(function_identity) AS (VALUES "};
            std::vector<std::string> values;
            values.reserve(count + 1U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql += "(?)";
                values.push_back(function_identities[offset + index]);
            }
            sql += "), latest AS (SELECT r.function_identity,MAX(t.task_id) AS task_id "
                   "FROM requested r CROSS JOIN runtime_tasks t INDEXED BY runtime_tasks_function_history "
                   "WHERE t.queue_name=? AND t.function_identity=r.function_identity "
                   "AND t.task_kind='decompile_function' GROUP BY r.function_identity) "
                   "SELECT t.status,COUNT(*) FROM latest l JOIN runtime_tasks t ON t.task_id=l.task_id "
                   "GROUP BY t.status;";
            values.emplace_back(queue_name);
            const auto query_started = std::chrono::steady_clock::now();
            const auto rows = connection_->query_text_rows(sql, values);
            query_elapsed_us += std::chrono::duration_cast<std::chrono::microseconds>(
                                    std::chrono::steady_clock::now() - query_started)
                                    .count();
            ++query_count;
            if (!rows)
                return std::unexpected(rows.error());
            for (const auto& row : *rows) {
                if (row.size() != 2U)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                             "Function page status query returned an invalid row"));
                const auto parsed_count = task_queue_detail::parse_u64(row[1], "function page task count");
                if (!parsed_count)
                    return std::unexpected(parsed_count.error());
                if (row[0] == "pending") total.pending += *parsed_count;
                else if (row[0] == "running") total.running += *parsed_count;
                else if (row[0] == "retry_wait") total.retry_wait += *parsed_count;
                else if (row[0] == "paused") total.paused += *parsed_count;
                else if (row[0] == "completed") total.completed += *parsed_count;
                else if (row[0] == "failed") total.failed += *parsed_count;
                else if (row[0] == "cancelled") total.cancelled += *parsed_count;
                else if (row[0] == "superseded") total.superseded += *parsed_count;
            }
        }
        span.attribute("recode.task_queue.query_count", query_count);
        span.attribute("recode.task_queue.query_elapsed_us", query_elapsed_us);
        span.result("summarized");
        return total;
    }

    /// Summarizes the latest run for one bounded page of stable non-function task resources.
    /// @param queue_name Queue lane shared by the requested rows.
    /// @param task_kind Exact handler kind, preventing similarly keyed work from mixing in the status counts.
    /// @param resource_identities Stable task resource keys stored in TaskRequest::function_identity.
    /// @return Current latest-run status totals for only the supplied keys, read in bounded SQL batches.
    [[nodiscard]] core::Result<TaskChildCounts>
    task_page_counts(std::string_view queue_name, std::string_view task_kind,
                     std::span<const std::string> resource_identities) const {
        // Keep the VALUES list below SQLite builds that still use the historical 999-variable limit.
        constexpr std::size_t maximum_query_identities{900U};
        constexpr std::size_t maximum_identity_bytes{4096U};
        if (queue_name.empty() || task_kind.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Task page summary requires a queue and handler kind"));
        for (const auto& identity : resource_identities)
            if (identity.empty() || identity.size() > maximum_identity_bytes)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Task page summary contains an invalid resource identity"));
        TaskChildCounts total;
        if (resource_identities.empty())
            return total;

        telemetry::Span span{"task_queue.sqlite.task_page_counts", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "task_queue"};
        span.attribute("recode.task_queue.identity_count", static_cast<std::int64_t>(resource_identities.size()));
        span.attribute("recode.task_queue.query_identity_limit", static_cast<std::int64_t>(maximum_query_identities));
        const auto mutex_wait_started = std::chrono::steady_clock::now();
        std::unique_lock lock{mutex_};
        span.attribute("recode.task_queue.mutex_wait_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - mutex_wait_started)
                           .count());
        std::int64_t query_count{};
        std::int64_t query_elapsed_us{};
        for (std::size_t offset{}; offset < resource_identities.size(); offset += maximum_query_identities) {
            const auto count = std::min(maximum_query_identities, resource_identities.size() - offset);
            std::string sql{"WITH requested(function_identity) AS (VALUES "};
            std::vector<std::string> values;
            values.reserve(count + 2U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql += "(?)";
                values.push_back(resource_identities[offset + index]);
            }
            sql += "), latest AS (SELECT r.function_identity,MAX(t.task_id) AS task_id "
                   "FROM requested r CROSS JOIN runtime_tasks t INDEXED BY runtime_tasks_function_history "
                   "WHERE t.queue_name=? AND t.function_identity=r.function_identity AND t.task_kind=? "
                   "GROUP BY r.function_identity) "
                   "SELECT t.status,COUNT(*) FROM latest l JOIN runtime_tasks t ON t.task_id=l.task_id "
                   "GROUP BY t.status;";
            values.emplace_back(queue_name);
            values.emplace_back(task_kind);
            const auto query_started = std::chrono::steady_clock::now();
            const auto rows = connection_->query_text_rows(sql, values);
            query_elapsed_us += std::chrono::duration_cast<std::chrono::microseconds>(
                                    std::chrono::steady_clock::now() - query_started)
                                    .count();
            ++query_count;
            if (!rows) {
                span.attribute("recode.task_queue.query_count", query_count);
                span.attribute("recode.task_queue.query_elapsed_us", query_elapsed_us);
                span.result("query_failed");
                return std::unexpected(rows.error());
            }
            for (const auto& row : *rows) {
                if (row.size() != 2U)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                             "Task page status query returned an invalid row"));
                const auto parsed_count = task_queue_detail::parse_u64(row[1], "task page count");
                if (!parsed_count)
                    return std::unexpected(parsed_count.error());
                if (row[0] == "pending") total.pending += *parsed_count;
                else if (row[0] == "running") total.running += *parsed_count;
                else if (row[0] == "retry_wait") total.retry_wait += *parsed_count;
                else if (row[0] == "paused") total.paused += *parsed_count;
                else if (row[0] == "completed") total.completed += *parsed_count;
                else if (row[0] == "failed") total.failed += *parsed_count;
                else if (row[0] == "cancelled") total.cancelled += *parsed_count;
                else if (row[0] == "superseded") total.superseded += *parsed_count;
            }
        }
        span.attribute("recode.task_queue.query_count", query_count);
        span.attribute("recode.task_queue.query_elapsed_us", query_elapsed_us);
        span.result("summarized");
        return total;
    }

    /// Applies pause, resume, stop, or restart to one permanent task row.
    /// @param task_id Stable logical identity returned by enqueue.
    /// @param action Requested lifecycle transition.
    /// @return Updated task metadata after the transition.
    [[nodiscard]] core::Result<TaskRecord> control_task(std::int64_t task_id, TaskControlAction action) {
        if (task_id <= 0)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Task lifecycle control requires a positive task identity"));
        std::scoped_lock lock{mutex_};
        auto transaction = task_queue_detail::Transaction::begin(connection_);
        if (!transaction)
            return std::unexpected(transaction.error());
        auto task = read_task_locked(task_id);
        if (!task)
            return std::unexpected(task.error());
        const auto now = std::to_string(task_queue_detail::now_milliseconds());
        if (action == TaskControlAction::pause) {
            if (task->status == "completed" || task->status == "failed" || task->status == "cancelled" ||
                task->status == "superseded")
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "A terminal task cannot be paused"));
            const bool running = task->status == "running";
            const auto updated = connection_->execute_cached(
                "UPDATE runtime_tasks SET paused=?,pause_requested=?,status=CASE WHEN status='retry_wait' "
                "THEN 'pending' ELSE status END,retry_at_ms=CASE WHEN status='retry_wait' THEN NULL ELSE retry_at_ms END,"
                "updated_at_ms=? WHERE task_id=?;",
                std::array<std::string, 4>{running ? "0" : "1", running ? "1" : "0", now,
                                           std::to_string(task_id)});
            if (!updated)
                return std::unexpected(updated.error());
            if (!running && task->current_run_id > 0) {
                if (const auto paused = update_run_locked(task->current_run_id, "paused", "paused"); !paused)
                    return std::unexpected(paused.error());
            }
        } else if (action == TaskControlAction::resume) {
            if (!task->paused && !task->pause_requested)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Task is not paused"));
            const auto updated = connection_->execute_cached(
                "UPDATE runtime_tasks SET paused=0,pause_requested=0,status=CASE WHEN status='retry_wait' "
                "THEN 'pending' ELSE status END,retry_at_ms=NULL,updated_at_ms=? WHERE task_id=?;",
                std::array<std::string, 2>{now, std::to_string(task_id)});
            if (!updated)
                return std::unexpected(updated.error());
            if (task->current_run_id > 0) {
                const auto resumed = connection_->execute_cached(
                    "UPDATE runtime_task_runs SET status='pending',completed_at_ms=NULL,updated_at_ms=? "
                    "WHERE run_id=? AND status='paused';",
                    std::array<std::string, 2>{now, std::to_string(task->current_run_id)});
                if (!resumed)
                    return std::unexpected(resumed.error());
            }
        } else if (action == TaskControlAction::stop) {
            if (task->status != "cancelled") {
                if (task->active_run_id > 0) {
                    if (const auto cancelled = update_run_locked(task->active_run_id, "cancelled", "cancelled");
                        !cancelled)
                        return std::unexpected(cancelled.error());
                }
                if (task->current_run_id > 0 && task->current_run_id != task->active_run_id) {
                    if (const auto cancelled = update_run_locked(task->current_run_id, "cancelled", "cancelled");
                        !cancelled)
                        return std::unexpected(cancelled.error());
                }
                const auto stopped = connection_->execute_cached(
                    "UPDATE runtime_tasks SET status='cancelled',paused=0,pause_requested=0,active_run_id=0,"
                    "lease_owner=NULL,lease_expires_at_ms=NULL,retry_at_ms=NULL,completed_at_ms=?,updated_at_ms=?,"
                    "result_key='cancelled' WHERE task_id=?;",
                    std::array<std::string, 3>{now, now, std::to_string(task_id)});
                if (!stopped)
                    return std::unexpected(stopped.error());
            }
            // A stopped coordinator must also fence its unclaimed children; claimed child handlers lose their leases.
            const auto child_runs = connection_->execute_cached(
                "UPDATE runtime_task_runs SET status='cancelled',result_key='parent_stopped',completed_at_ms=?,"
                "updated_at_ms=? WHERE task_id IN (SELECT task_id FROM runtime_tasks WHERE parent_task_id=? "
                "AND task_kind<>'decompile_function') "
                "AND status IN ('pending','running','retry_wait','paused');",
                std::array<std::string, 3>{now, now, std::to_string(task_id)});
            if (!child_runs)
                return std::unexpected(child_runs.error());
            const auto children = connection_->execute_cached(
                "UPDATE runtime_tasks SET status='cancelled',paused=0,pause_requested=0,active_run_id=0,"
                "lease_owner=NULL,lease_expires_at_ms=NULL,retry_at_ms=NULL,completed_at_ms=?,updated_at_ms=?,"
                "result_key='parent_stopped' WHERE parent_task_id=? AND task_kind<>'decompile_function' "
                "AND status IN ('pending','running','retry_wait');",
                std::array<std::string, 3>{now, now, std::to_string(task_id)});
            if (!children)
                return std::unexpected(children.error());
        } else {
            const auto initial = connection_->query_text_rows(
                "SELECT restart_payload_json,initial_payload_json FROM runtime_tasks WHERE task_id=?;",
                std::array<std::string, 1>{std::to_string(task_id)});
            if (!initial || initial->size() != 1U || initial->front().size() != 2U)
                return std::unexpected(initial ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                                    "Task restart payload is unavailable")
                                               : initial.error());
            TaskRequest request{
                .queue_name = task->queue_name,
                .task_kind = task->task_kind,
                .deduplication_key = task->deduplication_key,
                .function_identity = task->function_identity,
                .payload_json = !initial->front()[0].empty()
                                    ? initial->front()[0]
                                    : task->persistent && !initial->front()[1].empty()
                                          ? initial->front()[1]
                                          : task->payload_json,
                .input_fingerprint = task->input_fingerprint,
                .requested_revision = task->requested_revision,
                .priority = 0,
                .gate_batch_id = task->gate_batch_id,
                .parameters_json = task->parameters_json,
                .parent_task_id = task->parent_task_id,
                .persistent = task->persistent,
                .restart_payload_json = initial->front()[0],
                .estimated_work_units = task->estimated_work_units};
            if (task->active_run_id > 0) {
                if (const auto superseded = update_run_locked(task->active_run_id, "superseded", "restarted");
                    !superseded)
                    return std::unexpected(superseded.error());
            }
            const auto run = create_run_locked(task_id, request, task->parameters_hash);
            if (!run)
                return std::unexpected(run.error());
            const bool has_active_worker = task->status == "running" && task->active_run_id > 0;
            // Restarting a shared function is a global user action, so remove any legacy coordinator ownership as
            // the row begins its next run without requiring a project-wide migration during open.
            const auto restarted = connection_->execute_cached(
                "UPDATE runtime_tasks SET payload_json=?,status=?,paused=0,pause_requested=0,current_run_id=?,"
                "active_run_id=CASE WHEN ?='1' THEN active_run_id ELSE 0 END,attempt_count=0,"
                "retry_at_ms=NULL,completed_at_ms=NULL,result_key='',last_error='',progress_completed=0,"
                "progress_total=0,updated_at_ms=?,"
                "operation_id=?,traceparent=?,parent_task_id=CASE WHEN task_kind='decompile_function' THEN NULL "
                "WHEN runtime_tasks.parent_task_id IS NOT NULL AND "
                "EXISTS(SELECT 1 FROM runtime_tasks parent WHERE parent.task_id=runtime_tasks.parent_task_id AND "
                "parent.status IN ('cancelled','failed','superseded')) THEN NULL ELSE runtime_tasks.parent_task_id END "
                "WHERE task_id=?;",
                std::array<std::string, 8>{request.payload_json, has_active_worker ? "running" : "pending",
                                           std::to_string(run->run_id), has_active_worker ? "1" : "0", now,
                                           run->operation_id, run->traceparent, std::to_string(task_id)});
            if (!restarted)
                return std::unexpected(restarted.error());
        }
        auto result = read_task_locked(task_id);
        if (!result)
            return std::unexpected(result.error());
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        return result;
    }

    /// Persists one bounded step of a long-lived task without completing its logical identity.
    /// @param task_id Stable coordinator task.
    /// @param run_id Current run identity claimed by the worker.
    /// @param lease_owner Current worker lease.
    /// @param next_payload_json Continuation cursor/state after this bounded step.
    /// @param progress_completed Completed work estimate.
    /// @param progress_total Total work estimate, or zero when not yet known.
    /// @return Success after yielding or pausing the task.
    [[nodiscard]] core::Result<void> yield_task(std::int64_t task_id, std::int64_t run_id,
                                                std::string_view lease_owner,
                                                std::string_view next_payload_json,
                                                std::uint64_t progress_completed,
                                                std::uint64_t progress_total,
                                                std::chrono::milliseconds retry_delay = std::chrono::milliseconds{0}) {
        if (task_id <= 0 || run_id <= 0 || lease_owner.empty() || progress_completed > progress_total &&
                progress_total != 0U || retry_delay < std::chrono::milliseconds::zero() ||
            retry_delay > std::chrono::hours{1})
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Persistent task yield has invalid identity or progress"));
        std::scoped_lock lock{mutex_};
        auto transaction = task_queue_detail::Transaction::begin(connection_);
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto task = connection_->query_text_rows(
            "SELECT current_run_id,active_run_id,pause_requested FROM runtime_tasks WHERE task_id=? "
            "AND status='running' AND lease_owner=?;",
            std::array<std::string, 2>{std::to_string(task_id), std::string(lease_owner)});
        if (!task || task->size() != 1U || task->front().size() != 3U)
            return std::unexpected(task ? core::Error::make(core::DiagnosticCode::conflict,
                                                            "Persistent task no longer owns its running lease")
                                        : task.error());
        const auto current_run = task_queue_detail::parse_i64(task->front()[0], "current task run identity");
        const auto active_run = task_queue_detail::parse_i64(task->front()[1], "active task run identity");
        if (!current_run || !active_run)
            return std::unexpected(!current_run ? current_run.error() : active_run.error());
        const auto now = std::to_string(task_queue_detail::now_milliseconds());
        if (*active_run != run_id || *current_run != run_id) {
            if (const auto superseded = update_run_locked(run_id, "superseded", "superseded"); !superseded)
                return std::unexpected(superseded.error());
            const auto released = connection_->execute_cached(
                "UPDATE runtime_tasks SET status='pending',active_run_id=0,lease_owner=NULL,lease_expires_at_ms=NULL,"
                "updated_at_ms=? WHERE task_id=? AND active_run_id=? AND lease_owner=?;",
                std::array<std::string, 4>{now, std::to_string(task_id), std::to_string(run_id),
                                           std::string(lease_owner)});
            if (!released)
                return std::unexpected(released.error());
        } else {
            const bool pause = task->front()[2] == "1";
            const auto retry_at = retry_delay.count() == 0
                                      ? std::string{}
                                      : std::to_string(task_queue_detail::now_milliseconds() + retry_delay.count());
            const std::string next_status = pause || retry_delay.count() == 0 ? "pending" : "retry_wait";
            const auto yielded = connection_->execute_cached(
                "UPDATE runtime_tasks SET payload_json=?,progress_completed=?,progress_total=?,status=?,"
                "retry_at_ms=NULLIF(?,''),paused=?,pause_requested=0,active_run_id=0,lease_owner=NULL,"
                "lease_expires_at_ms=NULL,updated_at_ms=? WHERE task_id=? AND status='running' "
                "AND current_run_id=? AND active_run_id=? AND lease_owner=?;",
                std::array<std::string, 11>{std::string(next_payload_json), std::to_string(progress_completed),
                                            std::to_string(progress_total), next_status, retry_at, pause ? "1" : "0",
                                            now, std::to_string(task_id), std::to_string(run_id),
                                            std::to_string(run_id), std::string(lease_owner)});
            if (!yielded)
                return std::unexpected(yielded.error());
            if (*yielded != 1)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Persistent task yield lost its active lease"));
            if (pause) {
                if (const auto paused = update_run_locked(run_id, "paused", "paused"); !paused)
                    return std::unexpected(paused.error());
            } else if (retry_delay.count() != 0) {
                if (const auto waiting = update_run_locked(run_id, "retry_wait", "yielded"); !waiting)
                    return std::unexpected(waiting.error());
            }
        }
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        return {};
    }

    /// Publishes a coordinator's next bounded plan while retaining its active lease so new child tasks can validate
    /// their parent plan before the coordinator yields. This closes the enqueue/parent-payload race for durable work.
    [[nodiscard]] core::Result<void> update_running_task_payload(std::int64_t task_id, std::int64_t run_id,
                                                                  std::string_view lease_owner,
                                                                  std::string_view payload_json) {
        if (task_id <= 0 || run_id <= 0 || lease_owner.empty() || payload_json.empty() ||
            payload_json.size() > 1024U * 1024U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Running task payload update has invalid identity or size"));
        std::scoped_lock lock{mutex_};
        auto transaction = task_queue_detail::Transaction::begin(connection_);
        if (!transaction)
            return std::unexpected(transaction.error());
        const auto current = connection_->query_text_rows(
            "SELECT current_run_id,active_run_id FROM runtime_tasks WHERE task_id=? AND status='running' "
            "AND lease_owner=?;",
            std::array<std::string, 2>{std::to_string(task_id), std::string{lease_owner}});
        if (!current || current->size() != 1U || current->front().size() != 2U)
            return std::unexpected(current ? core::Error::make(core::DiagnosticCode::conflict,
                                                               "Running task no longer owns its payload lease")
                                           : current.error());
        const auto current_run = task_queue_detail::parse_i64(current->front()[0], "current task run identity");
        const auto active_run = task_queue_detail::parse_i64(current->front()[1], "active task run identity");
        if (!current_run || !active_run)
            return std::unexpected(!current_run ? current_run.error() : active_run.error());
        if (*current_run != run_id || *active_run != run_id)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "A newer task run superseded this payload update"));
        const auto updated = connection_->execute_cached(
            "UPDATE runtime_tasks SET payload_json=?,updated_at_ms=? WHERE task_id=? AND status='running' "
            "AND current_run_id=? AND active_run_id=? AND lease_owner=?;",
            std::array<std::string, 6>{std::string{payload_json},
                                      std::to_string(task_queue_detail::now_milliseconds()),
                                      std::to_string(task_id), std::to_string(run_id), std::to_string(run_id),
                                      std::string{lease_owner}});
        if (!updated)
            return std::unexpected(updated.error());
        if (*updated != 1)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Running task lost its lease before payload persistence"));
        if (const auto committed = transaction->commit(); !committed)
            return std::unexpected(committed.error());
        return {};
    }

    /// Returns the most recent bounded run history for one task.
    /// @param task_id Stable logical task identity.
    /// @param limit Maximum retained run rows, bounded to fifty.
    [[nodiscard]] core::Result<std::vector<TaskRunRecord>> runs(std::int64_t task_id,
                                                                std::uint32_t limit = 20U) const {
        if (task_id <= 0 || limit == 0U || limit > 50U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Task run history requires a task and limit 1..50"));
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT run_id,task_id,status,attempt_count,input_fingerprint,requested_revision,created_at_ms,"
            "COALESCE(started_at_ms,0),COALESCE(completed_at_ms,0),result_key,last_error,operation_id "
            "FROM runtime_task_runs WHERE task_id=? ORDER BY run_id DESC LIMIT ?;",
            std::array<std::string, 2>{std::to_string(task_id), std::to_string(limit)});
        if (!rows)
            return std::unexpected(rows.error());
        std::vector<TaskRunRecord> result;
        result.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 12U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Task run history row has an invalid shape"));
            const auto run_id = task_queue_detail::parse_i64(row[0], "task run identity");
            const auto row_task_id = task_queue_detail::parse_i64(row[1], "run task identity");
            const auto attempts = task_queue_detail::parse_u64(row[3], "run attempt count");
            const auto revision = task_queue_detail::parse_u64(row[5], "run input revision");
            const auto created = task_queue_detail::parse_i64(row[6], "run creation time");
            const auto started = task_queue_detail::parse_i64(row[7], "run start time");
            const auto completed = task_queue_detail::parse_i64(row[8], "run completion time");
            if (!run_id || !row_task_id || !attempts || !revision || !created || !started || !completed ||
                *attempts > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Task run history contains malformed numeric values"));
            result.push_back(TaskRunRecord{*run_id, *row_task_id, row[2], static_cast<std::uint32_t>(*attempts),
                                           row[4], *revision, *created, *started, *completed, row[9], row[10], row[11]});
        }
        return result;
    }

private:
    /// Counts claimed worker slots while allowing a batch to contain several running task rows.
    [[nodiscard]] core::Result<std::uint64_t> active_worker_slots_locked(std::string_view queue_name) const {
        return connection_->scalar_u64(
            "SELECT (SELECT count(*) FROM runtime_task_claim_batches WHERE queue_name=?)+"
            "(SELECT count(*) FROM runtime_tasks WHERE queue_name=? AND status='running' "
            "AND NOT EXISTS(SELECT 1 FROM runtime_task_claim_batch_members m "
            "WHERE m.task_id=runtime_tasks.task_id));",
            std::array<std::string, 2>{std::string(queue_name), std::string(queue_name)});
    }

    /// Inserts one execution-history row for a stable task and trims old terminal runs to a fixed per-task window.
    /// @param task_id Stable logical task identity receiving this new run.
    /// @param request Explicit request snapshot; its project inputs are recorded independently from task parameters.
    /// @param identity_hash Stable task-kind plus explicit-parameters hash.
    /// @param status Initial execution status, normally pending or paused.
    /// @return Monotonic run identity, or a SQLite diagnostic.
    [[nodiscard]] core::Result<task_queue_detail::CreatedRun>
    create_run_locked(std::int64_t task_id, const TaskRequest& request, std::string_view identity_hash,
                      std::string_view status = "pending") {
        if (status != "pending" && status != "paused" && status != "running")
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A new task run must start pending or paused"));
        const auto operation_id = telemetry::make_operation_id();
        const auto traceparent = telemetry::capture_context(operation_id).traceparent();
        const auto now = std::to_string(task_queue_detail::now_milliseconds());
        const auto effective_input = task_queue_detail::execution_input_fingerprint(
            request.input_fingerprint, request.payload_json);
        const std::array<std::string, 11> values{
            std::to_string(task_id), request.function_identity, std::string(identity_hash), effective_input,
            std::to_string(request.requested_revision), std::string(status), std::to_string(request.estimated_work_units),
            now, now, operation_id.value(), traceparent};
        const auto inserted = connection_->execute_cached(
            "INSERT INTO runtime_task_runs(task_id,function_identity,parameters_hash,input_fingerprint,"
            "requested_revision,status,estimated_work_units,created_at_ms,updated_at_ms,operation_id,traceparent) "
            "VALUES(?,?,?,?,?,?,?,?,?,?,?);",
            values);
        if (!inserted)
            return std::unexpected(inserted.error());
        const auto run_id = connection_->scalar_u64("SELECT last_insert_rowid();");
        if (!run_id || *run_id == 0U || *run_id > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
            return std::unexpected(run_id ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                               "Task run identity exceeds the supported range")
                                          : run_id.error());
        // Keep detailed history bounded even if a user restarts the same permanent task indefinitely.
        const auto trimmed = connection_->execute_cached(
            "DELETE FROM runtime_task_runs WHERE task_id=? AND run_id NOT IN ("
            "SELECT run_id FROM runtime_task_runs WHERE task_id=? ORDER BY run_id DESC LIMIT 20) "
            "AND run_id NOT IN (SELECT current_run_id FROM runtime_tasks WHERE task_id=? AND current_run_id>0) "
            "AND run_id NOT IN (SELECT active_run_id FROM runtime_tasks WHERE task_id=? AND active_run_id>0) "
            "AND status IN ('completed','failed','cancelled','superseded','paused');",
            std::array<std::string, 4>{std::to_string(task_id), std::to_string(task_id), std::to_string(task_id),
                                       std::to_string(task_id)});
        if (!trimmed)
            return std::unexpected(trimmed.error());
        return task_queue_detail::CreatedRun{static_cast<std::int64_t>(*run_id), operation_id.value(), traceparent};
    }

    /// Updates both the run history and the stable task row after a run-level state transition.
    /// @param run_id Execution run whose bounded metadata is updated.
    /// @param status Next durable run state.
    /// @param result_key Compact output disposition.
    /// @param error Bounded diagnostic, or an empty view.
    /// @return Success or a SQLite diagnostic.
    [[nodiscard]] core::Result<void> update_run_locked(std::int64_t run_id, std::string_view status,
                                                       std::string_view result_key, std::string_view error = {}) {
        constexpr std::size_t maximum_error_bytes = 2048U;
        const auto now = std::to_string(task_queue_detail::now_milliseconds());
        const std::array<std::string, 5> values{std::string(status), std::string(result_key),
                                                std::string(error.substr(0U, maximum_error_bytes)), now,
                                                std::to_string(run_id)};
        const auto updated = connection_->execute_cached(
            "UPDATE runtime_task_runs SET status=?,result_key=?,last_error=?,updated_at_ms=?,"
            "completed_at_ms=CASE WHEN ? IN ('completed','failed','cancelled','superseded','paused') THEN "
            "COALESCE(completed_at_ms,CAST(? AS INTEGER)) ELSE NULL END WHERE run_id=?;",
            std::array<std::string, 7>{values[0], values[1], values[2], values[3], values[0], values[3], values[4]});
        if (!updated)
            return std::unexpected(updated.error());
        if (*updated != 1)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Task execution run does not exist"));
        return {};
    }

    /// Takes ownership of the open sidecar connection until the final queue reference is destroyed.
    /// @param connection Open SQLite connection configured with WAL and FULL durability.
    explicit SqliteTaskQueue(std::shared_ptr<storage::SqliteConnection> connection)
        : connection_(std::move(connection)) {}

    /// Settles due retries under the caller's queue lock and transaction.
    /// @param queue_name Optional queue lane to promote; an empty value recovers due retries across all lanes.
    /// @return Number of retry rows made eligible; stale retries are marked superseded and excluded from this count.
    [[nodiscard]] core::Result<std::uint64_t>
    promote_due_retries_locked(std::optional<std::string_view> queue_name) {
        const auto now = std::to_string(task_queue_detail::now_milliseconds());
        std::vector<std::string> parameters{now, now};
        std::string filter{"status='retry_wait' AND retry_at_ms<=? AND paused=0 AND NOT EXISTS("
                           "SELECT 1 FROM runtime_task_claim_batch_members m WHERE m.task_id=runtime_tasks.task_id)"};
        if (queue_name) {
            filter += " AND queue_name=?";
            parameters.push_back(std::string(*queue_name));
        }
        const auto run_states = connection_->execute_cached(
            "UPDATE runtime_task_runs SET status='pending',retry_at_ms=NULL,completed_at_ms=NULL,updated_at_ms=? "
            "WHERE status='retry_wait' AND run_id IN (SELECT current_run_id FROM runtime_tasks WHERE " + filter + ");",
            parameters);
        if (!run_states)
            return std::unexpected(run_states.error());
        std::vector<std::string> values{now};
        values.insert(values.end(), parameters.begin() + 1, parameters.end());
        const auto promoted = connection_->execute_cached(
            "UPDATE runtime_tasks SET status='pending',retry_at_ms=NULL,updated_at_ms=? WHERE " + filter + ";",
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
                "CREATE TABLE IF NOT EXISTS runtime_task_claim_batches("
                "batch_id INTEGER PRIMARY KEY AUTOINCREMENT, queue_name TEXT NOT NULL REFERENCES runtime_queues(queue_name), "
                "task_kind TEXT NOT NULL, session_id TEXT NOT NULL, lease_owner TEXT NOT NULL, worker_slot INTEGER NOT NULL, "
                "work_unit_budget INTEGER NOT NULL CHECK(work_unit_budget>0), "
                "work_units INTEGER NOT NULL CHECK(work_units>0), lease_expires_at_ms INTEGER NOT NULL, "
                "created_at_ms INTEGER NOT NULL);"
                "CREATE INDEX IF NOT EXISTS runtime_task_claim_batches_queue_lease "
                "ON runtime_task_claim_batches(queue_name,lease_expires_at_ms);"
                "CREATE INDEX IF NOT EXISTS runtime_task_claim_batches_session "
                "ON runtime_task_claim_batches(session_id,lease_expires_at_ms);"
                "CREATE TABLE IF NOT EXISTS runtime_tasks("
                "task_id INTEGER PRIMARY KEY AUTOINCREMENT, queue_name TEXT NOT NULL REFERENCES runtime_queues(queue_name), "
                "task_kind TEXT NOT NULL, deduplication_key TEXT NOT NULL, function_identity TEXT NOT NULL DEFAULT '', "
                "task_name TEXT NOT NULL DEFAULT '', "
                "payload_json TEXT NOT NULL, input_fingerprint TEXT NOT NULL DEFAULT '', requested_revision INTEGER NOT NULL, "
                "status TEXT NOT NULL CHECK(status IN ('pending','running','retry_wait','completed','failed','cancelled','superseded')), "
                "priority INTEGER NOT NULL DEFAULT 100, gate_batch_id INTEGER REFERENCES queue_batches(batch_id), "
                "attempt_count INTEGER NOT NULL DEFAULT 0, lease_owner TEXT, lease_expires_at_ms INTEGER, retry_at_ms INTEGER, "
                "created_at_ms INTEGER NOT NULL, updated_at_ms INTEGER NOT NULL, started_at_ms INTEGER, completed_at_ms INTEGER, "
                "result_key TEXT NOT NULL DEFAULT '', last_error TEXT NOT NULL DEFAULT '', "
                "operation_id TEXT NOT NULL DEFAULT '', traceparent TEXT NOT NULL DEFAULT '', "
                "parameters_hash TEXT NOT NULL DEFAULT '', parameters_json TEXT NOT NULL DEFAULT '', "
                "initial_payload_json TEXT NOT NULL DEFAULT '', "
                "restart_payload_json TEXT NOT NULL DEFAULT '', "
                "current_run_id INTEGER NOT NULL DEFAULT 0, "
                "active_run_id INTEGER NOT NULL DEFAULT 0, parent_task_id INTEGER REFERENCES runtime_tasks(task_id), "
                "persistent INTEGER NOT NULL DEFAULT 0 CHECK(persistent IN (0,1)), "
                "paused INTEGER NOT NULL DEFAULT 0 CHECK(paused IN (0,1)), "
                "pause_requested INTEGER NOT NULL DEFAULT 0 CHECK(pause_requested IN (0,1)), "
                "progress_completed INTEGER NOT NULL DEFAULT 0 CHECK(progress_completed>=0), "
                "progress_total INTEGER NOT NULL DEFAULT 0 CHECK(progress_total>=0));"
                "CREATE TABLE IF NOT EXISTS runtime_task_claim_batch_members("
                "task_id INTEGER PRIMARY KEY REFERENCES runtime_tasks(task_id), "
                "batch_id INTEGER NOT NULL REFERENCES runtime_task_claim_batches(batch_id), started_at_ms INTEGER);"
                "CREATE INDEX IF NOT EXISTS runtime_task_claim_batch_members_batch "
                "ON runtime_task_claim_batch_members(batch_id,task_id);"
                "CREATE TABLE IF NOT EXISTS runtime_task_runs("
                "run_id INTEGER PRIMARY KEY AUTOINCREMENT, task_id INTEGER NOT NULL REFERENCES runtime_tasks(task_id), "
                "function_identity TEXT NOT NULL DEFAULT '', parameters_hash TEXT NOT NULL DEFAULT '', "
                "input_fingerprint TEXT NOT NULL DEFAULT '', requested_revision INTEGER NOT NULL, "
                "status TEXT NOT NULL CHECK(status IN ('pending','running','retry_wait','completed','failed','cancelled',"
                "'superseded','paused')), attempt_count INTEGER NOT NULL DEFAULT 0, "
                "estimated_work_units INTEGER NOT NULL DEFAULT 1 CHECK(estimated_work_units>0), "
                "retry_at_ms INTEGER, created_at_ms INTEGER NOT NULL, updated_at_ms INTEGER NOT NULL, "
                "started_at_ms INTEGER, completed_at_ms INTEGER, "
                "result_key TEXT NOT NULL DEFAULT '', last_error TEXT NOT NULL DEFAULT '', operation_id TEXT NOT NULL DEFAULT '', "
                "traceparent TEXT NOT NULL DEFAULT '');"
                "CREATE INDEX IF NOT EXISTS runtime_task_runs_task_history ON runtime_task_runs(task_id,run_id DESC);"
                "CREATE INDEX IF NOT EXISTS runtime_task_runs_function_generation "
                "ON runtime_task_runs(function_identity,run_id DESC);"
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
        const auto current_task_columns = connection_->query_text_rows("PRAGMA table_info(runtime_tasks);");
        if (!current_task_columns)
            return std::unexpected(current_task_columns.error());
        const auto has_column = [&current_task_columns](std::string_view name) {
            return std::ranges::any_of(*current_task_columns, [name](const auto& column) {
                return column.size() > 1U && column[1] == name;
            });
        };
        const std::array<std::pair<std::string_view, std::string_view>, 13> task_migrations{{
            {"parameters_hash", "ALTER TABLE runtime_tasks ADD COLUMN parameters_hash TEXT NOT NULL DEFAULT '';"},
            {"parameters_json", "ALTER TABLE runtime_tasks ADD COLUMN parameters_json TEXT NOT NULL DEFAULT '';"},
            {"initial_payload_json", "ALTER TABLE runtime_tasks ADD COLUMN initial_payload_json TEXT NOT NULL DEFAULT '';"},
            {"restart_payload_json", "ALTER TABLE runtime_tasks ADD COLUMN restart_payload_json TEXT NOT NULL DEFAULT '';"},
            {"current_run_id", "ALTER TABLE runtime_tasks ADD COLUMN current_run_id INTEGER NOT NULL DEFAULT 0;"},
            {"active_run_id", "ALTER TABLE runtime_tasks ADD COLUMN active_run_id INTEGER NOT NULL DEFAULT 0;"},
            {"parent_task_id", "ALTER TABLE runtime_tasks ADD COLUMN parent_task_id INTEGER;"},
            {"persistent", "ALTER TABLE runtime_tasks ADD COLUMN persistent INTEGER NOT NULL DEFAULT 0;"},
            {"paused", "ALTER TABLE runtime_tasks ADD COLUMN paused INTEGER NOT NULL DEFAULT 0;"},
            {"pause_requested", "ALTER TABLE runtime_tasks ADD COLUMN pause_requested INTEGER NOT NULL DEFAULT 0;"},
            {"progress_completed", "ALTER TABLE runtime_tasks ADD COLUMN progress_completed INTEGER NOT NULL DEFAULT 0;"},
            {"retry_at_ms", "ALTER TABLE runtime_tasks ADD COLUMN retry_at_ms INTEGER;"},
            {"task_name", "ALTER TABLE runtime_tasks ADD COLUMN task_name TEXT NOT NULL DEFAULT '';"},
        }};
        for (const auto& [name, sql] : task_migrations) {
            if (has_column(name))
                continue;
            if (const auto migrated = connection_->execute(sql); !migrated)
                return std::unexpected(migrated.error());
        }
        const auto progress_total_present = connection_->query_text_rows("PRAGMA table_info(runtime_tasks);");
        if (!progress_total_present)
            return std::unexpected(progress_total_present.error());
        const bool has_progress_total = std::ranges::any_of(*progress_total_present, [](const auto& column) {
            return column.size() > 1U && column[1] == "progress_total";
        });
        if (!has_progress_total) {
            if (const auto migrated = connection_->execute(
                    "ALTER TABLE runtime_tasks ADD COLUMN progress_total INTEGER NOT NULL DEFAULT 0;");
                !migrated)
                return std::unexpected(migrated.error());
        }
        const auto run_columns = connection_->query_text_rows("PRAGMA table_info(runtime_task_runs);");
        if (!run_columns)
            return std::unexpected(run_columns.error());
        const bool has_run_retry_at = std::ranges::any_of(*run_columns, [](const auto& column) {
            return column.size() > 1U && column[1] == "retry_at_ms";
        });
        if (!has_run_retry_at) {
            if (const auto migrated = connection_->execute(
                    "ALTER TABLE runtime_task_runs ADD COLUMN retry_at_ms INTEGER;");
                !migrated)
                return std::unexpected(migrated.error());
        }
        const auto current_run_columns = connection_->query_text_rows("PRAGMA table_info(runtime_task_runs);");
        if (!current_run_columns)
            return std::unexpected(current_run_columns.error());
        const bool has_estimated_work_units = std::ranges::any_of(*current_run_columns, [](const auto& column) {
            return column.size() > 1U && column[1] == "estimated_work_units";
        });
        if (!has_estimated_work_units) {
            // A constant default adds the per-run estimate without scanning or rewriting historical task rows.
            if (const auto migrated = connection_->execute(
                    "ALTER TABLE runtime_task_runs ADD COLUMN estimated_work_units INTEGER NOT NULL DEFAULT 1;");
                !migrated)
                return std::unexpected(migrated.error());
        }
        if (const auto indexes = connection_->execute(
                // Requeued/yielded tasks need FIFO fairness within one priority. Sorting by the old stable task ID
                // repeatedly selected older zero-delay coordinators ahead of child work they had just admitted.
                "DROP INDEX IF EXISTS runtime_tasks_dispatch;"
                "CREATE INDEX IF NOT EXISTS runtime_tasks_fair_dispatch "
                "ON runtime_tasks(queue_name,status,priority,updated_at_ms,attempt_count,task_id);"
                "DROP INDEX IF EXISTS runtime_tasks_one_pending_resource;"
                "CREATE INDEX IF NOT EXISTS runtime_tasks_identity_lookup "
                "ON runtime_tasks(queue_name,task_kind,parameters_hash,task_id DESC);"
                "CREATE INDEX IF NOT EXISTS runtime_tasks_queue_history "
                "ON runtime_tasks(queue_name,task_id DESC);"
                "CREATE INDEX IF NOT EXISTS runtime_tasks_history_kind "
                "ON runtime_tasks(queue_name,task_kind,task_id DESC);"
                "CREATE UNIQUE INDEX IF NOT EXISTS runtime_tasks_stable_identity "
                "ON runtime_tasks(queue_name,task_kind,parameters_hash) "
                "WHERE parameters_hash<>'';"
                "CREATE UNIQUE INDEX IF NOT EXISTS runtime_tasks_one_pending_resource "
                "ON runtime_tasks(queue_name,task_kind,parameters_hash) "
                "WHERE status='pending' AND paused=0 AND parameters_hash<>'';"
                // Parent-task columns are added below for existing sidecars. Build this index only after those
                // ALTER TABLE migrations; otherwise opening an older project fails before its schema can upgrade.
                "CREATE INDEX IF NOT EXISTS runtime_tasks_parent_children "
                "ON runtime_tasks(parent_task_id,status,task_id) WHERE parent_task_id IS NOT NULL;"
                "CREATE INDEX IF NOT EXISTS runtime_tasks_parent_status "
                "ON runtime_tasks(parent_task_id,status,task_id);"
                "CREATE INDEX IF NOT EXISTS runtime_tasks_retry "
                "ON runtime_tasks(queue_name,status,retry_at_ms,task_id);"
                "CREATE TABLE IF NOT EXISTS runtime_task_runs("
                "run_id INTEGER PRIMARY KEY AUTOINCREMENT, task_id INTEGER NOT NULL REFERENCES runtime_tasks(task_id), "
                "function_identity TEXT NOT NULL DEFAULT '', parameters_hash TEXT NOT NULL DEFAULT '', "
                "input_fingerprint TEXT NOT NULL DEFAULT '', requested_revision INTEGER NOT NULL, "
                "status TEXT NOT NULL CHECK(status IN ('pending','running','retry_wait','completed','failed','cancelled',"
                "'superseded','paused')), attempt_count INTEGER NOT NULL DEFAULT 0, "
                "estimated_work_units INTEGER NOT NULL DEFAULT 1 CHECK(estimated_work_units>0), retry_at_ms INTEGER, "
                "created_at_ms INTEGER NOT NULL, updated_at_ms INTEGER NOT NULL, started_at_ms INTEGER, completed_at_ms INTEGER, "
                "result_key TEXT NOT NULL DEFAULT '', last_error TEXT NOT NULL DEFAULT '', operation_id TEXT NOT NULL DEFAULT '', "
                "traceparent TEXT NOT NULL DEFAULT '');"
                "CREATE INDEX IF NOT EXISTS runtime_task_runs_task_history ON runtime_task_runs(task_id,run_id DESC);"
                "CREATE INDEX IF NOT EXISTS runtime_task_runs_function_generation "
                "ON runtime_task_runs(function_identity,run_id DESC);");
            !indexes)
            return std::unexpected(indexes.error());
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
                    "INSERT INTO runtime_schema_versions(component, version) VALUES('task_queue', '6');");
                !recorded)
                return std::unexpected(recorded.error());
            stored_version = 5U;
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
            stored_version = 4U;
        }
        if (stored_version == 3U) {
            if (const auto upgraded = connection_->execute_cached(
                    "UPDATE runtime_schema_versions SET version='4' WHERE component='task_queue';");
                !upgraded)
                return std::unexpected(upgraded.error());
            stored_version = 4U;
        }
        if (stored_version == 4U) {
            if (const auto upgraded = connection_->execute_cached(
                    "UPDATE runtime_schema_versions SET version='5' WHERE component='task_queue';");
                !upgraded)
                return std::unexpected(upgraded.error());
            stored_version = 5U;
        }
        if (stored_version == 5U) {
            if (const auto upgraded = connection_->execute_cached(
                    "UPDATE runtime_schema_versions SET version='6' WHERE component='task_queue';");
                !upgraded)
                return std::unexpected(upgraded.error());
            stored_version = 6U;
        }
        if (stored_version == 6U) {
            // The task status RPC and source-generation observer poll frequently. Materialize eight counters per
            // queue once, then maintain them in triggers so status reads never scan historical task rows.
            const auto migrated = connection_->execute(
                "BEGIN IMMEDIATE;"
                "CREATE TABLE IF NOT EXISTS runtime_task_queue_counts("
                "queue_name TEXT PRIMARY KEY REFERENCES runtime_queues(queue_name),"
                "pending_count INTEGER NOT NULL DEFAULT 0 CHECK(pending_count>=0),"
                "running_count INTEGER NOT NULL DEFAULT 0 CHECK(running_count>=0),"
                "retry_wait_count INTEGER NOT NULL DEFAULT 0 CHECK(retry_wait_count>=0),"
                "completed_count INTEGER NOT NULL DEFAULT 0 CHECK(completed_count>=0),"
                "failed_count INTEGER NOT NULL DEFAULT 0 CHECK(failed_count>=0),"
                "cancelled_count INTEGER NOT NULL DEFAULT 0 CHECK(cancelled_count>=0),"
                "superseded_count INTEGER NOT NULL DEFAULT 0 CHECK(superseded_count>=0),"
                "paused_count INTEGER NOT NULL DEFAULT 0 CHECK(paused_count>=0),"
                "source_refresh_retry_wait_count INTEGER NOT NULL DEFAULT 0 CHECK(source_refresh_retry_wait_count>=0));"
                // A lower schema marker can be restored while an earlier version-7 table survives. Rebuild these
                // derived counters transactionally so the migration remains safe to replay.
                "DELETE FROM runtime_task_queue_counts;"
                "INSERT INTO runtime_task_queue_counts(queue_name,pending_count,running_count,retry_wait_count,"
                "completed_count,failed_count,cancelled_count,superseded_count,paused_count,"
                "source_refresh_retry_wait_count) "
                "SELECT queue_name,"
                "SUM(status='pending' AND paused=0),SUM(status='running'),SUM(status='retry_wait'),"
                "SUM(status='completed'),SUM(status='failed'),SUM(status='cancelled'),SUM(status='superseded'),"
                "SUM(status='pending' AND paused=1),"
                "SUM(task_kind='source_refresh' AND status='retry_wait') FROM runtime_tasks GROUP BY queue_name;"
                "INSERT OR IGNORE INTO runtime_task_queue_counts(queue_name) SELECT queue_name FROM runtime_queues;"
                "CREATE TRIGGER IF NOT EXISTS runtime_queue_counts_insert AFTER INSERT ON runtime_queues BEGIN "
                "INSERT INTO runtime_task_queue_counts(queue_name) VALUES(NEW.queue_name) "
                "ON CONFLICT(queue_name) DO NOTHING; END;"
                "CREATE TRIGGER IF NOT EXISTS runtime_tasks_counts_insert AFTER INSERT ON runtime_tasks BEGIN "
                "INSERT INTO runtime_task_queue_counts(queue_name,pending_count,running_count,retry_wait_count,"
                "completed_count,failed_count,cancelled_count,superseded_count,paused_count,"
                "source_refresh_retry_wait_count) VALUES(NEW.queue_name,"
                "(NEW.status='pending' AND NEW.paused=0),(NEW.status='running'),(NEW.status='retry_wait'),"
                "(NEW.status='completed'),(NEW.status='failed'),(NEW.status='cancelled'),(NEW.status='superseded'),"
                "(NEW.status='pending' AND NEW.paused=1),"
                "(NEW.task_kind='source_refresh' AND NEW.status='retry_wait')) ON CONFLICT(queue_name) DO UPDATE SET "
                "pending_count=pending_count+excluded.pending_count,running_count=running_count+excluded.running_count,"
                "retry_wait_count=retry_wait_count+excluded.retry_wait_count,"
                "completed_count=completed_count+excluded.completed_count,failed_count=failed_count+excluded.failed_count,"
                "cancelled_count=cancelled_count+excluded.cancelled_count,"
                "superseded_count=superseded_count+excluded.superseded_count,"
                "paused_count=paused_count+excluded.paused_count,"
                "source_refresh_retry_wait_count=source_refresh_retry_wait_count+excluded.source_refresh_retry_wait_count; END;"
                "CREATE TRIGGER IF NOT EXISTS runtime_tasks_counts_update AFTER UPDATE OF status,paused,task_kind ON runtime_tasks "
                "WHEN OLD.queue_name=NEW.queue_name AND (OLD.status<>NEW.status OR OLD.paused<>NEW.paused OR "
                "OLD.task_kind<>NEW.task_kind) BEGIN "
                "UPDATE runtime_task_queue_counts SET "
                "pending_count=pending_count+(NEW.status='pending' AND NEW.paused=0)-(OLD.status='pending' AND OLD.paused=0),"
                "running_count=running_count+(NEW.status='running')-(OLD.status='running'),"
                "retry_wait_count=retry_wait_count+(NEW.status='retry_wait')-(OLD.status='retry_wait'),"
                "completed_count=completed_count+(NEW.status='completed')-(OLD.status='completed'),"
                "failed_count=failed_count+(NEW.status='failed')-(OLD.status='failed'),"
                "cancelled_count=cancelled_count+(NEW.status='cancelled')-(OLD.status='cancelled'),"
                "superseded_count=superseded_count+(NEW.status='superseded')-(OLD.status='superseded'),"
                "paused_count=paused_count+(NEW.status='pending' AND NEW.paused=1)-"
                "(OLD.status='pending' AND OLD.paused=1),"
                "source_refresh_retry_wait_count=source_refresh_retry_wait_count+"
                "(NEW.task_kind='source_refresh' AND NEW.status='retry_wait')-"
                "(OLD.task_kind='source_refresh' AND OLD.status='retry_wait') WHERE queue_name=NEW.queue_name; END;"
                "CREATE TRIGGER IF NOT EXISTS runtime_tasks_counts_move AFTER UPDATE OF queue_name ON runtime_tasks "
                "WHEN OLD.queue_name<>NEW.queue_name BEGIN "
                "UPDATE runtime_task_queue_counts SET "
                "pending_count=pending_count-(OLD.status='pending' AND OLD.paused=0),"
                "running_count=running_count-(OLD.status='running'),"
                "retry_wait_count=retry_wait_count-(OLD.status='retry_wait'),"
                "completed_count=completed_count-(OLD.status='completed'),failed_count=failed_count-(OLD.status='failed'),"
                "cancelled_count=cancelled_count-(OLD.status='cancelled'),"
                "superseded_count=superseded_count-(OLD.status='superseded'),"
                "paused_count=paused_count-(OLD.status='pending' AND OLD.paused=1) WHERE queue_name=OLD.queue_name;"
                "UPDATE runtime_task_queue_counts SET source_refresh_retry_wait_count="
                "source_refresh_retry_wait_count-(OLD.task_kind='source_refresh' AND OLD.status='retry_wait') "
                "WHERE queue_name=OLD.queue_name;"
                "INSERT INTO runtime_task_queue_counts(queue_name,pending_count,running_count,retry_wait_count,"
                "completed_count,failed_count,cancelled_count,superseded_count,paused_count,"
                "source_refresh_retry_wait_count) VALUES(NEW.queue_name,"
                "(NEW.status='pending' AND NEW.paused=0),(NEW.status='running'),(NEW.status='retry_wait'),"
                "(NEW.status='completed'),(NEW.status='failed'),(NEW.status='cancelled'),(NEW.status='superseded'),"
                "(NEW.status='pending' AND NEW.paused=1),"
                "(NEW.task_kind='source_refresh' AND NEW.status='retry_wait')) ON CONFLICT(queue_name) DO UPDATE SET "
                "pending_count=pending_count+excluded.pending_count,running_count=running_count+excluded.running_count,"
                "retry_wait_count=retry_wait_count+excluded.retry_wait_count,"
                "completed_count=completed_count+excluded.completed_count,failed_count=failed_count+excluded.failed_count,"
                "cancelled_count=cancelled_count+excluded.cancelled_count,"
                "superseded_count=superseded_count+excluded.superseded_count,"
                "paused_count=paused_count+excluded.paused_count,"
                "source_refresh_retry_wait_count=source_refresh_retry_wait_count+excluded.source_refresh_retry_wait_count; END;"
                "CREATE TRIGGER IF NOT EXISTS runtime_tasks_counts_delete AFTER DELETE ON runtime_tasks BEGIN "
                "UPDATE runtime_task_queue_counts SET "
                "pending_count=pending_count-(OLD.status='pending' AND OLD.paused=0),"
                "running_count=running_count-(OLD.status='running'),"
                "retry_wait_count=retry_wait_count-(OLD.status='retry_wait'),"
                "completed_count=completed_count-(OLD.status='completed'),failed_count=failed_count-(OLD.status='failed'),"
                "cancelled_count=cancelled_count-(OLD.status='cancelled'),"
                "superseded_count=superseded_count-(OLD.status='superseded'),"
                "paused_count=paused_count-(OLD.status='pending' AND OLD.paused=1),"
                "source_refresh_retry_wait_count=source_refresh_retry_wait_count-"
                "(OLD.task_kind='source_refresh' AND OLD.status='retry_wait') WHERE queue_name=OLD.queue_name; END;"
                "UPDATE runtime_schema_versions SET version='7' WHERE component='task_queue';"
                "COMMIT;");
            if (!migrated) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                return std::unexpected(migrated.error());
            }
            stored_version = 7U;
        }
        if (stored_version == 7U) {
            // Names are added to the existing FTS row only when a task is created or renamed; the migration does not
            // scan retained history during project open. Old rows keep their existing searchable metadata.
            const auto migrated = connection_->execute(
                "BEGIN IMMEDIATE;"
                "DROP TRIGGER IF EXISTS runtime_task_search_insert;"
                "DROP TRIGGER IF EXISTS runtime_task_search_update;"
                "DROP TRIGGER IF EXISTS runtime_task_search_delete;"
                "CREATE TRIGGER runtime_task_search_insert AFTER INSERT ON runtime_tasks BEGIN "
                "INSERT INTO runtime_task_search_fts(rowid,search_text) VALUES(NEW.task_id,"
                "CAST(NEW.task_id AS TEXT)||' '||NEW.queue_name||' '||NEW.task_kind||' '||NEW.task_name||' '||"
                "NEW.deduplication_key||' '||NEW.function_identity||' '||NEW.status||' '||NEW.result_key||' '||"
                "NEW.last_error); END;"
                "CREATE TRIGGER runtime_task_search_update AFTER UPDATE ON runtime_tasks BEGIN "
                "DELETE FROM runtime_task_search_fts WHERE rowid=OLD.task_id;"
                "INSERT INTO runtime_task_search_fts(rowid,search_text) VALUES(NEW.task_id,"
                "CAST(NEW.task_id AS TEXT)||' '||NEW.queue_name||' '||NEW.task_kind||' '||NEW.task_name||' '||"
                "NEW.deduplication_key||' '||NEW.function_identity||' '||NEW.status||' '||NEW.result_key||' '||"
                "NEW.last_error); END;"
                "CREATE TRIGGER runtime_task_search_delete AFTER DELETE ON runtime_tasks BEGIN "
                "DELETE FROM runtime_task_search_fts WHERE rowid=OLD.task_id; END;"
                "UPDATE runtime_schema_versions SET version='8' WHERE component='task_queue';"
                "COMMIT;");
            if (!migrated) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                return std::unexpected(migrated.error());
            }
            stored_version = 8U;
        }
        if (stored_version == 8U) {
            // Batch metadata is bounded by worker count. Existing tasks and runs keep the one-unit default.
            // Queue-only transitions should not rewrite the FTS row unless searchable fields changed.
            const auto migrated = connection_->execute(
                "BEGIN IMMEDIATE;"
                "DROP TRIGGER IF EXISTS runtime_task_search_update;"
                "CREATE TRIGGER runtime_task_search_update AFTER UPDATE OF queue_name,task_kind,task_name,"
                "deduplication_key,function_identity,status,result_key,last_error ON runtime_tasks BEGIN "
                "DELETE FROM runtime_task_search_fts WHERE rowid=OLD.task_id;"
                "INSERT INTO runtime_task_search_fts(rowid,search_text) VALUES(NEW.task_id,"
                "CAST(NEW.task_id AS TEXT)||' '||NEW.queue_name||' '||NEW.task_kind||' '||NEW.task_name||' '||"
                "NEW.deduplication_key||' '||NEW.function_identity||' '||NEW.status||' '||NEW.result_key||' '||"
                "NEW.last_error); END;"
                "UPDATE runtime_schema_versions SET version='9' WHERE component='task_queue';"
                "COMMIT;");
            if (!migrated) {
                static_cast<void>(connection_->execute("ROLLBACK;"));
                return std::unexpected(migrated.error());
            }
            stored_version = 9U;
        }
        if (stored_version == 9U) {
            const auto count_columns = connection_->query_text_rows("PRAGMA table_info(runtime_task_queue_counts);");
            if (!count_columns)
                return std::unexpected(count_columns.error());
            const bool has_source_refresh_retry_count = std::ranges::any_of(*count_columns, [](const auto& column) {
                return column.size() > 1U && column[1] == "source_refresh_retry_wait_count";
            });
            if (!has_source_refresh_retry_count)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "Runtime task queue database schema is not supported",
                    "Recreate this development project to use the current runtime task queue schema."));
            if (const auto recorded = connection_->execute_cached(
                    "UPDATE runtime_schema_versions SET version='10' WHERE component='task_queue';");
                !recorded)
                return std::unexpected(recorded.error());
            stored_version = 10U;
        }
        if (stored_version != 10U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "Runtime task queue database schema is not supported",
                "Recreate this development project to use the current runtime task queue schema."));
        return {};
    }

    /// Reads a complete task row while the caller already owns the store mutex or write transaction.
    /// @param task_id Stable SQLite task identity to load.
    /// @return Task row, or an error if it is absent or malformed.
    [[nodiscard]] core::Result<TaskRecord> read_task_locked(std::int64_t task_id) const {
        const auto rows = connection_->query_text_rows(
            "SELECT t.task_id,t.queue_name,t.task_kind,t.deduplication_key,t.function_identity,t.payload_json, "
            "t.input_fingerprint,t.requested_revision,t.status,t.attempt_count,COALESCE(t.lease_owner, ''), "
            "COALESCE((SELECT b.lease_expires_at_ms FROM runtime_task_claim_batch_members m "
            "JOIN runtime_task_claim_batches b ON b.batch_id=m.batch_id WHERE m.task_id=t.task_id),"
            "t.lease_expires_at_ms,0), "
            "COALESCE(t.gate_batch_id, 0),t.created_at_ms,t.updated_at_ms, "
            "COALESCE(t.started_at_ms, 0),COALESCE(t.completed_at_ms, 0),t.result_key,t.last_error,t.operation_id,t.traceparent, "
            "COALESCE(t.active_run_id,0),COALESCE(t.current_run_id,0),t.parameters_hash,t.parameters_json,"
            "COALESCE(t.parent_task_id,0),t.persistent,t.paused,t.pause_requested,t.progress_completed,t.progress_total,"
            "COALESCE((SELECT estimated_work_units FROM runtime_task_runs WHERE run_id=t.current_run_id),1) "
            "FROM runtime_tasks t WHERE t.task_id=?;",
            std::array<std::string, 1>{std::to_string(task_id)});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() != 1U || rows->front().size() != 32U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Runtime task does not exist or has an invalid row shape"));
        return parse_task_record_locked(rows->front());
    }

    /// Reads every task currently assigned to a bounded claim group in one indexed query.
    [[nodiscard]] core::Result<std::vector<TaskRecord>> read_claim_batch_locked(std::int64_t batch_id) const {
        const auto rows = connection_->query_text_rows(
            "SELECT t.task_id,t.queue_name,t.task_kind,t.deduplication_key,t.function_identity,t.payload_json, "
            "t.input_fingerprint,t.requested_revision,t.status,t.attempt_count,COALESCE(t.lease_owner, ''), "
            "COALESCE((SELECT b.lease_expires_at_ms FROM runtime_task_claim_batch_members m "
            "JOIN runtime_task_claim_batches b ON b.batch_id=m.batch_id WHERE m.task_id=t.task_id),"
            "t.lease_expires_at_ms,0), "
            "COALESCE(t.gate_batch_id, 0),t.created_at_ms,t.updated_at_ms, "
            "COALESCE(t.started_at_ms, 0),COALESCE(t.completed_at_ms, 0),t.result_key,t.last_error,t.operation_id,t.traceparent, "
            "COALESCE(t.active_run_id,0),COALESCE(t.current_run_id,0),t.parameters_hash,t.parameters_json,"
            "COALESCE(t.parent_task_id,0),t.persistent,t.paused,t.pause_requested,t.progress_completed,t.progress_total,"
            "COALESCE((SELECT estimated_work_units FROM runtime_task_runs WHERE run_id=t.current_run_id),1) "
            "FROM runtime_tasks t JOIN runtime_task_claim_batch_members m ON m.task_id=t.task_id "
            "WHERE m.batch_id=? ORDER BY t.priority ASC,t.task_id ASC;",
            std::array<std::string, 1>{std::to_string(batch_id)});
        if (!rows)
            return std::unexpected(rows.error());
        std::vector<TaskRecord> tasks;
        tasks.reserve(rows->size());
        for (const auto& row : *rows) {
            const auto task = parse_task_record_locked(row);
            if (!task)
                return std::unexpected(task.error());
            tasks.push_back(*task);
        }
        return tasks;
    }

    /// Validates and converts one bounded task query row into its durable runtime record.
    [[nodiscard]] core::Result<TaskRecord> parse_task_record_locked(const std::vector<std::string>& row) const {
        if (row.size() != 32U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Runtime task query returned an invalid row shape"));
        const auto row_id = task_queue_detail::parse_i64(row[0], "task identity");
        const auto revision = task_queue_detail::parse_u64(row[7], "requested revision");
        const auto attempts = task_queue_detail::parse_u64(row[9], "attempt count");
        const auto lease_expiry = task_queue_detail::parse_i64(row[11], "lease expiry");
        const auto batch_id = task_queue_detail::parse_i64(row[12], "batch identity");
        const auto created_at = task_queue_detail::parse_i64(row[13], "task creation time");
        const auto updated_at = task_queue_detail::parse_i64(row[14], "task update time");
        const auto started_at = task_queue_detail::parse_i64(row[15], "task start time");
        const auto completed_at = task_queue_detail::parse_i64(row[16], "task completion time");
        const auto active_run = task_queue_detail::parse_i64(row[21], "active task run identity");
        const auto current_run = task_queue_detail::parse_i64(row[22], "current task run identity");
        const auto parent_task = task_queue_detail::parse_i64(row[25], "parent task identity");
        const auto progress_completed = task_queue_detail::parse_u64(row[29], "completed task progress");
        const auto progress_total = task_queue_detail::parse_u64(row[30], "total task progress");
        const auto estimated_work_units = task_queue_detail::parse_u64(row[31], "estimated task work units");
        if (!row_id || !revision || !attempts || !lease_expiry || !batch_id || !created_at || !updated_at ||
            !started_at || !completed_at || !active_run || !current_run || !parent_task || !progress_completed ||
            !progress_total || !estimated_work_units)
            return std::unexpected(!row_id ? row_id.error() : !revision ? revision.error()
                                            : !attempts ? attempts.error()
                                            : !lease_expiry ? lease_expiry.error()
                                            : !batch_id ? batch_id.error()
                                            : !created_at ? created_at.error()
                                            : !updated_at ? updated_at.error()
                                            : !started_at ? started_at.error()
                                            : !completed_at ? completed_at.error()
                                            : !active_run ? active_run.error()
                                            : !current_run ? current_run.error()
                                            : !parent_task ? parent_task.error()
                                            : !progress_completed ? progress_completed.error()
                                            : !progress_total ? progress_total.error()
                                                              : estimated_work_units.error());
        if ((row[26] != "0" && row[26] != "1") || (row[27] != "0" && row[27] != "1") ||
            (row[28] != "0" && row[28] != "1"))
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Runtime task lifecycle flags are malformed"));
        if (*attempts > std::numeric_limits<std::uint32_t>::max() || *estimated_work_units == 0U ||
            *estimated_work_units > std::numeric_limits<std::uint32_t>::max())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "Runtime task attempt count or work estimate exceeds its supported range"));
        return TaskRecord{*row_id,
                          row[1], row[2], row[3], row[4], row[5], row[6], *revision, row[8],
                          static_cast<std::uint32_t>(*attempts), row[10], *lease_expiry,
                          *batch_id == 0 ? std::nullopt : std::optional<std::int64_t>{*batch_id},
                          *created_at, *updated_at, *started_at, *completed_at, row[17], row[18], row[19], row[20],
                          *active_run, *current_run, row[23], row[24],
                          *parent_task == 0 ? std::nullopt : std::optional<std::int64_t>{*parent_task},
                          row[26] == "1", row[27] == "1", row[28] == "1", *progress_completed, *progress_total,
                          static_cast<std::uint32_t>(*estimated_work_units)};
    }

    /// Serializes queue operations that require multiple SQL statements on this connection.
    mutable std::mutex mutex_;
    /// Shared durable SQLite sidecar connection, physically separate from the disposable projection.
    std::shared_ptr<storage::SqliteConnection> connection_;
};

} // namespace recode::runtime::task_queue
