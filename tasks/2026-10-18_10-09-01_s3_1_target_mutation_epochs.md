# S3.1 Target Mutation Epochs and Fresh Semantic Evidence

## Task Statement

Implement the S3.1 adversarial-path gate from the Program Semantic Model design. On fixed local Global DFG graphs, exercise target-table states T0 through T6 and verify that each newly built semantic generation reflects the current target facts. Reject stale target-only support after a target mutation, and ensure an open residual alternative cannot establish a must-current discriminator/tag claim. Add the plan-required focused integration coverage, paired reports where applicable, update the design and test documentation, run focused and directly dependent validation, and commit this savepoint. Keep the broader Program Semantic Model objective active until every planned S2/S3 and later stress/scale gate is complete.

## Execution Timeline

- 2026-10-18 10:09:01 UTC: Started S3.1 after S2.11 was saved as commit `2f1ecbd9`.
- 2026-10-18 10:11 UTC: Confirmed S2.11's 108 Class Recovery GoogleTests and Mermaid validation passed in snapshot REWRITE and VERIFY modes.
- 2026-10-18 10:12-10:17 UTC: Traced the isolated target-overlay design and added a bounded initial target-fact input to the Class Recovery build policy. The initial non-test build failed in 6.2 seconds because the preserved CMake cache had `BUILD_TESTING=OFF`; the focused test-mode build then configured testing and exposed a GTest macro parsing error after 83.2 seconds. The test assertion was split into a named local to avoid the macro comma parse.
- 2026-10-18 10:18-10:45 UTC (approx.): Added the seven-stage fixed-graph integration fixture, paired report generation, telemetry assertions, policy validation and documentation. The first full compile/test iteration exposed two semantic gaps: callee STORE provenance was discarded by discriminator analysis, and caller object memory bases were not mapped onto the callee ABI argument register. The first attempt to capture the newly recovered cross-function STORE was rejected by snapshot validation.
- 2026-10-18 10:46 UTC (approx.): Updated the resolver to map only exact same-object full-width COPY aliases across a call; updated discriminator evidence to retain a selected callee STORE's function-qualified provenance; and extended snapshot validation to accept only cross-function alternatives bridged by a call-argument relation and, when indirect, the exact selected candidate. Corrected the test to distinguish whole-state must certainty from route-local may certainty: all alternatives can agree on one must-current value while each individual disjunct remains `may`.
- 2026-10-18 10:47-10:55 UTC (approx.): A full 109-test run caught an actual regression: internally discovered partial feedback rows were suppressing unresolved static-dispatch frontiers. Distinguished explicit closed input seeds from internally discovered rows; only the former can close an unresolved target expression. All previous Class Recovery tests then passed, leaving only the new report snapshots stale.
- 2026-10-18 10:56-10:59 UTC: Rewrote the S3.1 paired reports and completed a full Class Recovery VERIFY run: 109/109 GoogleTests passed and Mermaid validation passed. Final diff review and savepoint commit follow.

## Implementation Details

- Added bounded `initial_analysis_call_targets` to [`core/contracts/class_recovery.cppm`](../core/contracts/class_recovery.cppm), with equality support in [`core/contracts/global_dfg.cppm`](../core/contracts/global_dfg.cppm). Class Recovery validates each supplied row against installed indirect-call sites and candidate functions, seeds only the per-build immutable query overlay, exposes bounded telemetry, and merges the selected rows into the resulting semantic model.
- Added [`class_recovery_target_overlay_integration_tests.cppm`](../services/class-recovery/tests/class_recovery_target_overlay_integration_tests.cppm), which reuses four unchanged local graphs and builds fresh model generations for T0-T6. It verifies candidate and call-argument replacement, open-residual behavior, must-current discriminator handling, fixed graph/target revisions, snapshot round-trip, and build-span instrumentation.
- Extended [`global_dfg_service.cppm`](../services/global_dfg/src/global_dfg_service.cppm) to translate callee memory bases only when caller and callee resolve to the same exact full-width COPY-normalized input, and to retain selected cross-function reaching STORE provenance for discriminator evidence.
- Extended [`semantic_snapshot_codec.cppm`](../services/class-recovery/src/semantic_snapshot_codec.cppm) to validate cross-function current-memory alternatives through call-argument provenance and selected indirect targets.
- Preserved unresolved feedback frontiers unless a caller explicitly supplies a closed target set. This keeps internally discovered candidates as partial evidence.
- Added paired raw Global DFG and semantic-model reports for all seven stages under the existing report categories. Updated [`services/class-recovery/README.md`](../services/class-recovery/README.md), [`tests/README.md`](../services/class-recovery/tests/README.md), and test registration.

