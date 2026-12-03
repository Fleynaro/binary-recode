# Grafana Findings: Undefined Function Analysis Read Bottlenecks

## Task Statement

Produce a detailed English Markdown handoff for another optimization agent. Report the concrete places where repeated Undefined Function Coverage analysis stalls, using Grafana Tempo/Loki evidence and the performance guide. Explain the current analyzer/provider/SQLite read architecture, identify source locations and bottlenecks, and document how the test profile and analysis were launched. The report must distinguish measured facts from hypotheses and must state that latest code changes have not yet been performance-validated in a fresh-folder run.

## Execution Timeline

- 2026-12-03 12:25:21 UTC: Started the handoff report task and inspected the current worktree, performance guide, analyzer, and SQLite Listing provider call sites.
- 2026-12-03 12:26–12:33 UTC: Requeried Loki counters for the stopped 10-minute run and operation records for the successful selected run; fetched and summarized three Tempo traces (slow selected, successful selected, full default). Traced the current analyzer → pinned project query → projection → SQLite Listing provider path, checked launcher argument handling and Ghidra `CodeManager.getInstructionAt`, then completed this handoff with measured/unmeasured distinctions and next-agent hypotheses.

## Executive Handoff

**Highest-confidence bottleneck:** candidate-graph instruction lookup repeatedly enters the SQLite Listing provider for sparse exact-address and short fallthrough-predecessor queries. A provider request loads and decodes the complete 16 KiB Listing scope group, then filters it to the few requested addresses. In the user's 10-minute run, Loki measured 29,290 cache misses and 176,784,922,335 encoded bytes loaded by 10:45 elapsed; the analyzer had processed only 8 of 288 candidates and 653 graph instructions. This is roughly 586 seconds of group-load time if the early-trace ~20 ms/group samples are representative, close to the observed 614.6-second graph phase. The accumulated byte counter represents repeated logical encoded payload reads; it is not a measurement of physical disk I/O or simultaneous RAM.

The next agent should remove repeated whole-scope reconstruction at the data-provider boundary. The analyzer needs a bounded multi-address instruction lookup that uses the persisted indexed Listing rows directly (or a demonstrably equivalent bounded decoded working set), preserving the pinned revision and overlays. Do not start by increasing the cache: the observed hit rate was only 7.97% with about 1.75 GB already resident according to cache accounting.

The current worktree contains a staged-read experiment that reuses compact facts from the required sequential pass. It builds and its focused tests pass, but **there is no fresh-folder performance run after the latest graph-read changes**. The report therefore describes an actionable implementation hypothesis, not a proven speedup.

## Implementation Details

This task creates a diagnostic handoff only; it changes no analyzer or provider implementation. The report is based on the required [performance guide](../docs/RECODE_PERFORMANCE_OPTIMIZATION_GUIDE.md), current [Undefined Function Coverage](../services/analyzers/undefined_function/src/undefined_function_coverage.cppm), [AnalyzerContext Listing merge](../services/analyzers/shared/src/analyzer_context.cppm), [SoftwareModelProjection](../runtime/projections/software_model_projection.cppm), and [SQLite Listing query](../runtime/storage/sqlite_listing_query.cppm). It compares the point-read strategy in Ghidra `CodeManager.java` under `GHIDRA_SOURCE_DIR` and records current Grafana evidence separately from earlier successful experiments and unvalidated hypotheses.

## Grafana Findings

### User's 10-minute Undefined Function Coverage run

