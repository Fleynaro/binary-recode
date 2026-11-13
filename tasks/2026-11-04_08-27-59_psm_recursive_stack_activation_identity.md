# Program Semantic Model Recursive Stack Activation Identity

## Task Statement

Continue the Program Semantic Model implementation in the `global-isolated-dfg` worktree and advance a high-priority open P4 requirement from the design plan: safely model caller-owned stack objects passed through exact interprocedural calls, including recursive call paths. Inspect the existing Global DFG memory resolver and Class Recovery memory bindings, identify the narrowest unsound or missing behavior, implement a bounded correction with focused regression coverage, preserve activation-local stack separation, and retain conservative uncertainty where dynamic activation identity cannot be proven. Add or update required telemetry and Markdown reports, validate the focused checks, preserve unrelated worktree changes, and do not stage or commit.

## Execution Timeline

- 2026-11-04 08:27:59 UTC — Started the next high-priority P4 continuation after completing the focused guarded-conjunction checkpoint.
- 2026-11-04 08:30 UTC — Inspected the open P4/G07 activation-binding item, the owner-bound stack coordinate contract, the root-query guard in `resolve_memory_locked`, the exact pointer-argument rebasing route, and existing recursive stack regressions.
- 2026-11-04 08:34 UTC — Added a proposed assertion that the root STORE remain a candidate after a recursive CALL. The focused test failed: the only returned alternative was the explicit nested-activation Unknown at call depth 2. This exposed that the proposed expectation would claim a value route without invocation identity or a no-alias proof.
- 2026-11-04 08:37 UTC — Reframed the regression to test both sides of the boundary: the same owner-bound coordinate must resolve the root STORE before the recursive call, while the post-call query must remain partial and must not promote the nested base-case constant to MUST. Corrected the explanatory source sketch to match the fixture's zero return.
- 2026-11-04 08:42 UTC — Regenerated the paired semantic-model and raw Global DFG report snapshots in REWRITE mode. The reports now distinguish the root pre-call MUST candidate from the post-call `stack_frame_activation_context_unavailable` frontier.
- 2026-11-04 08:44 UTC — The categorized Mermaid validator passed for the complete report corpus.
- 2026-11-04 08:49 UTC — Reconfigured to VERIFY, rebuilt the focused target, and confirmed the targeted test passes against the checked-in report snapshots.
- 2026-11-04 08:53 UTC — Scoped whitespace validation passed and the P4 plan log was updated with the remaining limitation.

## Implementation Details

This checkpoint tightens the existing recursive-frame regression rather than changing resolver semantics. The test in [class_recovery_lifetime_integration_tests.cppm](../services/class-recovery/tests/class_recovery_lifetime_integration_tests.cppm) now makes two queries against the actual Class Recovery overlay:

- Before the recursive CALL, the root activation's prior STORE resolves as a complete MUST candidate with that STORE in provenance.
- Before the post-call LOAD, Global DFG keeps an unresolved `stack_frame_activation_context_unavailable` frontier and does not promote the nested `0x22` base-case STORE to a root MUST value.

The test still checks the boundary span attributes and diagnostic log. The paired reports are [the semantic-model report](../services/class-recovery/tests/reports/semantic_model/RecursiveStackStoreDoesNotCrossActivationBoundary.md) and [the raw Global DFG report](../services/class-recovery/tests/reports/global_dfg/control_flow/RecursiveStackStoreDoesNotCrossActivationBoundary.md). The latter's query observation explicitly separates the pre-call result from the post-call result; the former includes a Mermaid diagram showing the two activation routes. The fixture source sketch was corrected so its declared return value agrees with the Low P-code.

