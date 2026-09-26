# Review Report: Bounded Worker-Pool Submission

## Review Metadata

- [x] Scope confirmed: worker count/capacity accessors and optional queue-capacity waiting in [`worker_pool.cppm`](worker_pool.cppm).
- [x] Date: 2026-09-26.
- [x] Reviewer: Kilo, implementation self-review.
- [x] Reviewed diff: uncommitted changes against `33c23a7` on `re/batch-decomp`.
- [x] Assumptions: only orchestration callers use capacity waiting; the batch path submits from the RPC/session caller, never from a pool worker.
- [x] Source inspected: queue capacity predicate, dequeue notifications, pool shutdown, task submission, and batch caller.
- [x] Tests inspected: project test submits multiple bounded waves through a two-worker runtime.
- [x] Areas not inspected: stress under multiple simultaneous projects with a saturated global queue.

## Findings By Severity

### critical
- [x] No findings.

### high
- [x] No findings.

### medium
- [x] No findings.

### low
- [x] No findings.

## Verified Strengths

- [x] Non-batch submissions retain the existing nonblocking queue-full behavior.
- [x] Batch-only waiting uses the pool condition and exits when the pool is stopping.
- [x] Worker and queue-capacity values are stable and expose the actual configured bounds.

## Reviewed Areas With No Findings

- [x] Task promise/future ownership.
- [x] Priority ordering and worker-loop dequeue.
- [x] Shutdown notification of blocked submitters.
- [x] Separate worker and producer condition variables avoid waking idle workers to notify capacity waiters.

## Validation Results

- [x] `build.bat project`, `build.bat rpc`, and `build.bat decompiler` passed.
- [x] `build.bat runtime` passed the saturated-capacity wakeup regression; the full task suite passed before this final wakeup refinement.
- [x] `tidy.bat runtime --check` skipped module consumers; `git diff --check` passed.
- [x] `build.bat all`: full build passed; 56/56 CTest targets passed in 355.64 seconds.

## Unresolved Questions And Residual Risks

- [x] The waiting flag is intentionally used only by the external batch orchestrator; worker-thread use is not a supported path.
- [x] [`runtime_tests.cppm`](../tests/runtime_tests.cppm) exercises a one-slot full queue, observes the waiting producer, releases one worker slot, and verifies the deferred task completes.

## Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs are proposed for remediation.
