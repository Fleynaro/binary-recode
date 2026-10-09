# Focused Analyzer Performance Changes

## Task Statement

Create an isolated backend/frontend worktree pair with the repository script. Select and implement three small, targeted analyzer optimizations from the prior research report, prioritizing expected impact supported by the measured trace. Do not implement architectural proposals. Measure the same representative analysis before changes and after the changes, using comparable binaries, input, configuration, cache state, and telemetry settings. Run relevant validation and report measured results, code changes, risks, and any limitations.

## Execution Timeline

- 2026-10-09 18:28:29 UTC: Began the task; confirmed the original backend worktree was clean and resolved the paired checkout paths.
- 2026-10-09 18:28:35 UTC: Created the paired worktrees with `scripts/create_agent_worktree.bat analyzer-micro-optimizations`.
- 2026-10-09 18:28 UTC: Created this execution report before source investigation and implementation.
- 2026-10-09 18:34–18:36 UTC: Prepared the paired frontend dependencies offline, launched `dev:extension:real:ready` against the unchanged `RelWithDebInfo` baseline, confirmed TRACE logging initialization, and captured the completed analysis trace.
- 2026-10-09 18:36 UTC: Selected Scalar Operand References, Aggressive Instruction Finder, and Non-Returning Functions from the measured analyzer spans.
- 2026-10-09 18:40–18:45 UTC: Implemented the first bounded changes, added overlapping-instruction regression coverage for Scalar, and synchronized port evidence.
- 2026-10-09 18:45–18:49 UTC: Built and tested the focused analyzer modules in `RelWithDebInfo`; all three module test targets passed.
- 2026-10-09 18:49–18:57 UTC: Built the complete backend and ran CTest. The first cold build hit a missing `sleigh_runtime` BMI during parallel C++ module compilation; an incremental retry completed and 58 of 59 CTest executables passed.
- 2026-10-09 18:57–19:02 UTC: Rechecked the RPC test executable and its generated-MSVC compile test in a Visual Studio Developer Command Prompt; isolated snapshot failures passed when run alone, and a serial full RPC run passed 143/143.
- 2026-10-09 19:05–19:07 UTC: Captured the first post-change trace (20.419 seconds). It showed the occupied-gap scan did not improve Aggressive Instruction Finder, so that experiment was removed.
- 2026-10-09 19:09–19:10 UTC: Replaced gap skipping with cached instruction-record reuse for known function-start shape keys; the focused AGF test passed.
- 2026-10-09 19:10–19:14 UTC: Rebuilt backend/RPC targets and ran their tests. One snapshot case reported the same event-idempotency conflict seen intermittently in the full suite; the case passed in isolation.
- 2026-10-09 19:15–19:17 UTC: Ran the final `dev:extension:real:ready` workload with the worktree backend, verified process-environment TRACE configuration in startup logs, and captured the 17.244-second trace.
- 2026-10-09 19:18–19:21 UTC: Re-ran the complete RPC test executable serially after the final source changes; all 143 tests passed.

## Implementation Details

The investigation uses [the preceding optimization research report](2026-10-09_17-33-33_analysis-optimization-proposals.md) and its same-binary baseline. The baseline binary identifies revision `5b082c5a776e` and `RelWithDebInfo`; scoped Git inspection confirmed no changes in the relevant analyzer sources between that revision and the worktree base `4d1fcb1`.

### Baseline

- The baseline was launched through `pnpm.cmd run dev:extension:real:ready` in the paired frontend worktree with the main-checkout baseline executable selected. It analyzed the same `test_analyzers_integration.exe` fixture used by the preceding trace task. The fixture copied into the backend worktree has the same SHA-256 as the source fixture.
- Tempo trace `c6ac85a2d10016d818441fa4f8474022` completed with **6,709 spans** and a **28.739-second** trace duration. It contains 347 sequential `analysis.legacy_analyzer` spans totaling **27.152 seconds**.
- Baseline analyzer boundaries: Aggressive Instruction Finder **6.742 seconds / 19 calls**; Scalar Operand References **5.752 seconds / 20 calls**; Non-Returning Functions - Discovered **4.427 seconds / 44 calls**. These enclosing durations define the optimization budgets; nested spans are not added.
- Useful counters: Scalar inspected **361,973 operands**, checked **75,635** relocation candidates, and found **140 instruction offcuts**. AGF considered **454,801 bytes**, of which **422,357** were already-defined addresses; it formed **31,257 shape candidates** and attempted **61 proofs**. NonReturning visited **577,432** post-call fallthrough addresses while examining a growing reference collection.
- Startup telemetry confirmed the backend used `RelWithDebInfo`, build revision `5b082c5a776e`, and detailed TRACE logging from `process_environment`. The selected backend process reported the expected open/ready project and worktree fixture.

