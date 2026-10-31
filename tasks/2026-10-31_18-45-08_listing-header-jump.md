# Execution Report: Keep Listing Jumps Clear of Section Headers

## Task Statement

Fix Listing navigation so a global variable is not hidden behind the yellow section header when its address region has not been loaded yet. The first click from source must position the variable below the section header. Repeating the click currently positions it correctly after the region has loaded; preserve that behavior.

The user attached a screenshot showing the `.rdata` yellow header at the top of the Listing and generated globals in `globals/default.h` around lines 1322-1344. The arrow points to the header area where the target row is obscured on the initial jump.

## Execution Timeline

- **2026-10-31 18:45:08 UTC** - Started investigation and created this report before source changes.
- **2026-10-31 18:45-18:48 UTC (approx.)** - Traced Global Search through `listingNavigationRequest` and `reveal`. Confirmed source navigation requests start alignment, while DOM-based correction was only applied to function-header navigation. Added a regression case with the target absent from the initial row cache and a pinned `.rdata` header.
- **2026-10-31 18:48-18:50 UTC** - The first full-file Vitest attempt ran for 60 seconds without results and was interrupted to avoid spending time on unrelated cases. The focused regression, TypeScript check, ESLint, and integrated migration launch completed.

## Implementation Details

Updated [CodeDataListing.tsx](../../re-vscode/webview/src/components/CodeDataListing.tsx) so explicit `start` navigation performs a second-frame DOM alignment correction after the target page loads. The correction uses the actual row and scroll viewport rectangles. Since the pinned section header is laid out above the viewport, aligning to the viewport top places the target directly beneath that header without a hard-coded inset. Existing function-header navigation keeps its current correction and trace event.

Extended [codeDataListing.test.tsx](../../re-vscode/webview/tests/codeDataListing.test.tsx) with an unloaded-page Global Search case. The target is absent from the initial sparse row cache; after navigation, the test checks that the target row aligns with the viewport below the pinned `.rdata` header.

## Problems and Resolutions

The full listing test file did not finish within the first 60 seconds and emitted no test result. It was interrupted and replaced by a name-filtered run that exercises the new regression directly. No source-level or tool-environment failure occurred.

## Validation

From `C:\RE\re-vscode\webview`:

- `pnpm exec vitest run tests/codeDataListing.test.tsx --pool=forks --maxWorkers=1 --minWorkers=1` - started, produced no results after 60 seconds, then interrupted; this broad run was not counted as a pass.
- `pnpm exec vitest run tests/codeDataListing.test.tsx --pool=forks --maxWorkers=1 --minWorkers=1 -t "keeps an unloaded global-search destination below its pinned section header"` - passed (1 test; 70 skipped; Vitest reported 2.34 seconds).
- `pnpm run typecheck` - passed in 10.46 seconds.
- `pnpm exec eslint src/components/CodeDataListing.tsx tests/codeDataListing.test.tsx` - exit code 0 in 13.64 seconds; reported four existing React Hook dependency warnings in `CodeDataListing.tsx` at lines 513, 1543, and 1875, with no errors.
- `git diff --check` - passed.
- `pnpm run dev:extension:real:migration` from `C:\RE\re-vscode` - exited successfully in 13.26 seconds, built the frontend, reused the unchanged backend build, and started the VS Code Extension Development Host in migration mode. The launcher prepared an empty migration destination because no source archive was supplied.

## Performance and Process Reflection

Elapsed wall time was about 5 minutes 45 seconds from the recorded start to final verification. Investigation took about 2.5 minutes, implementation and regression setup about 1.5 minutes, and focused validation plus migration launch about 1 minute 45 seconds. The focused Vitest run took 2.34 seconds; typecheck took 10.46 seconds; ESLint took 13.64 seconds; migration launch took 13.26 seconds. The full listing test file was attempted once, waited for 60 seconds, then interrupted due to no output; no full suite was run afterward. No parallel agents or worktrees were used. A faster workflow would add a stable listing-focused Vitest script so contributors do not start the entire large component test file for one navigation regression.

## Final Outcome

The first navigation to a target in an unloaded region now performs a DOM-based start-alignment correction after the page is rendered, keeping the variable visible beneath the pinned yellow section header. The focused regression, TypeScript check, lint command, whitespace check, and requested migration launch succeeded. The full component test file remains unverified because its initial run did not finish in 60 seconds. The migration launch used its default empty destination; the user's own migration archive was not supplied to this launch.
