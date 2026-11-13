# Interprocedural Guard Projection into Shared Callees

## Task Statement

Continue the active Program Semantic Model implementation under P4/G07 after checkpoint `39a0beed`. Build on the exact caller guard-field-to-object-root links added to interprocedural current-memory routes. Determine and implement a sound way to expose caller guard alternatives at matching callee object/memory facts while retaining distinct callsite and caller-object contexts, preserving unknown alternatives, and avoiding false caller/callee SSA identity. Add focused tests and paired semantic/raw Global DFG reports, snapshot compatibility as needed, bounded OpenTelemetry spans/logs, English code comments, module documentation, and a plan continuation. Run focused Class Recovery validation and review generated reports. The user then explicitly asked to commit this as a checkpoint and continue the larger implementation. This is one increment of the broader active goal; do not claim that P4/G07 or the complete Program Semantic Model is finished unless all planned requirements are met.

## Execution Timeline

- 2026-10-20 11:53:39 UTC - Started the next P4/G07 continuation after committing the exact caller guard-field proof slice as `39a0beed`.
- 2026-10-20 12:00-12:25 UTC (estimated from the earlier execution log) - Added a regression for two guarded callers entering one shared field reader, found that caller-contextual discriminator evidence could overwrite the shared callee's local guard, and changed projection to retain caller predicates only on caller-relative views. Added bounded projection telemetry and its test assertions.
- 2026-10-20 12:25-12:31 UTC (estimated) - Added paired raw Global DFG and semantic-model reports, documented the behavior, and recorded the v27 rule-set continuation in the design plan.
- 2026-10-20 12:31-12:35 UTC (estimated) - Bumped the ruleset and stable identity domain; an initial full snapshot rewrite exposed migration tests that still assumed v26 was current.
- 2026-10-20 12:35-12:37 UTC - Updated the schema migration fixture to downgrade v27 rules independently of schema v39, and updated the current-rule serialization assertion.
- 2026-10-20 12:37-12:39 UTC - The filtered migration suite passed, the full report rewrite passed, and the full VERIFY suite passed. Reviewed the diff and prepared the requested checkpoint commit.

## Implementation Details

- Updated [`core/contracts/class_recovery.cppm`](../core/contracts/class_recovery.cppm) to declare `program-semantic-model.rules.v27` as the current ruleset. Updated [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) to keep the v27 identity domain distinct from v26, preserve compatibility for both versions, and prevent contextual caller guarded-load comparisons from mutating a shared callee's local field guard. Caller-relative projection continues to retain each invocation's own guard. The projection span and required aggregate log expose a bounded preservation count.
- Extended [`class_recovery_regular_type_graph_tests.cppm`](../services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm) with two distinct callers guarded by `type == 1` and `type == 2` invoking the same callee. Assertions verify exact argument/call routes, both independent caller contexts and object groups, the unchanged local callee guard, each caller-relative field view, and aggregate telemetry.
- Added paired reports: [`InterproceduralCallerGuardsRemainAlternativeAtSharedCallee.md`](../services/class-recovery/tests/reports/global_dfg/control_flow/InterproceduralCallerGuardsRemainAlternativeAtSharedCallee.md) and [`InterproceduralCallerGuardsRemainAlternativeAtSharedCallee.md`](../services/class-recovery/tests/reports/semantic_model/InterproceduralCallerGuardsRemainAlternativeAtSharedCallee.md). The v27 ruleset requires snapshot baseline refresh; the full rewrite updated existing report snapshots as well as these new ones.
- Updated [`semantic_snapshot_codec.cppm`](../services/class-recovery/src/semantic_snapshot_codec.cppm) so the exact full-width route invariant applies to v27 as well as v26. Updated the v27-to-historical compatibility path and current-version test in [`class_recovery_tests.cppm`](../services/class-recovery/tests/class_recovery_tests.cppm).
- Updated [`services/class-recovery/README.md`](../services/class-recovery/README.md) and [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) with the caller/local guard boundary and remaining P4/G07 gaps.

## Problems and Resolutions

- A full VERIFY after the guard fix found one stale golden report. The generated content correctly reflected the changed guard semantics; a focused and then full snapshot rewrite updated the baselines.
- The first full REWRITE after introducing v27 failed 19 tests because schema migration helpers only recognized v26 as the newest ruleset. The persisted schema remains v39, so the fix was to downgrade v27 to v26 in the fixture's ruleset chain independently of its schema downgrade, and to assert that current serialization emits v27. The filtered compatibility suite and subsequent full rewrite/verify both passed.
- Git emitted the repository's normal LF-to-CRLF conversion warnings while inspecting Windows working-copy diffs. `git diff --check` returned exit code 0; no whitespace errors were found.

## Validation

| Validation command | Runs | Result and duration |
|---|---:|---|
| `services\class-recovery\build.bat --test --snapshot-mode=verify` | 4 full runs | One pre-rewrite run had 156/157 GTests pass and failed only on a stale expected report; later runs passed all 157 GTests and both CTest entries. Durations: approximately 120 s, 186 s, 42 s, and 114 s. |
| `services\class-recovery\build.bat --test --snapshot-mode=rewrite` | 2 full runs | First run exposed 19 migration-fixture failures (138/157 passed; about 113 s); after the fixture fix, all 157 GTests and both CTest entries passed (about 36 s). |
| Focused Class Recovery rewrite runs | 5 runs | The fixture fix, projection correction, mega-fixture report, telemetry, and v27 migration filter passed. Recorded durations were approximately 39 s, 103 s, 193 s, 130 s, and 79 s. |
| Final Mermaid validation, run through CTest | Included in final VERIFY | Parsed 4,655 Mermaid diagrams across 648 Markdown reports; passed in 18.56 s. |
| `git diff --check` | 1 final run | Exit code 0; only Git line-ending conversion warnings appeared. |

The final Class Recovery CTest run passed `class_recovery_tests` (157 cases) and `class_recovery_mermaid_validation` (2/2 CTest entries). No full-project suite was run because only the Class Recovery service and its generated reports changed.

## Performance and Process Reflection

- Start time: 2026-10-20 11:53:39 UTC; final review was at approximately 12:39 UTC, for about 46 minutes wall-clock.
- Across the 11 focused/full build-and-test commands, recorded wall time was about 19 minutes. Those commands include compilation, test execution, Mermaid parsing, and synchronous wait time; the snapshot-mode switch back to VERIFY triggered a test-module rebuild lasting about 114 seconds.
- Investigation took an estimated 12 minutes, code/test/report editing about 10 minutes, and final diff/report review about 4 minutes. These are estimates from the remaining wall-clock intervals; editing and investigation were not separately timed while active.
- Four full VERIFY runs, two full REWRITE runs, and five focused runs were used. The repeated full validation was necessary because each behavior/ruleset change required checking either its golden output or compatibility boundary. The final order could be faster in a similar task by adding the ruleset migration case before the first full REWRITE, then performing one full rewrite followed by one full verify.
- No parallel agents or worktree conflicts occurred. Setup and dependency installation added only a few seconds; vcpkg confirmed all dependencies were already installed. No formatting or static-analysis tool was run because neither was requested.

## Final Outcome

- Completed this continuation: caller guards remain invocation-local when multiple guarded callers reach one shared callee, paired reports and v27 snapshots are current, and focused/full Class Recovery validation passes. The change set and this report are ready as the requested checkpoint commit.
- Still open: general P4/G07 memory epochs, alias-driven strong/weak updates, stack activation/lifetime modeling, opaque/volatile/atomic call effects, and broader guard transfer. The active Program Semantic Model goal remains in progress; continue with the next open requirement after the checkpoint.
