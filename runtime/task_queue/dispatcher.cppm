// Module purpose: This module claims durable project tasks, runs registered handlers outside the SQLite writer lock,
// and records bounded retry/completion outcomes while leaving backlog in the sidecar instead of process memory.
export module recode.runtime.task_queue.dispatcher;

import std;
import recode.core;
import recode.observability.telemetry;
import recode.runtime.task_queue.sqlite_store;

export namespace recode::runtime::task_queue {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;

/// Carries one handler result and states whether its durable outcome was already recorded atomically.
struct TaskHandlerResult final {
    /// Compact result key persisted in the queue history when the dispatcher owns completion.
    std::string result_key;
    /// True when a handler committed task status in the same transaction as its result artifact.
    bool queue_state_recorded{};
    /// True when a persistent handler durably yielded its current bounded step without ending the task run.
    bool yielded{};
};

/// Runs one durable queue lane with configured handler slots, round-robin claims, and a process-local lease owner.
class DurableTaskDispatcher final {
public:
    /// Handler for one claimed task; successful handlers return a compact durable result key.
    using Handler = std::function<core::Result<TaskHandlerResult>(const TaskRecord&, std::stop_token)>;

    /// Binds one queue, owner identity, and task handler to the durable polling lifecycle.
    /// @param queue Durable SQLite task store shared by this project session.
    /// @param queue_name Queue lane whose configured concurrency is enforced by atomic claims.
    /// @param session_id Live project session whose heartbeat protects its gated mutation batches.
    /// @param lease_owner Unique process/session owner recorded on every claim.
    /// @param handler Registered operation for the queue's supported task kinds.
    /// @param poll_interval Maximum idle delay before due retries and externally enqueued work are noticed.
    /// @return A dispatcher that has not started, or throws when its required identity/callback is invalid.
    DurableTaskDispatcher(std::shared_ptr<SqliteTaskQueue> queue, std::string queue_name, std::string session_id,
                          std::string lease_owner, Handler handler,
                          std::chrono::milliseconds poll_interval = std::chrono::milliseconds{200})
        : queue_(std::move(queue)), queue_name_(std::move(queue_name)), session_id_(std::move(session_id)),
          lease_owner_(std::move(lease_owner)), handler_(std::move(handler)),
          poll_interval_(std::max(std::chrono::milliseconds{10}, poll_interval)) {
        if (!queue_ || queue_name_.empty() || session_id_.empty() || lease_owner_.empty() || !handler_)
            throw std::invalid_argument("Durable task dispatch requires a queue, lane, session, owner, and handler");
    }

    /// Stops and joins the polling thread before releasing its queue and handler references.
    ~DurableTaskDispatcher() {
        stop();
    }

    /// Prevents copying a thread-owning dispatcher.
    DurableTaskDispatcher(const DurableTaskDispatcher&) = delete;

    /// Prevents copying a thread-owning dispatcher.
    DurableTaskDispatcher& operator=(const DurableTaskDispatcher&) = delete;

    /// Starts the bounded heartbeat and per-queue worker threads once.
    /// @param paused Whether task claims should wait for a later project-recovery barrier.
    /// @return Success or a lifecycle diagnostic when the dispatcher is already active or cannot start.
    [[nodiscard]] core::Result<void> start(bool paused = false) {
        const auto configuration = queue_->configuration(queue_name_);
        if (!configuration)
            return std::unexpected(configuration.error());
        const auto requested_workers = std::max<std::uint32_t>(1U, configuration->concurrency_limit);
        std::unique_lock lock{lifecycle_mutex_};
        if (!worker_threads_.empty() || heartbeat_thread_.joinable())
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Durable task dispatcher is already running"));
        try {
            dispatch_enabled_ = !paused;
            worker_count_ = requested_workers;
            worker_available_.assign(worker_count_, false);
            claim_cursor_ = 0U;
            heartbeat_thread_ = std::jthread([this](std::stop_token stop) { heartbeat(stop); });
            worker_threads_.reserve(worker_count_);
            for (std::size_t worker_index = 0U; worker_index < worker_count_; ++worker_index)
                worker_threads_.emplace_back(
                    [this, worker_index](std::stop_token stop) { run(stop, worker_index); });
        } catch (const std::exception& error) {
            auto partial_workers = std::move(worker_threads_);
            auto partial_heartbeat = std::move(heartbeat_thread_);
            lock.unlock();
            for (auto& worker : partial_workers)
                worker.request_stop();
            partial_heartbeat.request_stop();
            wake_condition_.notify_all();
            claim_condition_.notify_all();
            for (auto& worker : partial_workers)
                if (worker.joinable())
                    worker.join();
            if (partial_heartbeat.joinable())
                partial_heartbeat.join();
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Unable to start durable task queue workers",
                                                     error.what()));
        }
        return {};
    }

    /// Enables task claims only after the project event log and disposable projection have been recovered.
    void enable_dispatch() noexcept {
        {
            std::scoped_lock lock{lifecycle_mutex_};
            dispatch_enabled_ = true;
        }
        // The wait predicate observes this generation; notifying alone can leave paused workers asleep until polling.
        wake_generation_.fetch_add(1U, std::memory_order_release);
        wake_condition_.notify_all();
        claim_condition_.notify_all();
    }

    /// Wakes an idle lane after new tasks become visible or a dispatch gate is released.
    void wake() noexcept {
        wake_generation_.fetch_add(1U, std::memory_order_release);
        wake_condition_.notify_all();
        claim_condition_.notify_all();
    }

    /// Stops accepting claims and joins the active handler before returning.
    void stop() noexcept {
        std::vector<std::jthread> joining_workers;
        std::jthread joining_heartbeat;
        {
            std::scoped_lock lock{lifecycle_mutex_};
            if (worker_threads_.empty() && !heartbeat_thread_.joinable())
                return;
            for (auto& worker : worker_threads_)
                worker.request_stop();
            heartbeat_thread_.request_stop();
            joining_workers = std::move(worker_threads_);
            joining_heartbeat = std::move(heartbeat_thread_);
        }
        wake_condition_.notify_all();
        claim_condition_.notify_all();
        for (auto& worker : joining_workers)
            if (worker.joinable())
                worker.join();
        if (joining_heartbeat.joinable())
            joining_heartbeat.join();
    }

