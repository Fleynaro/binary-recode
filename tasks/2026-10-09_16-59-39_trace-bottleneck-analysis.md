# Real Ready Startup and Analyzer Bottleneck Trace Report

## Task Statement

Start a fresh real ready-mode extension session, inspect the newly added Tempo traces and analyzer spans, identify all significant performance bottlenecks, and create a detailed Markdown report. Name each reported span exactly as it appears in Tempo and link to its source definition. Do not modify source files.

## Execution Timeline

- 2026-10-09 16:59:39 UTC — Began the investigation and created this report.
- About 17:00:03–17:00:38 UTC — Ran **pnpm run dev:extension:real:ready** in the VS Code checkout. The backend and Extension Development Host started; startup took about 34.9 seconds.
- 2026-10-09 17:00:38.619 UTC — Fresh backend trace **31e74a1e43abb2cb8e898519a39200b0** began; it completed in 27.935 seconds with 6,765 backend spans.
- 17:01:31–17:01:42 UTC — Inspected three user-facing decompile traces for **function/get** and **source/map**, including graph-publication and SQLite stages.
- 17:01:25–17:02:47 UTC — Examined source-tree status polling and the completed **source/tree** trace.
- About 17:05 UTC — Read-only RPC checks returned project state **ready** and source generation **complete** (351/351 functions, no errors).
- About 17:15 UTC — Completed trace analysis and report drafting.
- 17:19 UTC — Verified all 52 source links resolve, checked the final worktree status, and completed the report. No source implementation files were changed.

## Implementation Details

This was a read-only investigation. I inspected the real ready-mode backend trace, Extension Host RPC traces, source-tree traces, and source definitions. Startup telemetry confirmed TRACE logging was loaded from **dotenv**; Loki and Tempo datasources were healthy. The backend trace resource identified configuration **RelWithDebInfo**.

The primary trace is **31e74a1e43abb2cb8e898519a39200b0** (operation **op_9362a311-e60d-4e3b-b5c2-4d2ddfd90e97**). It spans 27.935 seconds. The 347 **analysis.legacy_analyzer** spans are non-overlapping siblings totaling 26.538 seconds, about 95% of trace wall time. Child spans such as **analyzer.scalar_operand_references** and **decompiler.native** are nested inside analyzer calls, so their durations must not be added to the parent totals.

### Bottleneck Findings

#### 1. The compatibility analyzer loop dominates analysis

The main cost is repeated analyzer dispatch, not project opening or frontend rendering. The umbrella **analysis.legacy_analyzer** span is defined in [analyzer_manager.cppm:525](../services/analyzers/shared/src/analyzer_manager.cppm:525). It ran 347 times while analyzing the same 350-function project.

