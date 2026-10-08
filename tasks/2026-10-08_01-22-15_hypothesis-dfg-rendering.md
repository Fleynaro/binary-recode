# Hypothesis DFG Rendering

## Task Statement

In a separate worktree, improve the frontend DFG viewer, with particular attention to the layout of nodes in hypothesis DFGs. Add storage descriptions to hypothesis DFG edges using native High P-Code SSA edges as the reference; for example, label an edge that produces a value in the RAX register as `RAX`. Replace raw or low-level register strings such as `register:0x0` with readable register names and presentation.

## Execution Timeline

- 2026-10-08 01:22:15 UTC — Began the task and recorded this report.
- 2026-10-08 01:22 UTC — Created the paired backend and VS Code worktrees with `scripts\\create_agent_worktree.bat hypothesis-dfg-layout` (about 3.4 seconds).
- 2026-10-08 01:22–01:26 UTC — Read frontend instructions, DFG viewer/layout/adapter code, native edge-label behavior, and existing hypothesis viewer tests. Traced the cycle placement fallback and opaque register-name handling.
- 2026-10-08 01:26–01:28 UTC — Implemented SCC-based rank assignment, iterative crossing-reduction passes, readable fallback storage names, native register-name enrichment for opaque identities, and register labels on hypothesis result edges. Added focused regression tests; validation is in progress.
- 2026-10-08 01:28–01:29 UTC — Installed the frontend worktree's cached dependencies and ran focused Vitest checks. One new storage-normalization assertion exposed that pseudo-named unique values were not included in deterministic temporary numbering; updated the adapter to treat those names as unnamed.
- 2026-10-08 01:29–01:32 UTC — Added readable storage details and documented hypothesis graph behavior. Built the workspace contracts package, passed webview typecheck, reran all 44 focused graph tests successfully, and passed four focused native DFG UI regression tests.
- 2026-10-08 01:32–01:35 UTC — Added an assertion for native `RAX` in the node details, reran the focused graph tests and typecheck, built the production webview, and reviewed both worktrees and final diffs.
- 2026-10-08 01:35–01:36 UTC — Completed the execution report and confirmed final worktree status.

## Implementation Details

- [`webview/src/lib/highPcode.ts`](../../re-vscode/webview/src/lib/highPcode.ts) now ranks the SCC-condensed DFG so a loop-carried component no longer strands all its descendants at one fallback rank. Layer order uses repeated forward and reverse barycenter sweeps. The existing iterative graph model and native top-to-bottom default remain intact. An opt-in layout flag labels physical register result edges.
- [`webview/src/lib/hypothesisGraphViewerAdapters.ts`](../../re-vscode/webview/src/lib/hypothesisGraphViewerAdapters.ts) treats `space:offset` names that duplicate a value's storage as opaque, requests the compatible native graph for those register identities, and falls back to readable storage descriptions for register, stack, memory, constants, and unique temporaries.
- [`webview/src/components/DfgViewer.tsx`](../../re-vscode/webview/src/components/DfgViewer.tsx) enables adaptive layout and register-result labels only for hypothesis DFGs.
- [`webview/README.md`](../../re-vscode/webview/README.md) now records the layout and display behavior.
- Added regression coverage in [`highPcode.test.ts`](../../re-vscode/webview/tests/highPcode.test.ts), [`hypothesisGraphViewerAdapters.test.ts`](../../re-vscode/webview/tests/hypothesisGraphViewerAdapters.test.ts), and [`hypothesisGraphViewers.test.tsx`](../../re-vscode/webview/tests/hypothesisGraphViewers.test.tsx).

## Problems and Resolutions

- An initial search guessed `webview/src/lib/highPcodeGraph.ts`; that file does not exist. Corrected the lookup to `highPcode.ts`; no code change resulted.
- Two patch attempts used stale surrounding text and were rejected without changing files. Re-read the exact source context and applied smaller patches successfully.
- The first focused test run exposed a mismatch between pseudo-name normalization and temporary-label allocation; the adapter now recognizes opaque `unique:offset` names before assigning deterministic temporary labels.
- The first typecheck found that the fresh frontend worktree had not built `@recode/contracts`; building the workspace contract package resolved the missing module and cascading type errors.

