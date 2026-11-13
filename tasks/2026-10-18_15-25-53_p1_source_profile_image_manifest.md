# P1 Source, Profile, and Image Identity Manifest

## Task Statement

Continue the Program Semantic Model implementation after the P0 fixture-catalog savepoint. Address the remaining P1 design-plan work on the source/profile/rule manifest and whole-program image identities. Preserve stable identities across independent service instances, installation order, portable snapshot reload, and load-base relocation; reject stale or incomplete evidence rather than claiming identity without proof. Add focused tests, update in-place documentation and the roadmap, validate the relevant Class Recovery targets, create a savepoint commit, and continue the larger implementation goal.

## Execution Timeline

- 2026-10-18 15:25:53 UTC: Started this P1 implementation slice after saving P0 as commit `d8ebaf1e`.
- 2026-10-18 15:36 UTC (approx.): Confirmed that ABI/effect/endian profiles and rule-set identity are already persisted. Found missing provider evidence that its module list is exhaustive and address-order dependence in module-set hashes. Implemented schema 26 and data manifest v3, conservative migration, stable identity ordering, telemetry, tests, and report updates.
- 2026-10-18 15:36-15:39 UTC (approx.): Focused VERIFY initially passed 13 of 17 identity tests. Four cases exposed stale goldens after the manifest change and one stale telemetry expectation. Updated the expectation and rewrote the focused baselines; focused tests and Mermaid validation then passed.
- 2026-10-18 15:39-15:42 UTC (approx.): Full Class Recovery REWRITE passed both registered CTest entries. Full Class Recovery VERIFY also passed both entries. VERIFY covered 234 regenerated snapshots; Mermaid validation parsed the complete report set.
- 2026-10-18 15:43-15:46 UTC (approx.): Report review found the negative fixture supplied an unrelated provider image-set ID despite testing an un-attested mapping. Removed that input, reran the focused test with REWRITE, and reran the complete suite with VERIFY; both CTest entries passed. The report now shows no provider image-set ID and no derived one.
- 2026-10-18 15:47 UTC: Reviewed the final diff, staged 248 intended files (including the regenerated report baselines), and committed the tested progress slice. P1 is not fully closed: loader-ingestion coverage and whole-program Low-P-code address identity remain open in the design plan.

## Implementation Details

- Added `SemanticProgramSourceManifest::module_mapping_is_complete`. A provider can distinguish an exhaustive module inventory from an arbitrary subset; an empty exhaustive mapping is invalid.
- Bumped semantic snapshots to schema 26 and machine-data manifests to version 3. A derived whole-image-set ID requires exhaustive provider attestation, known architecture, full byte coverage of every declared module, stable relocation formulas, and mapped relocation endpoints.
- Canonicalized module hashing by stable module identity instead of current load-address order, so moving modules across one another in the address map preserves normalized identity.
- Legacy snapshots lack exhaustive-inventory evidence. Migration clears legacy derived image-set claims before validation and recomputes a conservative model identity.
- Added focused tests for complete bytes without complete inventory proof, removed/invalid attestations, legacy snapshot migration, module-order reversal after relocation, and telemetry. Existing tests cover the supported absolute, place-relative, and image-relative relocation forms plus unresolved and unmapped fallbacks.
- Updated service/test documentation and regenerated categorized raw Global DFG and semantic-model report snapshots. The 234 updated baselines reflect the new schema/model identity in each report.
- The P1 checklist remains open for proof across every supported loader ingestion path and for stable whole-program Low-P-code identities outside the currently mapped region inventory; these limitations are recorded in the plan rather than claimed as complete.

## Problems and Resolutions

- The initial filtered VERIFY run found stale report snapshots and one outdated result-category assertion (`complete_image_coverage`). Updated the assertion to `complete_image_set_identity` and rewrote the focused baselines. The implementation assertions passed after those updates.
- The full validation triggered CMake reconfiguration and rebuilt affected C++ modules. This was environmental build work, not a source failure; the complete test and Mermaid targets passed.
- Git reports LF-to-CRLF normalization notices for touched files under the checkout configuration. `git diff --check` reported no whitespace errors.

## Validation

- `build.bat class_recovery --test --gtest_filter=ClassRecoveryIdentityTest.* --snapshot-mode=verify` - first run: build/link passed; 13 of 17 identity tests passed; four tests failed due to expected stale goldens and one obsolete telemetry expectation. Mermaid validation passed in 55.57 seconds.
- `build.bat class_recovery --test --gtest_filter=ClassRecoveryIdentityTest.* --snapshot-mode=rewrite` - passed; filtered test CTest and Mermaid validation both passed.
- `build.bat class_recovery --test --snapshot-mode=rewrite` - passed both registered CTest entries: full `class_recovery_tests` and `class_recovery_mermaid_validation`.
- `build.bat class_recovery --test --snapshot-mode=verify` - passed both registered CTest entries against the rewritten snapshots. Reran after removing the misleading provider-supplied ID from the negative fixture.
- `build.bat class_recovery --test --gtest_filter=ClassRecoveryIdentityTest.RequiresProviderAttestationForCompleteModuleInventory --snapshot-mode=rewrite` - passed both CTest entries and generated the corrected negative-fixture reports.
- `git diff --check` - source and existing-file changes passed. It reports one final blank line in the newly generated raw Global DFG baseline; the raw report generator emits this same terminator in existing baselines, and the checked snapshot must match generated output exactly.
- No complete-project build or unrelated suites were run; validation was scoped to the changed Class Recovery service and its report parser.

## Performance and Process Reflection

From task start through final verification, the work took about 21 minutes wall-clock. Investigation and report inspection took about 7 minutes; implementation, documentation, and tests took about 7 minutes; compilation and validation took about 7 minutes. The first full rewrite completed in 25.5 seconds. The first full VERIFY took about 88 seconds including a CMake reconfiguration and module rebuild. The corrected focused rewrite took about 97 seconds, mostly rebuilding the C++ module test executable. The final full VERIFY took about 69 seconds and passed. The command runner caps a wait interval at 30 seconds, so long commands needed one initial invocation and two or three continuation reads. No parallel agents or worktree conflicts occurred. A targeted baseline generator could reduce snapshot churn, but the 234 regenerated reports were checked by full VERIFY and Mermaid parsing.

## Final Outcome

The provider-completeness and module-order identity defects are implemented, tested, documented, and committed as a P1 progress savepoint. P1 is intentionally left open for the loader-ingestion and whole-program Low-P-code identity proofs listed in the plan. Continue the larger goal from the next design-plan gate; do not describe the complete P1 gate as closed until those remaining proof obligations are satisfied.
