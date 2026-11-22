# Correct Listing Pointer References

## Task Statement

Correct listing-reference rendering in `C:\RE\wt\materialized-global-init-plan`. Never replace a real global/data-symbol listing row with a synthetic pointer row. If a symbol label and its inferred reference destination have the same name, show the destination once as a blue clickable link rather than `X = X`. For referenced pointer slots whose first byte is only a one-byte `uint1` placeholder and whose remaining pointer-width bytes are unsymbolized, render the slot as `void_t *` with the full pointer width while retaining the original symbol row identity and name. Add regression tests and validate the `dev:extension:migration` profile.

The user attached a screenshot of `.rdata` around `0x14000C330`–`0x14000C390`. The visible rows included `engine::Ped::kind` at `0x14000C350`, rendered as `uint1` and duplicated as both a yellow symbol and blue reference (`engine::Ped::kind = engine::Ped::kind`). The requested outcome is one blue clickable name, correct pointer-width rendering, and preservation of the existing symbol row.

## Execution Timeline

- 2026-11-22 12:27 UTC — Started the correction task and created this report before investigation.
- Investigated the listing DTO path and confirmed the backend replaced `data_symbol` rows with synthetic `pointer.<address>` rows when a memory reference and seven following unknown bytes were present.
- Updated the backend to keep the existing `data.<symbol-id>` row and symbol name while attaching the inferred pointer type, complete bytes, and destination metadata. Restricted symbol-backed inference to one-byte `uint1` rows whose continuation remains anonymous.
- Updated the frontend to suppress the source label and `=` only when it duplicates the reference destination name; the blue destination button remains the sole label.
- Added backend and webview regression assertions. The webview test, typecheck, backend regression test, and migration profile all passed.
- After noticing `dataTypeId` would falsely imply a user-assigned type, removed that field and added a backend assertion that it remains absent. Re-ran the backend test and migration profile against this final DTO.
- 2026-11-22 12:54 UTC — Confirmed the final migration project was ready through RPC and finalized validation.

## Implementation Details

- [runtime/rpc/service/listing.cppm](../runtime/rpc/service/listing.cppm) now enriches the existing symbol row rather than replacing it. It retains the `data.<symbol-id>` identity and emits `symbolName`, inferred `void_t *`, pointer-sized bytes, and a resolved reference target. The inferred type has no `dataTypeId`, so it is not presented as a user-assigned type. Continuation bytes remain covered by the inferred pointer row.
- [runtime/rpc/tests/unit/function_listing_tests.cppm](../runtime/rpc/tests/unit/function_listing_tests.cppm) verifies the original symbol row identity/name is preserved while its `uint1` placeholder is represented as a complete pointer, that no persisted type ID is attached, and that a separate anonymous pointer slot is covered.
- [webview/src/components/CodeDataListing.tsx](../../re-vscode/webview/src/components/CodeDataListing.tsx) shows the symbol separately only when its label differs from the destination. Matching names render only the blue, navigable destination button.
- [webview/tests/codeDataListing.test.tsx](../../re-vscode/webview/tests/codeDataListing.test.tsx) verifies a same-named symbol/reference produces one destination label, does not show a duplicate declaration button, keeps the inferred type subdued, and navigates to the destination.

## Problems and Resolutions

- `pnpm exec vitest run webview/tests/codeDataListing.test.tsx -t "same-named symbol pointer"` failed because Vitest is exposed through the `@recode/webview` workspace package, not the repository root.
- `pnpm --filter @recode/webview exec vitest run webview/tests/codeDataListing.test.tsx -t "same-named symbol pointer"` failed because the test path was repository-relative while Vitest runs from the package root. Both were invocation errors, not test failures; the package test script with `codeDataListing.test.tsx` passed. The failed invocations completed in under one second each (estimated from their immediate error output; the second overlapped a separate 30-second backend wait).
- The first backend build emitted CMake module-location disagreement diagnostics for the PDB and Microsoft demangler modules during CMake/Ninja dependency generation. The build continued to completion and the selected tests passed. The subsequent migration-profile builds also completed successfully; no source change was needed for this transient build-state diagnostic.
- An early broad `git diff --check` also reported a pre-existing trailing blank line in the already-staged prior task report `tasks/2026-11-22_11-35-04_listing-reference-rendering.md`. Focused checks for this task's changed files pass; the unrelated prior report was left untouched.

## Validation

- Passed: `pnpm --filter @recode/webview test -- codeDataListing.test.tsx -t "same-named symbol pointer"` — run once; 1 test passed, 79 skipped; Vitest total duration 88.62 seconds (test body 0.917 seconds).
- Passed: `pnpm --filter @recode/webview typecheck` — run once in 21 seconds.
- Passed twice: `build.bat rpc --test --gtest_filter=RuntimeRpcListing.MemoryReferencesRenderPointerAndCoverContinuationBytes` — CTest completed 7/7 selected targets both times (0.98 seconds and 0.75 seconds of CTest execution, respectively), including the final no-`dataTypeId` assertion. Each command also rebuilt the RPC test configuration; each build took about 2 minutes 40 seconds to 2 minutes 55 seconds.
- Passed twice: `pnpm run dev:extension:migration` — frontend/contracts/extension and real backend built, packaging completed, and the migration Extension Development Host launched. The final launch was after the DTO correction; its build/profile command took about 2 minutes 30 seconds.
- Passed: `rpc-agent.bat discover` reported the final target-worktree backend live; `project/status` reported `analysisStatus: ready`, `analysisComplete: true`, and project state `open`.
- Passed: focused `git diff --check` for current changed source/test/report files.

## Performance and Process Reflection

- Total wall-clock task duration: approximately 27 minutes 41 seconds (12:27:14–12:54:55 UTC).
- Investigation, edits, and reporting took approximately 15 minutes; build/test waiting took approximately 12 minutes. These phase totals are estimates from command and worktree timestamps.
- The focused webview test ran once and took 88.62 seconds end-to-end, though the test body itself took 0.917 seconds. Typecheck ran once and took 21 seconds.
- The backend regression command ran twice. It rebuilt the RPC test configuration each time because the migration profile toggles test targets in the shared build directory; CTest execution itself took 0.98 seconds and 0.75 seconds. The repeat was intentional to validate the final DTO after removing `dataTypeId`.
- The migration profile ran twice; each changed the shared build configuration and rebuilt the real backend. The second launch verified the final code and left its backend live. The repeated profile was necessary because the inferred-type metadata was corrected after the first profile run.
- Two Vitest invocation attempts failed due to workspace command/path mistakes. The package test script and package-relative path resolved them. A large-chunk Vite advisory remained non-fatal.
- No parallel-agent or worktree conflicts occurred. The target profile was verified through RPC rather than UI automation.
- For similar work, inspect the package's test script and working-directory semantics before invoking Vitest, and avoid switching between test and profile build configurations until the code is final to prevent redundant backend rebuilds.

## Final Outcome

- Completed: symbol-backed pointer inference preserves the original data-symbol row identity and label while returning the correct pointer width and destination reference.
- Completed: duplicate `X = X` presentation is removed when the symbol and target names match; the remaining blue name navigates to the target.
- Completed: the inferred pointer type is presentation-only and does not claim a user-assigned type ID.
- Completed: anonymous referenced pointer slots and one-byte `uint1` placeholder slots are covered by regression tests.
- Completed: focused tests, typecheck, and the final migration profile validation.
- Remaining limitations: none identified for the requested behavior. The unrelated staged whitespace warning in the prior task report remains unchanged.
