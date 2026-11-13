# Global DFG Priority 10 Fixes

## Task Statement

Fix both priority-10 high findings from the Global DFG review in the existing isolated worktree: invalidate stale call-target overlays when a function body is rebuilt, and prevent false exact memory results when symbolic memory addresses or callee memory writes invalidate a prior value. Add focused regression coverage, preserve the standalone service boundary, update relevant English documentation/comments, and run the narrow Global DFG build and tests.

## Execution Timeline

- 2026-10-12 16:57:31 UTC: Started the requested priority-10 fixes in the existing `global-isolated-dfg` worktree at the current clean HEAD.
- 2026-10-12 16:58 UTC: Added three focused regression tests and confirmed all three fail against the prior implementation, reproducing stale target reuse, symbolic-address conflation, and stale caller memory after a known callee STORE.
- 2026-10-12 17:00 UTC: Invalidated old graph-owned target overlays before body replacement, made non-absolute memory queries conservative, and prevented register preservation from standing in for callee memory summaries. Added public contract, README, telemetry attribute, and test documentation updates.
- 2026-10-12 17:02 UTC: Focused regression filter passes all three tests. Full Global DFG CTest entry passes, and the direct executable reports 49 tests across eight suites passing.
- 2026-10-12 17:04:38 UTC: Tightened the R01 test to assert the rebuilt direct target and clobber diagnosis, rebuilt and passed the final focused CTest entry, reran the executable (49/49), checked report links, and confirmed `git diff --check`.

## Implementation Details

The service invalidates explicit target overlays owned by the old function snapshot while holding the publication lock, before exposing a rebuilt graph. This handles stable call-site IDs whose machine target or effect has changed and records the invalidation count in the build span and structured log. Direct raw targets are derived again from the replacement graph.

Memory resolution now matches exact stores only when the requested memory address is an absolute `const`-space location; a register or unique pointer offset is never compared to an absolute address as though both were in one namespace. `resolve_call_output` returns a bounded Unknown alternative for memory contents until candidate-specific callee memory summaries exist, with the call operation retained as provenance and a stable `memory_effect_summary_unavailable` reason.

Three regression tests cover these cases in [global_dfg_tests.cppm](../services/global_dfg/tests/global_dfg_tests.cppm). Public location semantics and the deliberate current precision limit are described in [the Global DFG contract](../core/contracts/global_dfg.cppm) and [service README](../services/global_dfg/README.md); the [test README](../services/global_dfg/tests/README.md) lists the new coverage. Review finding status is updated in [the plan review](../services/global_dfg/review/2026-10-12_15-48-27_global-dfg-plan-review.md).

## Problems and Resolutions

- The first diagnostic build reconfigured CMake and exceeded the command runner's 30-second synchronous wait; its completion was collected once. The expected GoogleTest failures then confirmed all three regressions against the old implementation.
- One investigation command used the Unix `head` alias in PowerShell and failed after printing useful source context. Subsequent source reads used PowerShell-native `Select-Object`.
- An early report-link audit parsed C++ lambdas inside the fenced diagnostic appendix as Markdown links. After excluding fenced code, the link check passed; the false-positive run took 0.251 seconds. An English-content `rg` scan found no Cyrillic text and returned its normal no-match exit code 1.
- Callee-specific memory summaries are not implemented. The safe resolution is an explicit Unknown, so the service may return less precise memory results across every call until those summaries are added.

## Validation

| Command | Runs | Result | Duration |
|---|---:|---|---:|
| `cmd /c "build.bat global_dfg --test --gtest_filter=GlobalDfgCallBoundary.BodyMutationInvalidatesCallTargetOverlay:GlobalDfgMemory.SymbolicPointerDoesNotMatchAbsoluteStoreOffset:GlobalDfgMemory.KnownCalleeStoreInvalidatesCallerMemoryValue"` before the fix | 1 | Build succeeded; all three new cases failed on the expected stale/false exact values. | 30.2 s initial wait; completion collected once. |
| Same filtered build/test after the fix | 1 | Passed all three regressions. | 18.246 s. |
| `cmd /c build.bat global_dfg --test` | 3 | Passed focused CTest entry and all seven report goldens on each run. | 1.892 s, 18.628 s, and 9.993 s. |
| `build\services\global_dfg\tests\global_dfg_tests.exe --gtest_brief=1` | 2 | Passed all 49 tests across eight suites both times. | 0.081 and 0.174 s wall; 29 and 46 ms GoogleTest body. |
| `git diff --check` and final diff/status inspection | 2 | Passed whitespace check; changes are limited to service, contract, tests, documentation and review/task reports. | Subsecond. |
| Read-only relative-link audit | 3 | First attempt misread lambda captures inside the fenced diagnostic appendix; two fenced-aware reruns passed for both linked reports. | 0.251 s false positive, then 0.139 and 0.226 s passes. |

## Performance and Process Reflection

The five build-wrapper invocations across this task took approximately **79.0 seconds** of command time. One pre-fix test invocation exceeded the runner's 30-second wait; its completion was collected once. CMake regeneration/dependency scanning accounted for the first and final rebuilds. Three full focused runs were intentional: the first verified behavior after the fix, the second rebuilt dependents after contract-comment edits, and the last compiled the tightened target assertion. Direct executable and diff checks were subsecond. The `head` retry and bounded source inspection cost under one minute. Total task wall-clock duration at final validation was **7 minutes 7 seconds**, including short audit retries. No full-project build, formatter, or unrelated suite was run. No subagents, extra worktrees, or parallel-edit conflicts occurred.

## Final Outcome

Both requested priority-10 defects are fixed and covered by regressions. The current 49-test Global DFG suite and checked-in Markdown golden verification pass. Memory after calls remains explicitly Unknown until sound per-callee memory summaries are implemented; that precision limit is documented and does not allow stale caller values to appear exact.