| Tempo span | Count; cumulative; maximum | Trace evidence and impact | Span definition |
|---|---:|---|---|
| **analyzer.aggressive_instruction_finder** | 19; 6.696 s; 524.6 ms | Rescanned 454,801 executable bytes, evaluated 31,257 shape candidates, and attempted 61 pseudo-flow proofs. Eighteen calls found a candidate; one full scan found none. This repeated byte scan is the largest single optimization opportunity. | [aggressive_instruction_finder.cppm:278](../services/analyzers/aggressive_instruction_finder/src/aggressive_instruction_finder.cppm:278) |
| **analyzer.scalar_operand_references** | 20; 5.716 s; 304.1 ms | Scanned 222,787 instructions and inspected 361,973 operands. Nineteen calls returned **no_match**; 37 references were added across all calls. Expensive whole-list scans with a low output rate dominate this analyzer. | [scalar_operand_references.cppm:33](../services/analyzers/scalar_operand_references/src/scalar_operand_references.cppm:33) |
| **analyzer.non_returning.discovered** | 44; 4.436 s; 125.1 ms | Visited 577,432 fallthrough addresses. Thirty-eight calls returned **no_evidence**; six inferred a non-returning function. This is the most frequently repeated no-op scan. | [non_returning_functions.cppm:426](../services/analyzers/non_returning_functions/src/non_returning_functions.cppm:426) |
| **analyzer.create_address_tables** | 20; 2.392 s; 2,365.3 ms | One call scanned 110,421 cells across 11,127 ranges, considered 8,118 possible table cells, validated 846 targets, and accepted six tables (117 entries). The other 19 calls returned **no_match**. The first scan is useful but expensive; repeats are mostly no-op. | [create_address_tables.cppm:534](../services/analyzers/create_address_tables/src/create_address_tables.cppm:534) |
| **analyzer.decompiler_parameter_id.decompile** | 4; 2.141 s; 1,875.2 ms | The slow call attempted 341 candidates (8,451 body instructions total), committed 338 signatures, failed three, and recovered storage for 67 parameters. Productive work, but it decompiles nearly every function. Enclosing span: **analyzer.decompiler_parameter_id**. | [decompiler_parameter_id.cppm:160](../services/analyzers/decompiler_parameter_id/src/decompiler_parameter_id.cppm:160), [decompiler_parameter_id.cppm:232](../services/analyzers/decompiler_parameter_id/src/decompiler_parameter_id.cppm:232) |
| **analyzer.decompiler_switch_analysis.decompile** | 2; 1.855 s; 1,854.6 ms | One call attempted 350 decompilations: 346 found no switch, three failed, and one recovered a function with eight target references. Candidate gathering saw 699 addresses, including 349 duplicates before de-duplication. Enclosing span: **analyzer.decompiler_switch_analysis**. | [decompiler_switch_analysis.cppm:173](../services/analyzers/decompiler_switch_analysis/src/decompiler_switch_analysis.cppm:173), [decompiler_switch_analysis.cppm:222](../services/analyzers/decompiler_switch_analysis/src/decompiler_switch_analysis.cppm:222) |
| **analyzer.disassemble_entry_points** | 1; 1.246 s; 1,246.3 ms | Tried flow disassembly for 281 executable seeds, decoded 124, added 11,077 instructions, and added 4,346 references. Large, but a productive one-time stage. | [disassemble_entry_points.cppm:33](../services/analyzers/disassemble_entry_points/src/disassemble_entry_points.cppm:33) |

The shared decompiler pipeline ran **decompiler.native** 750 times for 3.594 seconds total (46.1 ms maximum) and **decompiler.decode_bodies** 750 times for 2.833 seconds (41.3 ms maximum). These are nested in analyzer work and overlap the totals above. The high call count, rather than an isolated slow native call, is material. [decompiler_impl.cppm:2902](../services/decompiler/src/decompiler_impl.cppm:2902), [decompiler_impl.cppm:3034](../services/decompiler/src/decompiler_impl.cppm:3034).

#### 2. Secondary analyzer costs

| Tempo span | Observed cost and result | Span definition |
|---|---|---|
| **analyzer.function_id** | 8 calls, 507.9 ms; two changed state and six did not. Child **analyzer.function_id.database_load** ran eight times for 299.4 ms: one cold load took 298.1 ms, then seven were cache hits. | [function_id.cppm:134](../services/analyzers/function_id/src/function_id.cppm:134), [function_id.cppm:280](../services/analyzers/function_id/src/function_id.cppm:280) |
| **analyzer.constant_propagation** | 20 calls, 515.8 ms; 18 reported no state changes. | [constant_propagation.cppm:335](../services/analyzers/constant_propagation/src/constant_propagation.cppm:335) |
| **analyzer.x86_constant_reference** | 20 calls, 169.5 ms; 18 reported no state changes. | [x86_constant_reference.cppm:72](../services/analyzers/x86_constant_reference/src/x86_constant_reference.cppm:72) |
| **analyzer.reference** | 20 calls, 154.1 ms, 75.7 ms maximum; 17 reported no state changes. | [reference.cppm:209](../services/analyzers/reference/src/reference.cppm:209) |
| **analyzer.subroutine_references** | 32 calls, 95.1 ms in its child span and 109.6 ms in enclosing analyzer spans; one call took 93.0 ms and 31 reported no state changes. | [subroutine_references.cppm:34](../services/analyzers/subroutine_references/src/subroutine_references.cppm:34) |
| **analyzer.function_start.memory_search** | One call took 97.0 ms. Near a material one-off stage, but not a repeated-run driver. | [function_start_search.cppm:768](../services/analyzers/function_start_search/src/function_start_search.cppm:768) |