## Validation

- `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/highPcode.test.ts tests/hypothesisGraphViewerAdapters.test.ts tests/hypothesisGraphViewers.test.tsx` — five invocations. The first returned after 30.2 seconds during dependency linking without a final status. The second took 16.1 seconds and failed 1 new assertion (43/44 passed); after fixing pseudo-temporary numbering, the third took 18.0 seconds and passed 44/44. Two final runs took 5.3 and 5.0 seconds and each passed 44/44.
- `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/ui.test.tsx -t "selects a High P-Code node|shows contracted SSA provenance|focuses a selected node and its incident edges by default|focuses the whole data flow while keeping category and selection focus active together"` — passed 4 native DFG UI cases; 24 unrelated cases were skipped (5.8 seconds).
- `pnpm --filter @recode/contracts build` — passed once (2.5 seconds).
- `pnpm --filter @recode/webview typecheck` — three runs: first failed after 10.4 seconds because `@recode/contracts` had not been built; after the contract build it passed in 7.6 seconds, and the final rerun passed in 5.5 seconds.
- `pnpm --filter @recode/webview build` — passed once in 6.0 seconds (Vite build phase 2.8 seconds). Vite emitted its chunk-size warning for the 863.4 kB minified JavaScript bundle; bundling was outside this task.
- `git diff --check` — passed twice in the frontend worktree (initial and final checks) and once in the backend worktree. Final source review confirmed only the intended seven frontend files and this task report are changed.
- Full Webview test suite, full repository build, lint, formatting, and a live VS Code session were not run. Focused tests, typecheck, and the affected Webview production build covered the changed surface; formatting and static-analysis tools were not requested.

## Performance and Process Reflection

- Total wall-clock duration: about 13 minutes 58 seconds (01:22:15–01:36:13 UTC).
- Estimated phase split: 4 minutes investigating existing adapters/layout and tests; 5 minutes editing and reviewing code, tests, and documentation; about 2 minutes running builds, typechecks, and focused tests; about 3 minutes reporting and final diff checks. Phase times are estimates from the tool timeline and include short gaps between commands.
- The worktree setup command completed in approximately 3.4 seconds.
- The first focused Vitest invocation spent about 20.2 seconds linking cached dependencies before the command runner returned at 30.2 seconds; its follow-up took 16.1 seconds. Later graph-suite runs took 18.0, 5.3, and 5.0 seconds.
- The focused native UI run took 5.8 seconds. Contract build took 2.5 seconds. Typecheck runs took 10.4 seconds (environment setup failure), 7.6 seconds (pass), and 5.5 seconds (pass). Webview build took 6.0 seconds (pass).
- Dependency linking in the new frontend worktree was the main setup cost. One test retry was needed for a fixture expectation, and the first typecheck required a contract build; no other retries or blocked work occurred.
- No parallel agents, worktree conflicts, rebases, blocked files, or duplicated edits were involved. A similar task would be faster if the fresh frontend worktree's contract package were built before the first typecheck and the targeted tests were run after all storage-label changes were complete.

## Final Outcome

- Completed in paired worktrees: `C:\RE\wt\hypothesis-dfg-layout\re` and `C:\RE\wt\hypothesis-dfg-layout\re-vscode`.
- Hypothesis DFG layout now condenses cyclic regions before ranking, so loop consumers continue below their cycle, and applies four forward/backward crossing-reduction rounds.
- Hypothesis operation-result edges display resolved register labels such as `RAX`. Opaque storage strings no longer appear as source variable names; native graph aliases are used when available, with readable storage-address fallbacks otherwise. Node details use the same readable storage descriptions.
- Focused graph tests (44/44), native DFG UI regressions (4/4 selected), Webview typecheck, Webview build, and `git diff --check` passed.
- Remaining limitation: exact architecture register aliases need the owning function ID and a successful `highPcode/get`; without that lookup the viewer shows `Register storage at <offset> (<size> bytes)` rather than guessing an alias. No full suite or live VS Code run was performed.