## Problems and Resolutions

- The default build cache had tests disabled, so the first command could not find the test target. Re-ran through the module wrapper in `--test` mode, which configured the target.
- An `EXPECT_EQ` call treated a comma in a temporary set expression as an additional macro argument. Bound the expected set to a local before asserting.
- Cross-function current-state resolution initially found no callee STORE when the caller object was held in a preserved register and the callee used its ABI argument register. Added a conservative ABI-input mapping requiring exact identity after full-width COPY aliases; computed pointer expressions and PHIs do not qualify.
- Snapshot encoding initially rejected the legitimate callee STORE route because it required all memory-state provenance to be function-local. The codec now checks a same-function STORE/value pair and an exact call-argument bridge, plus candidate membership at indirect sites.
- The first whole-state assertion incorrectly required every alternative route to be individually `must`. It now checks that the complete fact is `must` and every route carries constant `0x3`; route-local `may` certainty is retained and visible in the report.
- The first full suite after adding target overlays found that internal partial feedback rows could suppress static-dispatch incompleteness. Only an explicit closed seed now suppresses that frontier. The full test run passed after this correction.
- Snapshot REWRITE and VERIFY each trigger CMake reconfiguration and broad test-module recompilation in this configuration. Each mode was run once after the final semantic changes; repeating them during ordinary edits was avoided.

## Validation

- `services/class-recovery/build.bat` — failed after 6.2 seconds before compilation: `unknown target 'class_recovery_tests'` because tests were disabled in the existing CMake cache.
- `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryTargetOverlayIntegration.*` — first compile failed after 83.2 seconds on the GTest macro issue described above.
- Focused iterations after code changes — the first test run exposed failing must-current and snapshot-provenance assertions; after corrections, the test passed in both REWRITE and VERIFY modes, including Mermaid validation.
- `services/class-recovery/build.bat --test` — first full run completed in about 44 seconds: 101/109 tests passed; seven cases had stale generated report snapshots and one uncovered the unresolved-frontier regression. After fixing the regression, the next full run completed in about 103 seconds: 108/109 passed, with only the new S3.1 snapshots needing regeneration.
- `services/class-recovery/build.bat --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryTargetOverlayIntegration.*` — passed after final logic changes; rewrote seven semantic reports and seven raw Global DFG reports. Mermaid validation passed.
- `services/class-recovery/build.bat --test --snapshot-mode=verify` — final full check passed: 109/109 Class Recovery GoogleTests, including the 10,000-function relay test; Mermaid validation passed. The focused test executable took about 8.4 seconds, Mermaid validation about 12.8 seconds, and total CTest time was 21.3 seconds after compilation.
- `git diff --check` — passed. It emitted only Git line-ending conversion warnings for modified Windows-worktree files.

## Performance and Process Reflection

- Total wall-clock time from task start to final validation is approximately 51 minutes.
- Approximate active investigation/design time: 14 minutes; editing and report updates: 12 minutes; build/test execution and waiting: 19 minutes; remaining time was tool and output inspection overhead. These are estimates based on command wall times and the UTC start/current timestamps.
- The no-test-target failure took 6.2 seconds. One initial test build took 83.2 seconds before the GTest source error. Three later full module builds took roughly 44, 103, and 95 seconds; the REWRITE and VERIFY mode switches each caused broad test-module recompilation. The final test pass took 21.3 seconds including Mermaid parsing, with the 10k relay case taking about 7.8 seconds inside the GoogleTest executable.
- The 10,000-function stress test was kept in the full Class Recovery validation because the S3.1 code changes shared build/model and target-overlay paths. The complete repository suite was not run; only the affected Class Recovery service target and its Mermaid report validator were exercised.
- No parallel agents or worktree conflicts occurred. The main inefficiency was discovering the scope of snapshot-mode cache invalidation late; future milestones should batch report updates and switch modes only after semantic assertions stabilize.

## Final Outcome

S3.1 is implemented and passes the full Class Recovery service suite with verified paired reports. The commit is the requested savepoint; the broader PSM plan remains active. The next planned adversarial case is S3.2: one shared handler with distinct callback and table-slot receiver routes, while rejecting unsupported Task/Entity unification and scalar-callback-as-vfptr claims. Later S3 cases and the remaining persistence, scale, and release gates are still outstanding.
