# PSM Continuation: Audit FunctionWork Identity Retention

## Task Statement

Continue the PSM P2 whole-build residency audit after checkpoint `e21af8a3`. Trace every retained `FunctionWork` identity string and determine which payloads remain necessary after function sorting, collision validation, source-reference checks, and model identity construction. If a per-function preimage or duplicate representation has no later consumer, release or avoid retaining it while preserving deterministic identities and collision diagnostics. Add focused regression and aggregate telemetry if behavior or measurable residency changes, update module documentation and the PSM design ledger, run focused and complete Class Recovery VERIFY checks, commit the validated checkpoint, and continue the larger PSM objective.

## Execution Timeline

- 2026-10-22 04:16:16 UTC - Started the next P2 residency audit after code checkpoint `e21af8a3` and report commit `acfce3ab`.
- 2026-10-22 04:17 UTC (approx.) - Audited all reads of `FunctionWork` identity strings. The anchor preimage, content digest, and optional module identity are needed through ordering/collision validation and then only copied into the durable function manifest; the separate function anchor still has downstream provenance and call-context consumers.
- 2026-10-22 04:18 UTC (approx.) - Changed manifest construction to move the three owned string payloads, added aggregate span/log counts and exact character-byte totals, added a focused identity ownership/telemetry test, and updated the module docs and PSM plan ledger.
- 2026-10-22 04:20 UTC (approx.) - Focused VERIFY passed after a 54-task incremental rebuild. Tightened the test to assert the transfer strategy and lifecycle-log parity.
- 2026-10-22 04:22 UTC (approx.) - Full Class Recovery VERIFY suite passed.
- 2026-10-22 04:23 UTC (approx.) - Re-ran the focused test after the assertion changes; a 22-task incremental rebuild and test passed.
- 2026-10-22 04:25 UTC (approx.) - Re-ran the full Class Recovery VERIFY suite, checked the unstaged and staged diffs, and prepared the checkpoint commit before continuing with the next PSM residency audit.

## Implementation Details

The durable identity stage now transfers `function_anchor_material`, `content_id`, and optional `module_identity` into `SemanticFunctionManifest` with move semantics after their final build-side consumers. `FunctionWork::function_anchor` remains staged because later passes still use it for provenance and call-context keys. The small optional numeric module-relative entry remains copied by value.

The identity span and a bounded lifecycle log record the moved string count and exact character payload bytes (not allocator capacity or an estimated heap saving), plus a bounded strategy attribute. `ClassRecoveryIdentityTest.MovesIdentityPayloadIntoFunctionManifestWithoutDuplicateStringStorage` checks output identity survival, the unmapped-module case, span strategy/count/byte values, and log-to-output parity. Relevant documentation and the plan ledger are updated in [service README](../services/class-recovery/README.md), [source README](../services/class-recovery/src/README.md), [test README](../services/class-recovery/tests/README.md), and [PSM design ledger](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

No correctness or build failures occurred. The audit found that `function_anchor` itself is still needed after manifest creation, so it was deliberately left in `FunctionWork`; the optimization is limited to identity strings with no later staging-row consumer. Telemetry reports exact string character bytes, which demonstrates transferred payload volume but does not claim a measured allocator or process-RSS reduction.

## Validation

- `.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryIdentityTest.MovesIdentityPayloadIntoFunctionManifestWithoutDuplicateStringStorage` - passed twice. First wrapper run took about 151 seconds including a 54-task rebuild; focused CTest execution took 21.56 seconds. Second wrapper run took about 108 seconds including a 22-task rebuild; focused CTest execution took 20.91 seconds.
- `.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY` - passed twice; CTest took 35.54 seconds and 35.31 seconds, respectively. Both runs exercised the full registered Class Recovery and report-generation checks; no Ninja rebuild was needed for these incremental runs.
- `git diff --check` - passed twice on the working diff; `git diff --cached --check` also passed on the complete staged checkpoint.
- No full-project build or test suite was run: this slice changes only Class Recovery identity materialization, its unit test, and its documentation, so the focused service suite is the relevant validation.

## Performance and Process Reflection

Elapsed time from the recorded start to the pre-commit review was about 9 minutes 36 seconds. Investigation and code/documentation edits took approximately 2-3 minutes; the four wrapper validations took about 330 seconds total, including two incremental rebuilds and their CTest runs. The focused command was run twice (one rebuild of 54 Ninja tasks, then one of 22); the full Class Recovery VERIFY command was run twice and was incremental. No parallel agents or worktree conflicts were involved. The first focused invocation's CMake regeneration/build was the largest setup cost; subsequent full-suite runs provided broad regression confidence without another rebuild. The current slice was kept narrow instead of rerunning all project targets. The previous slice measurements are in [its execution report](2026-10-22_03-55-53_compact_cfg_operation_membership.md).

## Final Outcome

The audited duplicate string ownership has been removed at manifest construction, with identity behavior and telemetry covered by focused tests and the full Class Recovery VERIFY suite. The function anchor copy, remaining FunctionWork/model payloads, wider P2 bounds, and P10 persistence remain open in the larger PSM objective; this checkpoint does not complete that objective. The task report is included with the validated implementation checkpoint.
