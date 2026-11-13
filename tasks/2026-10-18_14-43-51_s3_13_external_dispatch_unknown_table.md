# S3.13 Externally Constructed Dispatch with Unknown Table Data

## Task Statement

Continue the Program Semantic Model roadmap after S3.12. Implement and validate S3.13 from `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`: model an externally constructed object whose dispatch/table evidence is incomplete, preserve the observed generic dispatch shape and uncertainty, and avoid inventing a constructor or table and avoid concluding that virtual dispatch is absent. Review existing Low P-code fixtures, semantic contracts, and reports; add or fix tests and implementation only where coverage demonstrates a gap; generate and inspect paired reports; update roadmap/test documentation; run focused and appropriate full validation; and commit this slice before moving to S3.14.

## Execution Timeline

- 2026-10-18 14:43:51 UTC: Started the S3.13 audit after committing S3.12 as the current savepoint.
- 2026-10-18 14:44–14:46 UTC (approx.): Compared the S3.13 fixture requirement with existing unknown-target tests. Existing tests covered mapped callback tables, writable tables, and a known table plus an external alternative, but not an externally supplied object with both table levels unknown.
- 2026-10-18 14:46–14:48 UTC (approx.): Added the canonical Low P-code fixture and assertions for the two loads, exact field offsets, code-pointer use, residual target uncertainty, and the absence of invented image/table/constructor facts. Generated paired reports with backward and forward traversals from both loaded values.
- 2026-10-18 14:47–14:49 UTC: Focused REWRITE build and test passed; the class-recovery executable and Mermaid validator both passed (2/2 CTest tests).
- 2026-10-18 14:50–14:52 UTC: Full Class Recovery VERIFY build and test passed; the complete class-recovery executable and Mermaid validator both passed (2/2 CTest tests).
- 2026-10-18 14:53 UTC: Reviewed the changed source, paired reports, Mermaid output, and `git diff --check`; updated roadmap and test/report documentation.

## Implementation Details

- Added `ExternalObjectDispatchShapeRemainsUnknown` to [class_recovery_target_overlay_integration_tests.cppm](../services/class-recovery/tests/class_recovery_target_overlay_integration_tests.cppm). Its machine input is one Microsoft x64 function with `LOAD [RCX+0]`, `LOAD [loaded_vfptr+8]`, and `CALLIND(target, RCX)`. It installs no constructor, static image, relocation, or callee graph.
- Assertions require two read-only local memory accesses at offsets 0 and 8, must code-pointer use at CALLIND, an empty known target list with residual unknown set, a `call_target_unresolved` frontier, and no static-image/table metadata or invented candidate target. The model retains the two field observations and remains incomplete.
- Generated and reviewed [the semantic report](../services/class-recovery/tests/reports/semantic_model/S3_13ExternalObjectDispatchShapeRemainsUnknown.md) and [the paired raw Global DFG report](../services/class-recovery/tests/reports/global_dfg/control_flow/S3_13ExternalObjectDispatchShapeRemainsUnknown.md). The raw report traverses backward and forward from the loaded vfptr and loaded target; the semantic report separates the +0x00 data-pointer observation from the +0x08 code-pointer use.
- Updated the [Class Recovery test guide](../services/class-recovery/tests/README.md), [report index](../services/class-recovery/tests/reports/README.md), and [Program Semantic Model roadmap](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). No production changes were needed because the existing model and Global DFG call snapshot already preserve unresolved targets conservatively.

## Problems and Resolutions

- Existing adjacent tests could have been mistaken for S3.13 coverage, but none exercised the required two-load runtime object/table path. Added the missing isolated fixture instead of broadening already-covered image-backed cases.
- Report review confirmed that the first read is a data-pointer use, the second slot is a code-pointer use, and no concrete target/table provenance exists. No report-generation or traversal logic defect was found for this fixture.
- No command failures or implementation regressions occurred. Git emitted line-ending normalization warnings for edited text files; `git diff --check` passed and the actual patch was reviewed.

## Validation

- Passed once: `build.bat class_recovery --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryStaticDispatchIntegration.ExternalObjectDispatchShapeRemainsUnknown`. The selected GoogleTest case passed; CTest ran the class-recovery executable and Mermaid validator (2/2). Command wall time was approximately 101.4 seconds; Mermaid validation took 13.38 seconds.
- Passed once: `build.bat class_recovery --test --snapshot-mode=verify`. The full class-recovery suite passed (8.34 seconds for its executable); Mermaid validation passed (13.15 seconds); CTest passed 2/2. Total command wall time was 109.52 seconds.
- Passed once: `git diff --check`.
- Manual report review confirmed that the generated Mermaid traversals show `RCX -> LOAD +0 -> pointer +8 -> LOAD +8 -> CALLIND`, preserve unresolved target frontiers, and do not claim a concrete vtable, method, or type hierarchy. The Mermaid parser passed on generated and checked-in report trees.

## Performance and Process Reflection

The measured task interval from 14:43:51 UTC to the final validation review at approximately 14:53 UTC was about 9.5 minutes. Roughly 4 minutes went to fixture/contract investigation and report review, 1.5–2 minutes to editing and documentation, and 3.5 minutes to build/test waiting; these work-category estimates overlap slightly with command setup. The focused and full build commands took about 101.4 and 109.52 seconds respectively. Both invoked the prescribed `build.bat` path, including vcpkg/CMake checks; glob re-evaluation caused the test target to rebuild during the full VERIFY. The focused run was used first for fast fixture feedback, followed by one full service VERIFY at the milestone. No retries, agent/worktree conflicts, blocked files, or duplicated work occurred. Future slices can be faster by keeping the feature-mode build configured between checkpoints so the wrapper avoids repeated CMake/vcpkg startup and test-module rebuilds.

## Final Outcome

S3.13 is implemented and fully validated with paired reports. The model retains the externally supplied dispatch-shaped data flow while keeping candidate callees and table metadata unknown, and it does not treat missing constructor evidence as proof that no virtual type exists. This report and the validated changes are being committed as the next savepoint; S3.14 is next.
