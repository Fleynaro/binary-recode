# P0 Mandatory Fixture Coverage Catalog

## Task Statement

Continue the Program Semantic Model implementation after the S3.14 savepoint by addressing the open P0 acceptance gate. Import the mandatory S1/S2/S3/M/L fixture matrix into a typed coverage catalog, connect each selected case to machine-backed fixture inputs, and define typed expected machine accesses, relations, and uncertainty frontiers. Keep the catalog independent of analyzer nominations and source-language declarations, reuse the existing fixture oracle where appropriate, add tests that expose missing or malformed catalog rows, update the in-place documentation and roadmap, validate the focused Class Recovery targets, commit this slice, and continue the larger roadmap.

## Execution Timeline

- 2026-10-18 15:09:50 UTC: Started P0 follow-up after saving S3.14 as commit `7022dc19`.
- 2026-10-18 15:10-15:12 UTC: Audited the existing typed raw/semantic oracle, fixture plan's S1/S2/S3 cases, M0-M21 mutation stages, L1-L10 scale cases, and P0 acceptance text. Confirmed the plan contains 73 stable rows (16/11/14/22/10 by family).
- 2026-10-18 15:12-15:16 UTC: Added a typed coverage catalog and connected plan IDs to the nested-return, loop-PHI, virtual-image dispatcher, and signed-vbtable fixture manifests. Added catalog and malformed-binding tests and updated the P0 roadmap and test README.
- 2026-10-18 15:16 UTC: The first focused build failed at compile time because enum bitwise expressions narrowed from `int` to `uint16_t` and one catalog row used an unwrapped enum. Added explicit casts and wrapped the singleton dimension. No product-code failure occurred.
- 2026-10-18 15:17-15:19 UTC: Re-ran the focused catalog/oracle and linked S1.1/S1.3/S2.1/S2.8 tests; the C++ tests and Mermaid validator passed.
- 2026-10-18 15:19-15:20 UTC: Ran the complete Class Recovery VERIFY suite; all 124 GoogleTests and Mermaid report validation passed. Strengthened catalog validation afterward to verify every numeric ID belongs to the declared family, then reran the focused catalog tests and complete GoogleTest executable against the final code.
- 2026-10-18 15:21 UTC: A compile-only wrapper attempt used a CMake configuration with tests disabled and therefore could not find `class_recovery_tests`; reran through the required `--test` wrapper, which reconfigured, rebuilt, and passed.
- 2026-10-18 15:22-15:24 UTC: Final focused CTest passed 2/2, Mermaid validation passed, all 124 GoogleTests passed after the final catalog edit, and `git diff --check` passed.
- 2026-10-18 15:25 UTC: Committed the P0 catalog and documentation as a standalone savepoint; verified the worktree was clean.

## Implementation Details

Added the `FixturePlanFamily`, `FixtureOracleDimension`, `FixtureOracleDimensionSet`, and `FixturePlanCoverageCase` contracts in [class_recovery_fixture_oracle.cppm](../services/class-recovery/tests/class_recovery_fixture_oracle.cppm). The static catalog contains all 73 S1/S2/S3/M/L IDs, assigns each a short purpose and typed evidence dimensions, rejects duplicate/empty rows, enforces family counts and category-specific requirements, and rejects unknown dimension bits or family/prefix mismatches.

`FixtureOracleManifest` now has an optional plan-case binding. The raw validation phase requires the catalog-declared exact memory and call anchor vectors; the semantic phase requires typed field, positive relation, MUST-NOT relation, and explicit-frontier vectors when those dimensions are declared. The existing exact anchors remain authoritative, so the catalog never invents instruction addresses or source-language types. Bound fixtures are the nested return relay (S1.1), loop-carried PHI (S1.3), relocation-backed virtual-image dispatcher (S2.1), and signed-vbtable diamond (S2.8).

