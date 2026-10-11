# Follow-up Analyzer Optimizations

## Task Statement

Continue analysis-performance work in the existing isolated backend and frontend worktrees. Choose three additional promising, small optimizations, measure analysis time before and after the changes, implement them, and reduce end-to-end analysis time further. Keep the changes focused and avoid broad architectural redesign.

## Execution Timeline

- 2026-10-09 19:51:39 UTC — Began the follow-up investigation and created this report in the active backend worktree.
- 19:51:40–19:56:46 UTC — Reviewed prior optimization reports, launched the paired frontend, confirmed the worktree backend was RelWithDebInfo with TRACE enabled, and captured the fresh baseline trace.
- 19:56–20:03 UTC — Implemented the switch-candidate prefilter, Parameter ID listing-instruction reuse, and an initial aligned-address-table scan experiment. Ran focused builds and tests for all three modules.
- 20:03–20:07 UTC — Relinked the backend, launched ready mode, and measured the first post-change trace. The switch and Parameter ID stages improved; the address-table scan did not.
- 20:07–20:12 UTC — Removed the ineffective address-table alignment experiment and replaced it with a sorted instruction/data range index. Added focused overlap and defined-data regressions and updated the port evidence.
- 20:12–20:17 UTC — Rebuilt the RPC backend, relaunched ready mode, verified the selected fixture and TRACE configuration, fetched the final trace, and completed the final diff and report review.

## Implementation Details

### Selected Changes

1. **Switch-analysis candidate prefilter.** The candidate loop now skips functions whose current instruction listing contains no indirect-branch instruction, matching the later result-acceptance condition. See [decompiler_switch_analysis.cppm](../services/analyzers/decompiler_switch_analysis/src/decompiler_switch_analysis.cppm) and its [port evidence](../services/analyzers/decompiler_switch_analysis/GHIDRA_PORT.md).
2. **Parameter ID p-code instruction reuse.** The provider reuses a listing instruction at the requested address only when its length and bytes match the mapped PE image; otherwise it retains the prior decode fallback. See [decompiler_parameter_id.cppm](../services/analyzers/decompiler_parameter_id/src/decompiler_parameter_id.cppm) and its [port evidence](../services/analyzers/decompiler_parameter_id/GHIDRA_PORT.md).
3. **Address-table listing range index.** Candidate and table-cell checks previously scanned the full instruction and data maps each time. A sorted range snapshot with prefix maximum ends now preserves overlap checks while reducing each lookup to a binary search and only relevant overlapping ranges. The snapshot refreshes after table materialization and reachable-code disassembly. See [create_address_tables.cppm](../services/analyzers/create_address_tables/src/create_address_tables.cppm), [its tests](../services/analyzers/create_address_tables/tests/create_address_tables_tests.cppm), and [port evidence](../services/analyzers/create_address_tables/GHIDRA_PORT.md).

The first address-table idea advanced directly between aligned starts. Its first pass measured 2.522 seconds versus 2.415 seconds at baseline, so it was removed. The replacement targets the measured repeated full-listing scans directly. Regression tests cover overlapping synthetic instruction ranges and existing defined data.

### Measurements

All traces use the same ready-mode integration fixture. The first two post-change columns have comparable legacy-analyzer call counts; the fresh baseline has a different count, so the final total is also compared with the intermediate result.

| Measure | Fresh baseline | After first iteration | Final |
|---|---:|---:|---:|
| End-to-end analysis trace | 19.642 s | 18.035 s | **14.217 s** |
| `analysis.legacy_analyzer` summed duration | 17.804 s across 347 calls | 16.425 s across 382 calls | **12.770 s across 382 calls** |
| Create Address Tables spans | 2.446 s total; 2.415 s first pass | 2.583 s total; 2.522 s first pass | **77 ms total; 54.7 ms maximum** |
| Main switch decompile span | 2.023 s / 350 attempts | 166 ms / 22 attempts | **184 ms / 22 attempts** |
| Main Parameter ID decompile span | 2.089 s / 341 candidates | 745 ms / 341 candidates | **745 ms / 341 candidates** |