private:
    /// Successful handler outcome held until a bounded queue-completion transaction is flushed.
    struct PendingCompletion final {
        TaskCompletion completion;
        std::size_t member_index{};
    };

    /// Keeps the project heartbeat fresh while worker slots spend time inside long native operations.
    /// @param stop Cooperative lifecycle signal that interrupts the bounded heartbeat wait during shutdown.
    void heartbeat(std::stop_token stop) noexcept {
        telemetry::ContextScope context{telemetry::capture_context()};
        telemetry::Span span{"task_queue.heartbeat", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "task_queue"};
        span.attribute("recode.task_queue.name", queue_name_);
        auto next_abandoned_lease_recovery = std::chrono::steady_clock::now() + std::chrono::seconds{10};
        while (!stop.stop_requested()) {
            bool dispatch_enabled{};
            {
                std::scoped_lock lock{lifecycle_mutex_};
                dispatch_enabled = dispatch_enabled_;
            }
            if (const auto renewed = queue_->heartbeat_session(session_id_); !renewed)
                record_dispatch_error(renewed.error(), "renew_session_heartbeat");
            if (const auto renewed = queue_->heartbeat_claim_batches(session_id_, std::chrono::hours{1}); !renewed)
                record_dispatch_error(renewed.error(), "renew_task_claim_batches");
            if (dispatch_enabled) {
                const auto released = queue_->release_recovered_batches(session_id_);
                if (!released)
                    record_dispatch_error(released.error(), "recover_abandoned_batches");

                // Startup recovery may see a just-closed process whose heartbeat is still fresh. Recheck
                // periodically so its running tasks are not stranded until their much longer task lease expires.
                const auto now = std::chrono::steady_clock::now();
                if (now >= next_abandoned_lease_recovery) {
                    next_abandoned_lease_recovery = now + std::chrono::seconds{10};
                    const auto recovered = queue_->recover_abandoned_leases(session_id_);
                    if (!recovered) {
                        record_dispatch_error(recovered.error(), "recover_abandoned_task_leases");
                    } else if (*recovered != 0U) {
                        telemetry::Span recovery_span{"task_queue.recover_abandoned_leases",
                                                      telemetry::current_operation_id(),
                                                      telemetry::SpanKind::internal, "task_queue"};
                        recovery_span.attribute("recode.task_queue.recovered_count",
                                                static_cast<std::int64_t>(*recovered));
                        recovery_span.result("recovered");
                    }
                }
            }
            wait_for_wake(stop, std::chrono::seconds{1});
        }
        span.result("stopped");
    }

    /// Claims and runs tasks on one configured slot while SQLite enforces the same durable concurrency ceiling.
    /// @param stop Cooperative lifecycle signal used to stop new claims and interrupt idle waits.
    /// @param worker_index Stable zero-based slot used by round-robin claim admission and telemetry.
    void run(std::stop_token stop, std::size_t worker_index) noexcept {
        telemetry::ContextScope context{telemetry::capture_context()};
        telemetry::Span loop_span{"task_queue.dispatcher", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "task_queue"};
        loop_span.attribute("recode.task_queue.name", queue_name_);
        loop_span.attribute("recode.task_queue.worker_index", static_cast<std::int64_t>(worker_index));
        std::uint64_t claimed_count{};
        std::uint64_t completed_count{};
        std::uint64_t failed_count{};
        while (!stop.stop_requested()) {
            bool dispatch_enabled{};
            {
                std::scoped_lock lock{lifecycle_mutex_};
                dispatch_enabled = dispatch_enabled_;
            }
            if (!dispatch_enabled) {
                record_idle_state("dispatch_paused", worker_index);
                wait_for_wake(stop);
                continue;
            }
            if (!acquire_claim_slot(stop, worker_index))
                continue;
            const auto claimed = queue_->claim_next_batch(queue_name_, session_id_, lease_owner_, worker_index,
                                                          std::chrono::hours{1}, true);
            if (!claimed) {
                release_claim_slot(worker_index);
                record_dispatch_error(claimed.error(), "claim_task");
                wait_for_wake(stop);
                continue;
            }
            if (!claimed->has_value()) {
                release_claim_slot(worker_index);
                record_idle_state("no_claimable_task", worker_index);
                wait_for_wake(stop);
                continue;
            }

            auto batch = std::move(**claimed);
            claimed_count += batch.tasks.size();
            const auto batch_started_at = std::chrono::steady_clock::now();
            const auto completed_before_batch = completed_count;
            const auto failed_before_batch = failed_count;
            std::size_t visited_members{};
            std::size_t started_members{};
            std::size_t skipped_members{};
            std::size_t start_errors{};
            bool batch_interrupted{};
            std::vector<PendingCompletion> pending_completions;
            pending_completions.reserve(std::min<std::size_t>(batch.tasks.size(), 50U));
            std::optional<telemetry::Span> batch_span;
            if (batch.tasks.size() > 1U) {
                batch_span.emplace("task_queue.batch.execute", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "task_queue");
                batch_span->attribute("recode.task_queue.name", batch.tasks.front().queue_name);
                batch_span->attribute("recode.task.kind", batch.task_kind);
                batch_span->attribute("recode.task_queue.batch_id", batch.batch_id);
                batch_span->attribute("recode.task_queue.worker_index", static_cast<std::int64_t>(worker_index));
                batch_span->attribute("recode.task_queue.batch_member_count",
                                      static_cast<std::int64_t>(batch.tasks.size()));
                batch_span->attribute("recode.task_queue.batch_work_units",
                                      static_cast<std::int64_t>(batch.work_units));
                batch_span->attribute("recode.task_queue.batch_work_unit_budget",
                                      static_cast<std::int64_t>(batch.work_unit_budget));
                batch_span->attribute("recode.task_queue.claim_candidate_count",
                                      static_cast<std::int64_t>(batch.candidate_count));
                batch_span->attribute("recode.task_queue.claim_elapsed_us", batch.claim_elapsed_us);
                batch_span->attribute("recode.task_queue.claim_mutex_wait_us", batch.mutex_wait_us);
                batch_span->attribute("recode.task_queue.claim_readiness_query_us", batch.readiness_query_us);
                batch_span->attribute("recode.task_queue.claim_candidate_query_us", batch.candidate_query_us);
                batch_span->attribute("recode.task_queue.claim_transaction_us", batch.transaction_elapsed_us);
                telemetry::log(telemetry::Severity::info, "task_queue", "Claimed durable task batch",
                               std::array{telemetry::Field{"recode.task_queue.name", batch.tasks.front().queue_name},
                                          telemetry::Field{"recode.task.kind", batch.task_kind},
                                          telemetry::Field{"recode.task_queue.batch_id", batch.batch_id},
                                          telemetry::Field{"recode.task_queue.worker_index",
                                                           static_cast<std::int64_t>(worker_index)},
                                          telemetry::Field{"recode.task_queue.batch_member_count",
                                                           static_cast<std::int64_t>(batch.tasks.size())},
                                          telemetry::Field{"recode.task_queue.batch_work_units",
                                                           static_cast<std::int64_t>(batch.work_units)},
                                          telemetry::Field{"recode.task_queue.batch_work_unit_budget",
                                                           static_cast<std::int64_t>(batch.work_unit_budget)},
                                          telemetry::Field{"recode.task_queue.claim_candidate_count",
                                                           static_cast<std::int64_t>(batch.candidate_count)},
                                          telemetry::Field{"recode.task_queue.claim_elapsed_us",
                                                           batch.claim_elapsed_us},
                                          telemetry::Field{"recode.task_queue.claim_mutex_wait_us",
                                                           batch.mutex_wait_us},
                                          telemetry::Field{"recode.task_queue.claim_readiness_query_us",
                                                           batch.readiness_query_us},
                                          telemetry::Field{"recode.task_queue.claim_candidate_query_us",
                                                           batch.candidate_query_us},
                                          telemetry::Field{"recode.task_queue.claim_transaction_us",
                                                           batch.transaction_elapsed_us}});
            }
            constexpr std::size_t maximum_task_start_group_size{50U};
            for (std::size_t group_start{}; group_start < batch.tasks.size(); group_start += maximum_task_start_group_size) {
                if (stop.stop_requested())
                    break;
                const auto group_count = std::min(maximum_task_start_group_size, batch.tasks.size() - group_start);
                const auto group = std::span<const TaskRecord>{batch.tasks}.subspan(group_start, group_count);
                const auto& first_record = group.front();
                const core::OperationId group_operation_id = first_record.operation_id.empty()
                                                                 ? telemetry::make_operation_id()
                                                                 : core::OperationId{first_record.operation_id};
                const auto group_context =
                    telemetry::extract_context(first_record.traceparent, "", group_operation_id);
                telemetry::ContextScope group_context_scope{group_context};
                telemetry::Span group_span{"task_queue.batch_start_group", group_operation_id,
                                           telemetry::SpanKind::internal, "task_queue"};
                group_span.attribute("recode.task_queue.batch_id", batch.batch_id);
                group_span.attribute("recode.task.kind", batch.task_kind);
                group_span.attribute("recode.task_queue.batch_member_count", static_cast<std::int64_t>(group_count));
                group_span.attribute("recode.task_queue.started_with_claim", batch.members_started_inline);
                std::int64_t start_transition_us{};
                std::vector<TaskClaimStart> start_results;
                if (batch.members_started_inline) {
                    start_results.assign(group_count, TaskClaimStart::started);
                } else {
                    const auto start_transition_started = std::chrono::steady_clock::now();
                    const auto started = queue_->start_claimed_batch_tasks(batch.batch_id, group, lease_owner_);
                    start_transition_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                              std::chrono::steady_clock::now() - start_transition_started)
                                              .count();
                    if (!started) {
                        ++failed_count;
                        ++start_errors;
                        group_span.fail(started.error(), "start_claimed_batch_tasks");
                        if (batch_span)
                            batch_span->fail(started.error(), "start_claimed_batch_tasks");
                        record_dispatch_error(started.error(), "start_claimed_batch_tasks");
                        break;
                    }
                    start_results = std::move(*started);
                }
                group_span.attribute("recode.task_queue.elapsed_us", start_transition_us);
                visited_members += group_count;
                group_span.attribute(
                    "recode.task_queue.started_count",
                    static_cast<std::int64_t>(std::ranges::count(start_results, TaskClaimStart::started)));
                group_span.attribute(
                    "recode.task_queue.skipped_count",
                    static_cast<std::int64_t>(std::ranges::count(start_results, TaskClaimStart::skipped)));
                group_span.result(batch.members_started_inline ? "started_with_claim" : "transitioned");
                group_span.end();
                for (std::size_t group_index{}; group_index < group_count; ++group_index) {
                    if (stop.stop_requested()) {
                        skipped_members += group_count - group_index;
                        batch_interrupted = true;
                        break;
                    }
                    constexpr std::size_t pause_check_interval{10U};
                    if (group_count > pause_check_interval && group_index != 0U &&
                        group_index % pause_check_interval == 0U) {
                        const auto pause_requested =
                            queue_->claimed_batch_has_pause_request(batch.batch_id, lease_owner_);
                        if (!pause_requested) {
                            ++failed_count;
                            batch_interrupted = true;
                            if (batch_span)
                                batch_span->fail(pause_requested.error(), "claimed_batch_has_pause_request");
                            record_dispatch_error(pause_requested.error(), "claimed_batch_has_pause_request");
                            skipped_members += group_count - group_index;
                            break;
                        }
                        if (*pause_requested) {
                            skipped_members += group_count - group_index;
                            batch_interrupted = true;
                            if (batch_span)
                                batch_span->attribute("recode.task_queue.pause_interrupted_batch", true);
                            break;
                        }
                    }
                    const auto member_index = group_start + group_index;
                    auto& record = batch.tasks[member_index];
                    const core::OperationId task_operation_id = record.operation_id.empty()
                                                                    ? telemetry::make_operation_id()
                                                                    : core::OperationId{record.operation_id};
                    const auto start_context = telemetry::extract_context(record.traceparent, "", task_operation_id);
                    telemetry::ContextScope task_context_scope{start_context};
                    std::optional<telemetry::Span> start_span;
                    if (batch.tasks.size() > 1U) {
                        start_span.emplace("task_queue.batch_member.start", task_operation_id,
                                            telemetry::SpanKind::internal, "task_queue");
                        start_span->attribute("recode.task.id", record.task_id);
                        start_span->attribute("recode.task.kind", record.task_kind);
                        start_span->attribute("recode.task_queue.batch_id", batch.batch_id);
                        start_span->attribute("recode.task_queue.batch_member_index",
                                              static_cast<std::int64_t>(member_index));
                        start_span->attribute("recode.task_queue.start_group_size",
                                              static_cast<std::int64_t>(group_count));
                        start_span->attribute("recode.task_queue.start_group_transition_us", start_transition_us);
                    }
                    if (start_results[group_index] == TaskClaimStart::skipped) {
                        ++skipped_members;
                        if (start_span)
                            start_span->result("skipped");
                        continue;
                    }
                    if (start_span)
                        start_span->result("started");
                    ++started_members;
                    execute_claimed_task(record, stop, worker_index, batch, member_index, start_transition_us,
                                         pending_completions, completed_count, failed_count);
                    if (pending_completions.size() >= 50U)
                        settle_successful_batch(batch, pending_completions, completed_count, failed_count);
                }
                if (batch_interrupted)
                    break;
            }
            if (!pending_completions.empty())
                settle_successful_batch(batch, pending_completions, completed_count, failed_count);
            const auto release_started = std::chrono::steady_clock::now();
            const auto released = queue_->release_claim_batch(batch.batch_id, lease_owner_);
            const auto release_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                                std::chrono::steady_clock::now() - release_started)
                                                .count();
            if (!released) {
                if (batch_span)
                    batch_span->fail(released.error(), "release_task_claim_batch");
                record_dispatch_error(released.error(), "release_task_claim_batch");
            }
            if (batch_span) {
                const auto batch_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                                  std::chrono::steady_clock::now() - batch_started_at)
                                                  .count();
                const auto completed_in_batch = completed_count - completed_before_batch;
                const auto failed_in_batch = failed_count - failed_before_batch;
                const auto unvisited_members = batch.tasks.size() - visited_members;
                batch_span->attribute("recode.task_queue.batch_started_count",
                                      static_cast<std::int64_t>(started_members));
                batch_span->attribute("recode.task_queue.batch_skipped_count",
                                      static_cast<std::int64_t>(skipped_members));
                batch_span->attribute("recode.task_queue.batch_start_error_count",
                                      static_cast<std::int64_t>(start_errors));
                batch_span->attribute("recode.task_queue.batch_unvisited_count",
                                      static_cast<std::int64_t>(unvisited_members));
                batch_span->attribute("recode.task_queue.batch_completed_count",
                                      static_cast<std::int64_t>(completed_in_batch));
                batch_span->attribute("recode.task_queue.batch_failed_count",
                                      static_cast<std::int64_t>(failed_in_batch));
                batch_span->attribute("recode.task_queue.batch_release_succeeded", released.has_value());
                batch_span->attribute("recode.task_queue.batch_release_us", release_elapsed_us);
                batch_span->attribute("recode.task_queue.batch_elapsed_us", batch_elapsed_us);
                if (!released)
                    batch_span->result("release_failed");
                else if (!stop.stop_requested() && failed_in_batch == 0U)
                    batch_span->result("completed");
                else if (!stop.stop_requested())
                    batch_span->result("completed_with_failures");
                else
                    batch_span->result("interrupted");
                telemetry::log(telemetry::Severity::info, "task_queue", "Finished durable task batch",
                               std::array{telemetry::Field{"recode.task_queue.name", batch.tasks.front().queue_name},
                                          telemetry::Field{"recode.task.kind", batch.task_kind},
                                          telemetry::Field{"recode.task_queue.batch_id", batch.batch_id},
                                          telemetry::Field{"recode.task_queue.worker_index",
                                                           static_cast<std::int64_t>(worker_index)},
                                          telemetry::Field{"recode.task_queue.batch_member_count",
                                                           static_cast<std::int64_t>(batch.tasks.size())},
                                          telemetry::Field{"recode.task_queue.batch_started_count",
                                                           static_cast<std::int64_t>(started_members)},
                                          telemetry::Field{"recode.task_queue.batch_skipped_count",
                                                           static_cast<std::int64_t>(skipped_members)},
                                          telemetry::Field{"recode.task_queue.batch_start_error_count",
                                                           static_cast<std::int64_t>(start_errors)},
                                          telemetry::Field{"recode.task_queue.batch_unvisited_count",
                                                           static_cast<std::int64_t>(unvisited_members)},
                                          telemetry::Field{"recode.task_queue.batch_completed_count",
                                                           static_cast<std::int64_t>(completed_in_batch)},
                                          telemetry::Field{"recode.task_queue.batch_failed_count",
                                                           static_cast<std::int64_t>(failed_in_batch)},
                                          telemetry::Field{"recode.task_queue.batch_release_succeeded",
                                                           released.has_value()},
                                          telemetry::Field{"recode.task_queue.batch_release_us", release_elapsed_us},
                                          telemetry::Field{"recode.task_queue.batch_elapsed_us", batch_elapsed_us}});
            }
        }
        loop_span.attribute("recode.task_queue.claimed_count", static_cast<std::int64_t>(claimed_count));
        loop_span.attribute("recode.task_queue.completed_count", static_cast<std::int64_t>(completed_count));
        loop_span.attribute("recode.task_queue.failed_count", static_cast<std::int64_t>(failed_count));
        loop_span.result("stopped");
    }

    /// Runs one already-started task and settles its durable result independently from its batch siblings.
    void execute_claimed_task(const TaskRecord& record, std::stop_token stop, std::size_t worker_index,
                              const TaskClaimBatch& batch, std::size_t member_index,
                              std::int64_t start_transition_us,
                              std::vector<PendingCompletion>& pending_completions,
                              std::uint64_t& completed_count, std::uint64_t& failed_count) noexcept {
        const core::OperationId task_operation_id =
            record.operation_id.empty() ? telemetry::make_operation_id() : core::OperationId{record.operation_id};
        const auto task_context = telemetry::extract_context(record.traceparent, "", task_operation_id);
        telemetry::ContextScope task_context_scope{task_context};
        telemetry::Span task_span{"task_queue.execute", task_operation_id,
                                  telemetry::SpanKind::internal, "task_queue"};
        task_span.attribute("recode.task_queue.name", record.queue_name);
        task_span.attribute("recode.task.id", record.task_id);
        task_span.attribute("recode.task.kind", record.task_kind);
        task_span.attribute("recode.task.attempt", static_cast<std::int64_t>(record.attempt_count));
        task_span.attribute("recode.task_queue.worker_index", static_cast<std::int64_t>(worker_index));
        task_span.attribute("recode.task_queue.batch_id", batch.batch_id);
        task_span.attribute("recode.task_queue.batch_member_index", static_cast<std::int64_t>(member_index));
        task_span.attribute("recode.task_queue.batch_member_count", static_cast<std::int64_t>(batch.tasks.size()));
        task_span.attribute("recode.task_queue.estimated_member_work_units",
                            static_cast<std::int64_t>(record.estimated_work_units));
        task_span.attribute("recode.task_queue.batch_work_units", static_cast<std::int64_t>(batch.work_units));
        task_span.attribute("recode.task_queue.batch_work_unit_budget",
                            static_cast<std::int64_t>(batch.work_unit_budget));
        task_span.attribute("recode.task_queue.member_start_group_transition_us", start_transition_us);
        if (member_index == 0U) {
            task_span.attribute("recode.task_queue.claim_candidate_count",
                                static_cast<std::int64_t>(batch.candidate_count));
            task_span.attribute("recode.task_queue.claim_elapsed_us", batch.claim_elapsed_us);
            task_span.attribute("recode.task_queue.claim_mutex_wait_us", batch.mutex_wait_us);
            task_span.attribute("recode.task_queue.claim_readiness_query_us", batch.readiness_query_us);
            task_span.attribute("recode.task_queue.claim_candidate_query_us", batch.candidate_query_us);
            task_span.attribute("recode.task_queue.claim_transaction_us", batch.transaction_elapsed_us);
        }
        core::Result<TaskHandlerResult> result = std::unexpected(core::Error::make(
            core::DiagnosticCode::resource_unavailable, "Task handler did not return a result"));
        const auto handler_started = std::chrono::steady_clock::now();
        try {
            result = handler_(record, stop);
        } catch (const std::exception& error) {
            result = std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                      "Durable task handler threw an exception", error.what()));
        } catch (...) {
            result = std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                      "Durable task handler threw a non-standard exception"));
        }
        const auto handler_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                            std::chrono::steady_clock::now() - handler_started)
                                            .count();
        task_span.attribute("recode.task_queue.handler_elapsed_us", handler_elapsed_us);
        if (result) {
            if (result->queue_state_recorded) {
                task_span.attribute("recode.task_queue.settlement_owner", "handler");
                task_span.attribute("recode.task_queue.settlement_elapsed_us", std::int64_t{0});
                if (!result->yielded)
                    ++completed_count;
                task_span.result(result->yielded ? "yielded"
                                                 : result->result_key == "superseded" ? "superseded"
                                                                                      : "completed_atomically");
                return;
            }
            task_span.attribute("recode.task_queue.settlement_owner", "dispatcher_batch");
            task_span.attribute("recode.task_queue.settlement_deferred", true);
            task_span.result("handler_succeeded_pending_batch_settlement");
            pending_completions.push_back(
                {TaskCompletion{record.task_id, record.active_run_id, std::move(result->result_key)}, member_index});
            return;
        }
        const bool retryable = result.error().code != core::DiagnosticCode::invalid_argument &&
                               result.error().code != core::DiagnosticCode::unsupported &&
                               result.error().code != core::DiagnosticCode::generation_failed;
        const auto exponent = std::min<std::uint32_t>(record.attempt_count > 0U ? record.attempt_count - 1U : 0U,
                                                       8U);
        const auto retry_delay = std::chrono::milliseconds{250} * (std::uint64_t{1} << exponent);
        // Coordinator pages remain retryable while migration work advances in bounded durable steps.
        const auto maximum_attempts = record.task_kind == "source_refresh" ? 1000U : 5U;
        auto failure_message = result.error().message;
        if (!result.error().remediation.empty()) {
            if (!failure_message.empty())
                failure_message += ": ";
            failure_message += result.error().remediation;
        }
        task_span.attribute("recode.task_queue.settlement_owner", "dispatcher");
        std::optional<telemetry::Span> settlement_span;
        if (batch.tasks.size() > 1U) {
            settlement_span.emplace("task_queue.batch_member.settlement", task_operation_id,
                                     telemetry::SpanKind::internal, "task_queue");
            settlement_span->attribute("recode.task.id", record.task_id);
            settlement_span->attribute("recode.task.kind", record.task_kind);
            settlement_span->attribute("recode.task_queue.batch_id", batch.batch_id);
            settlement_span->attribute("recode.task_queue.batch_member_index",
                                       static_cast<std::int64_t>(member_index));
        }
        const auto settlement_started = std::chrono::steady_clock::now();
        const auto failed = queue_->fail(record.task_id, record.active_run_id, lease_owner_, failure_message,
                                         retryable, maximum_attempts, retry_delay);
        const auto settlement_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                               std::chrono::steady_clock::now() - settlement_started)
                                               .count();
        task_span.attribute("recode.task_queue.settlement_elapsed_us", settlement_elapsed_us);
        if (settlement_span) {
            settlement_span->attribute("recode.task_queue.elapsed_us", settlement_elapsed_us);
            settlement_span->result(failed ? "retry_scheduled" : "failed");
        }
        if (failed) {
            const bool terminal_failure = !retryable || record.attempt_count >= maximum_attempts;
            if (record.attempt_count == 1U || terminal_failure) {
                if (failure_message.size() > 2048U)
                    failure_message.resize(2048U);
                telemetry::log_required(
                    terminal_failure ? telemetry::Severity::error : telemetry::Severity::warning,
                    "task_queue",
                    terminal_failure ? "Durable task failed" : "Durable task failed; retry scheduled",
                    std::array{telemetry::Field{"recode.task.id", record.task_id},
                               telemetry::Field{"recode.task.queue", record.queue_name},
                               telemetry::Field{"recode.task.kind", record.task_kind},
                               telemetry::Field{"recode.task.function_id", record.function_identity},
                               telemetry::Field{"recode.task.deduplication_key", record.deduplication_key},
                               telemetry::Field{"recode.task.attempt", static_cast<std::int64_t>(record.attempt_count)},
                               telemetry::Field{"recode.task.retryable", retryable},
                               telemetry::Field{"recode.task.terminal_failure", terminal_failure},
                               telemetry::Field{"recode.error.code",
                                                std::string{core::diagnostic_code_name(result.error().code)}},
                               telemetry::Field{"recode.error.message", failure_message}});
            }
        } else {
            record_dispatch_error(failed.error(), "record a task handler failure");
        }
        ++failed_count;
        if (!failed)
            task_span.fail(failed.error(), "record_failure");
        else
            task_span.fail(result.error(), retryable ? "retry_scheduled" : "terminal_failure");
    }

    /// Flushes up to fifty successful handlers through one queue transaction, with per-task fallback on conflict.
    void settle_successful_batch(const TaskClaimBatch& batch, std::vector<PendingCompletion>& pending,
                                 std::uint64_t& completed_count, std::uint64_t& failed_count) noexcept {
        if (pending.empty())
            return;
        telemetry::Span settlement_span{"task_queue.batch.settlement", telemetry::current_operation_id(),
                                        telemetry::SpanKind::internal, "task_queue"};
        settlement_span.attribute("recode.task_queue.name", queue_name_);
        settlement_span.attribute("recode.task_queue.batch_id", batch.batch_id);
        settlement_span.attribute("recode.task.kind", batch.task_kind);
        settlement_span.attribute("recode.task_queue.settlement_count",
                                  static_cast<std::int64_t>(pending.size()));
        const auto started_at = std::chrono::steady_clock::now();
        core::Result<void> settled;
        if (pending.size() == 1U) {
            const auto& completion = pending.front().completion;
            settled = queue_->complete(completion.task_id, completion.run_id, lease_owner_, completion.result_key);
        } else {
            std::vector<TaskCompletion> completions;
            completions.reserve(pending.size());
            for (const auto& member : pending)
                completions.push_back(member.completion);
            settled = queue_->complete_batch(completions, lease_owner_);
        }
        const auto elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                    std::chrono::steady_clock::now() - started_at)
                                    .count();
        settlement_span.attribute("recode.task_queue.settlement_elapsed_us", elapsed_us);
        std::size_t fallback_count{};
        std::size_t fallback_failure_count{};
        if (!settled && pending.size() > 1U) {
            settlement_span.attribute("recode.task_queue.settlement_fallback", true);
            // A concurrent edit may supersede one run. Retry members independently so one stale lease does not keep
            // unrelated successful siblings running or roll back their durable task history.
            for (const auto& member : pending) {
                const auto& record = batch.tasks[member.member_index];
                const auto& completion = member.completion;
                const auto operation_id = record.operation_id.empty()
                                              ? telemetry::make_operation_id()
                                              : core::OperationId{record.operation_id};
                telemetry::ContextScope task_context_scope{
                    telemetry::extract_context(record.traceparent, "", operation_id)};
                telemetry::Span member_span{"task_queue.batch_member.settlement", operation_id,
                                            telemetry::SpanKind::internal, "task_queue"};
                member_span.attribute("recode.task.id", record.task_id);
                member_span.attribute("recode.task.kind", record.task_kind);
                member_span.attribute("recode.task_queue.batch_id", batch.batch_id);
                member_span.attribute("recode.task_queue.batch_member_index",
                                      static_cast<std::int64_t>(member.member_index));
                const auto member_started = std::chrono::steady_clock::now();
                const auto individual = queue_->complete(completion.task_id, completion.run_id, lease_owner_,
                                                         completion.result_key);
                const auto member_elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
                                                std::chrono::steady_clock::now() - member_started)
                                                .count();
                member_span.attribute("recode.task_queue.elapsed_us", member_elapsed);
                if (individual) {
                    ++completed_count;
                    ++fallback_count;
                    member_span.result("completed_individually_after_batch_conflict");
                } else {
                    ++failed_count;
                    ++fallback_failure_count;
                    member_span.fail(individual.error(), "complete_task_fallback");
                    record_dispatch_error(individual.error(), "complete_task_fallback");
                }
            }
        } else if (settled) {
            completed_count += pending.size();
        } else {
            ++failed_count;
            record_dispatch_error(settled.error(), "complete_task");
        }
        if (settled) {
            for (const auto& member : pending) {
                const auto& record = batch.tasks[member.member_index];
                const auto operation_id = record.operation_id.empty()
                                              ? telemetry::make_operation_id()
                                              : core::OperationId{record.operation_id};
                telemetry::ContextScope task_context_scope{
                    telemetry::extract_context(record.traceparent, "", operation_id)};
                telemetry::Span member_span{"task_queue.batch_member.settlement", operation_id,
                                            telemetry::SpanKind::internal, "task_queue"};
                member_span.attribute("recode.task.id", record.task_id);
                member_span.attribute("recode.task.kind", record.task_kind);
                member_span.attribute("recode.task_queue.batch_id", batch.batch_id);
                member_span.attribute("recode.task_queue.batch_member_index",
                                      static_cast<std::int64_t>(member.member_index));
                member_span.attribute("recode.task_queue.batch_group_settlement_elapsed_us", elapsed_us);
                member_span.result(pending.size() == 1U ? "completed_individually" : "completed_in_group");
            }
        }
        settlement_span.attribute("recode.task_queue.settlement_fallback_count",
                                  static_cast<std::int64_t>(fallback_count));
        settlement_span.attribute("recode.task_queue.settlement_fallback_failure_count",
                                  static_cast<std::int64_t>(fallback_failure_count));
        settlement_span.result(settled ? "completed"
                                       : pending.size() > 1U && fallback_failure_count == 0U
                                             ? "completed_with_fallbacks"
                                             : "failed");
        if (!settled && fallback_failure_count != 0U)
            settlement_span.fail(settled.error(), "complete_batch");
        pending.clear();
    }

    /// Waits for this idle slot's turn in the rotating worker order before it attempts a durable claim.
    /// @param stop Cooperative lifecycle signal that wakes the selector during shutdown.
    /// @param worker_index Slot requesting permission to perform one claim attempt.
    /// @return True after the slot becomes next among currently waiting workers; false after shutdown or selector timeout.
    [[nodiscard]] bool acquire_claim_slot(std::stop_token stop, std::size_t worker_index) {
        std::unique_lock lock{claim_mutex_};
        worker_available_[worker_index] = true;
        claim_condition_.notify_all();
        const auto selected = claim_condition_.wait_for(lock, stop, poll_interval_, [this, worker_index, stop] {
            if (stop.stop_requested())
                return true;
            for (std::size_t distance = 0U; distance < worker_count_; ++distance) {
                const auto candidate = (claim_cursor_ + distance) % worker_count_;
                if (worker_available_[candidate])
                    return candidate == worker_index;
            }
            return false;
        });
        if (stop.stop_requested()) {
            worker_available_[worker_index] = false;
            return false;
        }
        if (!selected) {
            // A timed-out slot is no longer waiting for the selector; keeping it marked available can make other
            // workers wait for a claim turn owned by a thread that has already left this condition variable.
            worker_available_[worker_index] = false;
            claim_condition_.notify_all();
            return false;
        }
        worker_available_[worker_index] = false;
        claim_cursor_ = (worker_index + 1U) % worker_count_;
        claim_condition_.notify_all();
        return true;
    }

    /// Removes an idle slot from the selector before it sleeps because its claim attempt found no task or failed.
    /// @param worker_index Slot whose claim attempt ended without starting a handler.
    void release_claim_slot(std::size_t worker_index) noexcept {
        {
            std::scoped_lock lock{claim_mutex_};
            worker_available_[worker_index] = false;
        }
        claim_condition_.notify_all();
    }

    /// Waits only when no task is immediately claimable so durable work remains bounded in SQLite.
    /// @param stop Cooperative shutdown token that wakes the wait before the next claim.
    /// @param maximum_wait Maximum idle delay before external producers or retry timers are rechecked.
    void wait_for_wake(std::stop_token stop, std::chrono::milliseconds maximum_wait = std::chrono::milliseconds{0}) {
        const auto observed_generation = wake_generation_.load(std::memory_order_acquire);
        std::unique_lock lock{wake_mutex_};
        wake_condition_.wait_for(lock, stop,
                                 maximum_wait.count() > 0 ? maximum_wait : poll_interval_,
                                 [this, observed_generation] {
            return wake_generation_.load(std::memory_order_acquire) != observed_generation;
        });
    }

    /// Emits a bounded diagnostic for dispatcher storage failures without including task payloads.
    /// @param error Storage or state-transition diagnostic returned by the durable queue.
    /// @param stage Fixed lifecycle stage that identifies the failed queue operation.
    void record_dispatch_error(const core::Error& error, std::string_view stage) const {
        telemetry::log_diagnostic(telemetry::Severity::error, "task_queue",
                                  "Durable task dispatcher could not " + std::string(stage), error);
    }

    /// Emits one dispatcher-idle diagnostic on state changes and at most once per 15 seconds otherwise.
    void record_idle_state(std::string_view state, std::size_t worker_index) {
        const auto now = std::chrono::steady_clock::now();
        {
            std::scoped_lock lock{idle_telemetry_mutex_};
            if (state == last_idle_state_ && now - last_idle_report_ < std::chrono::seconds{15})
                return;
            last_idle_state_ = state;
            last_idle_report_ = now;
        }
        telemetry::Span span{"task_queue.dispatcher_idle", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "task_queue"};
        const auto counts = queue_->counts(queue_name_);
        span.attribute("recode.task_queue.name", queue_name_);
        span.attribute("recode.task_queue.session_id", session_id_);
        span.attribute("recode.task_queue.worker_index", static_cast<std::int64_t>(worker_index));
        span.attribute("recode.task_queue.dispatcher.idle_state", state);
        span.attribute("recode.task_queue.counts_available", counts.has_value());
        if (counts) {
            span.attribute("recode.task_queue.pending_count", static_cast<std::int64_t>(counts->pending));
            span.attribute("recode.task_queue.running_count", static_cast<std::int64_t>(counts->running));
            span.attribute("recode.task_queue.retry_wait_count", static_cast<std::int64_t>(counts->retry_wait));
            span.attribute("recode.task_queue.paused_count", static_cast<std::int64_t>(counts->paused));
            span.attribute("recode.task_queue.active_worker_count",
                           static_cast<std::int64_t>(counts->active_workers));
        } else {
            span.attribute("recode.task_queue.counts_error", counts.error().message);
        }
        span.result(state);
        if (counts) {
            telemetry::log(telemetry::Severity::info, "task_queue", "Durable task dispatcher is idle",
                           std::array{telemetry::Field{"recode.task_queue.name", queue_name_},
                                      telemetry::Field{"recode.task_queue.session_id", session_id_},
                                      telemetry::Field{"recode.task_queue.worker_index",
                                                       static_cast<std::int64_t>(worker_index)},
                                      telemetry::Field{"recode.task_queue.dispatcher.idle_state",
                                                       std::string{state}},
                                      telemetry::Field{"recode.task_queue.pending_count",
                                                       static_cast<std::int64_t>(counts->pending)},
                                      telemetry::Field{"recode.task_queue.running_count",
                                                       static_cast<std::int64_t>(counts->running)},
                                      telemetry::Field{"recode.task_queue.retry_wait_count",
                                                       static_cast<std::int64_t>(counts->retry_wait)},
                                      telemetry::Field{"recode.task_queue.paused_count",
                                                       static_cast<std::int64_t>(counts->paused)},
                                      telemetry::Field{"recode.task_queue.active_worker_count",
                                                       static_cast<std::int64_t>(counts->active_workers)}});
        } else {
            telemetry::log_diagnostic(telemetry::Severity::warning, "task_queue",
                                      "Durable task dispatcher could not read queue counts while idle",
                                      counts.error());
        }
    }

    /// Durable store that owns the claim/lease/status state machine.
    std::shared_ptr<SqliteTaskQueue> queue_;
    /// Queue name whose concurrency and priority policy are applied by claims.
    std::string queue_name_;
    /// Live project identity used to keep gated work from other still-active sessions closed.
    std::string session_id_;
    /// Unique session owner token required for every completion or failure transition.
    std::string lease_owner_;
    /// Registered executor for the durable kinds supported by this dispatcher.
    Handler handler_;
    /// Idle poll bound for durable inserts performed by another process or session.
    std::chrono::milliseconds poll_interval_;
    /// Shared idle-state limiter prevents one event per polling worker or poll interval.
    std::mutex idle_telemetry_mutex_;
    std::string last_idle_state_;
    std::chrono::steady_clock::time_point last_idle_report_{};
    /// Protects thread start, move-out, and join ownership from concurrent lifecycle calls.
    std::mutex lifecycle_mutex_;
    /// Remains false while startup replays authoritative events and rebuilds the disposable projection.
    bool dispatch_enabled_{};
    /// Configured maximum number of independent in-flight handlers for this lane.
    std::size_t worker_count_{1U};
    /// Owns one durable queue heartbeat independently from potentially long-running worker calls.
    std::jthread heartbeat_thread_;
    /// Owns the configured bounded number of task execution slots.
    std::vector<std::jthread> worker_threads_;
    /// Separates condition-variable wait state from lifecycle ownership.
    std::mutex wake_mutex_;
    /// Wakes the loop on shutdown or a local enqueue/gate release notification.
    std::condition_variable_any wake_condition_;
    /// Monotonic wake count prevents a notification racing with the beginning of an idle wait from being lost.
    std::atomic_uint64_t wake_generation_{};
    /// Protects the available worker set and next round-robin claim position.
    std::mutex claim_mutex_;
    /// Wakes idle slots after a claim turn changes, queue mutation, dispatch enable, or shutdown.
    std::condition_variable_any claim_condition_;
    /// Worker slots currently waiting for their round-robin turn inside the claim selector.
    std::vector<bool> worker_available_;
    /// First slot considered by the next round-robin claim selection.
    std::size_t claim_cursor_{};
};

} // namespace recode::runtime::task_queue
