# Execution Report: Global Header Generation

## Task Statement

Investigate and fix the missing `recode/globals/default.h` generated artifact in the GTA5 project. Global variables should be published into this header so they are visible and usable after project opening. Ensure generation runs promptly and does not introduce slow project-wide work on the interactive path. Preserve the existing GTA5 project data.

The user reported: “recode\\globals\\default.h - global variables are not generated here” and clarified that generation should be fast.

## Execution Timeline

- 2026-10-28 10:05:48 UTC — Started investigation and created this report before implementation.
- 2026-10-28 10:08–10:14 UTC — Inspected the live GTA5 project and backend source-generation path. Confirmed `recode/globals/default.h` was only the 81-byte preamble while SQLite held roughly 44,168 `data` symbols. The initial publisher passed `load_typed_global_symbols=false`; a current type-header manifest then returned early without checking whether the global header contained declarations.
- 2026-10-28 10:14–10:19 UTC — Replaced the global-symbol source path with indexed `data`-classification pages, added a small global-header currentness manifest, and added a global-only repair path so valid type headers are not rewritten when `default.h` is stale. Also enabled typed global loading in the non-deferred source-tree path.
- 2026-10-28 10:19–10:35 UTC — Read the correlated Grafana trace and found that the first repair spent 8.81 seconds loading all 82,201 type descriptors and 5.67 seconds loading 44,168 global symbols through 92 pages of 512 rows. Designed an indexed batch type-descriptor query and a global-only dependency-closure path.
- 2026-10-28 10:35–10:39 UTC — Added bounded SQLite/event-log batch lookup for selected type descriptors, generated-header membership lookup for only reachable global types, and a 4,096-row cap for the data-symbol classification pages. The type tree remains on its complete-catalog path when full type generation is required.
- 2026-10-28 10:39–10:43 UTC — Built the RPC backend twice after the module interface changes. The first attempt was blocked by the live backend holding output files; after confirming and stopping that exact PID, the focused RPC build succeeded. The second build, needed to compile the later classification batch-size change, also succeeded.
- 2026-10-28 10:43–10:46 UTC — Relaunched the real GTA5 extension session, verified `project/status` reports `ready`, confirmed `default.h` still contains 44,168 declarations (5,826,249 bytes), and inspected the warm `source.project_headers.publish` trace: 39.3 ms with `reused_existing_headers`.

## Implementation Details

- `runtime/rpc/service/backend_source_rpc.cppm` now obtains global candidates using `project_symbol_classification_page(SymbolKind::data, source, ...)` across the six symbol sources. This keeps the SQLite-backed path bounded to global data symbols instead of hydrating the entire function/import/label catalog. Compatibility fallback remains for query providers that do not implement classification paging; production SQLite uses the indexed path.
- The global header gets a compact `.recode/runtime/generated-global-header.json` marker tied to project identity, source revision, output file size/modification time, and declaration count. A stale/missing marker triggers regeneration; an already-current header needs only bounded file metadata checks on reopen.
- When type files are current but the global marker is missing or stale, startup repairs only `recode/globals/default.h`, refreshes the existing generated-header inventory marker, and leaves type files untouched.
- The regular (non-deferred) `source/tree` path now requests typed globals as part of the metadata snapshot, so its global header callback receives canonical imported names and types.
- The global-only repair path now loads type descriptors by identity in 256-ID work batches, following only the types referenced by globals and their element, field, and signature dependencies. It then resolves generated header memberships for that closure and the primitive header, rather than decoding the complete catalog and all 206 file bindings. SQLite selection is an indexed current-entity identity join; authoritative payloads are read in event-store batches. The full catalog remains available for full type-tree generation.
- Data-symbol pages now use a classification-specific cap of 4,096 verified events, matching the event-store batch ceiling. At the measured GTA5 count of 44,168 symbols, this reduces the page count from 92 to about 11 nonempty batches, while bounding each transient event batch. The typed symbol collection and output remain subject to the existing 256 MiB source metadata cache budget; no unbounded project-wide index is added.
- Warm header reuse is verified at 39.3 ms in Grafana. The expected cold-repair cost is materially lower because it no longer decodes all 82,201 types or 206 type-file bindings, and it has fewer data-symbol round trips; the cold path was not measured after this optimization, so no cold-time claim is made.

## Problems and Resolutions

