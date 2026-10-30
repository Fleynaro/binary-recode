# Program Semantic Model Next Requirement Execution Report

## Task Statement

Continue implementing the complete Program Semantic Model and class-recovery service defined in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` and `todo/class-recovery/RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`. Reinspect the current repository state and unresolved plan requirements, select a concrete high-value gap, implement it without narrowing the requested end state, add focused regression coverage, run the relevant validation, and update the plan evidence. Keep the overall goal active until every requirement is implemented and verified.

## Execution Timeline

- 2026-10-28 19:42:15 UTC: Created this execution report before reviewing the next open requirement.
- 2026-10-28 19:46 UTC: Rechecked the active plan, source, and existing worktree. Confirmed that Global DFG assigns the same immutable block-summary guard to each operation in a block, while Class Recovery copied one full map row and expression per operation into every detached projection.
- 2026-10-28 19:49 UTC: Added a graph-projection compaction verifier and exact per-block guard storage with the original per-operation map as a conservative fallback. Updated guard consumers, projection-size estimation, release accounting, aggregate span attributes, and the structured handoff log.
- 2026-10-28 19:53 UTC: Added telemetry assertions to the 10,000-function/500,000-operation density fixture and included the source/retained/omitted guard-row counts in its generated performance artifact. Updated implementation/test documentation and the plan evidence without claiming whole-build memory bounds.
- 2026-10-28 19:59 UTC: Focused snapshot-VERIFY runs passed for the 10k density fixture and guarded-route integrations. The generated artifact confirms 500,000 source guard rows, 10,000 retained block rows, and 490,000 omitted duplicate rows; `git diff --check` passed.
- 2026-10-28 19:59:56 UTC: Final diff check passed for source, tests, documentation, plan evidence, and this execution report. The overall Program Semantic Model goal remains active.

## Implementation Details

- In [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm), replaced the boolean-only graph-compaction check with a plan that validates dense operation IDs, exact ordered block memberships, complete guard coverage, and equality of all guard semantics within each block. Typed guard alternatives must share pointer identity; a merely deep-equal or malformed row uses the full map fallback.
- `FunctionWorkGraphProjection` now retains one optional guard per block when proven safe. Its `operation_guard()` accessor maps a stable operation ID to its parent block and returns the exact representative; call-input, typed-guard, field-memory, and pointer-adjustment consumers use this accessor. Fallback projections preserve the original per-operation lookup behavior.
- Projection admission estimates now account for block-guard rows and one expression string per nonempty block. Release accounting counts retained facts and their actual vector/string capacities. The aggregate handoff span and required lifecycle log report source, retained, omitted guard rows, and compacted/fallback function counts.
- [`class_recovery_stress_tests.cppm`](../services/class-recovery/tests/class_recovery_stress_tests.cppm) asserts the measured guard-row reduction for the representative-density test and writes those counts into the generated performance artifact. [`src/README.md`](../services/class-recovery/src/README.md) and [`tests/README.md`](../services/class-recovery/tests/README.md) document the invariant, fallback, and fixture.
- Appended bounded P2 evidence to [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). The evidence explicitly keeps source-graph memory, whole-build RSS, P10, and the 200,000-function/10-million-operation gate open.

## Problems and Resolutions

- The first large patch did not apply because its context spanned adjacent documentation blocks with different wording. It changed no files; the change was split into smaller patches and applied successfully.
- One test-wrapper command had a mistaken source path while applying an accessor patch. It failed before editing; the corrected path applied cleanly.
- The test runner is exposed through a Windows command session capped at 30 seconds per wait. The 10k build/test therefore required bounded session continuations; the process completed normally and no tests timed out.
- Remaining limitation: the optimization compacts detached Class Recovery copies only. Global DFG's source graph still owns its per-operation guard map during graph publication, and the measured fixture does not establish a whole-build RSS ceiling or complete the 200k density gate.

## Validation

- `git diff --check -- services/class-recovery/src/class_recovery_service.cppm services/class-recovery/src/README.md services/class-recovery/tests/class_recovery_stress_tests.cppm services/class-recovery/tests/README.md` — passed; Git printed only expected LF-to-CRLF working-copy warnings.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=VERIFY` — run twice; both runs passed 2/2 CTest entries. The selected GoogleTest passed in 72.53 seconds on the first run and 50.26 seconds on the second run after adding performance-report rows. The first wrapper/build/test wall time was approximately 201 seconds; the second was approximately 90 seconds.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryGuardContextIntegration.PreservesDisjunctiveGuardRoutesAndTheirConjunctiveAtoms --snapshot-mode=VERIFY` — passed 2/2 CTest entries in 0.08 seconds.
- `.\build.bat class_recovery --test --gtest_filter='ClassRecoveryGuardContextIntegration.*:ClassRecoveryRegularTypeGraph.*Guard*:ClassRecoveryMemoryStateIntegration.*Guard*' --snapshot-mode=VERIFY` — passed 2/2 CTest entries in 0.71 seconds; the selected guarded suite took 0.68 seconds.
- The generated, machine-local artifact [`TenThousandFunctionInventoryRepresentativeDensity.performance.md`](../build/test-reports/class_recovery/performance/TenThousandFunctionInventoryRepresentativeDensity.performance.md) records 10,000 functions, 500,000 operations, 500,000 source guard rows, 10,000 retained block rows, 490,000 omitted duplicates, 10,000 compacted functions, and zero fallback functions. The latest measured semantic-build duration was 34,973 ms. This run is a semantic/row-count validation, not a controlled before/after memory benchmark.
- The repository-wide Mermaid validator and complete Class Recovery suite were not rerun for this internal storage change; report graph syntax did not change. Snapshot VERIFY in the selected integration cases passed.

## Performance and Process Reflection

- Elapsed wall time from report creation to this checkpoint: approximately 17 minutes 41 seconds. Source investigation took about 4 minutes; implementation and documentation about 6 minutes; focused builds/tests occupied about 6 minutes of wall time, plus roughly 3 minutes spent continuing the capped Windows test session. These are approximate because editing and tool waits overlapped.
- The 10k density test was run twice because the first passing run proved the counters but preceded adding them to the generated performance artifact. The second run produced and verified the final artifact. Guarded route tests were then run as one exact case and one broader related filter; both were fast and did not require rebuilds.
- Two failed patch attempts were tooling/context errors, not compiler or test failures, and were corrected without reverting unrelated worktree changes. No asynchronous background process, parallel agent, or worktree operation was used.
- Focused VERIFY validation was chosen because only graph projection storage/access changed; source report grammar did not change. A full suite would add substantial runtime without improving the immediate invariant check, though broader completion gates remain outstanding.
- For a similar follow-up, preserve a small telemetry assertion fixture first, then add measured output to the stress artifact in the same edit to avoid repeating the 10k semantic build.

## Final Outcome

The detached graph projection no longer duplicates uniform per-operation guard facts across every instruction in a block; exact fallback behavior remains for nonuniform or malformed inputs. Focused builds and guarded integrations pass. The full Program Semantic Model objective remains active: this change does not complete whole-build memory accounting, the 200k/10M L11 gate, all P10 persistence requirements, or the remaining plan audit.