### Implemented Focused Changes

1. **Scalar Operand References (P01):** replace its per-candidate all-instruction scan with one sorted prefix-maximum interval index per invocation, then use binary search per target. The prefix maximum preserves the old any-overlap behavior even though direct synthetic `define_instruction()` records can overlap. See [the implementation](../services/analyzers/scalar_operand_references/src/scalar_operand_references.cppm:126), [the overlap regression test](../services/analyzers/scalar_operand_references/tests/scalar_operand_references_tests.cppm), and [port evidence](../services/analyzers/scalar_operand_references/GHIDRA_PORT.md).
2. **Aggressive Instruction Finder (P04, measured refinement):** use existing decoded instruction records when constructing known function-start shape keys, avoiding a second full decode for already-listed instructions. Undefined candidate bytes still use the decoder. The initial occupied-gap skipping experiment did not reduce this stage and was removed before the final benchmark. See [the implementation](../services/analyzers/aggressive_instruction_finder/src/aggressive_instruction_finder.cppm:80) and [port evidence](../services/analyzers/aggressive_instruction_finder/GHIDRA_PORT.md).
3. **Non-Returning Functions (P06, first step):** build a temporary target-to-reference-index map before the post-call evidence walk and check only references that target the visited address. Preserve reference order and evaluate current reference fields so flow-override updates retain existing semantics. See [the implementation](../services/analyzers/non_returning_functions/src/non_returning_functions.cppm:508) and [port evidence](../services/analyzers/non_returning_functions/GHIDRA_PORT.md).

These are local indexes inside the existing analyzer calls. No dependency worklist, persistent context index, decoder pool, graph publication redesign, or other architectural proposal is included.

### Before/After Measurement

The baseline and final runs used the same ready-mode PE fixture, `RelWithDebInfo`, detailed TRACE settings, and paired frontend workflow. The copied worktree fixture has the same SHA-256 as the original. The final trace reports worktree revision `4d1fcb13f60f` and contains 7,011 spans. Tempo trace duration was calculated from the earliest span start to the latest span end.

| Measure | Baseline | Final | Change |
|---|---:|---:|---:|
| Full analysis trace | 28.739 s | 17.244 s | 11.495 s faster (40.0%) |
| `analysis.legacy_analyzer` total (347 calls) | 27.152 s | 15.554 s | 11.598 s faster (42.7%) |
| `analyzer.scalar_operand_references` total (20 calls) | 5.742 s | 0.166 s | 5.576 s faster (97.1%) |
| `analyzer.aggressive_instruction_finder` total (19 calls) | 6.733 s | 4.818 s | 1.915 s faster (28.4%) |
| `analyzer.non_returning.discovered` total (44 calls) | 4.397 s | 1.038 s | 3.359 s faster (76.4%) |

The analyzer result counters stayed equal to the baseline: Scalar inspected 361,973 operands and added 37 references; AGF considered 454,801 bytes, rejected 422,357 as already defined, generated 31,257 shape candidates, and attempted 61 proofs; Non-Returning visited 577,432 fallthrough addresses across 36,233 calls with fallthrough. This supports preserved coverage for this fixture, though it is not a proof over all possible provider records.

## Problems and Resolutions