The open design checklist was not marked complete: static owner identity is still not a dynamic invocation identity, so the resolver does not follow a local stack object's contents through arbitrary recursive activations. No safe production change was justified by this investigation; returning the root candidate after recursion would require a dynamic binding or proof that the callee cannot alias the frame. The evidence and remaining P4 requirement are recorded in [the design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- The first new assertion required a root STORE candidate in the post-call result. It failed because the resolver returned only an Unknown alternative whose detail named the static owner, same function, and nested call depth. This is the current conservative behavior when no dynamic frame binding exists; preserving the value as a concrete candidate would be unjustified without alias evidence. The test was changed to check the root STORE before recursion and the explicit Unknown after recursion.
- One initial `cmd.exe` build invocation had incorrect nested quoting and failed before starting compilation (about 0.1 seconds). Reissuing it with PowerShell single-argument quoting fixed the command.
- The first VERIFY run after changing the report failed only because the two checked-in snapshots still contained the old text. REWRITE regenerated the snapshots; the final VERIFY run passed.
- CMake's `RECODE_TEST_SNAPSHOT_MODE` switch forces a broad rebuild of the Class Recovery test target in this configuration. This was needed once for REWRITE and once for VERIFY; it was not a source compile failure.

## Validation

- `cmake --build build --target class_recovery_tests --parallel 4` — passed during focused iteration (three incremental builds: approximately 11.5 s, 10.7 s, and 10.3 s). One extra incremental invocation after configuration reported `ninja: no work to do` (1.4 s).
- `ClassRecoveryStackMemoryIntegration.RecursiveStackStoreDoesNotCrossActivationBoundary` — initial attempted post-call-candidate assertion failed (about 0.14 s); after correction, REWRITE passed (about 0.13 s) and final VERIFY passed (about 0.17 s). The first VERIFY attempt between edits reported the expected stale-snapshot mismatch; it was resolved by regenerating both reports.
- `cmake -S . -B build -DRECODE_TEST_SNAPSHOT_MODE=REWRITE` — passed in 7.6 s; the broad `class_recovery_tests` rebuild passed in about 94 s.
- `ctest --test-dir build -R '^class_recovery_mermaid_validation$' --output-on-failure` — passed in 49.7 s; this parsed the categorized report corpus including both changed reports.
- `cmake -S . -B build -DRECODE_TEST_SNAPSHOT_MODE=VERIFY` — passed in 5.1 s; the broad focused-target rebuild passed in about 94 s.
- `git diff --check -- services/class-recovery/tests/class_recovery_lifetime_integration_tests.cppm services/class-recovery/tests/reports/global_dfg/control_flow/RecursiveStackStoreDoesNotCrossActivationBoundary.md services/class-recovery/tests/reports/semantic_model/RecursiveStackStoreDoesNotCrossActivationBoundary.md todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` — passed; Git printed only the repository's LF-to-CRLF notice for the plan file.
- The full Class Recovery suite and full PSM plan gate were not run. This checkpoint changed one regression and its reports; broad suite status is therefore not claimed.

## Performance and Process Reflection

Total elapsed wall time was about 25 minutes 19 seconds (08:27:59–08:53:18 UTC). Investigation and editing took an estimated 14–16 minutes; measured compilation/configuration took about 3 minutes 55 seconds; the Mermaid validator took about 50 seconds. The remaining time was command orchestration and waits between context checkpoints. Six build invocations were made, including two broad rebuilds caused by switching REWRITE/VERIFY, one no-op incremental check, and three focused incremental builds. The targeted GoogleTest was run six times: two runs exposed the invalid post-call assertion, one run detected stale snapshots, and three REWRITE/VERIFY runs passed after the correction. The focused report-corpus validator ran once. A full suite was skipped to avoid spending several additional minutes on unrelated tests after the changed focused scenario and corpus parser passed. For a similar change, run the root-before-call and recursive-after-call assertions before entering REWRITE mode; that would have avoided one diagnostic build and one report rewrite cycle.

## Final Outcome

The recursive stack test now clearly validates the exact root-frame behavior and the conservative nested-activation boundary, with accurate paired reports and passing focused VERIFY/Mermaid checks. The checkpoint does **not** implement the plan's dynamic invocation-qualified stack binding; this remains a high-priority P4/G07 follow-up. No unrelated worktree changes were staged or committed.
