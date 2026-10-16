# Execution Report: Unified Reference Model and Listing XREFs

## Task Statement

Implement a reusable, Ghidra-informed reference system in ReCode, adapted to the project's event and projection architecture. Support the relevant reference kinds and provide fast indexes in both directions (source to target and target to source). The frontend Code/Data Listing must show references clearly on the right for instruction and data rows. Existing right-side arrows for jump-like instructions must obtain their information from the unified reference model. Use the user's architecture guide at `C:\Users\Fleynaro\Downloads\GHIDRA_REFERENCES_ARCHITECTURE.md` and the original Ghidra sources as references.

## Execution Timeline

- **2026-10-16 18:16:37 UTC** - Started the task and created this report before investigation.
- **18:17-18:19 UTC** - Read the supplied architecture guide and inspected Ghidra's `RefType`, `Reference`, and `ReferenceManager` sources through `GHIDRA_SOURCE_DIR`.
- **18:19-18:27 UTC (estimated)** - Traced existing ReCode analyzer reference events, software-model projection, SQLite materialization, project query interface, Listing RPC, and frontend Listing contracts. Confirmed references existed in partial form, while Listing XREF rows were empty and flow arrows had a separate derivation path.
- **18:27-18:42 UTC (estimated)** - Added the typed reference vocabulary, bidirectional indexed projection, replay and replacement behavior, backward-compatible event serialization, SQLite metadata/indexes, Listing XREF and edge queries, frontend chips, and port documentation.
- **18:42-18:49 UTC (estimated)** - Ran focused project/runtime/RPC/frontend checks and corrected compilation, fixture, and test-assumption issues described below.
- **18:49-18:54 UTC (estimated)** - Ran a clean RPC-mode build and filtered integration validation after changing the runtime CMake target graph.
- **18:55-18:58 UTC** - Reviewed both worktree diffs, confirmed `git diff --check`, corrected report encoding, and completed this report.

## Implementation Details

- Expanded [`core/domain/reference.cppm`](../core/domain/reference.cppm) with stable semantic kinds, access direction, origin, specialized location metadata, identity and classification helpers, and a bounded page result. Existing enum ordinals remain stable; newly mapped kinds are appended.
- Added [`runtime/projections/reference_index.cppm`](../runtime/projections/reference_index.cppm) and registered it in [`runtime/CMakeLists.txt`](../runtime/CMakeLists.txt). The index tracks current rows by insertion ordinal and maintains source-address, target-address, ID, and analyzer-provenance indexes. Source and target pages preserve deterministic projection order.
- Connected the shared index to [`runtime/projections/software_model_projection.cppm`](../runtime/projections/software_model_projection.cppm) and [`runtime/projections/software_model/query.cppm`](../runtime/projections/software_model/query.cppm). Listing-derived flow relations and analyzer-produced rows now share the same query model. Scoped replacement removes only stale rows owned by the replaced listing source or analyzer producer, and projection replay reconstructs the indexes from committed events.
- Extended [`core/contracts/project_query.cppm`](../core/contracts/project_query.cppm) with outgoing and incoming reference queries, counts, and bounded pages. Callers can query either endpoint without scanning unrelated reference rows.
- Evolved [`core/events/reference_events.cppm`](../core/events/reference_events.cppm) and [`core/events/reference_events_impl.cpp`](../core/events/reference_events_impl.cpp) to persist the typed metadata in schema 2 while retaining schema-1 decoding and legacy row identities. Updated [`runtime/storage/reference_projection.cppm`](../runtime/storage/reference_projection.cppm) and [`runtime/storage/sqlite_projection_store.cppm`](../runtime/storage/sqlite_projection_store.cppm) with additive metadata migration and source/target indexes. SQLite remains a rebuildable analyzer-event projection; listing-derived flow rows are rebuilt into the in-memory software-model projection.
- Updated [`runtime/rpc/service/listing.cppm`](../runtime/rpc/service/listing.cppm), [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm), and [`runtime/rpc/service/backend_state.cppm`](../runtime/rpc/service/backend_state.cppm). Instruction, data, and function-header rows receive inbound XREFs and total counts. Jump/call arrows are selected from the shared reference index. RPC results are bounded to eight XREFs per row and 512 edges per request, with an 8,192-row scan budget for edge queries.
- Updated [`re-vscode/contracts/src/index.ts`](../../../re-vscode/contracts/src/index.ts), [`re-vscode/webview/src/components/CodeDataListing.tsx`](../../../re-vscode/webview/src/components/CodeDataListing.tsx), and its component tests. Compact XREF chips appear at the right of instruction and data rows and navigate to the source; additional references are represented by a count.
- Added [`runtime/projections/GHIDRA_PORT.md`](../runtime/projections/GHIDRA_PORT.md) and synchronized the related projection, storage, event, RPC, and frontend README/API documentation. The port document records the Ghidra sources reviewed, preserved behavior, architecture differences, limits, and follow-up work.