- An early PowerShell preflight used an invalid expression for checking branch existence and failed during parsing in approximately 0.17 seconds. No repository or worktree state was changed by that command; the repository worktree script validates branch uniqueness itself.
- One execution-report patch initially used stale surrounding text and failed in under 0.1 seconds. Reading the file and matching its actual context resolved it; no file was changed by the failed patch.
- Some early `rg` calls used a missing source path or a PowerShell literal wildcard and returned exit code 1. Narrowed searches against the actual module paths resolved these lookups in approximately 0.1–0.2 seconds.
- A source-link probe used `.NET Path.GetRelativePath`, which is unavailable in this PowerShell runtime, and a follow-up treated `Resolve-Path -Relative` as a `PathInfo` object. Both probes failed in under 0.3 seconds. No machine-specific source path was written; the new port document names the Java source relative to `GHIDRA_SOURCE_DIR`.
- The first `build.bat all --test` cold build stopped at task 1117/1210 because `debugger_worker_main.cpp` could not see the `sleigh_runtime` BMI while parallel module generation was still in progress. An incremental retry generated the BMI and completed the build; the error did not recur. This was a build-graph/toolchain ordering issue, not an analyzer compile error.
- The first full CTest invocation passed 58/59 executables; `recode_runtime_rpc_tests` intermittently rejected a repeated `ListingStateChanged` idempotency key in `SnapshotCreationExampleEntityUpdate`. The named case passed alone, and the complete RPC executable passed in a serial rerun. After the final AGF change, a different snapshot test emitted the same conflict in the `rpc --test` run; that case passed alone and a final serial run passed all 143 RPC tests. No reproducible failure remained, but one all-in-one parallel CTest invocation was not green.
- A direct CTest launch from ordinary PowerShell lacked Visual Studio's `INCLUDE` environment and its generated-type ABI test could not find `cstddef`. The same filtered test passed from `VsDevCmd.bat`, and the final full RPC suite was run from that developer environment.
- `build.bat rpc --test` initially could not replace the backend DLL while the ready Extension Host still owned it. The task-owned host was identified by its unique temporary user-data directory and stopped; the target build then completed.
- The RPC rebuild printed CMake diagnostics about competing generated BMI locations for `analyzer_pdb_universal`, but Ninja completed linking and started CTest. No source in that module was changed.
- AGF's first interval-gap skipping implementation did not improve its trace span. It was removed and replaced with known-instruction reuse; the final AGF span decreased by 28.4% while retaining the same analyzer counters.
- A PowerShell command tried to assign `$Host`, a read-only automatic variable, and then attempted `taskkill` with the missing PID. No process was stopped by that command. Re-running with a task-specific variable closed only the verified ready-host tree.
- Other failed probes were confined to setup: a PowerShell branch-check parser error (about 0.17 seconds), stale patch context (under 0.1 seconds), a few invalid `rg` path/wildcard probes (about 0.1–0.2 seconds each), and unsupported `.NET Path.GetRelativePath` / incorrect `Resolve-Path` assumptions (under 0.3 seconds each). No repository content was changed by these failed probes.

## Validation

