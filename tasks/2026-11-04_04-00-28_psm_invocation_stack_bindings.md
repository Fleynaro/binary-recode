# PSM Mutual-Recursion Stack-Binding Coverage

## Task Statement

Continue the active Program Semantic Model implementation in the `global-isolated-dfg` worktree, following `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` and prioritizing high-impact gaps. For the selected P4/G07 area, add a multi-function Low P-code integration scenario that exercises an escaped caller stack object through mutual recursion A -> B -> A. Verify the concrete store route, per-call provenance, same-displacement frame-local negative cases, conservative recursive uncertainty, and telemetry. Generate and review paired semantic-model and raw Global DFG Markdown reports with clear Mermaid diagrams, update relevant test/report navigation and the plan log, and run focused tests plus report parsing. Preserve the pre-existing worktree changes; do not stage or commit.

## Execution Timeline

- 2026-11-04 04:00:28 UTC: Resumed the active PSM goal in `C:\RE\wt\global-isolated-dfg\re`; reviewed current worktree state and the unchecked P4/G07 dynamic stack-activation item.
- 2026-11-04 04:00-04:05 UTC: Confirmed existing tests cover a direct leaf call, a pointer-only relay, self-recursion, and equal-offset frame separation. Selected mutual recursion as the missing high-value call-SCC case; the resolver already has conservative recursive-frontier behavior, so this checkpoint targets regression coverage rather than changing the memory algorithm.
- 2026-11-04 04:05-04:10 UTC: Added the Low P-code caller, mutually recursive A/B functions, and assertions for exact store/call provenance, frame-local exclusion, incomplete status, and OTel binding evidence.
- 2026-11-04 04:10-04:15 UTC: The first build invocation used a nested `cmd /c` while also selecting `cmd` as the shell and failed immediately with a shell syntax error. Retried from PowerShell using `cmd.exe /c`; the REWRITE build completed and generated both reports.
- 2026-11-04 04:15-04:20 UTC: Reviewed the semantic report. Corrected an inaccurate first Mermaid sketch that showed the depth-2 recursion reaching the base case on the first B-to-A return; the final diagram shows the A/B cycle repeating until A observes depth zero.
- 2026-11-04 04:20-04:31 UTC: Regenerated reports, passed focused VERIFY, ran the direct filtered GoogleTest, parsed the complete categorized Mermaid corpus, and updated the P4/G07 progress log and report navigation.

## Implementation Details

[`class_recovery_stress_tests.cppm`](../services/class-recovery/tests/class_recovery_stress_tests.cppm) adds `ClassRecoveryStackMemoryIntegration.MutualRecursionPreservesEscapedCallerStackObjectBinding`. The caller allocates a local at entry RSP-0x20, passes it in RCX with depth 2, and reads object+8 afterward. Function A decrements depth and calls B; B calls A with the same pointer and depth. A's base case writes `0x5a` through RCX+8. A and B also write `0xe1` and `0xe2` to their own RSP-0x18 locals, matching the caller field's static displacement.

The test requires the concrete `0x5a` candidate to retain the outer call, both distinct SCC callsites, and base STORE provenance. It excludes both RSP-local stores, checks the exact stack-owner binding span and structured log, and keeps the overall query/model partial with the recursive-memory frontier. No production resolver behavior changed in this checkpoint.

The test generates paired reports:

- [`semantic_model/MutualRecursionPreservesEscapedCallerStackObjectBinding.md`](../services/class-recovery/tests/reports/semantic_model/MutualRecursionPreservesEscapedCallerStackObjectBinding.md) shows the call-route evidence, uncertainty, and the corrected repeated-cycle Mermaid diagram.
- [`global_dfg/interprocedural/MutualRecursionPreservesEscapedCallerStackObjectBinding.md`](../services/class-recovery/tests/reports/global_dfg/interprocedural/MutualRecursionPreservesEscapedCallerStackObjectBinding.md) shows the caller -> A -> B -> A call graph, Low P-code, local graphs, and bounded DFG traversal. The forward traversal from the base constant correctly remains partial at `unknown_store_aliases`; the semantic route diagram and resolver assertions provide the complete finite candidate path without hiding that frontier.

Updated the test navigation in [`tests/README.md`](../services/class-recovery/tests/README.md), the report catalog in [`reports/README.md`](../services/class-recovery/tests/reports/README.md), and the P4/G07 progress log in [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). The dynamic invocation-identity checklist remains open.

## Problems and Resolutions

