# GTA 5 Analyzer Step Equivalence - Paused Checkpoint

## Task Statement

Achieve step-by-step behavioral equivalence between the native analyzers and Ghidra 12.3 on GTA 5 for the same six-analyzer profile: Disassemble Entry Points, Function Start Search, Subroutine References, Shared Return Calls, Non-Returning Functions - Known, and Non-Returning Functions - Discovered. Generate and compare matched traces, identify the earliest meaningful divergence, and implement focused fixes backed by small analyzer fixture tests. Preserve current worktree changes and trace artifacts. The user explicitly paused this objective while requesting analyzer test and main-merge stabilization; the objective is not complete.

## Execution Timeline

- 2026-10-30 17:58 UTC - Resumed the GTA 5 step-equivalence investigation in native worktree `C:\RE\wt\analyzer-oracle-min\re` and Ghidra worktree `C:\RE\wt\analyzer-oracle-min\ghidra-12.3-jsonl`.
- 2026-10-30 18:01-18:03 UTC - Validated an exact-six analyzer profile on the small integration PE with native and Ghidra 12.3. The instruction decode sequences matched (10,977 instructions); entry-point seed decisions matched (92 per side). Raw mutation ordering/granularity differed, and native emitted six duplicate function-creation request rows.
- 2026-10-30, later - Added compact `commands` trace detail mode while retaining invocation and deferred-command streams. Added numeric thunk-target ownership/carve facts to deferred function-creation decision records. These are diagnostic changes; no Shared Return behavior change was made.
- 2026-10-30, later - Added a reverse-address-order Shared Return fixture where `wrapper < owner entry < target`, including a stack write so Ghidra does not classify the owner itself as a thunk. Added native and Ghidra checks for the later-owner case and a trace test for owner-range/carve facts.
- 2026-10-30, later - One fixture probe accidentally used installed Ghidra 12.1.3 and was not accepted as oracle evidence. Reran through `scripts/run_ghidra_python.bat` with the isolated Ghidra 12.3 runtime. Both positive and negative carve fixtures passed on 12.3.
- 2026-10-30, later - Focused native Shared Return tests passed (two cases); analyzer trace tests passed 3/3 after changing trace facts to stable numeric hex addresses. `git diff --check` passed apart from line-ending notices.
- 2026-10-30 19:35 UTC - A compact native GTA 5 run was recorded as `run-1793388914383-0` under `build/analyzer_step_equivalence_gta5_20261030/native-trace-commands`. Its summary reports completed status, 268.163 seconds, 148,518 functions, 6,187,452 instructions, and 2,531,313 references. This checkpoint records the artifact but does not claim its owner-range facts were fully compared with Ghidra.
- 2026-10-30 21:52 UTC - The user explicitly paused GTA 5 differential work and requested analyzer tests, a conditional commit, committed-main integration, and another analyzer-test run. Work switched to that stabilization task; its execution record is [`2026-10-30_21-52-14_analyzer-tests-commit-merge-main.md`](2026-10-30_21-52-14_analyzer-tests-commit-merge-main.md).
- 2026-10-30 22:10 UTC - The stabilization task completed its requested merge and second analyzer-test run. This GTA 5 objective remains paused and unresolved.

## Implementation Details

