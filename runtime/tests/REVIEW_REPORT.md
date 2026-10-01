# Test Coverage Review: runtime/tests

## Review Metadata

- [x] **Scope:** runtime/tests, its CMake registration, test sources, fixtures, and the architecture commits 778c5d87ad and 3c123d1fda.
- [x] **Date:** 2026-09-16.
- [x] **Reviewer:** Kilo, independent test-coverage review.
- [x] **Assumptions:** Existing green tests are regression coverage, not proof of complete architecture behavior. Generated `build` directories are excluded.

## Inventory

- [x] Existing files: CMakeLists.txt, README.md, runtime_tests.cppm.
- [x] CMake registration and nearby target ownership inspected.

## Findings: Critical

### No findings

No missing test was classified as critical in this directory. Runtime lifetime gaps are tracked in the root report.

## Findings: High

### TEST-RUNTIME_TESTS-HIGH-001: Runtime failure and concurrency contracts are not tested

- [ ] **Remediation status:** Open.
- **Affected component:** runtime/tests.
- **Source references:** runtime_tests.cppm. CMake registration is in `../CMakeLists.txt` where present.
- **Technical evidence:** Successful worker execution, replay, checksum rejection, and trigger coalescing are covered, but queued-task destruction, shutdown, subscriber exceptions, SQLite failure, and atomic multi-event commits are absent.
- **Expected behavior:** The suite proves the component contract through valid, invalid, failure, and runtime-composed cases.
- **Actual behavior:** Successful worker execution, replay, checksum rejection, and trigger coalescing are covered, but queued-task destruction, shutdown, subscriber exceptions, SQLite failure, and atomic multi-event commits are absent.
- **Impact:** Important regressions can pass the focused suite.
- **Failure scenario:** A future change breaks the listed contract while preserving current happy-path fixtures.
- **Root cause:** Coverage was migrated around the successful path without the required failure/contract scenarios.
- **Recommended fix:** Add the required tests below to a deterministic CTest target.
- **Regression risks:** New fixtures and fault injection must remain deterministic and CI-safe.
- **Relevant validation:** Full CTest currently passes 49/49, but does not exercise this gap.

#### Required tests

- [ ] Blocked-worker service destruction and shutdown race.
- [ ] Mixed-validity batch and SQLite fault-injection rollback.
- [ ] Throwing subscriber and context/task cancellation identity.

## Findings: Medium

### No medium-severity test gap identified

## Findings: Low

### No low-severity test gap identified

## Verified Strengths

- [x] Existing test sources and fixtures remain available in this directory.
- [x] CMake/CTest ownership was inspected.
- [x] Full CTest currently reports 49/49 passing tests.

## Reviewed Areas With No Findings

- [x] Existing successful-path assertions.
- [x] Existing fixture path ownership.
- [x] Existing CMake/CTest registration where present.

## Validation Results

- [x] Test source and CMake registration inspected.
- [x] `ctest --test-dir build --output-on-failure`: 49/49 passed.
- [x] `git diff --check`: passed for implementation commits.
- [ ] No tests were added by this review.

## Unresolved Questions And Residual Risks

- [ ] Required tests above must be assigned to deterministic CTest targets and fixture owners.
- [ ] Cross-directory integration gaps may require shared fake services and fault-injection helpers.

## Follow-Up Decision

- [ ] Implement the listed missing tests before treating this directory coverage as complete.
- [ ] No source or test implementation changes were authorized.

## Worker-Pool Capacity Regression Self-Review (2026-09-26)

- [x] Scope confirmed: one-slot queue backpressure and wakeup test in [`runtime_tests.cppm`](runtime_tests.cppm).
- [x] Reviewer: Kilo, implementation self-review. Reviewed diff: uncommitted changes against `33c23a7` on `re/batch-decomp`.
- [x] Assumptions: the single worker is held by a test barrier while the only queue slot is occupied; a capacity waiter must remain blocked until dequeue.
- [x] Test inspection: the test observes the blocked-producer count before releasing the worker, then checks all task results and uses bounded waits for cleanup.
- [x] Implementation inspection: the worker condition and producer capacity condition are distinct; dequeue notifies one producer and shutdown notifies all waiters.
- [x] Areas not inspected: simultaneous full-queue producers across multiple projects.