**Embedded Media** took 4.4 ms in this run and is not currently a bottleneck.

#### 3. Event persistence adds a smaller repeated cost

**project.event_commit** ran 51 times for 763.0 ms total. Forty-nine commits contained one event, one contained 139 events, and the largest contained 917 events and took 108.6 ms. Nested **projection.commit** spans total 762.3 ms; **projection.commit.sqlite_persist** totals 730.6 ms; **storage.sqlite_projection.persist_batch** totals 414.9 ms. These are different views of the same persistence path, not additive costs. The largest batch's SQLite persistence took 99.3 ms. This is under one second, materially below analyzer time, but worth tracking as output grows.

Definitions: [project_session.cppm:6686](../runtime/project/project_session.cppm:6686), [projection_coordinator.cppm:81](../runtime/projections/projection_coordinator.cppm:81), [projection_coordinator.cppm:135](../runtime/projections/projection_coordinator.cppm:135), [sqlite_projection_store.cppm:192](../runtime/storage/sqlite_projection_store.cppm:192).

The automatic **project.analysis.post_commit_delta** worker took 897.2 ms total; its two nested **project.analysis** calls total 896.0 ms. This separate native-analysis path did not account for the 26.5-second legacy loop. Definitions: [project_session.cppm:6392](../runtime/project/project_session.cppm:6392), [project_session.cppm:5689](../runtime/project/project_session.cppm:5689), [worker_pool.cppm:79](../runtime/workers/worker_pool.cppm:79).

#### 4. Function graph publication dominates some interactive decompile RPCs

Three user-facing traces show a second performance issue:

- **source/map**, trace **b053000474939e384d0db90dab53c585**, took 436.5 ms for **strncmp**. Native decompilation took 60.5 ms; **decompiler.completion** and **project.hypothesis.graph_publish** each took about 315.9 ms. The graph had 163 nodes and 188 edges and published 87 hypothesis events. Its nested publication path included a 243.6 ms **project.event_commit**, 230.3 ms SQLite persistence, 197.1 ms flush, and 187.5 ms projection apply. **hypothesis.registry.add** ran 29 times, totalling 139.8 ms. These are nested stages; do not add their durations.
- Two **function/get** traces for the same 16-byte **filler_engine_a** function took 189.9 ms and 317.0 ms. Native decompilation took only 2.7–3.0 ms. **project.hypothesis.graph_publish** took 168.5 ms and 299.5 ms, with **recode.hypothesis.graph_publish.lock_wait_ms** reporting 162 ms and 293 ms. Both publications returned **reused**, so waiting for the graph-publication lock dominates these small reads.

These traces point to graph publication and serialized commit, not native decompilation. Definitions: [decompiler_service.cppm:572](../services/decompiler/decompiler_service.cppm:572), [project_session.cppm:4048](../runtime/project/project_session.cppm:4048), [project_session.cppm:520](../runtime/project/project_session.cppm:520), [hypothesis_store.cppm:124](../runtime/hypotheses/hypothesis_store.cppm:124), [projection_coordinator.cppm:81](../runtime/projections/projection_coordinator.cppm:81).

#### 5. Some source-tree status calls wait outside backend handling

Most **source/tree/status** polls complete quickly. Two outliers show client latency the backend spans do not explain:

