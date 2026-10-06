# Hypothesis UI Readability and Focused DFG Subgraphs

## Task Statement

Continue the hypothesis-system work with the frontend as the main focus, making backend or RPC changes when needed. Fix the StructField inspector error `Malformed response for hypothesis/endpoint/field-accesses: required fields are missing`. Replace opaque hypothesis IDs across the GUI with short semantic names that identify the proposition and its subject; for example, show a StructField offset and identify a DFG by its function. Make DFG node labels explain operation operands, name registers where the native graph provides a reliable match, use readable temporary names instead of raw `unique` offsets, and route multiple edges into one node through distinct nearby ports. Add a focused subgraph action for selected DFG nodes, matching the existing native High P-Code flow behavior and opening the selected flow in a separate tab.

The user attached three screenshots. Screenshot 1 shows the Hypothesis List for `FUN_140001B00`, with StructField propositions at `+0x10` and `+0x8`; its inspector reports the malformed field-access response. Screenshot 2 shows long `hyp-sha256-v1-...` identifiers in SameType evidence, support premises, and derived propositions, while the meaning describes caller/callee pointee arguments. Screenshot 3 shows DFG nodes labeled `load 57, 41`, `register:0x0`, and `unique:0x8F00`, with incoming arrows visually merging at a node. The user asks for concise semantic names, legible operation/storage labels, distinct edge routes, and interactive selected-flow exploration.

## Execution Timeline

- **2026-10-06 22:49:18 UTC** - Created this report before code changes.
- **2026-10-06** - Traced the malformed response to the Webview-side RPC result validator; added deep validation for the ABI endpoint field-access page and nested memory-expression items.
- **2026-10-06** - Reworked hypothesis list and graph presentation to prioritize semantic titles, facts, and readable relationship labels, while putting raw IDs and payload bytes behind collapsed technical-detail sections.
- **2026-10-06** - Added semantic DFG value and operation labels, distinct edge ports, and a bridge path to open selected hypothesis DFG flow in a new editor tab.
- **2026-10-06 23:15 UTC** - Matched the Webview field-access validator to the stricter Extension Host contract, completed full test suites, reran the focused RPC validation, inspected the diff, and finalized validation notes.

## Implementation Details

- Added a Webview RPC response validator for the endpoint field-access page, matching Extension Host constraints for pagination, item identity, memory expression terms, pointer width, and signed fixed offsets: [rpcClient.ts](../../re-vscode/webview/src/lib/rpcClient.ts).
- Replaced primary GUI ID output in hypothesis list and graph inspectors with semantic names; retained exact IDs, subjects, scopes, and bytes in collapsed technical sections: [HypothesisListViewer.tsx](../../re-vscode/webview/src/components/HypothesisListViewer.tsx), [HypothesisGraphViewer.tsx](../../re-vscode/webview/src/components/HypothesisGraphViewer.tsx), [App.tsx](../../re-vscode/webview/src/components/App.tsx).
- Built readable DFG labels from SSA value metadata, including `tmp_N` names for unnamed unique-space values, operation-specific LOAD/STORE wording, and native register-name enrichment when the exact storage matches: [hypothesisGraphViewerAdapters.ts](../../re-vscode/webview/src/lib/hypothesisGraphViewerAdapters.ts), [contracts/src/index.ts](../../re-vscode/contracts/src/index.ts).
- Assigned distinct deterministic source and target edge ports for fan-in and fan-out relationships: [highPcode.ts](../../re-vscode/webview/src/lib/highPcode.ts).
- Extended the Webview-to-extension request contract to identify either a native function graph or one exact hypothesis DFG, then opened a new pinned hypothesis DFG tab with the selected node's flow focused: [DfgViewer.tsx](../../re-vscode/webview/src/components/DfgViewer.tsx), [protocolBridge.ts](../../re-vscode/extension/src/protocolBridge.ts), [analysisPanels.ts](../../re-vscode/extension/src/analysisPanels.ts).
- Added tests for malformed and valid field-access pages, semantic LOAD labels, distinct edge ports, semantic graph/list presentation, and native/hypothesis subgraph routing: related tests are in `../../re-vscode/webview/tests/` and `../../re-vscode/extension/tests/protocolBridge.test.ts`.

## Problems and Resolutions

- **Malformed endpoint response:** The extension host already validated this RPC method, but the Webview client result switch had no case for it. The Webview rejected successful backend responses as malformed. Added a method-specific deep validator aligned with the page and memory-expression contract.
- **Tests coupled to ID presentation:** Existing graph/list assertions expected visible ID suffixes or queried the full screen after filtering. Updated them to assert semantic names and scope filter checks to the newly accessible `Loaded hypotheses` region; the inspector may intentionally retain the previously selected proposition while rows are filtered.
- **Subgraph bridge test initially failed:** The callback was passed at the wrong optional constructor position in a positional `ProtocolBridge` test fixture. Corrected the fixture. The real focused bridge test now exercises both native and hypothesis-backed routing.
- **Incorrect package filter used during an early check:** `@recode/extension` did not match the extension package name and caused pnpm to select zero workspace projects. Re-ran the checks with the actual package name, `recode-vscode`.

## Validation

