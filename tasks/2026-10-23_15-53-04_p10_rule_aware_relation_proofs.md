# Execution Report: P10 Rule-Aware Proof Recipes

## Task Statement

Continue the complete Program Semantic Model and class-recovery objective in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. Inspect the current plan and code, then implement the next incomplete P10 proof/provenance requirement after producer-grouped relation support: represent derivations with explicit rule identity, premise structure, alternatives, and source provenance in compact bounded storage. Preserve sound AND/OR meaning instead of inferring it from source-occurrence bundles. Integrate the representation with canonicalization, identity, queries, spill and snapshots where required; add focused tests, observability, and documentation. Keep the overall PSM goal active until all plan requirements and focused validation are complete.

## Execution Timeline

- **2026-10-23 15:53:04 UTC:** Began this increment after checkpointing grouped relation provenance. Current branch and worktree were verified before creating this report.
- **2026-10-23 16:07 UTC (approx.):** First focused module build/test attempt exposed a C++ error in a temporary implementation that mutated a const table row; changed canonicalization to append separately normalized derivation rows.
- **2026-10-23 16:07–16:10 UTC (approx.):** Focused build and Mermaid validation passed before adding final span-capture assertions and documentation updates.
- **2026-10-23 16:18 UTC:** Resumed after the user's terminology question; reviewed remaining schema-v48 references and found one stale generated report statement.
- **2026-10-23 16:19–16:21 UTC (approx.):** Rebuilt the final focused changes; the two targeted GoogleTests and Mermaid validation passed. A direct invocation confirmed both selected test cases individually.
- **2026-10-23 16:21–16:22 UTC:** Full `verify` detected 131 stale report comparisons caused by the expected model-identity revision from v21 to v23; spot checks showed report content unchanged apart from identity.
- **2026-10-23 16:22–16:24 UTC (approx.):** First full rewrite refreshed report snapshots. It exposed one real test expectation still counting provenance slots only (6) after premise slots were added (10).
- **2026-10-23 16:24–16:26 UTC:** Isolated the failing storage test, updated its telemetry expectation to include provenance and premises, and confirmed the failure cause.
- **2026-10-23 16:26–16:29 UTC (approx.):** Rebuilt and ran all tests in rewrite mode successfully.
- **2026-10-23 16:29–16:32 UTC (approx.):** Rebuilt and ran all tests in strict verify mode successfully; both the full test executable and Mermaid validator passed.
- **2026-10-23 16:33 UTC:** Audited the report diff: 298 report files changed, with 598 changed content lines, all matching the expected v21/v22-to-v23 model IDs or the single schema-v46-to-v48 statement; `git diff --check` passed.
- **2026-10-23 16:34 UTC:** Final report update completed after checking the worktree diff and schema references.

## Implementation Details

- Added stable relation producer-rule identities and versions, with a separate explicit premise list and `unknown`/`all_of` composition in [the shared contracts](../core/contracts/class_recovery.cppm). Provenance anchors remain separate from premises, and each independent derivation bundle is an OR alternative.
- Flattened provenance and premise occurrence ranges into the existing relation support arena and fixed descriptor table; the bounded mapping, canonicalization, identity digest, query view, and snapshot path now include rule metadata and premise ranges in [the service](../services/class-recovery/src/class_recovery_service.cppm) and [snapshot codec](../services/class-recovery/src/semantic_snapshot_codec.cppm).
- Versioned the snapshot format at schema v48. Legacy schema-v47 compositions migrate as unknown because the earlier format reused provenance as premises; v46 and earlier derivations migrate as unclassified/unknown.
- Added tests in [the service test suite](../services/class-recovery/tests/class_recovery_tests.cppm) and [relation storage tests](../services/class-recovery/tests/class_recovery_memory_state_route_tests.cppm) for premise/provenance separation, rule identity, bundle canonicalization, compact storage and rebasing, malformed schema-v48 payloads, conservative v47/v46/v45 migration, and telemetry for alternate derivation retention.
- Updated the [P10 plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) and service documentation; corrected the stale schema version in the generated packed-memory report.

## Problems and Resolutions

- An initial build failed because a by-value row accessor returned a const row and the interim code attempted to mutate it. The design was corrected to gather distinct derivations and append canonical rows without mutating table views.
- A report search command initially used Unix `tail` in PowerShell and failed; switched to `Select-Object`.
- One inspection command failed due to an unterminated PowerShell quote; reran it with single-quoted regex input.
- The first root-level build command configured a mode without the feature test target but still requested that target; switched to the module-local wrapper, which correctly configures and runs the feature validation.

