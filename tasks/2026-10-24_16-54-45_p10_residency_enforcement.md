# P10 Residency Enforcement Continuation

## Task Statement

Continue the active implementation of the Program Semantic Model/Class Recovery service from `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, using the supplied `RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md` and preserving the current worktree. The current P10 slice must enforce a configurable estimate for detached Global DFG projection payload before copying a graph into build staging; strict builds must fail at the budget boundary, partial builds must retain the complete-function prefix and report a frontier, and telemetry plus persisted policy/snapshot identity must expose the setting. Add focused tests and update contracts/documentation. Keep the overall goal active because complete P10 residency and the wider plan remain unproven. During this work, also answer the user's conceptual clarification about what normalized facts the planned compact semantic index should store.

## Execution Timeline

- 2026-10-24 16:54:45 UTC: Created this report before inspecting the next P10 implementation opportunity.
- 2026-10-24 17:00-17:10 UTC (approx.): Added the pre-copy graph projection payload estimate, strict/partial budget handling, span/log attributes, build-policy manifest field, v2 digest, and schema v52 support. First focused build/test run compiled but the snapshot policy test exposed that the compact binary header rejected schema 52; added schema 52 to the header and JSON schema allow-lists.
- 2026-10-24 17:10-17:12 UTC (approx.): Rebuilt and reran the focused tests. The budget regression passed; the policy snapshot test reached the old-schema migration helper and failed because its downgrade chain expected schema 51.
- 2026-10-24 17:12-17:14 UTC (approx.): Explained the user's "what facts?" question with examples of normalized value identity, field/range accesses, guards, and virtual dispatch facts, separated from DFG provenance references.
- 2026-10-24 17:14-17:17 UTC (approx.): Made zero explicitly disable this one byte cap, added a schema-v52-to-v51 compatibility adapter for v1/no-cap snapshots, and updated the legacy migration fixtures to use that policy. The 4 GiB default remains active.
- 2026-10-24 17:14-17:16 UTC (approx.): Focused `build.bat --test` compile completed. The first filter had a misspelled relation test name; reran with the corrected name and the wrapper reported the Class Recovery CTest target passed.
- 2026-10-24 17:17 UTC: Ran `git diff --check` for the touched contract, service, test, and documentation paths; no whitespace errors were reported. Git emitted only its existing LF-to-CRLF working-copy notices.

## Implementation Details

- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) estimates fixed graph rows and nested vector payload before `make_function_work_graph_projection`, checks the accepted build subtotal, and applies strict failure or partial-prefix behavior. Zero skips only this projection-byte check; other work limits stay mandatory. The build span and lifecycle warning report the configured cap, accepted estimate, rejected candidate, and avoided copy.
- [class_recovery.cppm](../core/contracts/class_recovery.cppm) adds the projection byte limit to `ClassRecoveryBuildPolicy` and `SemanticBuildPolicyManifest`; the default remains 4 GiB. [semantic_snapshot_codec.cppm](../services/class-recovery/src/semantic_snapshot_codec.cppm) persists the cap in schema v52 and retains v1 policy IDs when no cap is set.
- [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm) covers strict/partial pre-copy behavior, v2 cap persistence, zero-cap compatibility, and v52-to-v51 migration for uncapped historical fixtures. The migration fixture does not fabricate a v1 digest for a policy with a nonzero v2 cap.
- Updated [Class Recovery README](../services/class-recovery/README.md), [contract README](../core/contracts/README.md), and the P10 continuation record in [the design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).
- The conceptual answer described candidate semantic-index facts as value equivalence/flow, object and field locations (including bit ranges), inferred storage/value kinds, guard/context constraints, dispatch relations, confidence, and compact provenance handles back to Global DFG. It emphasized storing normalized conclusions rather than copying operation payloads into the index.

## Problems and Resolutions

- The compact snapshot binary header and JSON root validator initially accepted schemas only through v51. The first build succeeded but decoding schema v52 failed; both validators now accept the current schema.
- Once schema v52 decoded, the historical schema-v15 migration test failed inside its schema-v51 helper. A nonzero v2 policy cannot be downgraded by deleting its cap field without invalidating its digest. The policy now permits zero to disable this individual cap; the schema adapter accepts only v52 snapshots whose policy is already v1-compatible and has no cap member. Migration fixtures use zero explicitly. This leaves the safe default capped at 4 GiB.
- A focused filter typo (`RoundsTrips` instead of `RoundTrips`) meant the first wrapper invocation might not select the relation migration case. The corrected filter was run afterward.
- `apply_patch` initially resolved relative paths against the main checkout rather than the active isolated worktree. Reissued the patch with absolute paths under the active worktree. Two PowerShell inspection commands also used an incorrect relative `tasks/` or `core/` base; these were read-only navigation errors and caused no source changes.
- The estimate intentionally does not claim to bound total heap/RSS: dynamic strings, allocator slack, Global DFG source-body residency, semantic fact arenas, active solver memory, and OS page residency remain outside this cap.

## Validation

- `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryResidencyTest.ProjectionPayloadBudgetStopsBeforeDetachedGraphCopy:ClassRecoverySnapshotTest.PersistsAndValidatesBuildPolicyManifest` - run twice before migration helper work. Both builds compiled; first run failed because schema v52 was not admitted by the compact header. After that was fixed, the byte-budget regression passed and the policy snapshot test failed at the v51-only downgrade helper. Approximate durations: 173 s and 184 s respectively, based on runner elapsed waits.
- `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryResidencyTest.ProjectionPayloadBudgetStopsBeforeDetachedGraphCopy:ClassRecoverySnapshotTest.PersistsAndValidatesBuildPolicyManifest:ClassRecoverySnapshotTest.RoundsTripsRelationProofPremisesAndMigratesLegacyBundlesConservatively:ClassRecoveryUseObservationIntegration.IndexesMemoryAndControlRolesWithProvenance` - compiled and passed the CTest target in about 159 s. The relation case in this first filter was misspelled, so this run is not counted as validation of that specific case.
- Corrected command: `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryResidencyTest.ProjectionPayloadBudgetStopsBeforeDetachedGraphCopy:ClassRecoverySnapshotTest.PersistsAndValidatesBuildPolicyManifest:ClassRecoverySnapshotTest.RoundTripsRelationProofPremisesAndMigratesLegacyBundlesConservatively:ClassRecoveryUseObservationIntegration.IndexesMemoryAndControlRolesWithProvenance` - no rebuild needed; focused CTest target passed in 0.13 s.
- `git diff --check -- core/contracts/class_recovery.cppm core/contracts/README.md services/class-recovery/src/class_recovery_service.cppm services/class-recovery/README.md services/class-recovery/tests/class_recovery_tests.cppm todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` - passed (exit 0, under 1 s).
- No full Class Recovery suite or full repository suite was run; validation stayed focused because only handoff-budget and snapshot compatibility behavior changed, and the target's module compilation is expensive.

## Performance and Process Reflection

- Total wall-clock duration: approximately 23 minutes from 16:54:45 to 17:17:59 UTC.
- Investigation and editing took approximately 14 minutes; build/test waiting took approximately 8 minutes 40 seconds across four wrapper invocations, with three recompiling the large C++ module test target and one reusing the build. The three long runs took about 173 s, 184 s, and 159 s; the corrected no-op build/test took about 2.5 s. CTest itself reported about 0.13 s for the passing target.
- The narrow filtered test target was used; a full service suite would add time without increasing coverage of the schema/cap path. The first two failures were useful feedback and were not hidden. One later filter typo required a quick corrected rerun.
- Tooling overhead included one patch-path retry and a few read-only PowerShell path/regex mistakes. No agents, parallel worktrees, rebases, or file-lock conflicts occurred.
- For similar schema changes, update header allow-lists and all chained migration helpers in the same edit before running the module build. A small standalone codec/helper test could further shorten iteration, but the existing build graph recompiles most Class Recovery test module units when the shared test module changes.

## Final Outcome

The estimated detached-graph payload cap, pre-copy enforcement, strict/partial behavior, telemetry, persisted policy identity, schema v52 codec support, zero/no-cap compatibility, and focused tests are implemented and the corrected focused validation passes. The cap estimates tracked fixed and nested-vector payload only; it is not an RSS limit. Complete P10 bounded fact-store coverage, build/solver working-set accounting, source-body eviction equivalence, disk rollback/cancellation validation, and the representative 200,000-function performance/resource gate remain open. The overall Program Semantic Model/Class Recovery goal therefore remains active; no commit was made.