- Native compact trace mode and deferred thunk-target diagnostic facts are in [`analyzer_execution_trace.cppm`](../services/analyzers/shared/src/analyzer_execution_trace.cppm) and [`analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm).
- Deferred command trace scope integration is in [`analyzer_manager.cppm`](../services/analyzers/shared/src/analyzer_manager.cppm).
- Focused trace coverage is in [`analyzer_execution_trace_tests.cppm`](../services/analyzers/shared/tests/analyzer_execution_trace_tests.cppm).
- Shared Return fixture coverage is in [`shared_return_calls_tests.cppm`](../services/analyzers/shared_return_calls/tests/shared_return_calls_tests.cppm), with fixture definition and Ghidra verification in `services/analyzers/shared_return_calls/tests/data/`.
- Existing native and Ghidra GTA 5 trace roots are listed below under Validation. Full traces are multi-gigabyte; the compact run retains only the shared invocation/deferred-command records and callback boundaries.

## Problems and Resolutions

- Full native decision detail occupied approximately 2.866 GB and the Ghidra trace approximately 2.439 GB. The `commands` mode avoids high-volume per-callback decision rows while retaining shared invocation and deferred-command streams.
- The fixture owner initially consisted only of a JMP and Ghidra classified it as a thunk. Adding an ordinary stack write made the owner a normal function while preserving the intended body-overlap condition.
- The first Ghidra fixture run used 12.1.3. It was superseded by successful fixture runs using the required isolated Ghidra 12.3 runtime.
- The GTA 5 mismatch is not yet explained. Ghidra reports wrapper `0x143B232B1` as a thunk to `0x1447C496E`; native deferred target creation because that address is owned by `0x143C745A4`. Ghidra's report for the owner shows body range `0x143C745A4-0x143C745B2`, while the exact native owner-range/carve facts have not yet been reviewed against the compact trace. No analyzer fix is claimed.
- A second full decision trace was deliberately avoided because the existing one consumed 2.866 GB. The compact trace is available for the next investigation step.

## Validation

- Prior full native six-analyzer run: 351.690 seconds; 148,518 functions, 6,187,452 instructions, 2,531,313 references. Artifacts: `build/analyzer_step_equivalence_gta5_20261030/native-trace/run-1793383598917-0` and `native-summary.json`.
- Prior native decisions run: 249.074 seconds with the same final counts. Artifacts: `native-trace-decisions/run-1793387171793-0` and `native-thunk-diagnostics-summary.json`; its trace totals 2,866,063,031 bytes.
- Prior Ghidra 12.3 six-analyzer run: 261.04 seconds and 148,523 final functions. Artifacts: `ghidra-12.3-jsonl/build/analyzer_step_equivalence_gta5_20261030/ghidra-trace/run-1793384012991-0` and `ghidra-report`. Per-analyzer times recorded earlier: DEP 151.266 s, Subroutine References about 10.693 s, Shared Return 20.039 s, Non-Returning Discovered 18.252 s, FSS 0.534 s, Non-Returning Known 0.187 s.
- Compact native GTA 5 run: `build/analyzer_step_equivalence_gta5_20261030/native-trace-commands/run-1793388914383-0`, completed in 268.163 s. The direct shared files are 303,496,213 bytes (`analyzer-invocations.jsonl`) and 168,185,492 bytes (`deferred-function-creations.jsonl`). Summary: `native-owner-facts-summary.json`.
- Small native fixture validation: Shared Return focused tests passed twice (about 14 seconds each including build); trace tests passed 3/3 (CTest about 0.27 seconds). Fixture build passed in about 2.2 seconds after one initial wrong-working-directory invocation failed in about 1.6 seconds.
- Ghidra 12.3 fixture checks passed: later-owner ordinary wrapper case in 9.94 seconds and carveable forward thunk case in 8.91 seconds.
- No GTA 5 analyzer behavior fix or final differential comparison was completed in this paused checkpoint.

## Performance and Process Reflection

- Calendar wall time from the report start (17:58 UTC) to the user's pause (22:10 UTC) was approximately 4 hours 12 minutes. Active hands-on time cannot be separated reliably from user pauses and session gaps, so calendar time is not presented as working time.
- Known long-run durations: native full trace 351.690 seconds, native decisions run 249.074 seconds, compact native run 268.163 seconds, and Ghidra 12.3 run 261.04 seconds. Focused 12.3 fixture runs took 9.94 and 8.91 seconds.
- The compact trace reduced the shared JSONL streams to about 471.7 MB, compared with the 2.866 GB detailed native decisions trace. It still writes per-callback boundary records; memory use was not separately profiled.
- Small fixture tests and the exact Ghidra 12.3 runtime were used before attempting to change analyzer behavior. No change to analyzer algorithm semantics was made.
- No parallel agents or worktree conflicts occurred during this GTA 5 investigation. A more efficient continuation should inspect the already-retained compact trace's wrapper/owner deferred decision, compare its exact owner range and carve interval with Ghidra's corresponding command facts, then add a fixture only if a concrete behavioral delta is isolated.

## Final Outcome

- Paused at the user's explicit request. The active objective remains incomplete.
- Compact tracing and fixture diagnostics are available, but the decisive native-vs-Ghidra GTA 5 owner-range comparison and any resulting analyzer fix remain pending.
- No completion claim or analyzer-diff commit is made for this objective.