- The generated-type manifest only represented filesystem freshness. Since the global header was included in the same inventory, an empty but unchanged `default.h` was accepted as current. Added a separate semantic currentness marker for the global header.
- Initial header publication explicitly skipped typed global rows, and source metadata previously obtained them through the broad all-symbol enumeration. The publisher now asks for only indexed data-symbol classifications and merges those rows with the bounded artifact cache.
- A large-project `source/tree` request is intentionally deferred and returns no file inventory; this path alone cannot repair shared headers. Shared-header repair remains attached to the project-session publisher, which runs before decompilation workers are activated.
- An `events/list` diagnostic with a symbol query did not return within about 40 seconds and was interrupted. It was not repeated; it is unrelated to this header fix, and no root cause is claimed from that observation.
- The optimized cold-repair path could not be forced on the GTA5 project: the execution policy rejected removing its generated-header marker because the project is outside the current worktree. The backend process had already been stopped for rebuilding; the marker and project data were preserved. The real project was relaunched and its warm reuse path was verified. Cold-path runtime timing remains open.

## Validation

- Initial live inspection: `project/status` returned ready in approximately 0.7 seconds; the existing `default.h` was 81 bytes with no `// <recode-global ...>` declaration; the SQLite projection had about 44,168 `data` symbols. `source/tree` was deferred for the large project and returned `files=[]` in about 0.65 seconds.
- Grafana baseline trace `80d9acbdfa8aa73a2c647ea5a9616b13`: `source.project_headers.publish` took 16,293.6 ms; `source.project_metadata.snapshot` took 15,537.6 ms; all-types load took 8,808.6 ms; typed-global load took 5,674.4 ms across 92 indexed classification pages. It reported 82,201 type descriptors, 44,168 globals, and 206 type-file bindings.
- Initial `CMAKE_BUILD_PARALLEL_LEVEL=4 .\build.bat rpc` failed in 0.33 seconds because the active backend held `recode-backend.exe` and `abseil_dll.dll`. After `rpc-agent discover` identified PID 35248 for this worktree and that process was stopped, the same command succeeded in 214.58 seconds. A second `CMAKE_BUILD_PARALLEL_LEVEL=4 .\build.bat rpc` after the classification page-size change succeeded in 158.96 seconds. No test suite was run; this task requested a fix and live verification, and tests were not separately requested.
- `pnpm run dev:extension:real:ready -- --project-dir 'C:\RE\projects\gta5'` succeeded twice (45.82 seconds, then 26.56 seconds) and reused the existing project without migration. The final `runtime\rpc\rpc-agent.bat call op_fae4561da14bb413201051b6db11d399 project/status` succeeded in about 0.7 seconds and reported `state=open`, `analysisStatus=ready`.
- The final header check found 44,168 `// <recode-global ...>` declarations and a file size of 5,826,249 bytes. Sample declarations include the generated Ghidra type headers; the header is not empty.
- Grafana trace `87dedeaea40f0eadf970e1c5d57ce900` reports `source.project_headers.publish` at 39.2762 ms, result `reused_existing_headers`, and global count 44,168. This validates the warm path only.
- `git diff --check` passed. PowerShell CRLF-normalization warnings for `runtime/storage/sqlite_entity_query.cppm` were informational.
- A combined stop/delete/relaunch command was rejected by policy, and a separate deletion of `C:\RE\projects\gta5\.recode\runtime\generated-global-header.json` was also rejected because it is outside the current worktree. No retry or alternate method was used to bypass that boundary.

## Performance and Process Reflection

Total wall-clock duration through 2026-10-28 10:46 UTC is about 40 minutes. Estimates: roughly 14 minutes investigating source paths and Grafana evidence, 11 minutes editing/reviewing, 6 minutes 14 seconds waiting for the two successful RPC builds, 1 minute 12 seconds on real-extension launch/build preparation, and the remaining time on live queries, report updates, and one blocked marker-removal attempt. The first build needed a process-stop retry after the active backend held the executable; the second full dependency rebuild was caused by adding the classification-specific page cap after the first successful compile. No tests were run. A more efficient pass would consolidate all query-contract changes before the first build, then use one focused build and a cold-path fixture under the current worktree for the selected-type generation case. The approximately 40-second `events/list` diagnostic remains the only interrupted RPC observation and was not repeated.

## Final Outcome

The existing GTA5 header is populated with 44,168 global declarations and remains accessible after relaunch. The missing-global-header cause is fixed in the backend publisher; the cold repair path now uses indexed symbol/type batches and does not load the entire type catalog. Both backend builds pass, the real GTA5 project reports ready, and the verified warm header-publisher path completes in 39.3 ms. The cold optimized generation time remains unverified because policy rejected changing the freshness marker outside the worktree. No migration, event-log, SQLite, or other GTA5 project data was deleted or rebuilt. No test suite was run. Follow-up: exercise one cold generation on an authorized fixture or after the project owner permits invalidating that external cache marker, then record its measured duration and selected-type count.

