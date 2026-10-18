# S3.5 Tagged, Relative, and Compressed Pointer Roles

## Task Statement

Continue the Program Semantic Model implementation after the S3.4 savepoint `c31d87cf`. Complete the S3.5 gate from the design plan: represent tagged, relative, and compressed pointer transformations with explicit semantic roles, and ensure raw tagged bits are never treated as an ordinary pointer or mistaken for a very large structure-field offset. Review existing coverage first, add or repair the necessary Low P-code integration cases and paired reports, and change the analyzer only where the tests demonstrate a real semantic gap. Validate the owning Class Recovery suite and report parsers, update the plan and test documentation, and commit this gate as the next savepoint. The larger Program Semantic Model objective remains active after S3.5.

## Execution Timeline

- 2026-10-18 12:24:01 UTC: Created this task report after confirming S3.4 savepoint `c31d87cf` and reading the S3.5 acceptance row in the design plan.
- 2026-10-18 12:24-12:26 UTC: Reviewed the existing tagged-mask, signed-relative, and compressed-pool Low P-code fixtures, their paired reports, and the type-role assertions. The first two already prove transformed-pointer versus encoded-scalar separation; the compressed case already preserves the 16-byte affine stride but only asserted the negative handle role, leaving the positive scalar-index-to-address role transition implicit.
- 2026-10-18 12:26 UTC: Extended the compressed-handle test to reject pointer roles on both its zero-extended integer and scaled offset, and to require data-pointer roles on the computed pool-slot and payload addresses. Updated the test guide and the design-plan continuation note.
- 2026-10-18 12:26-12:27 UTC: Ran the three S3.5 cases in VERIFY mode. The wrapper reconfigured and rebuilt the changed C++ module dependency graph; the three selected cases and Mermaid validation passed.
- 2026-10-18 12:28 UTC: Ran the complete Class Recovery VERIFY suite. All 112 tests passed, and Mermaid validation parsed 3,577 diagrams across 488 Markdown reports.
- 2026-10-18 12:29 UTC: Reviewed the staged scope and documentation references; the paired report snapshots needed no content rewrite. `git diff --check` passed with only Git's standard LF-to-CRLF notices.
- 2026-10-18 12:29 UTC: Committed the validated S3.5 savepoint and confirmed the worktree is clean.

## Implementation Details

- Reviewed [the existing tagged, relative, and compressed-pointer fixtures](../services/class-recovery/tests/class_recovery_stress_tests.cppm) and retained their already checked semantic and raw Global DFG snapshots. The tagged-pointer case keeps `[3,64)` exact bit mapping without full-pointer identity and gives the data-pointer role to the masked result. The relative-pointer case keeps the signed 32-bit displacement scalar, exposes sign replication in both traversal directions, and roots the payload at a separate computed object view.
- Strengthened the compressed-handle case to check the transition between semantic roles explicitly: the four-byte handle, its zero-extended form, and its stride-scaled offset are not data pointers; adding the pool base produces a data-pointer pool-slot address, and adding the in-entry payload displacement preserves that role. Existing assertions continue to pin the sixteen-byte stride and the `+0x10` payload field in a separate owner group, preventing either stride or handle value from becoming a huge owner offset.
- Updated [the test guide](../services/class-recovery/tests/README.md) and the S3.5 implementation history in [the Program Semantic Model design](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). No production algorithm change was needed: the existing model reports the intended scalar and pointer roles; the gap was test specificity.

## Problems and Resolutions

- The first README patch did not match the document's exact line wrapping and made no change. Read the surrounding text and reapplied the documentation edit with the correct context.
- The focused wrapper reconfigured CMake and rebuilt many C++ module dependents even though the semantic model itself was unchanged. This was a one-time dependency rebuild; it completed successfully and did not require a retry.

## Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.TaggedPointerMaskKeepsBitMappingAndPointeeOwnerSeparate:ClassRecoveryStress.RelativePointerKeepsEncodedOffsetAndPointeeViewSeparate:ClassRecoveryStress.CompressedHandleRemainsAnIndexedScalarBeforePoolDereference` — ran once, about 100.4 seconds including CMake reconfiguration and C++ module dependency rebuild. All three selected GoogleTests passed, as did `class_recovery_mermaid_validation`.
- `.\build.bat class_recovery --test` — ran once, about 23.5 seconds total. The executable reported **112/112 tests passed** across 27 suites; `class_recovery_mermaid_validation` parsed **3,577 diagrams across 488 Markdown reports**. Both CTest entries passed in VERIFY mode.
- `git diff --check` — passed. Git printed only its standard LF-to-CRLF conversion notices for the three edited text files.
- No full-project build or unrelated service test suite was run; the complete owning Class Recovery suite and its Markdown diagram validator cover this gate.

## Performance and Process Reflection

- Total wall-clock time through final review is about 5 minutes 25 seconds (12:24:01-12:29:24 UTC). Investigation and report review took an estimated 2 minutes, implementation and documentation about 1 minute, build/test execution plus waiting about 2 minutes 5 seconds, and report/final-diff review about 20 seconds. The focused test command ran once and took about 100.4 seconds because CMake reconfigured and rebuilt the changed C++ module dependency graph; the full owning suite ran once and took about 23.5 seconds. No test/build retry was needed. One documentation patch required a context correction. There were no parallel agents or worktree conflicts. A similar next gate should inspect the current test/report set before adding fixtures, then patch the narrowest missing invariant to avoid unnecessary report rewrites.

## Final Outcome

- S3.5 behavior is covered and verified: raw tags and encoded relative/compressed values remain distinct from pointer views, the computed transformations acquire address roles only when used as addresses, and the field offsets/strides stay bounded and separate. Existing paired reports remain snapshot-verified and parse. The full Class Recovery suite passed. The savepoint is committed and the worktree is clean. S3.6 is next; the overall Program Semantic Model plan is not complete.
