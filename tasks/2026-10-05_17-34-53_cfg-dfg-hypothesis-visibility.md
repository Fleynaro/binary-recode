# Task Execution Report

## Task Statement

Investigate whether CFG and DFG hypotheses and their graph data are implemented, and explain why they do not appear in the Hypothesis Graph Viewer. Determine whether the cause is missing backend production, missing provenance relations, frontend filtering, or a separate graph-viewing boundary. This is an investigation and explanation task; do not change implementation unless needed to answer the question.

## Execution Timeline

- 2026-10-05 17:34:53 UTC: Created this report at task start.
- 2026-10-05 17:35–17:37 UTC: Traced the High CFG/DFG kinds, payload creation and publication, provenance-neighborhood query, graph-page query, and the two dedicated frontend graph viewers. Checked local runtime discovery to see whether the screenshot's exact root could be queried live.

## Implementation Details

- Confirmed the durable proposition kinds `HighControlFlowGraphHypothesis.v1` and `FunctionDataFlowGraphHypothesis.v1` in [`high_pcode_graph.cppm`](../core/domain/high_pcode_graph.cppm:30). The typed payloads include High CFG blocks/edges and DFG SSA values, operations, provenance, and data-flow sections. The DFG record requires both its exact body and matching High CFG; the CFG requires its exact body owner.
- The publisher creates these records only after a complete candidate decompilation with non-empty High CFG blocks, P-Code provenance, and Varnode provenance, and it requires the exact currently eligible FunctionBody candidate. The candidate-decompilation completion callback publishes them into the project before that request resolves: [`project_session.cppm`](../runtime/project/project_session.cppm:831), record construction in [`high_pcode_graph.cppm`](../core/domain/high_pcode_graph.cppm:2575), completion hook in [`project_session.cppm`](../runtime/project/project_session.cppm:2346).
- `hypothesis/graph/neighborhood` returns only direct hypothesis/derivation provenance vertices, typed edges, and paging totals; its three direct hypothesis relation categories are supports, dependents, and ownership. The `all` first page is bounded to eight items per relation. See [`API.md`](../runtime/rpc/API.md:195) and the service projection in [`functions.cppm`](../runtime/rpc/service/functions.cppm:1368).
- `hypothesis/graph/page` is the dedicated backend API for reading typed CFG/DFG sections from a graph hypothesis, including `controlFlowBlocks`, `controlFlowEdges`, `values`, `operations`, and `dataFlowEdges`; it is documented at [`API.md`](../runtime/rpc/API.md:196). The current frontend Hypothesis Graph Viewer calls `hypothesis/graph/neighborhood` and `hypothesis/get`, but no frontend source calls `hypothesis/graph/page`.
- The frontend has separate graph surfaces: the decoded-machine CFG is loaded through `cfg/get`, while the High P-Code viewer requests `highPcode/get` and labels its SSA data-flow graph in [`store.ts`](../re-vscode/webview/src/state/store.ts:581) and [`HighPcodeViewer.tsx`](../re-vscode/webview/src/components/HighPcodeViewer.tsx:768). These are not the same view as the provenance Hypothesis Graph.

## Problems and Resolutions

- No live or mock RPC instance was available (`runtime\rpc\rpc-agent.bat discover` returned no instances), so the exact screenshot root and its retained snapshot could not be queried. The implementation explains the possible causes, but cannot confirm which one applies to that specific root.
- Search commands were narrowed after broad matches included unrelated type, ABI, and test documentation; focused source inspection established the relevant records and RPC boundaries without changing code.

## Validation

- Read-only source trace: `rg` searches for both hypothesis kind names and frontend/backend route consumers; inspected the payload constructor, publication gate and callback, neighborhood serialization, graph-page documentation, and frontend store/viewer calls.
- `runtime\rpc\rpc-agent.bat discover` — no ReCode runtime RPC instances discovered, so live graph data could not be checked.
- No tests or builds were run; this task required an implementation/architecture explanation, and no code changed.

## Performance and Process Reflection

- Total wall-clock duration: about 2 minutes 57 seconds, from 17:34:53 to 17:37:50 UTC.
- Time allocation estimate: about 2 minutes 15 seconds source inspection and cross-referencing, about 15 seconds runtime discovery, and about 25 seconds documenting conclusions. No build or test wait occurred.
- Search was initially too broad and produced truncated output; subsequent searches were scoped to core graph payloads, project publication, hypothesis RPC handlers, and frontend graph viewers. A useful improvement for similar investigations would be to begin with exact versioned kind constants and RPC method consumers, then expand only around those call sites.
- No files outside this report were changed; no agents, worktree conflicts, retries, or duplicated investigation occurred.

## Final Outcome

- CFG and DFG hypotheses and their typed graph payloads are implemented, but are published only for an eligible exact FunctionBody candidate after a complete native decompilation.
- The Hypothesis Graph Viewer is a provenance/evidence graph. It can display CFG/DFG hypothesis records as outer owner-linked propositions if they were published and included in the loaded page; it does not render their inner blocks, edges, SSA values, or operations. The backend graph-section API exists, but the frontend does not call it.
- To inspect decoded CFG topology, use the CFG Viewer. To inspect transformed High CFG plus SSA/DFG, use the High P-Code viewer. If the outer CFG/DFG hypothesis cards are missing, likely causes are that candidate graph publication has not run/succeeded, or that the nodes are beyond the current bounded relation page; the exact cause for the pictured snapshot remains unverified because no backend instance is running.
- No implementation change remains from this investigation. A follow-up UI feature would need to connect `hypothesis/graph/page` to the Hypothesis Graph Viewer if nested CFG/DFG topology is intended to appear there.
