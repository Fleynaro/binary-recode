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

---

# Worker Pool Change Review

## Review Scope

- [x] Scope confirmed: working-tree diff against `HEAD` on 2026-10-01 for the shutdown/destructor contract comment in [`worker_pool.cppm`](worker_pool.cppm).
- [x] Reviewer: Codex. Assumption: shutdown rejects new work and drains tasks already accepted by the bounded queue.
- [x] Source inspected: destructor/shutdown implementation and test-owned synchronization.
- [x] Tests inspected: [`../tests/runtime_tests.cppm`](../tests/runtime_tests.cppm), including `WorkerPoolShutdownDrainsAcceptedQueue`.
- [x] Validation status: final complete build/test passed.
- [x] Areas not inspected: unrelated worker scheduling/cancellation internals.

## Findings

### Critical

No findings.

### High

No findings.

### Medium

No findings.

### Low

No findings.

## Verified Strengths

- [x] The updated comment describes the implemented drain behavior rather than claiming queued work is discarded.
- [x] A deterministic test exercises active work, pending accepted work, post-shutdown rejection, and completion ordering.

## Reviewed Areas With No Findings

- [x] The implementation change is documentation-only; the added runtime test validates the existing shutdown behavior.

## Validation Results

- [x] `build.bat runtime --test` passed after adding the regression case.
- [x] `build.bat all --test` passed 56/56 CTest entries; log: [`../../build/refactor_all_test.log`](../../build/refactor_all_test.log).

## Unresolved Questions

- [ ] Broader runtime worker refactoring remains tracked in [`../../REFACTOR.md`](../../REFACTOR.md).

## Residual Risks

- [x] Long-running tasks still determine shutdown latency by design; this change did not alter that behavior.

## Follow-up Decision

- [x] No finding IDs require remediation. Preserve the shutdown behavior test as the pool implementation is reorganized.
