# Generated C++ Editor Navigation

## Task Statement

Fix generated-source navigation in the VS Code extension. F12 on `#include "globals/default.h"` must open that header. Opening a generated function `.cpp` directly, without first opening Listing, must show its CodeLens actions. CodeLens availability and behavior must not depend on which Listing is loaded. From a function `.cpp`, Show Listing must navigate the existing Listing to that function's instruction body. Add focused regression coverage, run only relevant checks, and launch the integrated frontend after frontend changes.

The user later clarified that F12 on `#include "globals/default.h"` still failed, direct opening of a function `.cpp` showed no CodeLens, and the Listing did not move to the corresponding instructions. The expected behavior is independent of Listing state.

## Execution Timeline

- **2026-10-28 21:41:17 UTC** - Started investigation in backend checkout `C:\RE\re` and paired frontend checkout `C:\RE\re-vscode`.
- **About 21:44 UTC** - Traced the large-project `source/tree` behavior and found it omits the full generated-function file catalog. Generated-source recognition and CodeLens discovery had depended on that catalog or on a path remembered during Listing navigation.
- **About 21:48 UTC** - Added bounded canonical-path inference for generated function `.cpp`/`.h` files and `globals/default.h`; wired it to generated-document detection, CodeLens discovery, include resolution, and Listing entry-address fallback. Added focused regression tests.
- **About 21:50 UTC** - `pnpm --filter recode-vscode typecheck` passed in 5.95 s. First focused unit run passed 7/9; two new expected absolute paths used POSIX separators on Windows. Corrected the tests to use `path.resolve`; focused rerun passed 9/9 (0.59 s wall time, 0.19 s test-reported duration).
- **About 21:51 UTC** - `pnpm run dev:extension:real:ready` compiled the frontend successfully, then failed while rebuilding the backend because Windows denied access to the executable and DLL held by the existing Extension Host (backend PID 33596). Did not terminate that user session.
- **About 21:52 UTC** - Prepared the already compiled extension package with `node tools/package-extension.mjs --prepare-only --real-backend` (9.44 s). Confirmed the existing real backend is serving the migrated integration fixture. Did not launch a second backend against the same live project.
- **21:52 UTC** - Re-ran `git diff --check`; it passed. No UI-level manual validation was possible because the integrated launcher could not rebuild the locked backend.

## Implementation Details

[`extension/src/generatedSourceInventory.ts`](../../re-vscode/extension/src/generatedSourceInventory.ts) now recognizes canonical generated paths without requesting a full file catalog: `functions/FUN_<hex>/FUN_<same-hex>.cpp`, the sibling `.h`, and `globals/default.h`. For functions, the address encoded in the path is converted to the backend's decimal `function-<entry>` ID. The resolver rejects paths outside the generated root and malformed/noncanonical function paths.

[`extension/src/generatedSource.ts`](../../re-vscode/extension/src/generatedSource.ts) can derive the generated root from the verified project root before or after `source/tree` initialization. Directly opened function files can therefore be recognized for CodeLens and source-map lookup without first visiting Listing. Where a tree exists and omits the opened file, the controller also stores the file in its existing bounded overlay, keeping the paired header discoverable. `resolveInclude` now falls back to path inference for the canonical global header, even when the lightweight tree omits it. CodeLens Show Listing uses a source-map address when available and the function entry encoded in the canonical path otherwise.

The existing `recode.codeLensShowListing` command routes through `GlobalSearch.showListingForFunction` or `AnalysisPanels.showListingForFunction`; those routes reuse the current Listing and select the supplied address, opening a Listing only when none exists. No Listing-dependent CodeLens gate was added.

Focused path-resolution regressions are in [`extension/tests/generatedSourceInventory.test.ts`](../../re-vscode/extension/tests/generatedSourceInventory.test.ts).

## Problems and Resolutions