- `pnpm --filter @recode/contracts build` - passed; 0.95 seconds.
- `pnpm --filter @recode/webview typecheck` - passed after an initial failure caused by stale contract build output and a possibly-undefined test access; 5.3 seconds on the successful run.
- `pnpm --filter @recode/extension typecheck` - an early invocation used a nonmatching filter and selected zero projects. The correctly filtered `pnpm --filter recode-vscode typecheck` passed; 2.2 seconds.
- Focused Webview suite `pnpm --filter @recode/webview test -- rpcClient.test.ts highPcode.test.ts hypothesisGraphViewerAdapters.test.ts hypothesisGraphViewers.test.tsx hypothesisListViewer.test.tsx hypothesisGraphViewer.test.tsx` - ran three times while updating assertions (70/73, 72/73, then 73/73; final successful command took 8.6 seconds). After strengthening the field-access validator to match the Extension Host, `pnpm --filter @recode/webview test -- rpcClient.test.ts` passed all 20 tests in 1.5 seconds.
- Full Webview suite `pnpm --filter @recode/webview test` - passed, 31 files and 291 tests, 125.89 seconds. One existing `CodeDataListing` file took about 56.7 seconds, so the full suite was reserved for the integration milestone.
- `pnpm --filter recode-vscode exec tsx --test tests/protocolBridge.test.ts` - passed, 8 tests in 0.85 seconds after the callback fixture was corrected.
- Full Extension suite `pnpm --filter recode-vscode test` - first run found the new callback-position test error (146/147); after correcting it, the suite passed all 147 tests in 15.66 seconds.
- `pnpm --filter @recode/webview typecheck` - passed after the final validator change in 7.35 seconds. `pnpm --filter recode-vscode typecheck` passed in 2.2 seconds. `pnpm --filter @recode/contracts build` passed in 0.95 seconds.
- `pnpm --filter @recode/webview build` - passed twice; final Vite build took 0.59 seconds. The generated JavaScript chunk is 816.63 kB and Vite warns that it exceeds its 500 kB recommendation; output is produced successfully.
- Full `pnpm --filter recode-vscode lint` passed in 10.7 seconds. ESLint on every changed Webview source/test file passed in 9.5 seconds. Full `pnpm --filter @recode/webview lint` reports two existing errors in unmodified `HexIntegerInput.tsx:45` (React ref mutation during render) and `TypeEditorTables.tsx:11` (import order); those files are outside this task's diff.
- `git diff --check` passed. A scan for common mojibake markers returned no matches (exit code 1 is the expected `rg` result for no matches).

## Performance and Process Reflection

- Total wall-clock time from **2026-10-06 22:49:18 UTC** to final report update at **23:15:16 UTC** was **25 minutes 58 seconds**. Estimated effort: about 8 minutes investigating validators, graph adapters, and navigation; 9 minutes editing and updating focused tests; about 5 minutes of cumulative build/test/lint command time; about 2 minutes waiting on the full Webview suite; and about 2 minutes reviewing the final diff and report. Categories are estimates and overlap where commands ran concurrently.
- The focused six-file Webview suite ran three times (about 10.1, 8.7, and 8.6 seconds); its first two runs exposed old ID-based expectations and one query that accidentally included inspector content. The dedicated RPC test ran once more after validator parity (1.5 seconds, 20/20). This narrow repeat was useful because only the response contract changed after the full suite.
- The full Webview suite ran once (125.89 seconds); the full Extension suite ran twice (about 19.2 seconds for 146/147, then 15.66 seconds for 147/147). The focused extension bridge test ran once (0.85 seconds). Full suites were reserved for final integration validation after focused feedback.
- The two Webview builds ran once before and once after the final validator alignment (about 0.59 seconds of Vite build time each). Contracts build ran once (0.95 seconds). Webview and Extension typechecks passed; changed-file Webview lint and full Extension lint passed.
- Two initial Extension commands used `@recode/extension`, which matched zero workspace projects; this wasted about 0.2 seconds plus diagnosis. The first full Extension test also exposed a callback shifted by one optional constructor argument; the fixture was corrected and the full suite passed. A package-name check and a helper for constructing positional bridge tests would prevent both issues.
- The full Webview lint command took 20.6 seconds and failed on two untouched files; changed-file lint passed. No implementation time was spent fixing unrelated findings. No worktree, rebase, agent, or duplicated-edit conflicts occurred.

## Final Outcome

All requested UI and navigation work is implemented and covered by focused and full frontend/extension validation. Valid endpoint field-access pages now pass the Webview RPC boundary, while malformed expressions are rejected. Hypothesis identifiers are hidden from normal list, graph, and relationship displays; readable proposition names are used throughout, with exact IDs retained under collapsed technical details for debugging. DFG operations now explain their operands, unnamed unique storage receives local `tmp_N` labels, exact register labels are reused where the native graph can identify the same storage, and fan-in/fan-out paths receive separate ports. A selected hypothesis DFG flow opens in a new tab pinned to its original graph and focused on the selected node.

No backend implementation change was required. If a durable graph's register storage has no unambiguous native name match, the UI uses an explicit register offset/width fallback instead of guessing a register name. The unrelated full Webview lint errors and the Vite bundle-size recommendation remain outside this change; changed-file lint, full tests, typechecks, and builds pass.