- Operation: `op_e477ebac65c9de60b5640676022e12cc`
- Trace: `272a6d7c246b79ced55642354237090f`
- Project: migration project `742318908217500`; selected profile contains only Undefined Function Coverage.
- Time: 2026-12-03 01:13:44–01:24:29 UTC in Loki; user closed the run. It did not complete.
- Input/work: 534,727 Listing instructions; sequential scan took 22.458 s over 1,045 batches; 288 candidates found.
- At 614.556 s of analyzer elapsed, only 8/288 candidates and 653 graph instructions had been processed. The final cache checkpoint was at approximately 645 s elapsed.
- Final cache counters: 31,826 Listing-scope lookups; 29,290 misses; 2,536 hits; 7.97% hit ratio; 176,784,922,335 encoded bytes cumulatively loaded; 44 groups retained; 1,749,676,594 shared-process resident bytes reported by the cache ledger. This cache estimate is not a process peak-RSS measurement.
- The graph checkpoint at 614.556 s reports 32 µs accumulated owner-query time and zero reference-query time for that graph phase. The SQL owner/reference paths therefore do not explain this tail.
- Tempo returned 5,315 spans, but their timestamps cover only 31.690 s (01:13:44.619–01:14:16.309 UTC). In that captured portion there are 896 `storage.sqlite_listing_query.group_load` spans. Individual samples show about 3,349–4,365 candidate records, around 4.9–6.8 MB encoded per group, and roughly 19.9–25.7 MB estimated resident per group; several loads take about 20–26 ms. Tempo's partial window cannot describe the remaining ten minutes; Loki progress/cache records are the evidence for the long tail.

### Earlier successful selected-profile run

- Operation: `op_303c207818c0b134c94445bfcabf3cb7`
- Trace: `7987a205fe56122a4d50fca4c4828050`
- Task/run: 261/537; project `756457019163500`; analyzer ID `undefined-function-coverage`.
- Durable task duration: 74.476 s, one complete attempt, 288 promoted functions. The trace's `analysis.legacy_profile` lasted 34.888 s; its sequential Listing scan was 29.229 s for the same 534,727 instructions/1,045 batches, and candidate graph construction was 5.636 s (266 graph builds, 22 graph reuses, 288 candidates).
- Tempo status is COMPLETE, but the spans cover only 35.637 s (05:06:56.440–05:07:32.077 UTC). Loki's `Project analysis completed` appears at 05:08:10.716 UTC. About 38.8 s of task wall time is outside the returned trace and must not be attributed to graph construction.
- This run has 190 `group_load` spans and 12 `multi_range` spans across its trace. The contrast with 896 group loads in the first 31.7 s of the slow run, despite matching instruction/candidate totals, means the two runs are not yet a controlled A/B comparison. Starting project revision, cache state, competing processes and exact executable state must be recorded before drawing a causal conclusion.
- This earlier run is evidence that the selected profile can finish quickly in one project state, not proof that the latest staged graph-read implementation meets the 120 s target. Its Tempo attributes include 4,574 staged uncovered rows (73,184 payload bytes), but the span predates the latest staged-hit/fallback counters, so it does not prove that graph point reads were served from staging.

### Full default analyzer run

- Operation: `op_4b135929eebbf156c78cda910f99be36`
- Trace: `4d919087c91b511d9230889dd7355c9d`
- Task/run: 285/626; fresh folder; all 21 `defaultEnabled` analyzers.
- End-to-end task duration: 277.069 s, one attempt. This exceeds the 180 s target by 97.069 s.
- Loki stage boundaries: analyzer callbacks settled at 06:05:14.834 (~160.5 s after start); legacy compatibility adapter returned at 06:06:34.184 (~239.9 s); output publication/final commit completed at 06:07:10.666 (~276.4 s).
- The adapter reconciled 534,727 instruction rows (99,337 changed, 9 added) and published 39 `instruction-chunk` objects totaling 261,999,167 canonical bytes, with zero object reuse.
- The coordinator published 13,257 analyzer mutations plus completion in 104 commits: 3,402 bookmarks, 4,692 data objects, 5,118 functions, 39 Listing chunks, and 6 symbols. The final 73-event projection commit alone took 11.113 s and executed 587 SQL statements.
- Process peak working set was 1,419,141,120 bytes (~1.32 GiB); project size was 1,930,123,979 bytes (~1.80 GiB). The multi-process run's peak is from process sampling, not the sum of independent per-process maxima.
- Tempo has 8,485 spans but spans only 1.676 s (06:02:34.286–06:02:35.962 UTC). It omits almost the entire analyzer and adapter work despite the trace being marked complete. Loki and durable task timings are required for this run.

