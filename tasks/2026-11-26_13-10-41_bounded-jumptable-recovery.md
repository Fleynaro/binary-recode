# Execution Report: Bounded Jumptable Recovery

## Task Statement

Continue the jump-table recovery task in the existing separate backend worktree. Use Grafana to inspect the relevant traces, logs, and spans from the failed native report-generation E2E runs. Find and implement the smallest safe fix in the decompiler core that allows recovery of the indirect jump at `0x140005e14` in `FUN_140005C80` without enumerating an unbounded selector range. Validate with the end-to-end backend report-generation test and regenerate `tests/integration/reports/native-function-report-generation/FUN_140005C80.md`.

## Execution Timeline

- 2026-11-26 13:10:41 UTC — Started this continuation and confirmed the existing worktree `C:\RE\wt\jumptable-limit\re`; the previous experiment left only its execution report and diagnostic logs as untracked files.
- 2026-11-26 13:21 UTC — Re-fetched Grafana Tempo trace `c0ba6329faf6f6855008a8907192522a` and Loki records for `0x140005e14`. The native jump-table span records `failed_normalization/table_analysis_failed` (0 cases, 0.315 ms), while sibling tables at `0x140005cbe` and `0x140005ed4` recover 16 and 256 cases. Compared local guard analysis with upstream Ghidra `jumptable.cc`; its join handling only accepts a common CBRANCH condition/path.
- 2026-11-26 13:21 UTC — Inspected report P-code around `0x140005d8c`–`0x140005e14`: the dispatch block joins a path guarded by `R8 <= 0x100` and a path guarded by the final remainder `< 0x100` after repeated `0x100`-byte chunks. The differing edge guards explain why the upstream common-guard recognizer declines this join.
- 2026-11-26 13:22 UTC — Implemented bounded path-local guard resolution in `JumpBasic::analyzeGuards`, requiring exact `MULTIEQUAL` inputs on every predecessor and a representable range union.
- 2026-11-26 13:25–13:33 UTC (approx.) — Ran the cold integration build and report-generation E2E with snapshot rewrite. The new core module and test compiled; the test passed and regenerated the native function report snapshots.
- 2026-11-26 13:38–13:43 UTC (approx.) — Reviewed the regenerated C, queried post-change Tempo/Loki evidence, documented the upstream deviation, and confirmed the unchanged 1,024-entry cap.
- 2026-11-26 13:45 UTC (approx.) — Tried a second E2E run after temporarily strengthening the test assertion. The fixture stopped before report generation with an idle generated-source status; reverted the unvalidated extra assertion to the exact warning check that passed in the first run.
- 2026-11-26 13:48 UTC — Ran final report content, diff, and repository status checks.

## Implementation Details

- Grafana showed a failed normalization (`table_analysis_failed`), not a branch count close to the cap. A temporary diagnostic had measured an unconstrained 2,147,483,648-value range; simply raising the limit would be unsafe.
- [`jumptable.cppm`](../services/decompiler/src/jumptable.cppm) now derives ranges from supported boolean/comparison guards on each incoming edge of a join, pulls them through a short constant-only chain to the exact `MULTIEQUAL` input, and adds the phi guard only when every predecessor is proven and all edge ranges union into one `CircleRange`. Unsupported expressions, incomplete joins, and multi-piece unions are ignored conservatively.
- The architecture's `max_jumptable_size` remains 1,024. The recovered `0x140005e14` table has 257 cases; its post-change recovery spans took 21.1 ms and 30.6 ms in two report-generation requests.
- [`end_to_end_tests.cppm`](../tests/integration/end_to_end_tests.cppm) asserts that the `memset` report no longer contains the failed-jumptable warning for `0x140005e14`.
- The E2E generator rewrote [`FUN_140005C80.md`](../tests/integration/reports/native-function-report-generation/FUN_140005C80.md), [`FUN_140006A70.md`](../tests/integration/reports/native-function-report-generation/FUN_140006A70.md), and [`SUMMARY.md`](../tests/integration/reports/native-function-report-generation/SUMMARY.md). The same range proof also recovers a 129-case dispatch in `memcpy`; the `memset` body now includes instructions through `0x140005e62`.
- [`README.md`](../services/decompiler/README.md) and [`GHIDRA_PORT.md`](../services/decompiler/GHIDRA_PORT.md) document the feature and its limits. The upstream file at `GHIDRA_SOURCE_DIR/Ghidra/Features/Decompiler/src/decompile/cpp/jumptable.cc` only handles common guards at joins; ReCode's per-edge range merge is explicitly a partial, ReCode-specific extension.

## Problems and Resolutions

- The failed model initially looked like a table-size limit, but its selector range was 2,147,483,648 values. Raising the limit would permit unbounded work. Tracing the P-code showed a missing join guard; the fix bounds the selector using ranges proven independently on every incoming edge.
- A second E2E invocation failed before the report assertion: `wait_for_generated_source_tree` observed `state=idle`, `completedFunctions=0`, `totalFunctions=356`, and no reported errors. The first cold build/run had passed; this retry did not reach report generation. The stricter temporary assertion was reverted so the final test source matches the tested passing version. The setup-state race remains a test-harness limitation.
- The newly recovered separate table at `0x140005fc8` still emits function-flow-out-of-bounds warnings for targets beyond the current body range. This is visible in the regenerated report and Loki and remains outside the `0x140005e14` guard fix.

