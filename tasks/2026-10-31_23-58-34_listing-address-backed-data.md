# Task Execution Report: Address-Backed Listing Data

## Task Statement

Update the frontend code/data listing so it displays strings and all available address-associated data objects, not only named global-variable symbols. Global variables currently appear because they have symbol records; address-backed objects without such a symbol should also be represented in the listing, similar to Ghidra.

The user attached a screenshot of the ReCode VS Code extension. It shows the listing in the `.rdata` range (`0x14000C000`–`0x1400163FF`) with byte-addressed rows and columns for mark/address, bytes, code/data, and operand/value. The visible code/data cells show `??`; a red arrow points at this column. The Global Search sidebar has the Strings tab selected and displays string entries with their addresses (for example, `LCMapStringEx` at `0x14000D2F0`). The screenshot supports the request to surface address-backed data in the listing, including strings and unnamed data objects.

## Execution Timeline

- 2026-10-31 23:58:34 UTC: Started investigation; identified the backend checkout and paired frontend checkout with `scripts/show_project_paths.bat`.
- 2026-10-31 23:59 UTC: Ran `scripts/setup_multi_workspace.bat`; the existing paired workspace was retained after a template mismatch notice, and setup completed.
- 2026-11-01 about 00:13 UTC: Traced listing response construction, project query, SQLite lookup, and `DataEntry` rendering. Found that the bounded address lookup filtered out selected objects without `type_state=present`, leaving analyzer-produced strings as raw `??` byte rows.
- 2026-11-01 about 00:20 UTC: Extended the bounded query and listing decorator for selected untyped objects; updated the wire contract, API reference, and frontend/RPC tests.
- 2026-11-01 about 00:30 UTC: The first native build succeeded but its GZF assertion exposed a test assumption error: the chosen migrated string already has a canonical `int1[45]` type. Added coverage for the analyzer-produced untyped string and retained the GZF typed-string coverage.
- 2026-11-01 00:32–00:35 UTC: Focused RPC build/tests passed, including the three-second listing-span check and 512-address bound.
- 2026-11-01 about 00:44 UTC: Ran `pnpm run dev:extension:real:ready`; the isolated real Extension Development Host was created. The PowerShell wrapper was stopped after its 10-minute command limit, but the detached VS Code process remained active.
- 2026-11-01 00:45 UTC: Reviewed both worktree diffs, checked whitespace, recorded disk headroom, and finalized this report.

## Implementation Details

The listing component already renders `DataEntry` values and collapses continuation rows. The backend decorates at most 512 data/padding addresses per requested page, but the query in [`runtime/storage/sqlite_entity_query.cppm`](../runtime/storage/sqlite_entity_query.cppm) and in-memory projection in [`runtime/projections/software_model_projection.cppm`](../runtime/projections/software_model_projection.cppm) originally returned only selected objects with a present type. Analyzer-produced strings have an address range and decoded value but no canonical type, so they were excluded before [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm) could create a row.

The project query now has an explicit `include_untyped` option; listing opts in while other consumers retain the typed-only default. The SQLite query still resolves exact page addresses through the `data_objects_by_range` index and returns no more than one selected object per requested address. The listing decorator emits string or generic `undefined` `DataEntry` roots when no canonical descriptor resolves, uses the object's inclusive range for its byte length, decodes from a bounded static read, and falls back to at most 512 bytes of stored display text when image bytes are unavailable. Existing page limits remain 512 address roots, 256 KiB of image reads per page, and 64 KiB per object. The frontend wire contract makes `dataTypeId` optional and adds the `unknown` category; the current component already renders these fields, so no rendering rewrite was needed.

Focused frontend cases in [`../../re-vscode/webview/tests/codeDataListing.test.tsx`](../../re-vscode/webview/tests/codeDataListing.test.tsx) cover strings without a canonical ID and generic unknown objects. RPC tests in [`runtime/rpc/tests/integration/backend_service_search_tests.cppm`](../runtime/rpc/tests/integration/backend_service_search_tests.cppm) cover analyzer-produced untyped strings, and [`runtime/rpc/tests/integration/backend_service_project_tests.cppm`](../runtime/rpc/tests/integration/backend_service_project_tests.cppm) verifies a migrated typed string retains its decoded value and covered extent. The change is documented in [`runtime/rpc/API.md`](../runtime/rpc/API.md) and reflected in the contract at [`../../re-vscode/contracts/src/index.ts`](../../re-vscode/contracts/src/index.ts).

## Problems and Resolutions

- `scripts/setup_multi_workspace.bat` reported that workspace settings differed from its template. The existing paired workspace was retained and setup completed; neither checkout needed manual repair.
- The first GZF listing assertion expected the migrated `GTA-like...` string to omit `dataTypeId`. The test output showed that record has a valid canonical `int1[45]` descriptor; the assertion was corrected to verify its actual string display, and the untyped behavior was tested against analyzer-produced data instead.
- The initial complete `codeDataListing.test.tsx` run exceeded its 180-second timeout. Two tests targeting the new string and unknown-object cases passed in a focused run; the complete file was not retried because the relevant tests and typecheck gave faster scoped feedback.
- The first frontend typecheck caught invalid test fixture region `RDATA`; the contract uses `RODATA`, which corrected the fixture. A preceding typecheck run in parallel with the timed-out test exited without diagnostics; a standalone run identified the fixture issue.
- The preserved CMake/Ninja build emitted nonfatal module-location disagreement diagnostics for `analyzer_pdb_universal` and `analyzer_demangler_microsoft`. The focused RPC target and tests completed successfully on each subsequent build; a clean rebuild was not attempted.
- The real Extension Development Host opened with the changed extension path, but the PowerShell wrapper returned `Unknown: ChildProcess.kill` at its 600-second timeout instead of exiting normally. The detached `Code.exe` process was verified with `--extensionDevelopmentPath=C:\RE\re-vscode\extension\.package` and the temporary ready workspace; it remains open for use.
- PowerShell 5.1 rejected `Get-Date -AsUTC`; `[DateTime]::UtcNow` provided the required timestamps.