- Worktree creation: `scripts/create_agent_worktree.bat analyzer-micro-optimizations` completed successfully in approximately 3.3 seconds. Backend branch `re/analyzer-micro-optimizations`, frontend branch `re-vscode/analyzer-micro-optimizations`; repository script added the group to the open VS Code workspace.
- Initial backend source checkout was clean. The frontend and backend paths were verified using `scripts/show_project_paths.bat`.
- Performance baseline: completed; trace `c6ac85a2d10016d818441fa4f8474022`, 28.739 seconds, same optimized backend revision as the fixture baseline.
- Paired frontend setup: `pnpm.cmd install --offline --frozen-lockfile` completed in 33.7 seconds and reused the local content store. Frontend `pnpm.cmd run dev:extension:real:ready` completed in approximately 41 seconds, including build/packaging and ready launch. Its mock backend build emitted existing missing-field initializer warnings; packaging also printed environment TLS and Node URL deprecation notices. The real backend launched and analysis completed successfully.
- Source review and documentation sync: added the previously missing Scalar port evidence and updated AGF/NonReturning port notes. `git diff --check` passed before compilation.
- `services\analyzers\scalar_operand_references\build.bat --test`: passed 1/1 focused CTest target; cold worktree compile took about 66.9 seconds and the test runner took about 0.55 seconds.
- `services\analyzers\aggressive_instruction_finder\build.bat --test`: passed 1/1 before and after the final shape-key change. The final build/test command took 24.34 seconds; final CTest time was 0.76 seconds.
- `services\analyzers\non_returning_functions\build.bat --test`: passed 1/1 target, covering all 9 GoogleTests; the test runner took 0.24 seconds.
- `build.bat all --test` was run twice. The first cold build failed at task 1117/1210 on the missing module BMI after about 227 seconds. The retry completed its build and ran all 59 CTest targets in 141.32 seconds; 58 passed and the RPC executable had the intermittent idempotency failure described above.
- The complete `recode_runtime_rpc_tests` CTest target passed 143/143 tests in a 145.45-second serial run before the final AGF refinement, then passed 143/143 in a 134.81-second serial run after it. A separate `build.bat rpc --test` rebuilt the current backend/RPC targets; two patch SDK targets passed, and one snapshot case failed among 143 RPC tests before passing in isolation and in the final serial full run.
- The specific generated-MSVC aggregate-layout test failed once when run outside a developer environment (7.15 seconds), then passed under `VsDevCmd.bat` (7.92 seconds). This is why later RPC CTest runs used the developer environment.
- Final ready-mode trace: Tempo trace `3cfac815f48d687c4dff58f0b62f704e`, 7,011 spans, 17.244 seconds. First post-change trace `73ae3cedd56b008fafc83d6b2d91f2d9` measured 20.419 seconds before replacing the ineffective AGF gap-skip experiment. Baseline trace was `c6ac85a2d10016d818441fa4f8474022`, 6,709 spans, 28.739 seconds.
- The final startup log confirms `process_environment` for the global TRACE level and all 16 analyzer/component overrides. RPC `project/status` reported the expected worktree fixture and `analysisComplete=true`.
- `git diff --check` passed after the final edit. Formatting and static-analysis tools were not run because they were not requested.

## Performance and Process Reflection

- Wall-clock duration: approximately 55 minutes 22 seconds at the final validation point (2026-10-09 18:28:29–19:23:51 UTC).
- Worktree creation took approximately 3.3 seconds; offline frontend dependency setup took 33.7 seconds. The baseline ready launch took about 41 seconds; the final warm launch took 16.7 seconds.
- Build, CTest, and launch commands consumed approximately 22 minutes of wall time in aggregate. This estimate sums the measured wrapper/test command durations and includes test time where a wrapper ran CTest; it does not add nested trace durations again.
- Source/trace investigation and result analysis took approximately 20 minutes; implementation and review took approximately 8 minutes. These are estimates from the timeline, not profiler timings.
- Expensive commands were repeated only at meaningful milestones: the cold full build was retried once after the BMI appeared; the RPC suite was run serially after intermittent integration failures; AGF was rebuilt once after replacing the ineffective experiment. These retries were justified by a concrete initial environment/build failure or by validating the final source state.
- The task encountered one worktree DLL lock from its own ready-mode backend and no parallel-agent, merge, rebase, or cross-worktree edit conflicts. A vcpkg junction reused the main checkout package tree rather than reinstalling dependencies.
- The remaining improvement opportunity is to profile AGF's candidate decoding/proof and `body_contains_data()` paths; the final AGF span remains the largest of the three targeted spans at approximately 4.82 seconds.
- Failed-command durations and environmental versus source failures are listed above; failed checks were not hidden.
- No agents, additional worktrees, conflicts, rebases, or duplicated implementation work.

## Final Outcome

Implemented three local analyzer optimizations in the isolated backend/frontend worktree pair. On the same ready-mode test PE, full analysis improved from 28.739 seconds to 17.244 seconds (40.0%). Scalar offcut indexing and Non-Returning incoming-reference indexing preserved their measured counters while reducing their spans substantially; AGF now reuses existing decoded records for shape keys, reducing its measured span by 28.4%. The initial gap-skipping attempt was removed after its trace showed no benefit.

The focused tests passed, all 143 RPC tests passed in the final serial rerun, and every other CTest target passed in the full run. One full parallel CTest invocation had a single intermittent RPC event-idempotency conflict; the failing case passed in isolation and the complete RPC test target passed on serial rerun. Remaining risk is that this nondeterministic snapshot conflict may recur under parallel scheduling. No architecture changes were made. The execution report and code changes are confined to this worktree; no commit was created.

