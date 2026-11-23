# Render Listing Data References Without Destination Symbols

## Task Statement

Fix the listing so a source address with a data reference displays its reference indicator, including when the destination is not represented by a global symbol. For symbol-less data-reference destinations, collapse the referenced pointer-sized bytes (eight bytes in the screenshot), display them as a `void_t*`-like reference with a label derived from the destination entity (function or global where available), and preserve click navigation to the target. Add regression coverage and validate using `dev:extension:migration` in the paired worktree for `C:\RE\wt\materialized-global-init-plan`.

The user attached a screenshot showing `0x14000C350` as the first byte of an eight-byte pointer value; that row is shown as unknown data and has no small reference indicator, although the corresponding destination-side reference can navigate back to it. The neighboring vtable slot at `0x14000C348` already has a visible reference indicator. The screenshot also shows bytes after the pointer and a `Ped` string at `0x14000C358`, with no symbol at the pointer source address.

## Execution Timeline

- 2026-11-22 01:29 UTC — Started investigation and created this report.
- 2026-11-22 01:31 UTC — Traced the missing source marker to mixed-listing reference collection skipping `unknown_bytes`; confirmed the WebView already hides byte rows marked `coveredByDataType` and can render a typed pointer row.
- 2026-11-22 01:36 UTC — Added a bounded source-reference batch for visible unknown-byte rows, pointer-row DTO metadata, target-name lookup, clickable source-reference affordance, and focused regression coverage in both projects.
- 2026-11-22 01:47 UTC — The first focused native test exposed that expanded unknown memory is represented by one-byte rows; adjusted pointer detection to verify the following contiguous rows. Rebuilt under the repository's Visual Studio environment and the RPC test CTest run passed.
- 2026-11-22 01:48 UTC — Built the contracts and passed the webview TypeScript typecheck.
- 2026-11-22 01:54 UTC — Ran `pnpm run dev:extension:migration`: frontend and real backend builds succeeded, the Extension Development Host launched with the migration profile, and backend output showed `globals/default.h` and `globals/default.cpp` generated in the migration project. Checked the profile's backend log for `[ERROR]` records; none were present.

## Implementation Details

The mixed listing service now queries outgoing references for visible unknown-byte addresses in one batched source-indexed lookup. Resolved memory data references can produce a pointer-sized `void_t *` row even without a global symbol; the subsequent contiguous byte rows are marked as covered so the existing virtual listing hides them while preserving their logical positions. A bounded resolver labels known function and global destinations, falling back to a reference label and address when unresolved. The frontend contract and row renderer expose the destination and a direct link control. The pointer width comes from the loaded project architecture.

Changed files: [listing.cppm](../runtime/rpc/service/listing.cppm), [backend_service.cppm](../runtime/rpc/backend_service.cppm), [function_listing_tests.cppm](../runtime/rpc/tests/unit/function_listing_tests.cppm), [contracts/src/index.ts](../../re-vscode/contracts/src/index.ts), [CodeDataListing.tsx](../../re-vscode/webview/src/components/CodeDataListing.tsx), and [codeDataListing.test.tsx](../../re-vscode/webview/tests/codeDataListing.test.tsx).

## Problems and Resolutions

Two read-only exploration commands initially ran from the wrong sibling-worktree directory, so those paths were not found; reran the inspections from the correct backend and frontend roots. The first backend test attempt failed because the unit fixture emitted one-byte rows and the new detection incorrectly required the first row itself to be eight bytes; corrected by checking the bounded contiguous page rows. A direct `cmake --build` retry without the repository's `VsDevCmd` environment then failed to find the MSVC standard header `sstream`; rerunning through `build.bat` supplied the expected toolchain environment. No source changes came from the failed commands beyond the described test fix.

## Validation

Validation completed:

- `pnpm --filter @recode/webview exec vitest run tests/codeDataListing.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` — passed, 80 tests; Vitest reported 102.56 seconds total duration (tests 86.45 seconds).
- `.\build.bat rpc --test --gtest_filter=RuntimeRpcListing.UnknownMemoryReferenceRendersPointerAndCoversContinuationBytes` — after fixing the first test failure, passed. The RPC build completed, and CTest ran 7 entries (RPC main/shards, debugger RPC, and patch SDK suites), all passed; CTest reported 0.36 seconds for tests. The initial invocation failed the new regression test before the byte-row fix.
- `pnpm build:contracts` then `pnpm --filter @recode/webview typecheck` — passed; 12.7 seconds combined.
- `pnpm run dev:extension:migration` — frontend build, real backend build, package preparation, and migration-profile Extension Development Host launch succeeded. The backend output log showed generated `globals/default.h` and `globals/default.cpp`; no `[ERROR]` records were found in that backend log. Vite emitted its existing large-chunk advisory. Per project instructions, no computer-use/UI automation was used, so validation confirms launch and migration activity from logs rather than visual inspection of the editor.
- `git diff --check` — passed in both backend and frontend worktrees.
- `pnpm exec prettier --check contracts/src/index.ts webview/src/components/CodeDataListing.tsx webview/tests/codeDataListing.test.tsx` — first check found formatting differences; applied Prettier to those three files and reran successfully.

## Performance and Process Reflection

Total wall-clock duration at final update: approximately 26 minutes. Investigation and implementation took about 6 minutes; backend setup/build plus the first failing test took roughly 10 minutes; frontend focused tests took 1 minute 43 seconds; the successful native retry took roughly 2 minutes including rebuild; migration-profile frontend/native builds and launch took about 6 minutes; typecheck, formatting, and source review used the remainder. One frontend test command was run once, one native test command was run twice (the first surfaced the bug and failed; the second passed), the contracts build/typecheck was run once, the migration profile was run once, and Prettier was checked twice (initial failure, then pass after formatting). The native first build was broader than the focused behavior because `build.bat rpc --test` rebuilds the RPC test target graph; it was appropriate for validating the module interface and regression. A direct CMake retry was an avoidable environment setup failure (about 30 seconds); using `build.bat` then succeeded. The migration launch rebuilt a large native dependency graph because the profile build directory lacked fresh artifacts. One mistaken relative path and a couple of wrong-root read commands added under a minute; always setting absolute backend/frontend workdirs would avoid this. No agent/worktree conflicts occurred.

## Final Outcome

The backend now supplies outgoing source references for unknown memory and identifies pointer-sized slots, including the case with no global symbol. The UI renders a folded `void_t *` data row, its resolved destination kind/name/address, and a direct source-to-target link. Backend and frontend regression coverage has been added. Focused tests, typecheck, migration-profile build and launch succeeded. Visual UI inspection was intentionally omitted because the repository instructions prohibit computer-use automation. A pointer beginning in the last seven rows of a bounded page is only recognized when its complete byte span is present in that page; a future cross-page lookahead can close that narrow boundary case if needed.
