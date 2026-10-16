# Listing Flow, Token, Source, and Register Interactions

## Task Statement

Implement five listing improvements: (1) combine control-flow arrows for multiple jump-like instructions that share one target, following the attached Ghidra listing screenshot; (2) prioritize local jump edges so local jumps remain visible and unexplained remote edges do not appear as detached margin strokes, as contrasted in the second screenshot; (3) make register names, P-Code unique nodes, instruction mnemonics, and P-Code operation names clickable so the listing highlights matching occurrences through one shared mechanism; (4) make double-clicking an instruction select its mapped source line or lines in the code editor, complementing the existing editor-to-listing selection; and (5) enrich register and P-Code register/unique hover information with the High-Pcode symbol associated with that storage at the current point, remove the Inspect register button, and preserve current register details and live debugging values. Add good unit tests for these behaviors. Do not modify or run end-to-end tests.

The first user screenshot shows three conditional jumps in one function converging on one target and a single consolidated green flow route; its annotations point to the repeated jumps and shared destination. The second screenshot shows a local conditional jump expected beside its source instruction, while the existing listing shows an edge marker detached at the right. The accompanying task text also requires click-highlighting for repeated register, unique-node, mnemonic, and P-Code operation names; reverse instruction-to-source selection on double-click; symbol-aware register/P-Code hover details; removal of the register inspection button; and preservation of runtime register values.

## Execution Timeline

- 2026-10-16 13:02:28 UTC — Created this report before implementation work.
- 13:02–13:07 UTC — Traced listing edge preparation, lane assignment, SVG rendering, P-Code token rendering, High-Pcode graph contracts, and generated-source navigation.
- 13:07–13:17 UTC — Implemented converging edge routes and local-edge priority; added shared token selection and storage-to-symbol resolution; connected listing hover and double-click behavior to the existing extension path.
- 13:17–13:21 UTC — Added and iterated focused unit coverage. A first broad affected-file run exposed opcode parsing, register alias, stale route-expectation, and component assertions that assumed static text; corrected the implementation/tests and reran focused cases.
- 13:21–13:23 UTC — Reviewed the final diff, completed source comments and task documentation, and reran focused validation.

## Implementation Details

- [edges.ts](../../re-vscode/webview/src/listing/edges.ts) groups conditional and unconditional jump edges with the same target row, side, and direction into one lane route. Each source retains a distinct branch port; the common trunk owns one target port and arrowhead. Route selection orders candidates by the count of offscreen endpoints before applying the edge budget and lane coloring, so local flow takes priority.
- [CodeDataListing.tsx](../../re-vscode/webview/src/components/CodeDataListing.tsx) renders shared clickable tokens for instruction mnemonics, assembly registers, P-Code opcodes, and native P-Code register/unique varnodes. One category-aware selection state highlights repeated names in mounted listing rows. Register and varnode hovers request Full High-Pcode lazily, display the mapped symbol when available, and retain existing storage details and live register values. The Inspect register control was removed. Instruction double-click sends the exact address and owning function through the existing source navigation message.
- [tokenSelection.ts](../../re-vscode/webview/src/listing/tokenSelection.ts) supplies shared case-insensitive token identity and preserves original P-Code text offsets while identifying operation names.
- [highPcodeSymbols.ts](../../re-vscode/webview/src/listing/highPcodeSymbols.ts) joins storage tokens to values used at the hovered instruction, including register aliases, unique/stack storage, and recovered local-variable storage fallback. If the graph has loaded but no symbol can be mapped, the hover states that the symbol was not identified.
- [generatedSource.ts](../../re-vscode/extension/src/generatedSource.ts) now validates that the requested source editor remains visible rather than active. This allows listing navigation opened with preserved focus to apply its address-to-source mapping.
- Added focused unit coverage in [codeDataListing.test.tsx](../../re-vscode/webview/tests/codeDataListing.test.tsx), [listingEdges.test.ts](../../re-vscode/webview/tests/listingEdges.test.ts), [tokenSelection.test.ts](../../re-vscode/webview/tests/tokenSelection.test.ts), and [highPcodeSymbols.test.ts](../../re-vscode/webview/tests/highPcodeSymbols.test.ts). No E2E files were changed.

## Problems and Resolutions