- Trace **a023096644521f0988ba9d4647bac81a**: **recode.operation** and **jsonrpc.client** took about 2.045 seconds. Backend **rpc.server** took 0.079 ms, **rpc.backend.lock_wait** 0.015 ms, and **rpc.backend.handler** 0.012 ms.
- Trace **73174f2f43ad7aff8dd63d7a9da369a**: client duration was 1.306 seconds; backend server handling took 37.1 ms, including 37.0 ms of dispatch lock wait.

About two seconds in the first trace and 1.27 seconds in the second are outside measured backend work. This points to delay in request transport/dispatch or the Extension Host RPC path, but current spans do not isolate the exact queue or component. It is a separate UI/RPC latency issue, not analyzer time. The poll is issued by [generatedSource.ts:859](../../re-vscode/extension/src/generatedSource.ts:859); the client span wraps the awaited send in [telemetry.ts:212](../../re-vscode/extension/src/telemetry.ts:212). Backend span definitions are [server.cppm:184](../runtime/rpc/server.cppm:184), [backend_service.cppm:590](../runtime/rpc/backend_service.cppm:590), [backend_service.cppm:607](../runtime/rpc/backend_service.cppm:607); the status method is [backend_service.cppm:4741](../runtime/rpc/backend_service.cppm:4741).

#### 6. Startup loading and source-tree publication are not the primary delay

