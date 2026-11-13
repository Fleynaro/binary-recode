# Fix Mermaid Parsing in Global DFG Traversal Reports

## Task Statement

Fix Mermaid syntax errors in the DFG traversal diagrams across the Global DFG integration reports, including `GuardedVehicleAndPedCallersRemainSeparate.md`, `IrreducibleThreeEntryStateMachine.md`, `NestedTagContextsSelectDistinctFieldGroups.md`, and any other affected reports. The screenshots identify failing backward and forward graphs whose edge labels contain guarded call-input expressions, `unknown(slice_loop_guard)`, and nested parentheses. Correct the report generator so labels retain their visible meaning and the Mermaid graphs parse, refresh every affected golden report, and add regression coverage that prevents this label syntax from returning. Validate the diagrams across all generated reports, not only the three examples.

### Screenshot Evidence

- The user attached a screenshot of `GuardedVehicleAndPedCallersRemainSeparate.md`. Its backward Mermaid graph fails near an edge label containing a guarded call-input expression with `&amp;&amp;`; the parser reports `got 'PS'`.
- The user attached a screenshot of `IrreducibleThreeEntryStateMachine.md`. Its backward and forward diagrams fail near edge labels containing `unknown(slice_loop_guard)`; the parser again reports `got 'PS'`.
- The user attached a screenshot of `NestedTagContextsSelectDistinctFieldGroups.md`. Its backward graph fails near a label containing nested parentheses and the parser reports `got 'DOUBLECIRCLESTART'`.
- The screenshots show that the affected content is in the Mermaid traversal diagrams, while the surrounding Markdown report sections render normally.

## Execution Timeline

- 2026-10-12 22:51:44 UTC - Started the task and created this report in the active worktree.
- 2026-10-12 22:54-22:59 UTC - Inspected the traversal renderer and reproduced the reported syntax failures with Mermaid 10.9.3; found that raw parentheses in link labels are tokenized as flowchart shape syntax.
- 2026-10-12 23:00 UTC - Changed shared Mermaid label escaping to encode parentheses as numeric HTML entities and added a report-level regression assertion for edge-label syntax.
- 2026-10-12 23:01 UTC - The first focused build compiled successfully; 89 of 93 tests passed, while four report tests detected stale golden text after the escaping change.
- 2026-10-12 23:02 UTC - Mermaid parsing identified six broken diagrams across four reports, including `OverlappingSubregisterWritesThroughLoopJoins.md`; refreshed those four goldens after confirming their diffs only encoded parentheses.
- 2026-10-12 23:03-23:05 UTC - The focused suite passed, all 54 Mermaid diagrams in both generated and checked-in reports parsed, and the final diff and execution-report checks completed.

## Implementation Details

- Updated [`services/global_dfg/tests/global_dfg_report_generator.cppm`](../services/global_dfg/tests/global_dfg_report_generator.cppm) so `(` and `)` in Mermaid labels are emitted as `&#40;` and `&#41;`. Mermaid renders the literal punctuation while its flowchart lexer treats the encoded text as label content.
- Added a generated-report regression check that scans Mermaid fences and rejects flowchart edge labels with raw parentheses or missing closing label delimiters. All integration cases exercise this check.
- Refreshed only the four broken reports: [`GuardedVehicleAndPedCallersRemainSeparate.md`](../services/global_dfg/tests/reports/GuardedVehicleAndPedCallersRemainSeparate.md), [`IrreducibleThreeEntryStateMachine.md`](../services/global_dfg/tests/reports/IrreducibleThreeEntryStateMachine.md), [`NestedTagContextsSelectDistinctFieldGroups.md`](../services/global_dfg/tests/reports/NestedTagContextsSelectDistinctFieldGroups.md), and [`OverlappingSubregisterWritesThroughLoopJoins.md`](../services/global_dfg/tests/reports/OverlappingSubregisterWritesThroughLoopJoins.md). Their only content changes encode parentheses in Mermaid text.
- The checked-in `MillionNodeIndexedQueries.performance.md` remains intact: its generated copy differed in per-run timing and memory measurements, and its checked-in Mermaid diagrams already parsed successfully.

