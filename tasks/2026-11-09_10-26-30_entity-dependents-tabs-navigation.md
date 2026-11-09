# Entity Dependents Tabs and Navigation

## Task Statement

Update the frontend Entity Dependents component so the two result lists are displayed in tabs instead of one after the other, source-file entries can be clicked to open their files, and selecting a function opens its `.cpp` source rather than its `.h` header. Make all changes in the frontend and do not start the backend.

## Execution Timeline

- 2026-11-09 10:26:30 UTC — Began the task and located the component in the frontend checkout.
- 2026-11-09 10:28 UTC — Traced function clicks through the extension-host source controller and found a header fallback when the loaded source inventory omitted the `.cpp` translation unit.
- 2026-11-09 10:29 UTC — Added tabs, clickable file rows, a bounded extension-host path for opening indexed generated files, and a function-source-only navigation path. Added focused UI, bridge-validation, and source-selection regression coverage.
- 2026-11-09 10:30 UTC — Formatted the changed TypeScript files; beginning focused checks.
- 2026-11-09 10:45 UTC — Frontend build, type checks, focused UI and extension tests, formatting, lint, and diff checks passed. Final review completed; the backend was not started.

## Implementation Details

The Entity Dependents view now uses Radix tabs for function and source-file results. Source-file rows post a typed `openGeneratedSourceFile` message; the extension host validates the project-relative path, resolves it within the generated `recode` root, and opens the indexed canonical C++ file in a native editor. The extension-host lookup is path-scoped and may reuse a cached file record or issue one indexed `source/file/get` lookup for that file.

Function clicks now use a function-source-only path. It chooses a matching `.cpp` file and, when the current source tree has only the sibling header, requests the function source on demand instead of opening `.h`. See [DependentFunctionsViewer](../../re-vscode/webview/src/components/DependentFunctionsViewer.tsx), [generatedSource](../../re-vscode/extension/src/generatedSource.ts), [generatedSourceInventory](../../re-vscode/extension/src/generatedSourceInventory.ts), [protocolBridge](../../re-vscode/extension/src/protocolBridge.ts), [analysisPanels](../../re-vscode/extension/src/analysisPanels.ts), [extension](../../re-vscode/extension/src/extension.ts), and the shared message contract [contracts](../../re-vscode/contracts/src/index.ts).

## Problems and Resolutions

The initial frontend file search command used a PowerShell-invalid quoting pattern and failed before searching (`rg` parser error; about 0.5 seconds for the parallel command batch); the query was rerun with PowerShell-safe quoting. One `apply_patch` attempt used an outdated validator context and applied no changes (under 1 second); the bridge file was inspected and the patch was reapplied against the actual function signature. Neither issue changed project files.

The first focused UI test run failed because its asynchronous function result was asserted synchronously. After adding an await, the next run showed that `fireEvent.click` does not reproduce Radix's tab interaction; the test was changed to use `userEvent.click`. The following run showed the cached VS Code webview API still referenced the previous test's spy; the tests now share and reset one API spy. The focused UI test then passed.

## Validation

Validation was performed from `C:\RE\re-vscode`; no backend process was started.

- `pnpm build:contracts` — passed, 1.32 s.
- `pnpm build:frontend` — passed twice, 7.57 s and 6.49 s. Vite reported the existing large main-chunk advisory (>500 kB); the build succeeded.
- `pnpm --filter @recode/webview typecheck` — passed twice, 12.17 s and 7.93 s.
- `pnpm --filter recode-vscode typecheck` — passed twice, 3.98 s and 4.03 s.
- `pnpm --filter @recode/webview exec vitest run tests/dependentFunctionsViewer.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` — run four times: three failed while correcting test interaction/setup (3.84 s, 28.78 s, 3.67 s); final run passed all 6 tests in 2.46 s.
- `pnpm --filter recode-vscode exec tsx --test tests/protocolBridge.test.ts tests/generatedSourceInventory.test.ts` — passed twice; final run passed all 29 tests in 2.05 s.
- `pnpm exec eslint` on the ten changed source/test files — passed with zero errors and two warnings in unchanged `useEffect` dependency arrays in `DependentFunctionsViewer.tsx`; duration 15.11 s.
- `pnpm exec prettier --check` on the ten changed source/test files — passed, 2.80 s. Targeted Prettier writes were run twice.
- `git diff --check` — passed in both checkouts. No backend source file was modified.

The integrated `pnpm run dev:extension:real:ready` launch was intentionally not run because that script builds and starts the real backend, contrary to the user's explicit instruction. No full test suite was run; focused UI and extension tests cover the changed behavior.

## Performance and Process Reflection

Total wall-clock duration was 18 minutes 56 seconds (10:26:30–10:45:26 UTC). Estimated active time was about 4 minutes investigating call paths and project conventions, 7 minutes editing, 5 minutes validating and correcting focused tests, and 2 minutes reporting and final-diff work; the remaining time was build, test, and tooling execution. Type checks, builds, and focused extension tests completed in 1–8 seconds each; the slower webview type check took 8–12 seconds. Three focused UI-test retries were needed (about 36 seconds of combined command time before the final pass), due to async test timing, Radix event semantics, and the test's cached VS Code API mock—not application failures. Formatting and builds were run at milestones rather than after every edit. No backend startup, worktree conflict, parallel-agent work, or duplicate implementation occurred. A similar task can be faster by using `userEvent` for Radix controls immediately and sharing the cached VS Code API test spy from the start.

## Final Outcome

All three requested frontend behaviors are implemented: result lists are separated into tabs, source-file rows open the canonical generated file, and function clicks resolve to `.cpp` translation units. Focused frontend validation passed. No backend code was changed or process started. The only omitted completion step is the integrated real-ready launch, which would start the backend and conflicts with the user's instruction; no further follow-up is required for the requested change.
