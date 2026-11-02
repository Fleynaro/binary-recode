# P5 Affine Scalar-Guard Projection Execution Report

## Task Statement

Continue implementing the Program Semantic Model in the `global-isolated-dfg` worktree. Address the P5 gap for scalar guard projection through computed, same-width affine call actuals. Preserve exact width, callsite/context, certainty, and overflow requirements, and never treat computed arithmetic as exact value identity. Add focused positive and negative Low P-code coverage, regenerate and inspect paired semantic-model and Global DFG reports, update the plan and module documentation, and validate the result. Do not claim the overall Program Semantic Model objective is complete as part of this bounded change.

## Execution Timeline

- 2026-11-02 06:27 UTC (approx.): Resumed work in `C:\RE\wt\global-isolated-dfg\re` on branch `re/global-isolated-dfg`; reviewed the active P5 test and implementation state.
- 2026-11-02 06:29:22 UTC: Created this report before changing source/test files.
- 2026-11-02 06:30-07:20 UTC (approx.): Completed the bounded Low-P-code affine resolver and expanded the fixture to cover exact COPY, stale overwritten actual, partial SUBPIECE/INT_ZEXT, and `selector + 1`. Updated rule-set v46 compatibility and documentation.
- 2026-11-02 07:20-07:40 UTC (approx.): Diagnosed two focused-test failures: literals were incorrectly looked up as call formals, then affine-adjusted and plain constants had incompatible equality keys. Fixed both.
- 2026-11-02 07:40 UTC (approx.): Focused REWRITE passed and generated the paired P5 reports.
- 2026-11-02 07:41-07:56 UTC (approx.): Full VERIFY found stale v45 report snapshots after the v46 model identity change: 160 GoogleTests failed snapshot comparisons. The loader target passed and Mermaid validation passed. A representative diff confirmed the old v45 rule/model hash versus the generated v46 rule/model hash.
- 2026-11-02 07:56-08:11 UTC (approx.): Full REWRITE regenerated the report snapshots; all three CTest targets passed. Compared generated reports against their checked-in counterparts and ran `git diff --check`.

## Implementation Details

- Added bounded same-width `INT_ADD`/`INT_SUB` scalar normalization, capped at 16 affine steps. The resolver accepts one ordinary constant operand, rejects unsupported subtraction direction and width changes, and uses modular bit-vector arithmetic.
- Preserved arithmetic outputs as computed values. The guard constraint carries source/operation provenance and emits only MAY type-assignability; it does not create ExactBits or SameType identity.
- Normalized exact scalar literals before call-argument lookup so invariant guard literals such as `tag == 1` are not mistaken for callee formals.
- When comparing a scalar equality to an exact resolver-proven numeric constant, both operands now use a consistent width-aware bit-vector key. Unresolved and mapped-address constants retain canonical identity.
- Expanded `RebasesScalarGuardAcrossCallOnlyRelayByExactAndAffineActuals` to validate an exact alias positive route, stale changed actual negative route, partial-width conversion negative route, and affine `selector + 1` positive route, including provenance and telemetry.
- Updated the v46 rule-set compatibility, plan, test README, and paired reports. Fixture values are reader selector `7` and affine caller selector `6`.
- Updated paired reports:
  - [Semantic model report](../services/class-recovery/tests/reports/semantic_model/ScalarGuardRebasesAcrossCallOnlyRelay.md)
  - [Global DFG report](../services/class-recovery/tests/reports/global_dfg/interprocedural/ScalarGuardRebasesAcrossCallOnlyRelay.md)
