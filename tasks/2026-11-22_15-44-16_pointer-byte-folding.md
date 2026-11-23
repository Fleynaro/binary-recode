# Pointer Byte Folding in Compact Listing

## Task Statement

Fix the listing in `C:\RE\wt\materialized-global-init-plan` so bytes that belong to an inferred pointer consistently fold into its pointer row. Diagnose why the existing fixes still leave individual byte rows visible, handle compact listing data without swallowing adjacent semantic data, add regression tests, and validate the result.

The user attached a screenshot where vtable pointer rows at `0x14000C338` and `0x14000C350` already show 8-byte pointer values and `void_t *`, while later rows at `0x14000C365`–`0x14000C367` remain visible as unknown bytes before the next typed pointer at `0x14000C368`. The requested outcome is predictable pointer-width folding with neighboring data preserved.

## Execution Timeline

- 2026-11-22 15:44:16 UTC — Started investigation and created this report before code changes.
- 2026-11-22 15:45 UTC — Found the boundary bug: pointer references were fetched only for row addresses inside the requested listing page. A page beginning at `0x14000C365` therefore did not know about the pointer source at `0x14000C360`, so it could not mark those continuation bytes as covered.
- 2026-11-22 15:46 UTC — Expanded the bounded reference-source lookup by at most pointer-width minus one addresses per visible candidate row, and added a regression where the page begins at the second byte of a compact 8-byte slot.
- 2026-11-22 15:48 UTC — Focused RPC build and test passed after correcting the test's expected canonical lowercase address spelling.

## Implementation Details

- [runtime/rpc/service/listing.cppm](../runtime/rpc/service/listing.cppm) now looks behind each visible unknown-byte or one-byte symbol row by at most seven bytes (three for 32-bit images) when collecting potential pointer-reference sources. The reference query remains bounded by the requested page size and pointer width; it does not scan the listing or project.
- [runtime/rpc/tests/unit/function_listing_tests.cppm](../runtime/rpc/tests/unit/function_listing_tests.cppm) verifies a continuation row at `ram:0xc351` is marked `coveredByDataType` when the page starts there and the pointer source at `ram:0xc350` is outside the page.

## Problems and Resolutions

- The first focused test run failed because the fixture formats canonical hexadecimal addresses with lowercase digits (`ram:0xc351`). The implementation behaved as intended; corrected the expected string and reran successfully.
- The first build attempt was blocked because the migration profile held `recode-backend.exe` and its DLLs open. Stopped only the backend process from this target worktree, as previously authorized, then rebuilt.
- CMake printed existing module-location disagreement diagnostics for analyzer modules during Ninja reconfiguration; the build and all registered RPC CTest targets still completed successfully.

## Validation

- Passed: `$env:CMAKE_BUILD_PARALLEL_LEVEL='4'; .\build.bat rpc --test --gtest_filter=RuntimeRpcListing.MemoryReferencesRenderPointerAndCoverContinuationBytes` — exit 0; all 7 registered CTest targets passed. Final rerun took 14.34 seconds total; CTest itself took 0.28 seconds.
- Failed then corrected: the first run completed its build but the focused test asserted uppercase `C351`; it failed in 0.67 seconds of CTest execution. The canonical address is lowercase. The corrected rerun passed.
- Passed: `git diff --check -- runtime/rpc/service/listing.cppm runtime/rpc/tests/unit/function_listing_tests.cppm tasks/2026-11-22_15-44-16_pointer-byte-folding.md`.

## Performance and Process Reflection

- Elapsed time so far: approximately 4 minutes from report creation through the passing focused run. Investigation and edits took about 2 minutes; blocked build setup and compile/test waiting took about 2 minutes.
- The focused test command ran twice: first exposed only a fixture expectation casing mistake; second passed. Its first build also recompiled the RPC target graph because the active backend had held output files open.
- A narrow pointer-folding test was chosen because the bug concerns page-boundary ownership; a full backend suite would add runtime without improving this particular diagnosis.
- No parallel agents or worktree conflicts occurred. A similar task can be faster by testing a viewport that starts strictly inside the pointer span on the first pass.

## Final Outcome

- Completed: continuation rows now resolve pointer sources just outside the requested page and are marked covered, so the frontend's existing covered-row filter can hide them.
- Neighboring data is preserved: only addresses inside the pointer-width interval can be marked covered.
- Remaining risks: none identified for page-boundary continuation folding; the reference-source lookup has an explicit bound of at most 8 candidates per displayed row.