Added two tests for catalog completeness and for rejecting a plan-bound manifest that omits required anchors. Updated [the test README](../services/class-recovery/tests/README.md) and the P0 checklist/progress in [the Program Semantic Model design](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). Existing raw fixture construction continues to use real Low P-code, ABI profiles, CFG/image data, and no candidate-group inputs.

## Problems and Resolutions

The first compile found two narrowing conversions in the compact dimension-set operators and a singleton enum used where the row field requires a set. Fixed both with explicit `uint16_t` casts. A first attempt to list manifest identifiers used a PowerShell/Ripgrep-ambiguous quote pattern and failed; the query was simplified to `rg -n 'case_id ='`, which returned the inventory. These were test-authoring/tooling issues and did not require changing production analysis behavior.

## Validation

- `git diff --check` — passed after final catalog-family strengthening; only Git's normal LF-to-CRLF working-copy notices were printed.
- Initial focused command `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryFixtureCoverageCatalog.*:ClassRecoveryFixtureOracle.*:ClassRecoveryStress.LoopCarriedPointerPhiKeepsFieldEvidenceAndTerminates:ClassRecoveryVirtualFamilyIntegration.CanonicalObjectAndVtableImagesRemainOracleOnly:ClassRecoveryDispatchIntegration.ResolvesTwoVbtableRoutesToOneVirtualBaseView:ClassRecoveryStress.InterproceduralChildReturnsKeepPointeeViewsSeparate --snapshot-mode=verify` — failed after about 13.4 seconds on the compile-time narrowing issues above.
- The same focused command after the fix — passed, CTest 2/2; the class-recovery executable and Mermaid validation both succeeded. The validation included the linked raw fixtures.
- `.\build.bat class_recovery --test --snapshot-mode=verify` — passed: CTest 2/2, all 124 GoogleTests (29 suites) passed in 9.13 seconds, Mermaid validation passed in 86.63 seconds, total CTest time 95.80 seconds.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryFixtureCoverageCatalog.* --snapshot-mode=verify` — passed after the final catalog-family strengthening; CTest 2/2 and Mermaid validation passed (14.12 seconds).
- `.\build\services\class-recovery\tests\class_recovery_tests.exe` — passed after the final catalog-family strengthening; all 124 GoogleTests across 29 suites passed in 8.86 seconds.
- `.\build.bat class_recovery` — failed after 5.38 seconds with `ninja: error: unknown target 'class_recovery_tests'` because this compile-only wrapper configuration had tests disabled. Corrected by using the wrapper's `--test` mode, which re-enabled and rebuilt the test target successfully.
- Mermaid validator is relatively expensive because it parses the complete existing report corpus. It was run once in the focused milestone check and once at the full suite milestone, not after each small edit.

## Performance and Process Reflection

Total wall time through commit was about 16 minutes. Estimated active investigation took about 2 minutes 30 seconds, editing/documentation/review about 5 minutes, and build/test/wait time about 6 minutes; the remainder was command setup and orchestration. The failed compile took about 13.4 seconds; the corrected focused compile/test cycle took about 115 seconds. The full Class Recovery VERIFY run took about 96 seconds, dominated by an 86.63-second Mermaid validation. Final hardening needed one CMake reconfiguration because a compile-only wrapper had disabled test targets; the recovered `--test` run took about 85 seconds including build and focused CTest. The final direct full GoogleTest executable took 8.86 seconds. A malformed Ripgrep query took about 0.3 seconds before it was replaced with a simpler query. No full-project suite, formatter, static analyzer, parallel agent, or additional worktree was used. The complete Class Recovery test executable and Mermaid parser both passed on the final source.

## Final Outcome

P0's typed 73-case catalog and representative plan-bound raw/semantic oracle checks are implemented and validated. All 124 Class Recovery tests pass after the final edit, Mermaid report validation passes, and the diff is whitespace-clean. This P0 slice is committed as a standalone savepoint. It does not complete the larger Program Semantic Model objective; later P1-P12 design gates and stress scenarios remain follow-up work.