- Main code/test/plan references: [semantic constraints](../services/class-recovery/src/semantic_type_constraints.cppm), [type-capability integration tests](../services/class-recovery/tests/class_recovery_type_capability_tests.cppm), [test README](../services/class-recovery/tests/README.md), [PSM design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- Initial builds failed because an OTel attribute call received an ambiguous `uint32_t` and because Global DFG index APIs return iterator/entry views rather than pointers. Both compile errors were fixed with an explicit signed 64-bit conversion and correct iterator/value handling.
- The first runnable fixture exposed a missing exact-value COPY in the affine setup; added an explicit COPY so the test distinguishes the original selector from the computed actual.
- The focused test initially failed because a constant guard operand was treated as a formal. Diagnostics identified a missing `(call, formal)` key for the literal occurrence; constants are now normalized before call substitution.
- The next focused failure showed a key mismatch: reader literal `7` adjusted to `6` used a numeric key while caller literal `6` kept canonical identity. Both exact scalar equality constants now use the same width-aware representation.
- Full VERIFY then reported 160 snapshot failures because v46 changes the global model identity in reports even for unrelated fixtures. A full REWRITE refreshed those snapshots; the subsequent complete test and report-parser run passed.
- A first manual generated/snapshot comparer failed because this environment's PowerShell/.NET does not provide `Path.GetRelativePath`. Replaced it with root-prefix-relative paths. The corrected set comparison found 366 common reports with zero content differences; eight generated-only outputs and three snapshot-only files are described under Validation.
- CMake mode switches and C++ module dependencies caused several multi-minute rebuilds. The broad VERIFY and REWRITE were run once each; no further full VERIFY was needed after full REWRITE plus direct byte-for-byte comparison of all paired report files.

## Validation

- Focused command, final successful run:
  - `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapabilityIntegration.RebasesScalarGuardAcrossCallOnlyRelayByExactAndAffineActuals --snapshot-mode=REWRITE`
  - Result: successful build; 2/2 CTest targets passed (filtered class-recovery executable and loader identity). The focused test passed and wrote both report snapshots.
- Full VERIFY command, one run:
  - `.\build.bat class_recovery --test --snapshot-mode=VERIFY`
  - Result: 2/3 CTest targets passed. The main executable ran 304 tests and reported 160 snapshot mismatches; one example showed v45 versus v46 model identity. Loader identity passed. Mermaid validation passed, parsing 5,894 diagrams across 825 reports. Total CTest time: 883.59 seconds; this was a stale-snapshot failure, not a final result.
- Full REWRITE command, one run:
  - `.\build.bat class_recovery --test --snapshot-mode=REWRITE`
  - Result: 3/3 CTest targets passed. The main executable ran 304 tests from 55 suites: 303 passed, `ClassRecoverySnapshotStore.ProcessQuotaWorker` was skipped by its guard, and three tests remain disabled. Loader identity passed. Mermaid validation parsed 5,904 diagrams across 825 Markdown reports. Total CTest time: 916.82 seconds; main suite 870.67 seconds and Mermaid validation 45.65 seconds.
- Post-REWRITE report comparison:
  - Compared SHA-256 hashes under `build/test-reports/class_recovery` and `services/class-recovery/tests/reports`.
  - 374 generated reports, 369 checked-in snapshots, 366 common paths, and zero byte differences among the common paths. Eight generated-only outputs are unsnapshotted test/performance reports; three snapshot-only files are existing `README.md`/older tagged-pointer report paths not emitted by this run. No unmatched files were deleted.
- `git diff --check`: passed with no whitespace errors. Git emitted expected LF-to-CRLF conversion warnings for many edited report files.
- The focused command was run five identifiable times in the resumed diagnostic phase: four failed before the final pass. Earlier iterations before context compaction included two compile failures and additional failing focused runs; their exact invocation count is not recoverable from retained tool output. Their failure classes and known durations are recorded above and below rather than presented as exact counts.
- A manual comparison attempt using `Path.GetRelativePath` failed once in about 3 seconds due to the older runtime API; one corrected set comparison exited nonzero because it treated expected unpaired generated/legacy files as errors; the final common-path hash comparison passed in about 4 seconds.

## Performance and Process Reflection

- Total elapsed wall-clock time was approximately 104 minutes, from the 06:27 UTC resumed investigation to the 08:11 UTC final check. Exact stage timing was not recorded continuously; the timestamps and command durations below are tool-reported where available and otherwise estimates.
- Estimated time split: about 45-50 minutes investigating/editing and reviewing reports/docs; about 50-55 minutes building and waiting for focused/full tests and the report parser. The full VERIFY consumed 883.59 seconds and failed only after executing the suite; the full REWRITE consumed 916.82 seconds and passed.
- The focused test executable itself completed in under one second. C++ module-interface rebuilds dominated focused iterations, typically about 3-4 minutes when the semantic module changed; test-only changes rebuilt much faster.
- Known command counts: one full VERIFY, one full REWRITE, one successful focused REWRITE among five identifiable focused invocations in this continuation, one failing initial report-comparison script, one corrected set comparison, one final passing common-report comparison, and one `git diff --check`. Additional earlier focused attempts preceded context compaction, so their exact count could not be recovered.
- Running full VERIFY before all v46 snapshots were refreshed cost about 14.7 minutes and exposed the broad report-identity effect. A faster workflow would have performed a focused REWRITE first, then one full REWRITE, followed by direct snapshot equality and parser validation; that ordering would have avoided the failed full VERIFY run.
- No agents, parallel worktrees, rebases, blocked files, or duplicated edits were involved. The worktree retains the user's existing uncommitted changes; no commit was requested or made.

## Final Outcome

The P5 affine scalar-guard route is implemented with bounded same-width modular reasoning, provenance, and safe MAY-only semantics. Positive and negative Low P-code cases pass; paired reports were regenerated and inspected; the complete Class Recovery REWRITE suite, loader test, and Mermaid validation pass. All 366 generated/snapshot report pairs compare byte-for-byte with zero mismatches. The eight generated-only outputs and three existing snapshot-only files remain untouched because they have no corresponding pair in this run.

The overall Program Semantic Model objective remains active and incomplete. This change closes only the bounded affine equality case; masked and ordering guards, unsupported conversions, the remaining P5 matrix, L11 density validation, P10/P12 gates, and the wider plan still require work.