## Validation

Validation commands and results:

- `pnpm --filter @recode/contracts build`: passed once, approximately 2 seconds.
- `pnpm --filter @recode/webview typecheck`: run three times. The first parallel run exited with code 2 without useful diagnostics; the next reported the invalid `RDATA` test value; after correction it passed in 9.85 seconds.
- `pnpm --filter @recode/webview test -- tests/codeDataListing.test.tsx`: run once and timed out at 180 seconds. The focused replacement, `pnpm --filter @recode/webview test -- tests/codeDataListing.test.tsx -t "address-backed string object|untyped data object"`, passed once in 5.24 seconds.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive`: first run compiled the target but the test failed on the incorrect assumption that the fixture string was untyped; the full command took 7 minutes 13 seconds.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive:BackendServiceIntegrationTest.GlobalSearchStringsFilterUsesIndexedSqlitePage`: passed twice after the test correction. The final run, which included the request-span and address-page bound assertions, completed in 1 minute 32 seconds; CTest reported 3/3 tests passed, with the RPC integration executable completing in 17.84 seconds.
- The performance assertion verifies `rpc.listing.range` stays at or below 3,000 ms in the integration fixture and that the untyped lookup requests no more than 512 addresses. The query uses equality on the leading `space,start_key` columns of `data_objects_by_range`; no `EXPLAIN QUERY PLAN` run or 200,000-function/10-million-instruction/500,000-reference benchmark was available.
- `git diff --check`: passed for both worktrees on final review. Git reported the repository's LF-to-CRLF working-copy warnings for backend files; no whitespace errors were found.
- `pnpm run dev:extension:real:ready`: invoked once; the extension host was opened as described above, but the wrapper did not return before its 600-second limit.

## Performance and Process Reflection

- Total wall-clock duration: approximately 46 minutes 49 seconds, from 2026-10-31 23:58:34 UTC to 2026-11-01 00:45:23 UTC.
- Time by phase, estimated from milestone intervals: repository investigation approximately 12 minutes; implementation, tests, and report edits approximately 11 minutes; synchronous builds/tests and launch validation approximately 23 minutes; final diff review/report closure approximately 1 minute. The shell runner did not expose precise edit-versus-investigation time.
- Native RPC build commands ran three times: 7 minutes 13 seconds for the initial build/test, then 52.72 seconds and 1 minute 31.99 seconds for incremental builds/tests. The complete frontend component test was allowed 180 seconds before narrowing to the two changed cases. The integrated launch command reached the 600-second wrapper limit after starting the detached host.
- Validation was focused: two new frontend cases, the analyzer-string RPC case, and the GZF migration case. No full frontend suite, all-target C++ suite, or large-binary baseline benchmark was run. Focused checks were chosen to avoid repeating long work after the initial build graph refresh and full component test timeout.
- Free space was approximately 40 GB before builds, approximately 25.3 GB after the first native build, and approximately 48.9 GB at final review. The pre-existing C++ build tree was retained for reuse; scoped integration fixtures were cleaned by their test lifecycle.
- Tooling overhead: one incorrect `RDATA` fixture, one false test assumption about the GZF string's type, the nonfatal CMake module-location diagnostics, one unsupported PowerShell UTC parameter, the 180-second full-test timeout, and the launch wrapper's 600-second timeout. No source merge, rebase, or worktree conflict occurred; a separate pre-existing adapter-audit report was left unchanged.
- A similar task would be faster by selecting a known untyped analyzer-produced string for the first RPC assertion, filtering the frontend test by the new case names immediately, and launching the detached VS Code host through a process runner that returns without waiting on inherited Windows handles.

## Final Outcome

The listing now renders selected, address-backed data objects already present in the project projection, including analyzer-produced strings without canonical types and generic unknown objects. It preserves type IDs for typed objects, exposes a stable `undefined`/`unknown` fallback for unresolved objects, and collapses visible continuation bytes. The query remains address-batched and the frontend's existing `DataEntry` renderer required only a contract update, not a component rewrite.

The behavior intentionally displays selected interpretations, not overlapping unselected candidates. It does not add persistence for non-string records in `LegacyAnalysisAdapter::run()`; the separate `AnalysisContext::data()` collection can contain address-backed objects that never reach the SQLite project projection, so those cannot yet appear in Listing. Listing layout modes that compress whole unknown-byte runs and the existing executable-region filter also remain outside this change. These are residual data-availability/layout limitations for any requirement that includes non-persisted analyzer records or hidden compact gaps.