- The initial test command failed with `The syntax of the command is incorrect` because `cmd` was selected as the shell and `cmd /c` was nested inside it. Reissued the same build through PowerShell with `cmd.exe /c`; no project or compiler failure was involved.
- Manual report review found a logic error in the first diagram: with depth 2, A -> B -> A does not immediately reach A's base case. The diagram was changed to show the guard at A and the repeated A/B cycle, then the report was regenerated and Mermaid validation rerun.
- The raw forward DFG slice from the base-case constant ends at the explicit `unknown_store_aliases` frontier. This is the service's bounded DFG result, not a lost resolver route: the test checks the separate `resolve_value_at` candidate's caller/A/B callsite and STORE provenance, and the semantic Mermaid diagram explains that finite route while retaining the recursive Unknown frontier.
- No implementation, focused-test, snapshot, or final Mermaid failures remain. The broader P4/G07 dynamic activation model is still intentionally unresolved.

## Validation

| Command/check | Result |
|---|---|
| `cmd /c build.bat class_recovery --test --snapshot-mode=REWRITE --gtest_filter=ClassRecoveryStackMemoryIntegration.MutualRecursionPreservesEscapedCallerStackObjectBinding` with `shell=cmd` | Failed immediately (about 0.16 s) with a command-shell syntax error; no build started. |
| `cmd.exe /c "build.bat class_recovery --test --snapshot-mode=REWRITE --gtest_filter=ClassRecoveryStackMemoryIntegration.MutualRecursionPreservesEscapedCallerStackObjectBinding"` from PowerShell, initial report generation | Passed the filtered GoogleTest and loader-identity CTest entry; both reports were generated. About 5.5 minutes including snapshot-mode reconfiguration and dependent module rebuild. |
| `ctest --test-dir build -R "^class_recovery_mermaid_validation$" --output-on-failure` before the diagram correction | Passed the then-current report set in 58.61 s. This was superseded by the final post-correction parser run below. |
| Same focused REWRITE command after correcting the diagram | Passed the filtered test and loader-identity test, regenerated both report snapshots, and completed in about 49.5 s with the build mode already set to REWRITE. |
| `cmd.exe /c "build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryStackMemoryIntegration.MutualRecursionPreservesEscapedCallerStackObjectBinding"` | Passed the filtered GoogleTest, loader-identity target, and exact snapshot comparison. About 149 s including mode reconfiguration and rebuild. |
| `& .\build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoveryStackMemoryIntegration.MutualRecursionPreservesEscapedCallerStackObjectBinding` | Passed 1/1 GoogleTest in 30 ms under the VERIFY-built executable. |
| Final `ctest --test-dir build -R "^class_recovery_mermaid_validation$" --output-on-failure` | Passed the complete categorized report corpus in 23.63 s; the new diagrams were included. |
| `git diff --check` on changed tracked code/docs/plan/report paths; trailing-whitespace and `Parse error` scans on both new reports | Passed; scans found no trailing whitespace or parse-error text. Git emitted only expected LF-to-CRLF working-copy notices. |

The full Class Recovery GoogleTest suite was not run: this checkpoint changes only one focused fixture and its snapshots, so the filtered test plus full report-corpus parser provided direct coverage without rerunning unrelated integration suites. The two build commands execute the filtered GoogleTest through the configured test target and also run the small loader-identity CTest target.

## Performance and Process Reflection

This checkpoint took about 31 minutes wall-clock (04:00-04:31 UTC). Estimated active work: about 6 minutes inspecting existing recursion and stack-binding behavior; 9 minutes writing and reviewing the fixture/report; 10 minutes in build and test waits; and 6 minutes in report, documentation, and final validation. Timing is estimated from command checkpoints. The initial REWRITE mode switch took about 5.5 minutes; the incremental REWRITE took about 49.5 seconds; the VERIFY mode switch took about 149 seconds; the final complete Mermaid parser took 23.63 seconds; the direct focused test took 30 ms. The first command-shell invocation cost less than one second and was immediately corrected. The first diagram review caught a semantic presentation error before final verification.

The focused GoogleTest was run four times in total: initial REWRITE, final REWRITE, VERIFY, and one direct executable run. The report parser was run twice; only the second run is final acceptance because it followed corrected snapshot generation. The full Class Recovery suite was skipped to avoid paying its unrelated execution cost for a one-fixture change. Switching snapshot modes is the main avoidable build cost; similar work should keep one mode for all edits and run exactly one final mode switch. No agents, additional worktrees, conflicts, rebases, staging, or commits occurred. The pre-existing dirty worktree was preserved.

## Final Outcome

The mutual-recursion stack-binding boundary now has a dedicated, snapshot-verified integration regression with a logically reviewed semantic route diagram and a raw interprocedural graph report. It proves that one bounded concrete candidate survives A -> B -> A, excludes equal-displacement activation-local stores, and retains the recursive Unknown frontier. Test/report navigation and the plan's progress log are updated.

This does not implement an unbounded dynamic activation identity, a general recursive-memory fixed point, or full P4/G07. The work confirms bounded candidate resolution for one exact stable-pointer mutual cycle; arbitrary recursive aliasing, activation lifetimes, and broader G07 conditions remain open. The overall PSM goal remains active.