## Problems and Resolutions

- The focused `@mermaid-js/parser` package does not include the flowchart grammar, so `parse("flowchart", ...)` could not validate the diagrams. Switched to the complete Mermaid 10.9.3 bundle, whose parser reproduces the exact error wording shown in the screenshots.
- The first parser-package probe took under one second and failed with `Unknown diagram type: flowchart`; a separate initial Mermaid import lacked a DOM and failed with `ReferenceError: document is not defined` after about 16 seconds. A short PowerShell quoting error and a temporary-script path typo (<1 second each) were corrected before parser results were used.
- A full temporary `npm install mermaid jsdom` exceeded the synchronous command window and was stopped after roughly 90 seconds. Downloading the Mermaid package tarball directly with `npm pack` completed in 2.7 seconds; its bundled parser was then exercised with the already available `jsdom` package. No repository dependency was added.
- `services/global_dfg/build.bat --test` exited in 0.06 seconds because that wrapper resolves its configured root outside this nested worktree. Running the repository-root `build.bat global_dfg --test` successfully built and tested the feature.
- The first build-and-test run reported four expected golden mismatches because generated labels now encode parentheses. The diffs showed no graph or query changes; after updating those four baselines, the same focused workflow passed.
- Two Mermaid SVG-render probes failed in `jsdom` (about 0.9 and 0.7 seconds): the first could not assign Node's read-only `navigator`, and the corrected setup reached missing `SVGElement.getBBox`. Parser validation uses Mermaid's real flowchart grammar and passed; visual layout rendering was not required to reproduce or verify the reported parser failure.

## Validation

- Mermaid 10.9.3 reproduction: the unescaped examples containing nested `(` or `unknown(...)` fail with the reported `PS`/`DOUBLECIRCLESTART` parser tokens; basic labels and labels with encoded parentheses parse successfully.
- `node parse_checked_in.mjs` - passed; parsed all 54 Mermaid diagrams in 10 checked-in reports (about 1.0 second).
- `node parse_reports.mjs` - passed; parsed all 54 Mermaid diagrams in 10 generated reports (about 1.1 seconds).
- `build.bat global_dfg --test` - first run took 28.7 seconds and built successfully; 89/93 cases passed, with only four expected golden mismatches. Second run took 6.4 seconds and passed the registered `global_dfg_tests` CTest target.
- `git diff --check` - passed. Git printed line-ending normalization warnings for edited files; no whitespace errors were reported.
- SVG rendering was not validated: `jsdom` lacks the layout method `SVGElement.getBBox`, although all source diagrams parsed successfully.

## Performance and Process Reflection

- Total elapsed time was about 14 minutes from the task's 2026-10-12 22:51:44 UTC start to final review. Investigation and parser setup took roughly 8 minutes; code and report edits took about 2 minutes; builds/tests took 35.2 seconds total; final parse checks took about 2.1 seconds. Phase estimates are approximate because review and shell work overlapped.
- The feature build/test command ran twice: first 28.7 seconds with four stale snapshots, then 6.4 seconds passing. Checked-in and generated parser scripts each ran twice (the initial checked-in run found six failures; both final runs parsed 54/54). `git diff --check` ran once and passed.
- Parser-tool setup included one unsupported diagram-type probe, one package install stopped after about 90 seconds, and two render probes blocked by `jsdom` layout gaps. Fetching the Mermaid 10.9.3 bundle directly took 2.7 seconds. There were no parallel agents, worktree conflicts, or duplicated implementation. Starting with the full Mermaid bundle and report-wide parser would have shortened investigation.

## Final Outcome

- Fixed all reported traversal-diagram parser failures and the additional failures in `OverlappingSubregisterWritesThroughLoopJoins.md`; the generator and integration checks now guard against regression.
- All 54 Mermaid diagrams in all 10 checked-in and generated Global DFG reports parse with Mermaid 10.9.3, and all 93 registered feature tests pass after the golden refresh.
- Remaining limitation: `jsdom` could not render SVG layout because it lacks `SVGElement.getBBox`; real-browser visual layout was not exercised. No production service behavior or runtime dependency changed.