## Problems and Resolutions

- **Reference index compile error:** an early focused C++ build reported missing `Address` declarations in the new module. The module had not imported `recode.core.address`; adding the explicit module import fixed the error.
- **Generated IFC output error:** an incremental RPC build failed with MSVC C3474 because a generated module interface output could not be opened. The preserved build graph was subsequently refreshed and later focused builds succeeded. A final clean RPC build also completed without the earlier IFC-location disagreement diagnostics.
- **Synthetic query fixture mismatch:** the runtime query context tests still constructed the old vector-backed reference collection after the query switched to `ReferenceIndex`. The fixtures and imports were updated to use the new index.
- **RPC integration assertion mismatch:** the first Listing integration run tried to read `xrefCount` at the top level of a function-header row, where it is nested under `function`. The test now skips that header when asserting instruction/data XREF fields.
- **Test relying on incidental order:** after adding `DATA_IND`, a projection test mapped rows to kinds using sorted row positions. Schema-2 semantic IDs changed that order, so the assertion was changed to resolve rows by stable ID.
- **Build output contention:** an RPC build at unrestricted parallelism failed with C1083 permission-denied and C3474 module-output errors. A separate CMake build was observed in another isolated worktree, but it used a different build directory, so a causal connection was not established. Subsequent RPC builds were run with `CMAKE_BUILD_PARALLEL_LEVEL=2` and passed.
- **Held log file:** one rerun could not open its selected build log because that file was already held (1.4 seconds). The next attempt used a new log path.
- A few initial repository search/read commands used a wrong worktree or search expression and failed in under a second; corrected commands found the intended sources. These did not change files or delay validation materially.

## Validation

All C++ builds and tests used the repository `build.bat` workflow. The exact final clean command is recorded below. The intermediate project/runtime wrapper invocations were run with focused GoogleTest filters; their full command lines were not retained in the task notes after context compaction, so the test names and measured results are recorded rather than reconstructing unverified shell arguments.

