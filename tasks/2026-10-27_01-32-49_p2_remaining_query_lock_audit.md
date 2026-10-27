# P2 Remaining Query-Lock and Residency Audit

## Task Statement

Continue the full Program Semantic Model implementation by auditing the still-open P2 requirements in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. Identify a concrete high-impact remaining path that can still reload or retain unbounded Global DFG bodies under the service-state lock or inflate whole-build residency, implement the next correct bounded/lock-releasing improvement, add focused regression coverage, and update the design log and module documentation. Preserve the complete PSM goal; this task increment does not close P2 or the overall objective.

## Execution Timeline

- 2026-10-27 01:32:49 UTC: Created this report and began comparing P2's open requirements with the current implementation.
- 2026-10-27 01:34 UTC: Reconfirmed that the target branch is `re/global-isolated-dfg`, that the current worktree had no source changes at task start, and that neither SQLite nor file renames were part of the current diff. Audited direct `acquire_by_key` call sites and nested resolver paths; public root acquisitions happen before the service lock, and recursive cold acquisitions route through helpers that unlock and revalidate. Optional no-lock branches use resident-only lookup.
- 2026-10-27 01:38 UTC: Found `work.reserve(inventory.revision_guard.size())` ignored `maximum_functions`, allocating `FunctionWork` descriptor capacity for an unselected inventory tail. Changed reservation to `min(inventory_rows, maximum_functions)` and exposed actual capacity in the handoff span/log.
- 2026-10-27 01:40–01:46 UTC: Added a regression with a two-function inventory and one-function limit. The first filtered build passed, then span/log parity was added and the filtered build was rerun; both targeted validations passed.

## Implementation Details

- In [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm), reserve `FunctionWork` descriptors only up to `min(inventory.revision_guard.size(), policy.maximum_functions)`. Full builds retain the same descriptor count; partial-prefix builds no longer preallocate for omitted functions.
- The `class_recovery.compact_graph_handoff` span and its lifecycle log now expose `function_work_capacity_rows`, so the actual retained fixed descriptor capacity is observable.
- In [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm), `ClassRecoveryResidencyTest.FunctionBudgetBoundsWorkDescriptorReservation` builds two functions with a one-function limit, checks the partial model, and checks the same one-row capacity in both span and log.
- Updated [class-recovery README](../services/class-recovery/README.md), [test README](../services/class-recovery/tests/README.md), and the P2 design log to document the bounded-prefix behavior and the remaining whole-build residency gap.
- A source-level query-lock audit found no additional direct cold body reload under the Global DFG service lock: public roots acquire before locking, and nested paths either use the lock-release/revalidation handoff or resident-only lookup. This does not replace broader concurrent multi-target and cancellation regression coverage.

## Problems and Resolutions

- The first documentation patch used context that did not match the wrapped Markdown lines and was rejected without changing files. Re-read the exact surrounding lines and applied a narrower patch successfully.
- The first targeted build forced a broad C++ module/test rebuild after CMake reconfiguration. It passed; adding structured-log parity after that first pass required a second incremental rebuild, which also passed.
- SQLite appeared in the audit because repository-wide `AGENTS.md` contains SQLite projection performance rules. No SQLite dependency or implementation was added or changed for this P2 increment.
- No file rename occurred. The only uncommitted source/documentation files were additions/modifications in the target Class Recovery worktree.

## Validation

- `git diff --check` — passed; Git emitted only its existing LF-to-CRLF working-copy notices for edited files.
- `services/class-recovery/build.bat class_recovery --test --gtest_filter=ClassRecoveryResidencyTest.FunctionBudgetBoundsWorkDescriptorReservation --snapshot-mode=VERIFY` — run twice; both builds completed successfully and registered CTest targets passed 2/2 (first run 0.26 s CTest time; second run 0.15 s). The first run rebuilt 83 Ninja actions after reconfiguration; the second rebuilt 35 actions.
- `build/services/class-recovery/tests/class_recovery_tests.exe --gtest_filter=ClassRecoveryResidencyTest.FunctionBudgetBoundsWorkDescriptorReservation` — run twice; 1/1 GoogleTest passed each time (10 ms, then 9 ms).
- No full Class Recovery or P2/P10/P12 scale suite was run in this increment. The 200,000-function representative-density tier remains a required but disabled/opt-in validation gate.

## Performance and Process Reflection

- Elapsed wall-clock time: approximately 14 minutes, from 01:32:49 to 01:46:54 UTC.
- Investigation and editing took approximately 6–7 minutes. Two focused build/test commands consumed approximately 7 minutes 23 seconds combined; direct GoogleTest executions took under 20 ms total. The first build compiled 83 Ninja actions due to CMake reconfiguration; the follow-up compiled 35 actions after the telemetry/log assertion changed.
- The focused filter was appropriate for this single reservation and telemetry change. A full Class Recovery suite and the opt-in 200,000-function density workload were intentionally not run because this increment does not alter semantic results or scale algorithms; those remain open goal-level validation.
- One small context mismatch cost under a minute. The second build was needed because structured-log parity was added after the first successful build; grouping all implementation and test edits before the first build would save roughly three minutes in a similar increment.
- No parallel-agent or cross-worktree conflicts occurred. Work stayed on `re/global-isolated-dfg`; the main checkout's unrelated untracked task report was left untouched.

## Final Outcome

- The partial-build descriptor reservation now honors `maximum_functions`, with matching span/log telemetry and a passing regression. The direct source audit found no additional cold body acquisition that blocks under the Global DFG service-state lock.
- P2 remains open: accepted `FunctionWork` graph projections and other cross-stage facts still scale with the full accepted corpus, and broader multi-target/cancellation coverage plus representative-density resource validation remain outstanding. P10, P12, and the overall Program Semantic Model objective are not complete.
- No SQLite code/dependency change or file rename was made.
- 2026-10-27 01:34 UTC: Checked the active worktree and latest commit after a status clarification. The only uncommitted file is this execution report; no SQLite implementation or file rename is present. SQLite appeared in the generic repository performance guidance, not as a selected PSM design choice. Began tracing the still-open P2 query-lock routes in Global DFG.