## Validation

- `.\build.bat class_recovery` — failed in about 7.56 seconds because this invocation did not configure `class_recovery_tests` but attempted to build it; command/mode mismatch, not a source failure.
- `.\services\class-recovery\build.bat --test --snapshot-mode=verify` — failed after about 60 seconds on the interim const-row mutation; implementation fixed as noted above.
- `.\services\class-recovery\build.bat --test --gtest_filter=ClassRecoverySnapshotTest.RoundTripsRelationProofPremisesAndMigratesLegacyBundlesConservatively:ProgramSemanticModelRelationSupportStorage.* --snapshot-mode=verify` — passed once in about 2m50s, including CTest 2/2 and Mermaid parsing 4,835 diagrams across 674 reports. This run preceded the final telemetry assertion, report version correction, and plan/documentation edits; rerun before completion.
- Final focused command `.\services\class-recovery\build.bat --test --gtest_filter=ClassRecoverySnapshotTest.RoundTripsRelationProofPremisesAndMigratesLegacyBundlesConservatively:ProgramSemanticModelRelationSupportStorage.* --snapshot-mode=verify` — passed; two GoogleTests passed, CTest 2/2, Mermaid validator 17.48 seconds. Wrapper wall time was about 96 seconds because the changed test modules rebuilt.
- Direct command `& .\build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoverySnapshotTest.RoundTripsRelationProofPremisesAndMigratesLegacyBundlesConservatively:ProgramSemanticModelRelationSupportStorage.*` — passed both selected tests in 0.143 seconds.
- Full verify command `.\services\class-recovery\build.bat --test --snapshot-mode=verify` — first run failed after about 57 seconds with 131 stale report snapshots; the test changes themselves were not failing, and the Mermaid validator passed. This was resolved by reviewing and regenerating the expected identity-only report changes.
- Full rewrite command `.\services\class-recovery\build.bat --test --snapshot-mode=rewrite` — first run took about 1m55s; 208 tests passed, one process-quota worker was skipped, and one spill-metric assertion failed because it still expected 6 instead of 10 occurrence slots. After fixing the assertion, the second rewrite run passed; CTest 2/2, GoogleTest executable 36.30 seconds, Mermaid validation 17.30 seconds.
- Final full verify command `.\services\class-recovery\build.bat --test --snapshot-mode=verify` — passed; CTest 2/2, GoogleTest executable 39.24 seconds, Mermaid validation 18.98 seconds. The 210-case suite had one intentionally skipped process-quota worker; all remaining cases passed.
- Report diff audit classified all 598 changed Markdown content lines in 298 files as model-identity revision or the one corrected schema-v48 sentence; there were zero other changed report lines. `rg` found no remaining stale `schema-v46` references in generated reports or current module docs. `git diff --check` passed; CRLF normalization notices were informational.

## Performance and Process Reflection

- Total elapsed wall time was about 40 minutes 40 seconds (15:53:04–16:33:42 UTC). Investigation and edits were interleaved and not separately timed; their combined non-build time is approximately 27 minutes. Successful/failed build and test wrapper wall times were about 2m50s (earlier pre-final focused pass), 7.56s (root mode mismatch), 60s (interim compile failure), 96s (final focused), 57s (stale-snapshot verify), 1m55s (first rewrite with the stale metric assertion), 2m57s (successful rewrite), and 2m45s (successful final verify). The final full CTest test phase took 53.64s in rewrite mode and 58.69s in verify mode; Mermaid phases took 17.30s and 18.98s. The direct focused executable took 0.143s.
- The module wrapper reconfigured and rebuilt many C++ module test objects each time `--snapshot-mode` changed; this consumed most of the repeated validation time. A more efficient loop would first run focused tests under one configured mode, then perform exactly one full rewrite followed by one full verify. The root-level build mode mismatch and the stale telemetry expectation were avoidable with earlier target discovery and a single derived slot-count assertion. One PowerShell `tail` command and one malformed quoted `rg` command failed during inspection and were immediately replaced with native PowerShell/single-quoted forms. No agents or worktree conflicts were used.

## Final Outcome

- This increment is complete: rule-aware relation recipes, explicit premises distinct from provenance, conservative schema migration, refreshed reports, focused and full Class Recovery validation, and clean report-diff checks are in place. This does not complete the overall Program Semantic Model plan. The shared recursive proof DAG, complete producer audit, durable compact-generation publication, source-body eviction equivalence, strict mapped working-set bounds, and planning-baseline measurements remain open.