- **CodeLens absent on a function opened directly from Explorer:** Large-project initialization defers the complete function-file catalog. CodeLens previously needed a matching catalog row or a path remembered from a Listing click. Canonical paths now supply bounded file metadata and the stable function identity directly.
- **F12 on `globals/default.h` failed:** Include resolution previously depended on the returned tree inventory. It now infers the canonical header path from the active generated root.
- **Listing navigation had no reliable address when the function had no source-map instruction mapping:** The canonical function path contains its entry address, which is now used as a fallback. The existing command reuses the active Listing panel.
- **Two first-run test failures:** The assertions expected POSIX absolute-path separators on Windows. The implementation returned the platform-native resolved path; tests now derive expected paths with `resolve`.
- **Required ready-mode launch could not rebuild the backend:** `dev:extension:real:ready` failed with `Access is denied` for `C:\RE\re\build\recode-backend.exe` and `abseil_dll.dll`, because PID 33596 in the already-running Extension Host was using that build. The live process was left untouched. Launching a second backend against its active migrated project was avoided to prevent concurrent project access.

## Validation

- `pnpm --filter recode-vscode typecheck` - passed (5.95 s).
- First `pnpm --filter recode-vscode exec tsx --test tests/generatedSourceInventory.test.ts` - 7/9 passed; two expected-path assertions failed only due to Windows path separators (about 1.67 s).
- Focused rerun, same command - passed 9/9 (0.59 s wall time; 0.19 s test-reported duration).
- `git diff --check` in `C:\RE\re-vscode` - passed.
- `pnpm run dev:extension:real:ready` in `C:\RE\re-vscode` - frontend compilation succeeded; native backend build then failed due to the active process lock described above (about 12.3 s for the failing build stage). No VS Code host was launched by this failed command.
- `node tools/package-extension.mjs --prepare-only --real-backend` - passed and staged the already compiled extension (9.44 s). This command does not launch VS Code.
- `runtime\\rpc\\rpc-agent.bat discover` and read-only `project/status` against the live instance - confirmed a migrated integration-fixture project is open in backend PID 33596. No project mutations were sent.
- Full backend/frontend suites and E2E were not run, as requested in the surrounding task history; only focused frontend checks were needed for this change.

## Performance and Process Reflection

- **Total wall-clock duration:** Approximately 11 minutes 16 seconds from 21:41:17 UTC to the final 21:52:33 UTC inspection, including tool turnaround.
- **Investigation/editing:** Approximately 8 minutes of source tracing and implementation. The main delay was following generated-source inventory, CodeLens, include resolution, and Listing-navigation interactions across the paired checkouts.
- **Build/test durations and counts:** Typecheck ran once and passed in 5.95 s. The focused unit command ran twice: one initial run (about 1.67 s, with two Windows path expectation failures) and one corrected run (0.59 s, passed). The ready-mode command ran once; frontend compilation succeeded but backend refresh failed after about 12.3 s because of a process lock. Package-only staging ran once and passed in 9.44 s. `git diff --check` passed.
- **Validation scope:** Focused tests and typecheck only; no full suites or E2E were repeated. The UI could not be manually exercised because the required integrated launch was blocked by the active backend process. The live process was not terminated and a duplicate writer was not opened on the same project.
- **Tooling/retry cost:** The only failed test attempt was a platform-path expectation issue and was fixed immediately. Ready-mode build time was lost to the active Windows file lock. No agent/worktree conflicts or duplicated implementation work occurred.
- **Efficiency improvement for similar work:** Prefer a small path-resolution test before changing host-dependent editor behavior; use a focused packaging command after frontend compilation, and schedule the integrated launch when the shared backend executable is not held by another Extension Host.

## Final Outcome

Implemented bounded canonical-path resolution so generated-source CodeLens, include F12, and function-to-Listing navigation no longer require a fully populated source tree or a previously opened Listing. Focused typecheck and tests pass. Runtime UI verification remains outstanding because the ready-mode backend rebuild was blocked by the live Extension Host lock; the existing host was preserved.
