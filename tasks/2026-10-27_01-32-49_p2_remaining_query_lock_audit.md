# P2 Remaining Query-Lock and Residency Audit

## Task Statement

Continue the full Program Semantic Model implementation by auditing the still-open P2 requirements in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. Identify a concrete high-impact remaining path that can still reload or retain unbounded Global DFG bodies under the service-state lock or inflate whole-build residency, implement the next correct bounded/lock-releasing improvement, add focused regression coverage, and update the design log and module documentation. Preserve the complete PSM goal; this task increment does not close P2 or the overall objective.

## Execution Timeline

- 2026-10-27 01:32:49 UTC: Created this report and began comparing P2's open requirements with the current implementation.
- 2026-10-27 01:34 UTC: Reconfirmed that the target branch is `re/global-isolated-dfg`, that the current worktree had no source changes at task start, and that neither SQLite nor file renames were part of the current diff. Audited direct `acquire_by_key` call sites and nested resolver paths; public root acquisitions happen before the service lock, and recursive cold acquisitions route through helpers that unlock and revalidate. Optional no-lock branches use resident-only lookup.
- 2026-10-27 01:38 UTC: Found `work.reserve(inventory.revision_guard.size())` ignored `maximum_functions`, allocating `FunctionWork` descriptor capacity for an unselected inventory tail. Changed reservation to `min(inventory_rows, maximum_functions)` and exposed actual capacity in the handoff span/log.
- 2026-10-27 01:40-01:46 UTC: Added a regression with a two-function inventory and one-function limit. The first filtered build passed, then span/log parity was added and the filtered build was rerun; both targeted validations passed.
- 2026-10-27 01:47-02:01 UTC: Measured system headroom before attempting the opt-in 200,000-function dense test. Its built-in gate correctly skipped at 21.6 GiB available commit versus 24 GiB required. Ran the non-dense 200,000-function high-fan-in test instead; both registered CTest targets passed, and the generated report recorded 200,000 functions, 400,000 operations, 199,999 call contexts, and a 4.76 GB private-memory peak.

## Implementation Details

- In [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm), reserve `FunctionWork` descriptors only up to `min(inventory.revision_guard.size(), policy.maximum_functions)`. Full builds retain the same descriptor count; partial-prefix builds no longer preallocate for omitted functions.
- The `class_recovery.compact_graph_handoff` span and its lifecycle log now expose `function_work_capacity_rows`, so the actual retained fixed descriptor capacity is observable.
- In [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm), `ClassRecoveryResidencyTest.FunctionBudgetBoundsWorkDescriptorReservation` builds two functions with a one-function limit, checks the partial model, and checks the same one-row capacity in both span and log.
- Updated [class-recovery README](../services/class-recovery/README.md), [test README](../services/class-recovery/tests/README.md), and the P2 design log to document the bounded-prefix behavior and the remaining whole-build residency gap.
- A source-level query-lock audit found no additional direct cold body reload under the Global DFG service lock: public roots acquire before locking, and nested paths either use the lock-release/revalidation handoff or resident-only lookup. This does not replace broader concurrent multi-target and cancellation regression coverage.
- The 200,000-function sparse high-fan-in report was checked after its snapshot-VERIFY run. Its completeness/counts agree with the test's whole-model assertions; it is a useful full-function-count measurement but does not represent the disabled 10-million-operation density tier.

## Problems and Resolutions

- The first documentation patch used context that did not match the wrapped Markdown lines and was rejected without changing files. Re-read the exact surrounding lines and applied a narrower patch successfully.
- The first targeted build forced a broad C++ module/test rebuild after CMake reconfiguration. It passed; adding structured-log parity after that first pass required a second incremental rebuild, which also passed.
- SQLite appeared in the audit because repository-wide `AGENTS.md` contains SQLite projection performance rules. No SQLite dependency or implementation was added or changed for this P2 increment.
- No file rename occurred. The only uncommitted source/documentation files were additions/modifications in the target Class Recovery worktree.

## Validation