- The first broad Vitest run failed because the initial P-Code parser mistook an uppercase assignment output such as `RAX` for an opcode, an alias case did not join `EAX` to `RAX`, and several existing component assertions expected plain text where tokens are now buttons. Updated opcode recognition, register-family matching, and assertions to reflect the interactive markup.
- A follow-up edge test still looked up an original backend edge ID as a standalone visual route after grouping. Updated it to locate the edge through the bundle's member IDs and verify its independent source port.
- The source editor was opened with preserved focus, so an active-editor identity check suppressed reverse address selection. Replaced that condition with a visibility check while retaining the stale-request guard.
- A broad first test attempt took 93.50 seconds and exposed several unrelated assertions in the same affected component file. Subsequent validation used focused test name filters and the dedicated pure-helper/edge suites.

## Validation

- `pnpm --filter @recode/webview typecheck` — passed (7.69 seconds); rerun after final source-comment edits also passed (6.48 seconds).
- `pnpm --filter recode-vscode typecheck` — passed, final run 3.13 seconds.
- `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/listingEdges.test.ts tests/tokenSelection.test.ts tests/highPcodeSymbols.test.ts tests/codeDataListing.test.tsx -t "local|priorit|converg|opcode|token|register|High-Pcode|highlights repeated|mapped source|double-click|opens the mapped|live register|PCode varnode|unique"` — passed: 4 files, 20 tests passed, 46 skipped; Vitest duration 5.86 seconds (runner wall time 7.32 seconds).
- `pnpm --filter recode-vscode exec tsx tests/sourceMapping.test.ts` — passed, 1.61 seconds.
- `git diff --check` — passed (0.25 seconds on the final functional diff); frontend and report repositories also passed final whitespace checks after documentation edits (0.21 and 0.19 seconds).
- Earlier iterative checks included `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/listingEdges.test.ts tests/tokenSelection.test.ts tests/highPcodeSymbols.test.ts tests/codeDataListing.test.tsx`; it failed after 93.50 seconds with 7 failed and 59 passed. The failures were corrected as described above.
- The first helper/edge rerun took 3.14 seconds and exposed one stale edge-ID expectation; after correction, `tests/codeDataListing.test.tsx` focused cases passed 10 tests (34 skipped, 2.74 seconds), the pure edge/helper suites passed 22 tests (3.39 seconds), and the final focused run passed all 20 selected cases.
- No end-to-end tests, full-project build, formatter, or static-analysis command was run. The focused TypeScript checks cover the changed frontend and extension projects; broader validation was unnecessary for these isolated UI and source-navigation changes.

## Performance and Process Reflection

- Total task duration was approximately 22 minutes 32 seconds, measured from report creation at 13:02:28 UTC through final validation at 13:25:00 UTC.
- Estimated active time: about 5 minutes investigating existing data/render paths, 10 minutes implementing the changes, 4 minutes debugging and validating, and 2 minutes reviewing/documenting, with roughly 1.5 minutes in setup and command startup. Validation commands accumulated about 2 minutes 36 seconds of execution time; parallel validation batches made elapsed wall time shorter, and the first broad Vitest run accounted for roughly 94 seconds.
- Two focused TypeScript checks and four changed-area unit-test files were used instead of a full project build or complete test suite. The full affected-file Vitest attempt was run once to discover initial gaps; after that, test-name filters and pure suites gave feedback in under 8 seconds per pass.
- There were no parallel agents, worktree conflicts, rebases, or blocked files. The shared workspace setup was checked before editing the separate frontend checkout.
- A similar task would be faster by starting with focused helper and component test names, then running a broader affected-file suite only after those cases pass.

## Final Outcome

All five requested behaviors are implemented with focused unit coverage. Converging jump edges render one shared target arrow with distinct source branches, and local edges win route selection. Listing names share an interactive highlight mechanism. Instruction double-click uses the existing address-to-source selection path, which now works when the source editor is visible but not active. Register and P-Code hover details include the current High-Pcode symbol when the backend graph provides a match, while preserving live debugger values and existing descriptions. The Inspect register button is removed.

No E2E tests were modified or run. The symbol association depends on the High-Pcode graph being available; if the backend omits a symbol association, the hover shows “Not identified” and keeps the native storage details.