## Current Read Architecture and Source Map

### Analyzer to provider path

1. `Undefined Function Coverage` is invoked as a legacy analyzer in the analysis profile. Its project scan calls `AnalysisContext::visit_project_instruction_batches_with_local_overlay` in [analyzer_context.cppm](../services/analyzers/shared/src/analyzer_context.cppm#L4318). That function merges the pinned persisted Listing with current-run decoded instructions, ordered by address, and calls the visitor with at most 512 rows. The persisted baseline remains revision-pinned; local decoder instructions supersede matching starts.
2. The context delegates its persisted Listing walk through the project query/projection. `SoftwareModelProjection::for_each_listing_instruction_batch` in [software_model_projection.cppm](../runtime/projections/software_model_projection.cppm#L2121) opens a pinned `SqliteListingQuery` and streams batches from `SqliteListingQuery::for_each_instruction` in [sqlite_listing_query.cppm](../runtime/storage/sqlite_listing_query.cppm#L969). This is the 1,045-batch sequential read measured by Tempo.
3. During that walk the analyzer checks executable ranges, asks for owner flags in bounded batches (up to 512 addresses), and asks for inferred-reference flags for uncovered starts. It keeps candidate addresses and, in the current worktree, compact uncovered facts in 65,536-row blocks.
4. Candidate graph construction in [undefined_function_coverage.cppm](../services/analyzers/undefined_function/src/undefined_function_coverage.cppm#L1453) walks incoming/outgoing control-flow references and needs exact instructions at active addresses plus fallthrough predecessors within a 15-byte x86 look-behind. The relevant readers are `graph_instructions_at` (line 1218) and `graph_fallthrough_predecessors` (line 1286).
5. In the current worktree, exact graph reads first check current-run instructions and then binary-search the staged uncovered rows. When the staging is complete, this avoids the Listing provider for those facts; if staging overflows its 10-million-row cap, missing addresses fall back to the provider. This path is in the working tree but has not been measured in a new migration folder. Its 65,536-row blocks reserve about 1 MiB each: up to about 153 MiB at 10 million rows and about 9 MiB for 534,727 staged rows if all are executable and unowned. The stage lives only for the analyzer invocation; it is not a persistent cache.

### SQLite Listing implementation

- `SoftwareModelProjection::instructions_in` dispatches bounded sparse queries to `SqliteListingQuery::instructions_in_ranges` when there are at most 512 ranges and at most 16 KiB aggregate address coverage ([software_model_projection.cppm](../runtime/projections/software_model_projection.cppm#L3725), [sqlite_listing_query.cppm](../runtime/storage/sqlite_listing_query.cppm#L1167)). Larger reads use paged range access.
- `instructions_in_ranges` groups sparse address intervals by `(address_space, scope_start)`, locks the query's cache mutex, locates each scope manifest, and calls `load_group` for the *entire active scope group* before applying lower/upper bounds to the requested intervals. The filtering is selective; the expensive read/decode unit is not.
- `load_group` in [sqlite_listing_query.cppm](../runtime/storage/sqlite_listing_query.cppm#L2187) reads active candidate objects for the scope, materializes a decoded `CachedGroup`, indexes record references, reserves from the shared cache ledger, and optionally retains eligible interactive groups. Scope groups may contain several thousand records, with encoded payload samples around 5–7 MB and 20–27 MB estimated decoded-resident bytes. Scope limits and the shared Listing cache are bounded (the storage guide documents a 512 MiB process-wide limit), but bounded retention does not prevent the same scope from being read and decoded repeatedly after eviction.
- This is a read-amplification problem: asking for a single instruction start or a 15-byte range can load thousands of unrelated rows from the same scope. The 10-minute run's 7.97% hit rate and 176.8 GB cumulative encoded loads disprove a cache-capacity-only remedy.
- The provider currently also has a sparse multi-range API to deduplicate scopes within one batch. That reduces within-batch duplication, but it does not eliminate per-batch reloading of scopes across 29,290 misses. The API has explicit 512-range and 16 KiB request bounds; it does not make the entire project resident.

### Ghidra comparison

Ghidra's `CodeManager.getInstructionAt(Address)` maps the exact address through `addrMap.getKey(address, false)`, looks up one instruction record with `instAdapter.getRecord(addr)`, then consults its instruction cache (`GHIDRA_SOURCE_DIR/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/CodeManager.java`, `getInstructionAt` around line 1227). `ListingDB.getInstructionAt` delegates to this method. The relevant design difference is an indexed exact-record lookup for a point read, rather than decoding every record in a Listing scope for each candidate address. This is a source comparison; no claim is made that the full Ghidra Undefined Function analyzer is behaviorally identical to ReCode's CFG-based coverage pass.

## Bottleneck Ranking and Falsifiable Work for the Next Agent

| Rank | Location | Evidence | What to change or prove |
|---|---|---|---|
| 1 | `graph_instructions_at` / `graph_fallthrough_predecessors` → `instructions_in_ranges` → `load_group` | 29,290 misses, 176.8 GB cumulative encoded load; 8/288 graphs after 614.6 s; group load samples ~20 ms and thousands of records | Implement exact multi-address lookup against pinned SQLite projection indexes, or another bounded provider-level representation that avoids full-scope materialization. Batch lookups by the active frontier. Preserve same-snapshot semantics and current-run overlay precedence. Track requested addresses, rows actually decoded, scopes loaded, bytes read/decompressed, and latency. |
| 2 | `projection.listing.sequential_batch_scan` and analyzer visitor | 22.458–29.229 s for 534,727 instructions in 1,045 batches; dominates the successful 34.9 s analyzer profile after graph fix/state variation | Treat as the next bottleneck only after random graph reads are fixed. Measure rows visited, chunk/page/object reads, decode throughput, and local-overlay merge costs. Do not infer this explains the 10-minute tail. |
| 3 | Full-profile compatibility adapter and publication | Full default: callbacks ~160.5 s, adapter ~239.9 s, final completion ~276.4 s; 99,337 changed Listing rows, 39 × ~262 MB output chunks, 104 serialized commits | After selected-profile target is achieved, separate adapter comparison/serialization, object write, and transaction/event commit costs. Prove what the 99,337 “changed” rows represent and why object reuse is zero. Keep bounded memory and verify output identity. |
| Unproven | CFG CPU, owner/reference SQL, cache admission | Slow-run graph checkpoint reports 32 µs owner SQL and 0 µs reference SQL; sampled cache admission waits/retries are zero | Do not optimize these first. Revisit only if new traces show they become dominant after read amplification is removed. |

The first experiment should predict: near-zero `listing_instruction_fallback_*` in the complete staged case, near-zero graph-phase `group_load` count, no repeated full-scope decompression, unchanged candidate/function result identity, and lower end-to-end wall time. Compare at least three same-state runs when feasible; if only one expensive run is affordable, state that limitation and capture exact process peak working set/private bytes. At planning scale (200k functions, 10M instructions, 500k references), keep any transient facts capped, avoid O(N) project-open work, and do not load a full decoded Listing plus its duplicate index into RAM.

## Test Procedure and Reproduction

### Isolated launch

The frontend package script is `dev:extension:courier_shift` in `re-vscode/package.json`. It builds the frontend and real backend, prepares the extension package, then invokes `tools/launch-real-extension.mjs --migration` against the Courier Shift archive. The launcher accepts `--project-dir-override` to override the script's default project destination and creates an isolated VS Code Extension Development Host.

Representative exact command from the measured runs:

```powershell
pnpm.cmd run dev:extension:courier_shift -- --project-dir-override C:\RE\projects\courier-shift-undef-currentness-20261203-0500
```

The launcher migrated into a unique empty folder. After the migration reached `analysisComplete=true`, the worktree-matched RPC agent started analysis with only `undefined-function-coverage` selected. The RPC selection was made through the connected agent, not by a CLI option in the `pnpm` command. The ten-minute operation was closed by the user; do not describe it as a completed run. The separate selected run 261/537 completed once in 74.476 s.

For the full default comparison, a separate fresh folder was used and all 21 `defaultEnabled` analyzers ran; the operation completed in 277.069 s. Both workflows used a fresh migration directory, not an already analyzed project folder. Migration and CMake regeneration time are reported separately from analysis duration.

### What the next agent must capture

1. Unique empty project folder, migration-completion time, exact backend executable/build revision and profile.
2. Task/run/operation/trace IDs; analyzer ID set and attempt count; durable completion time, not just analyzer span time.
3. Tempo root and child-span coverage interval; Loki progress checkpoints through completion.
4. Listing scans/batches, candidate count, graph progress, staged hits/misses/overflow, fallback addresses/batches, `group_load` count/bytes, owner/reference query counts and durations.
5. Process peak working set/private bytes for the backend and Extension Host during the same run; do not substitute the cache ledger's resident estimate for peak RSS.
6. Correctness: output function address/body identity, event/mutation counts, no task retry/revision restart, terminal durable task state.

## Problems and Resolutions

- Tempo is incomplete for both the slow and successful selected runs (31.7 s of a 10+ minute run; 35.6 s of a 74.476 s task). The full-default trace spans only 1.676 s of a 277.069 s task. Loki progress and durable task records were cross-checked instead of treating absent Tempo spans as absent work.
- The 74.476 s selected run and 10-minute stopped run have matching instruction/candidate counts but very different graph/provider behavior. The exact starting cache/project state and competing-process conditions are not controlled well enough to attribute the difference to one code change. Report both and require a controlled fresh-folder A/B run.
- Two source-inspection commands initially used the wrong working directory and returned no files (about 2.7 s and 1.6 s); they were rerun from `C:\RE\re` and `C:\RE\re-vscode` as appropriate. One initial Tempo summarizer had a JavaScript scope-variable typo (~5.8 s) and was rerun correctly. No source was changed by these failures.

## Validation

- Grafana Loki baseline: queried `{service_name="recode-backend"} | recode_operation_id="op_e477ebac65c9de60b5640676022e12cc"` over 2026-12-03 01:13–01:25 UTC; datasource statistics showed 4,241,612 bytes for the selected stream/time range. Confirmed cache counters and analyzer progress at the final checkpoint.
- Grafana Tempo: retrieved slow trace `272a6d7c246b79ced55642354237090f`, successful selected trace `7987a205fe56122a4d50fca4c4828050`, and full default trace `4d919087c91b511d9230889dd7355c9d`; summarized span count/time coverage and longest stages programmatically instead of dumping all spans.
- Focused implementation validation from the current worktree: `cmake --build build --target recode-backend --parallel 1` succeeded (40 build steps); `ctest --test-dir build -R '^analyzer_undefined_function_tests$' --output-on-failure` passed 1/1 target, 24/24 GoogleTests in 4.21 s; `git diff --check` passed with line-ending notices only.
- Performance acceptance is **not validated** after the latest staged graph-read change. No post-change fresh-folder analysis has been run. The last full-default measurement is 277.069 s; the <=180 s target is not met. The prior 74.476 s selected run is historical evidence and is not accepted as a benchmark of the latest changes.

## Performance and Process Reflection

This handoff task ran about 7 minutes 39 seconds from 12:25:21 to 12:33:00 UTC. Estimated effort: roughly 4 minutes querying/summarizing Grafana, 2 minutes tracing source and launcher behavior, and 1 minute drafting/checking the Markdown; there was no build, migration, benchmark, or external wait. Two wrong-directory reads and one summarizer typo were corrected immediately; their combined measured wall time was about 11 seconds. No agents or worktrees were used. This report task intentionally did not rerun analysis: its requested deliverable is an evidence-based handoff, and the latest source change still lacks a post-change fresh-folder measurement.

## Final Outcome

Created a detailed evidence-based optimization prompt with exact Grafana IDs/timings, source paths, provider/SQLite architecture, Ghidra comparison, launch procedure, resource measurements, and falsifiable next steps. It distinguishes direct observations from hypotheses and explicitly marks the latest staged-read change as unvalidated. No implementation was changed by this report task.