In the main trace, **project.load** took 325.7 ms. Its slowest stages were **project.load.initial_commit** at 321.0 ms, **project.load.decoder_open** at 298.0 ms, **project.load.entry_resolve** and **project.load.seed_decode** at about 199 ms each, and **project.load.listing_commit** at 108.8 ms. **project.manager.open**/**project.open** took about 126 ms, including event-log open at 121.9 ms and SQLite open at 118.9 ms. These spans are nested; startup stages remain under half a second and cannot explain the 27.9-second analysis.

Definitions: [project_session.cppm:5650](../runtime/project/project_session.cppm:5650), [primary_binary_loader.cppm:113](../runtime/project/loading/primary_binary_loader.cppm:113), [primary_binary_loader.cppm:125](../runtime/project/loading/primary_binary_loader.cppm:125), [primary_binary_loader.cppm:140](../runtime/project/loading/primary_binary_loader.cppm:140), [primary_binary_loader.cppm:266](../runtime/project/loading/primary_binary_loader.cppm:266), [primary_binary_loader.cppm:382](../runtime/project/loading/primary_binary_loader.cppm:382), [project_session.cppm:212](../runtime/project/project_session.cppm:212), [project_manager.cppm:27](../runtime/project/project_manager.cppm:27), [sqlite_projection_store.cppm:31](../runtime/storage/sqlite_projection_store.cppm:31).

The **source/tree** trace **4f082943ad6a7a58904a24643441099b** took 175.6 ms. Its **source.tree.publish** span took 167.8 ms, but reported 351/351 function files reused, zero generation candidates, zero pending functions, and no errors. Final **source/tree/status** also returned **complete**, 351/351. This was a cached inventory check, not the missing-function generation bottleneck. Definitions: [backend_service.cppm:4500](../runtime/rpc/backend_service.cppm:4500), [tree.cppm:95](../runtime/rpc/service/source/tree.cppm:95).

The initial **workspace/load** frontend operation took 33.1 ms, with a 31.7 ms client span and a 0.167 ms backend server span. It is not the prolonged analysis source.

#### 7. Trace errors and profile-span coverage

The main trace contains 15 **decompiler.flow_recovery** error spans: five failures each for **memset**, **FUN_140006920**, and **FUN_140006A70**. Each lasted under 7 ms, about 66 ms combined. These are not a major time cost, but show repeated failed recovery attempts. Definition: [decompiler_impl.cppm:3368](../services/decompiler/src/decompiler_impl.cppm:3368).

The trace also has an observability gap: two short **analysis.legacy_profile** spans are marked **skipped_for_native_delta**, but no profile span encloses the 26.5 seconds of legacy analyzer work. The analyzer manager declares a profile span around its explicit-seed scheduler run; the coordinator's delta path marks legacy profiling skipped. Why the manager-level span is absent from this exported trace is unknown. Per-analyzer spans still expose the work, but a full profile would make run timing clearer. Definitions: [analyzer_manager.cppm:340](../services/analyzers/shared/src/analyzer_manager.cppm:340), [analysis_coordinator.cppm:575](../runtime/project/analysis/analysis_coordinator.cppm:575), [analysis_coordinator.cppm:656](../runtime/project/analysis/analysis_coordinator.cppm:656).

## Problems and Resolutions

- Initial Tempo/Loki lookups ran before the fresh analysis trace was exported and returned no current spans. Re-querying after analysis completed returned all 6,765 spans.
- An initial TraceQL search treated **span.name** as an attribute and returned no results. The local TraceQL reference identified the intrinsic as **name**; corrected searches found the source-tree and decompile traces.
- Two seconds of Extension Host/client RPC latency are not explained by backend spans. The current trace does not identify whether delay is in a local request queue, stdio transport, or Extension Host scheduling; no cause is asserted.
- The source-tree trace found all files already materialized, so it does not show the duration or trace of the earlier generation pass. Runtime status confirms completion, but the exact generation timeline was not captured.

## Validation

- **pnpm run dev:extension:real:ready** — launched once; real frontend/backend session remained available.
- **runtime\\rpc\\rpc-agent.bat discover** — selected the live backend.
- **runtime\\rpc\\rpc-agent.bat call <instance> project/status \"{}\"** — succeeded; project was **open**, analysis **ready**.
- **runtime\\rpc\\rpc-agent.bat call <instance> source/tree/status \"{}\"** — succeeded; generation **complete**, 351/351 functions, zero errors.
- Tempo primary trace was complete (6,765 spans, 15 error spans); three on-demand decompile traces and one source-tree trace were inspected. Loki and Tempo health were OK; startup logging source was **dotenv**.
- Final repository status and report-link checks were performed; no source file changed.
- No build, test suite, formatter, or static-analysis command was run. The task was explicitly report-only.

## Performance and Process Reflection

- Total wall-clock time: about 19 minutes 52 seconds, from 16:59:39 to 17:19:31 UTC.
- Frontend ready-mode startup and wait took about 34.9 seconds. Trace ingestion required waiting until background analysis completed; the first empty lookup was not a code failure.
- Trace investigation and source mapping took about 14 minutes 40 seconds. Report drafting, link validation, and the final worktree check took about 4 minutes 10 seconds. These are milestone-based estimates; individual Grafana query durations were not recorded.
- The 5.9 MB main trace was filtered inside the tool runtime rather than printed. Several targeted re-reads isolated analyzer metrics, RPC spans, and source-tree traces; caching the parsed trace once would make similar work faster.
- One TraceQL syntax retry used the wrong name intrinsic. It took under a minute to resolve through local docs.
- Build time: zero. Test commands: zero. Source-edit time: zero. Writing this report was the only repository write. No agents, extra worktrees, conflicts, or duplicated implementation work occurred.
- A faster repeat would summarize one parsed trace into span-name/analyzer totals, top attributes, and error counts, then resolve source links in one batched **rg** call. The key findings required full analyzer metrics and distinct source-map traces, not only the longest-span list.

## Final Outcome

The principal analysis bottleneck is repeated analyzer execution: 26.538 seconds of 27.935 seconds are inside 347 **analysis.legacy_analyzer** spans. The largest costs are repeated full-code scans in Aggressive Instruction Finder, Scalar Operand References, and Non-Returning Functions; broad decompile candidate passes in Parameter ID and Switch Analysis; the address-table scan; and initial entry-point disassembly. The report also records graph-publication lock and persistence costs in interactive decompile requests, sporadic client-side status-RPC latency, lower-cost startup/storage stages, repeated decompiler errors, and missing run-level legacy profile coverage.

No source files were changed. Follow-up investigation targets are the missing profile span, client-side RPC wait, and earlier source-generation timeline. No optimization was implemented or benchmarked.