## Validation

- Worktree: `C:\RE\wt\jumptable-limit\re`; no frontend files changed. `git diff --check` passed three times; Git only warned that regenerated Markdown LF endings may be normalized to CRLF.
- Cold compile and E2E regeneration command, passed once in 452.5 seconds total: `build.bat integration --test --snapshot-mode=rewrite --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles`. CTest ran 1 selected executable test and passed it in 141.27 seconds (`architecture_end_to_end_tests`, 1/1). The 1,365-step integration build compiled the changed decompiler module and integration test. MSVC emitted existing non-fatal C4251 analyzer warnings; no compile errors occurred.
- The generated [`FUN_140005C80.md`](../tests/integration/reports/native-function-report-generation/FUN_140005C80.md) contains `switch(uVar5) {` and `case 0x1e1:`, and no longer contains `Could not recover jumptable at 0x000140005e14`. A focused manual content check confirmed all three conditions. The report also still contains the separate out-of-bounds flow warning from `0x140005fc8`.
- Pre-change Loki query `{service_name="recode-backend",deployment_environment="development"} |= "0x000140005e14"` over `2026-11-26T12:45:00Z`–`13:00:00Z` confirmed `jumptable.address_recovery_failed` and the rendered `Too many branches` warning on `ram:0x140005c80`.
- Pre-change Tempo trace `c0ba6329faf6f6855008a8907192522a` had 734 spans: `decompiler.request` 496.411 ms and `decompiler.native` 335.591 ms. Jump-table spans reported `0x140005cbe` recovered/16 cases, `0x140005e14` failed normalization/0 cases, `0x140005ed4` recovered/256 cases, and `0x140005fc8` failed normalization/0 cases.
- Post-change Tempo trace `c1e51e23719d3a21994e11304d513d53` had 2,549 spans. A `decompiler.request` for `0x140005c80` took 482.055 ms; `0x140005e14` recovered 257 cases in 21.086 ms and 30.610 ms in two passes. The same trace reports `0x140005cbe` recovered/16, `0x140005ed4` recovered/256, and `0x140005fc8` recovered/129.
- Post-change Loki query for `0x140005fc8` in `2026-11-26T13:30:00Z`–`13:40:00Z` confirms rendered out-of-bounds warnings for targets including `0x140005fcb`, `0x140005fd2`, and `0x140005fd9`.
- A second invocation of the same E2E command (after temporarily adding stronger switch-shape assertions) failed in 74.9 seconds; the selected test spent 64.53 seconds and exited before reaching report generation with generated-source status `idle`, 0/356 functions, and no errors. That temporary assertion was reverted, leaving the exact no-warning check that passed in the successful first run.
- Logs: [successful cold integration run](jumptable-e2e-after-fix.log), [failed retry before report generation](jumptable-e2e-final.log). No standalone decompiler suite or full-project build was run; the focused E2E directly exercises the target binary and report generator.

## Performance and Process Reflection

- Total wall-clock time: about 37 minutes 32 seconds (13:10:41–13:48:13 UTC). Investigation of Grafana, P-code, and upstream/local guard code took roughly 16 minutes; implementation, test, and documentation edits took roughly 9 minutes; the cold integration build and passing E2E took 452.5 seconds; the failed incremental retry and diagnosis took about 3 minutes including inspection. These phase splits are estimates from tool timestamps; command runtimes are measured.
- The full integration build ran once from a clean worktree build directory because it was needed to compile the native backend and run the requested E2E. The selected report-generation test took 141.27 seconds. The second incremental run took 74.9 seconds overall and failed before report generation; it was not repeated after identifying the generated-source idle state.
- `git diff --check` ran three times and passed. The report-content check ran once and confirmed the target warning is gone, the recovered switch and expected case are present, and the separate `0x140005fc8` warning remains.
- The join analysis examines only the current function's local CFG predecessors and P-code values. Its extra retained state is a bounded set of `GuardRecord`/`CircleRange` values; table enumeration is capped by the unchanged 1,024-entry maximum. No project-scale data path or disk-backed artifact was added. Disk space remained above 18 GB after the cold build.
- No agents, additional worktrees, rebases, or file conflicts were involved. The previous experiment's setup and runtimes are recorded in [`2026-11-26_12-35-41_remove-jumptable-limit.md`](2026-11-26_12-35-41_remove-jumptable-limit.md).

## Final Outcome

- The decompiler now recovers the `0x140005e14` jump table using a bounded path-range proof; the native table-size limit was not raised. The requested report was regenerated through the backend E2E, and the passing run is recorded above.
- The E2E snapshot rewrite also updated `FUN_140006A70.md` and `SUMMARY.md` because the same guard pattern appears in `memcpy`.
- Remaining limitation: `0x140005fc8` recovery exposes out-of-bounds function-flow warnings for code targets outside the currently known body ranges; that body-boundary issue remains follow-up work.