| Check | Runs and result | Wall time |
|---|---|---:|
| Focused project reference/replay tests, including `ListingFlowReferencesUpdateAndReplay` and schema-1 compatibility | Five focused build/test attempts across implementation: an initial compile failure, a pass, one assertion failure after `DATA_IND` was added, then two passes after correcting identity-based lookup. The first passing test process took 0.06 s; later focused wrapper runs took about 8.7 s and 9.99 s. | About 18.4 s for the compile-failing attempt; about 85.6 s for the first build and pass; 20.4 s for the order-assumption failure; 8.7 s and 9.99 s for corrected runs. |
| Focused runtime projection and event-history tests | Three wrapper attempts: one compile failure from stale vector-backed fixtures, followed by two successful focused runs. The successful event-history run included the SQLite metadata check. | 13.94 s (failure), 12.83 s (pass), 19.61 s (pass); final CTest runtime entry took 0.34 s. |
| RPC incremental builds before final clean verification | Two early `.\build.bat rpc` attempts failed (missing import, then generated IFC output). Later the Listing integration assertion failed once; one log-open retry failed; an unrestricted-parallelism build failed; then reduced-parallelism runs passed twice, including the strengthened Listing assertion. | 19.86 s, 11.79 s, about 102 s for the failed integration run, 1.4 s for the log-open issue, and 26.84 s for the strengthened passing run. The unrestricted-parallelism failure duration was not captured. Its passing filtered CTest run took 7.11 s. |
| Clean RPC build and Listing integration test | Ran once: `$env:CMAKE_BUILD_PARALLEL_LEVEL = '2'; .\build.bat rpc --clean --test --gtest_filter=BackendServiceIntegrationTest.ListingQueriesPreserveRowsAndEdges`. All three selected CTest entries passed; the RPC test binary took 7.11 s and CTest total was 7.48 s. No IFC-location disagreement diagnostics appeared. | About 4 min 30 s including clean configuration, dependency checks, and build. |
| Contracts package | `pnpm --filter @recode/contracts build`, once; passed. | 11.42 s |
| Webview type check | `pnpm --filter @recode/webview typecheck`, once; passed. | 15.70 s |
| Full Code/Data Listing component test file | `pnpm --filter @recode/webview exec vitest run tests/codeDataListing.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1`, once; 47/47 tests passed. | 99.74 s total; 66.36 s reported by Vitest for test code. |
| Focused XREF UI test | `pnpm --filter @recode/webview exec vitest run tests/codeDataListing.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 -t "renders destination XREFs beside instruction and data rows"`, once; 1/1 passed. | 2.24 s |
| Final whitespace/diff check | Ran `git diff --check` in `C:\RE\re` and `C:\RE\re-vscode` as part of the final status review; both passed. | Under 1 s per worktree |

No full-project build or complete CTest suite was run. No formatter or static-analysis tool was run because the project instructions prohibit running them unless explicitly requested. Git reported line-ending conversion notices for files with mixed repository working-tree conventions; `git diff --check` reported no whitespace errors.

## Performance and Process Reflection

- Total wall-clock duration was approximately **41 minutes**, from report creation at 18:16:37 UTC to the final checks at about 18:58 UTC.
- Estimated exclusive time allocation: about **7 minutes investigating**, **14 minutes editing/documenting/reviewing**, **14 minutes building and running tests**, and **3 minutes 50 seconds on setup, failed attempts, and tool overhead**. These are estimates from the task timeline; synchronous command waits are included in build/test time and are not counted twice.
- The clean RPC build was the most expensive single validation at about 4 minutes 30 seconds. It was run once, after the runtime CMake graph changed and an incremental build had emitted generated-module location diagnostics. Narrow tests and incremental builds were used before that point.
- The full Listing component file took about 100 seconds and was run once. The single new XREF-focused frontend test was then run separately and completed in 2.24 seconds, giving a faster feedback check for the final UI assertion.
- Several compile/test retries were needed for an omitted module import, stale test fixtures, a test that assumed sorted identity order, and a mislocated RPC assertion. These were implementation/test issues and were corrected. A generated IFC output failure and an unrestricted-parallelism permission error were build-environment failures; reducing parallelism and finishing with a clean graph produced a successful final build.
- No parallel agents or worktrees were created. An unrelated build was visible in another isolated worktree, but the final checks used the current worktree and its own build directory; no direct file conflict was established.
- For similar work, saving full wrapper invocations and build logs alongside the report would avoid losing exact intermediate command lines during context compaction. The final clean build should remain a single milestone check after module graph edits, while fast incremental checks cover earlier iterations.

## Final Outcome

Implemented a shared event/projection-backed reference model with rich typed metadata, stable replay behavior, fast address indexes in both directions, paged project queries, persistent analyzer metadata, Listing XREFs for instruction and data rows, and arrows sourced from the same reference data. Updated the frontend contracts and tests and documented the Ghidra mapping.

This is a substantial, explicitly partial Ghidra port. The project does not yet provide a general event-backed user/imported reference editing API, target-entity-only reverse index, register-location index, address-range enumeration, provenance-priority resolution, or an expandable Listing inspector beyond the eight visible XREFs. These gaps and proposed follow-ups are documented in `runtime/projections/GHIDRA_PORT.md`; they do not block the requested indexed query and Listing integration for current address-based producers.
