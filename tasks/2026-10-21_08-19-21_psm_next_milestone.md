# Program Semantic Model Next Milestone

## Task Statement

Continue the active Program Semantic Model implementation goal after checkpoint commit `70589b33`. From the next open P2 gate, implement a focused cancellation-responsiveness slice: poll cancellation inside long semantic value-use and relation scans, return a typed cancellation without publishing partial state, and prove the callback can re-enter bounded Global DFG inventory queries. Add focused coverage, telemetry, and design progress notes. Keep the broader P2 graph-residency requirement and full-program PSM objective open until their complete acceptance criteria are met.

## Execution Timeline

- 2026-10-21 08:19:21 UTC - Created this report immediately after committing the external memory no-write contract slice and before reviewing the next plan milestone.
- 2026-10-21 08:20 UTC - The plan's remaining checklist confirms that P2 graph residency is the next foundational open gate: `FunctionWork` retains a `shared_ptr` for every function throughout PSM build, and 100+ use sites depend on those handles. Selected this gate before layering more semantic rules on top of the unbounded source-body lifetime.
- 2026-10-21 08:23-08:29 UTC - Implemented bounded cancellation polling in operation, field-evidence, and relation use-role scans; instrumented the dedicated stage and added a deterministic single-function cancellation regression.
- 2026-10-21 08:29-08:34 UTC - The first attempts exposed a callback checkpoint that fired before the intended scan and a stress report whose Mermaid diagram exceeded the validator's edge limit. Corrected the checkpoint calculation and kept this lifecycle test report-free.
- 2026-10-21 08:34-08:37 UTC - Re-ran the focused test and full Class Recovery verification suite successfully, reviewed the final diff, and ran `git diff --check`.

## Implementation Details

The remaining P2 items include paged stable function identity, short-lived bounded graph leases, a compact cross-stage handoff, body eviction without function omission, and broader cancellation/short-lock coverage. The current `FunctionWork` still retains graph bodies and raw pointers across the build; that architectural requirement remains open. This slice closes one bounded responsiveness gap: `derive_semantic_use_observations` now polls the caller's cancellation callback every 256 operation, field, and relation rows, returns a stable stage name and scan counts, and causes the enclosing staging build to return a typed cancellation before publication. The new regression cancels in the first 256-operation batch, re-enters bounded Global DFG inventory from the callback, checks span attributes, and verifies a previously returned snapshot remains byte-for-byte unchanged.

The implementation and test are in [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) and [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm). User-facing service documentation, test rationale, and the PSM design progress note were updated in the service README files and [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). No full graph report is generated for the large cancellation fixture because its 261-operation graph exceeds the report validator's 500-edge diagram cap; this case validates cancellation lifecycle, not graph semantics.

## Problems and Resolutions

1. The first filtered REWRITE run cancelled at the pre-publication checkpoint, not in use-role extraction, because the test's assumed fixed checkpoint count did not include the identity-scan batch polls. The callback count is now derived from the exact graph operation/value counts, and the regression asserts the use-observation span reports exactly 256 operations.
2. Generating a paired DFG report for the 261-operation stress graph caused the Mermaid validator to reject a diagram above its 500-edge limit. The report generation was removed for this lifecycle-only test; existing smaller semantic fixtures continue to cover report generation and graph truth.
3. An attempted assertion used `DiagnosticCaptureScope` to capture an informational diagnostic, but that helper captures required logs only. The invalid assertion was removed; the implementation still emits the structured diagnostic, while the test verifies the exact cancellation span and result.
4. One inspection command used an invalid PowerShell wildcard pattern around `node_modules` and emitted an oversized minified source-map output. No repository files were changed by that command; subsequent inspection used bounded `git diff` reads.

## Validation

Validation was run through the repository's Class Recovery wrapper, focused first and then at the complete relevant suite level:

- `.\build.bat class_recovery --test --snapshot-mode=REWRITE --gtest_filter=ClassRecoveryMutationTest.LargeFunctionCancellationIsPolledInsideValueUseScan` - failed once because cancellation landed at `cancelled_before_publication`; CTest took about 17.84 s and the wrapper about 116 s while incrementally configuring/compiling.
- `.\build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryMutationTest.LargeFunctionCancellationIsPolledInsideValueUseScan` - failed once due the invalid diagnostic-capture expectation and Mermaid edge cap; the selected test itself failed in under 0.2 s and report generation took about 17.8 s; wrapper time was about two minutes.
- `.\build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryMutationTest.LargeFunctionCancellationIsPolledInsideValueUseScan` - passed CTest 2/2; selected test took 0.22 s, report validation 23.15 s, total 23.40 s. Incremental wrapper configure/compile took about 51 s.
- `.\build.bat class_recovery --test --snapshot-mode=VERIFY` - passed CTest 2/2; test executable took 14.48 s, report validation 23.43 s, total 37.95 s. Ninja reported no build work.
- `git diff --check` - passed; Git emitted only the repository's existing LF-to-CRLF working-copy notices.

The two failed test runs were implementation/test-harness issues, not toolchain or infrastructure failures. The full project test suite was intentionally not run because only the Class Recovery service and its reports are affected.

## Performance and Process Reflection

Elapsed wall time was about 18 minutes (08:19:21-08:37:17 UTC). Estimated effort: 4 minutes plan/source investigation, 5 minutes implementation and test edits, 7 minutes builds and test/report waits, and 2 minutes final review/reporting. The focused test command ran three times (two failed, one passed); the full Class Recovery VERIFY command ran once; `git diff --check` ran once. The second failed run and oversized PowerShell output were the main avoidable friction. The focused wrapper recompilation and Mermaid validation dominate validation time; for this lifecycle case, keeping report generation off the stress fixture removed a repeated validator failure without reducing graph-semantic coverage elsewhere. No parallel agents, worktree conflicts, rebases, or duplicated edits occurred.

## Final Outcome

The semantic use-role scan now has bounded cancellation checks, a typed non-publication failure path, stage telemetry, and focused lifecycle coverage. The complete Class Recovery VERIFY suite passes. This closes only a cancellation-responsiveness slice; P2 bounded graph residency and the remaining PSM plan requirements are still open, so the active overall goal is not complete. Next work should address compact cross-stage function state and bounded source graph-body residency.