- `git diff --check` — passed; Git emitted only its existing LF-to-CRLF working-copy notices for edited files.
- `services/class-recovery/build.bat class_recovery --test --gtest_filter=ClassRecoveryResidencyTest.FunctionBudgetBoundsWorkDescriptorReservation --snapshot-mode=VERIFY` — run twice; both builds completed successfully and registered CTest targets passed 2/2 (first run 0.26 s CTest time; second run 0.15 s). The first run rebuilt 83 Ninja actions after reconfiguration; the second rebuilt 35 actions.
- `build/services/class-recovery/tests/class_recovery_tests.exe --gtest_filter=ClassRecoveryResidencyTest.FunctionBudgetBoundsWorkDescriptorReservation` — run twice; 1/1 GoogleTest passed each time (10 ms, then 9 ms).
- `build/services/class-recovery/tests/class_recovery_tests.exe --gtest_also_run_disabled_tests --gtest_filter=ClassRecoveryScale.DISABLED_TwoHundredThousandFunctionInventoryKeepsRepresentativeOperationDensity` — ran once and was intentionally skipped by its resource guard: `GlobalMemoryStatusEx` reported 23,210,442,752 bytes (21.6 GiB) available commit, below the required 24 GiB.
- `services/class-recovery/build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsPerCallContexts --snapshot-mode=VERIFY` — run once; CTest passed 2/2 in 456.73 s (main Class Recovery target 456.63 s, loader-identity target 0.06 s). The build reconfigured and rebuilt 80 Ninja actions. Generated paired reports matched snapshots. The ignored build artifact [performance measurement](../build/test-reports/class_recovery/performance/TwoHundredThousandFunctionInventory.performance.md) recorded 200,000 functions, 400,000 operations, a 955,466,253-byte detached-projection estimate, a 4,757,807,104-byte private peak, and a 4,472,975,360-byte working-set peak.
- No complete Class Recovery suite or dense 200,000-function / 10-million-operation run was completed in this increment. The latter remains a required opt-in scale gate and was skipped by its explicit memory-headroom guard.

## Performance and Process Reflection

- Elapsed wall-clock time: approximately 30 minutes, from 01:32:49 to 02:02:34 UTC.
- Build/test commands consumed approximately 21 minutes 55 seconds total: two focused VERIFY builds (about 4 minutes 23 seconds and 3 minutes), the 200k VERIFY build plus stress test (about 14 minutes 31 seconds, including a 456.73-second CTest run), and under 20 ms total for direct focused GoogleTest executions. Investigation and editing accounted for approximately 7 minutes 50 seconds.
- The first C++ module build reconfigured broadly and compiled 83 Ninja actions; the second filtered build compiled 35; the 200k validation reconfigured again and compiled 80. This repeated reconfiguration/rebuild was the largest process cost. Build outputs also reported the repository's pre-existing `sqlite3` vcpkg package; no SQLite dependency or implementation was changed here.
- The one-function regression used a narrow filter. The 200k high-fan-in test was run because it supplies required scale evidence and fits current headroom; the dense tier was attempted only far enough to verify its explicit guard, which skipped it safely. A full suite was not repeated because the change is isolated and the 200k targeted workload was already much more expensive than the focused regression.
- One documentation-context mismatch cost under a minute. The second filtered build was needed because structured-log parity was added after the first successful build; batching code, span/log, test, and documentation edits before building would save about three minutes. No parallel-agent or cross-worktree conflicts occurred.

## Final Outcome

- The partial-build descriptor reservation now honors `maximum_functions`, with matching span/log telemetry and a passing regression. The direct source audit found no additional cold body acquisition that blocks under the Global DFG service-state lock. The sparse 200k high-fan-in integration test also passed and produced a reviewed performance artifact.
- P2 remains open: accepted `FunctionWork` graph projections and other cross-stage facts still scale with the full accepted corpus, and broader multi-target/cancellation coverage remains outstanding. The dense 200k / 10-million-operation test could not run because the machine had 21.6 GiB of free commit against the test's 24 GiB gate. P10, P12, and the overall Program Semantic Model objective are not complete.
- No SQLite code/dependency change or file rename was made.