The final trace (`257532d01210b4b262758feb8dbfae7b`) is 5.425 seconds (27.6%) faster than the fresh baseline and 3.818 seconds (21.2%) faster than the first post-change trace. The address-table speedup is the largest new gain: its total span time fell about 97% from the first iteration while `scanned_cells` (110,421), `table_cells_considered` (8,118), and accepted table count (6) remained unchanged. This supports that the improvement comes from cheaper conflict checks rather than doing less analysis.

In the final trace, switch analysis considered 350 candidates and attempted decompilation for 22; the other 328 lacked the indirect-branch evidence required by the acceptance path. Parameter ID reused 11,570 listing instructions and performed 74 fresh decodes across its main pass. Aggressive Instruction Finder remains the largest stage at 6.202 seconds across 24 spans and was not changed in this focused iteration.

## Problems and Resolutions

- The first baseline launch formed `BINARY_RECODE_BACKEND_PATH` from an incorrect relative path. The launcher still selected the paired worktree executable and telemetry confirmed the expected revision; subsequent launches used an explicit verified executable path.
- The first post-launch RPC discovery read stale or not-yet-registered instance metadata. A subsequent discovery selected the live process for the intended worktree, and `project/status` confirmed the expected integration fixture was open and analysis-complete.
- The aligned-address-table scan did not produce measurable improvement. It was removed and replaced by the range index after the trace showed repeated linear listing scans were the more direct cost.
- The initial Loki filter searched for `process_environment` as log text and returned no lines because that value is structured metadata. A query on the configuration message exposed the metadata and confirmed process-environment TRACE settings.

## Validation

- `services\analyzers\create_address_tables\build.bat --test` — run twice: 46.90 s and 17.85 s; both passed 1/1 CTest target. The second run includes the range-index regressions.
- `services\analyzers\decompiler_switch_analysis\build.bat --test` — run once in 15.53 s; passed 1/1 target.
- `services\analyzers\decompiler_parameter_id\build.bat --test` — run once in 17.35 s; passed 1/1 target.
- `build.bat rpc` — run twice to relink the executable for the two ready-mode measurements: 135.77 s and 62.55 s; both completed successfully in RelWithDebInfo.
- `pnpm.cmd run dev:extension:real:ready` — run three times for baseline, intermediate, and final measurements; launches completed in approximately 20.6 s, 18.67 s, and 16.85 s. The final `project/status` returned `analysisStatus: ready`, `analysisComplete: true`, and the expected fixture path.
- Final Loki startup record — confirmed revision `4a96a330f603`, RelWithDebInfo, TRACE minimum severity, 17 component overrides, and `process_environment` as the source for both global and component levels.
- Tempo traces `c0f801f7ea9322fea5dc96f8aa8d1de0`, `957319e2870a9604a7384e94d468a318`, and `257532d01210b4b262758feb8dbfae7b` — complete and used for the baseline, intermediate, and final measurements.
- `git diff --check` — passed after implementation.
- The full backend suite was not run; each of the three changed analyzer modules had its focused CTest target run successfully.

## Performance and Process Reflection

Total wall-clock duration was 25 minutes 27 seconds (19:51:39–20:17:06 UTC). Build and test commands took 4 minutes 56 seconds combined. The three ready-mode launch commands took about 56 seconds combined. Source/trace investigation took approximately 12 minutes and edits plus report updates approximately 5 minutes; these latter figures are estimates because editing and tool latency were not logged separately. The remaining roughly 2 minutes 35 seconds covered RPC/Loki/Tempo queries, process/worktree checks, and final review.

The initial address-table build refreshed the shared CMake graph and took longer than later focused commands. The two RPC relinks were needed because each benchmark required an executable containing the current source. The first ready-mode baseline path override and the immediate RPC discovery required small retries; neither caused code changes outside the intended worktrees. No parallel-agent or worktree conflicts occurred. For a similar run, capture the exact backend executable path before the initial launch and wait for a live RPC discovery entry before querying project status.

## Final Outcome

Implemented three additional, focused analyzer optimizations and reduced the measured ready-mode trace from 19.642 seconds to 14.217 seconds. All focused tests for changed modules passed. The unsuccessful alignment experiment was discarded. Aggressive Instruction Finder remains the largest measured analyzer stage and is a suitable next target; no architectural redesign or full backend test suite was part of this iteration.