### Findings By Severity

#### critical
- [x] No findings in this diff.

#### high
- [x] No findings in this diff.

#### medium
- [x] No findings in this diff.

#### low
- [x] No findings in this diff.

### Verified Strengths And Reviewed Areas

- [x] The regression distinguishes waiting on a full queue from submitting only after a slot becomes available.
- [x] Failure paths release the blocked worker and join the producer before returning.
- [x] Existing worker priority/context tests remain unchanged.

### Validation Results

- [x] `build.bat runtime` passed after this change; `recode_runtime_tests` passed in 0.17 seconds (0.52 seconds total CTest).
- [x] The final primary `NEW\build.bat all` validation is required by the integration task.
- [x] `git diff --check` passed.

### Unresolved Questions And Residual Risks

- [x] The test covers one blocked producer and one worker; multi-producer contention is not stress-tested.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs from this diff are proposed for remediation.

---

# Runtime Test Changes Review

## Review Scope

- [x] Scope confirmed: working-tree diff against `HEAD` on 2026-10-01 for the worker-pool shutdown regression case in [`runtime_tests.cppm`](runtime_tests.cppm).
- [x] Reviewer: Codex. Assumption: accepted queued tasks must drain during shutdown while new submissions are rejected.
- [x] Source and fixture inspected: test setup and assertions for active, queued, and post-shutdown work.
- [x] Test inspection status: changed case inspected; full runtime suite also ran in the final all-target validation.
- [x] Validation status: final full build/test passed.
- [x] Areas not inspected: other unchanged runtime tests.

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

- [x] The case coordinates worker entry with a promise/future instead of relying on timing sleeps.
- [x] Assertions cover rejection after shutdown and deterministic completion of already accepted queue items.
- [x] The test contains an intent comment explaining the lifecycle contract.

## Reviewed Areas With No Findings

- [x] Synchronization and future assertions match the worker-pool drain contract.

## Validation Results

- [x] `build.bat runtime --test` passed after the test was added.
- [x] `build.bat all --test` passed 56/56 CTest entries; log: [`../../build/refactor_all_test.log`](../../build/refactor_all_test.log).

## Unresolved Questions

- [ ] None for this test change; broader worker ownership tasks remain in [`../../REFACTOR.md`](../../REFACTOR.md).

## Residual Risks

- [x] Scheduler fairness and stress behavior remain outside the scope of this deterministic shutdown regression case.

## Follow-up Decision

- [x] No finding IDs require remediation. Retain the deterministic shutdown case as worker-pool behavior evolves.

## Phase 2 SQLite Contract Test Review (2026-10-01)

### Review Scope

- [x] Scope confirmed: [runtime_tests.cppm](runtime_tests.cppm) SQLite statement contract case and its relationship to the new [../storage/sqlite/statement.cppm](../storage/sqlite/statement.cppm).
- [x] Reviewer/date: Codex implementation self-review, 2026-10-01.
- [x] Assumptions: tests use a temporary SQLite project path and the connection wrapper removes/owns its database resources per existing test conventions.
- [x] Test/source inspected: empty string round-trip, invalid bind count, constraint step error, and no-row scalar diagnostic assertions.
- [x] Validation: runtime focused suite passed after the diagnostic correction; clean all-target CTest passed 56/56.
- [x] Areas not inspected: no unrelated runtime worker/project test cases were changed.

### Findings

#### critical

- [x] No findings; no remediation items.

#### high

- [x] No findings; no remediation items.

#### medium

- [x] No findings; no remediation items.

#### low

- [x] No findings; no remediation items.

### Verified Strengths and Reviewed Areas With No Findings

- [x] The contract test exercises real SQLite rather than mocking bind/step behavior.
- [x] Failure assertions check diagnostics and verify resources are finalized/usable through subsequent queries.
- [x] The test documents the runtime behavior it protects.

### Validation and Residual Risks

- [x] `build.bat all --clean --test`: passed 56/56.
- [x] `git diff --check`: passed.
- [ ] Higher-level event-family and reopen/replay persistence contracts remain separately tracked under storage.

### Final Follow-up Decision

- [x] No critical, high, or medium finding IDs are proposed for remediation.
