# Program Semantic Model Inventory Cancellation

## Task Statement

Continue the active Program Semantic Model implementation by making paged Global DFG metadata enumeration responsive to caller cancellation. Poll cancellation at bounded row and page boundaries, return a typed cancelled error before staging or publishing a partial model, keep callback execution outside Global DFG query locks, add a focused regression that re-enters bounded inventory from the callback, and update telemetry and service documentation. This is a P2 responsiveness subtask; it does not close the separate graph-body residency requirement or the overall PSM goal.

## Execution Timeline

- 2026-10-21 08:54:41 UTC - Started after the full Class Recovery VERIFY suite passed on the latest checkpoint.
- 2026-10-21 08:55-09:02 UTC - Added a stage span and row/page cancellation checkpoints to `read_inventory_metadata`, plus a 257-function regression that cancels after row 256 and re-enters the page API from the callback.
- 2026-10-21 09:02-09:04 UTC - Rebuilt the changed C++ module and dependent Class Recovery test modules; the focused test wrapper completed successfully.
- 2026-10-21 09:04-09:06 UTC - Ran the complete Class Recovery VERIFY wrapper, reviewed the full diff, and confirmed `git diff --check` passes.

## Implementation Details

`read_inventory_metadata` now polls `ClassRecoveryBuildPolicy::is_cancelled` every 256 copied metadata rows and before requesting another page when the prior page was shorter than that interval. The callback runs after `get_function_inventory_page` returns, and the regression deliberately re-enters that API to guard the lock boundary. Cancellation returns `DiagnosticCode::cancelled`, marks both inventory and outer build spans with the cancellation stage, emits a structured diagnostic, and discards the local prefix before any staged model can be published. Inventory telemetry records bounded page, row, and total-function counts and identifies a caller-limited prefix.

The source and test documentation and the PSM design checklist now record this behavior. The adjacent graph-body-residency investigation remains a separate, active P2 task and is not claimed as completed by this slice.

## Problems and Resolutions

The inventory reader has two call sites during a build: initial discovery and final source-revision validation. The cancellation helper marks the outer span directly, so both callers now avoid overwriting the more specific cancellation stage with a generic page-validation stage. A cancelled callback can be invoked during validation too, but validation still completes before publication and therefore preserves the previous immutable generation.

## Validation

- `.\build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryMutationTest.InventoryMetadataCancellationIsPolledWithinPage` - passed CTest 2/2. The wrapper took about 112 seconds because the service module change triggered CMake regeneration and dependent C++ module recompilation; `class_recovery_tests` and Mermaid validation passed in 0.09 and 17.98 seconds (18.42 seconds total CTest time).
- `.\build.bat class_recovery --test --snapshot-mode=VERIFY` - passed CTest 2/2 without rebuilding. The focused-feature GoogleTest executable passed in 13.32 seconds, Mermaid validation in 17.87 seconds, and CTest in 31.22 seconds.
- `git diff --check` - passed; Git reported only expected LF-to-CRLF working-copy notices.
- The full project test suite was not run; validation remained scoped to the affected Class Recovery feature. No formatting or static-analysis tools were run.

## Performance and Process Reflection

Elapsed wall time from report start to final review was about 12 minutes 15 seconds (08:54:41-09:06:54 UTC). Estimated effort: 3 minutes inspection and design, 1 minute editing, about 7 minutes waiting for the focused wrapper's CMake and C++ module rebuild, about 1 minute waiting for full VERIFY tests, and 15 seconds for final diff review. The focused wrapper ran once and the full-feature VERIFY wrapper ran once; no command retry or environment failure occurred. Using `--gtest_filter` did not avoid compilation because the modified module is imported by the aggregate test executable; subsequent focused changes should use the incremental feature wrapper after that rebuild. No agents, worktree conflicts, rebases, or duplicated edits were involved.

## Final Outcome

The metadata cancellation subtask is implemented and passes its focused regression plus the complete Class Recovery VERIFY suite. This checkpoint does not close P2 graph-body residency or the full Program Semantic Model objective; the latter remains active.
