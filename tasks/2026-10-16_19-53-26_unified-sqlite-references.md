# Execution Report: Unified SQLite References and Listing XREF Visibility

## Task Statement

Implement comprehensive reference support inspired by Ghidra while adapting it to ReCode's event-sourced, projection-based architecture. Store analyzer-produced references and direct instruction call/jump references, along with the other supported reference kinds, in one SQLite projection. Remove the long-lived in-memory reference index and provide indexed queries from source to targets and target to sources. Batch XREF reads for Code/Data Listing ranges and keep query results revision-consistent.

The Listing must show compact XREF controls for instruction and data rows, use a popup for full lists, and navigate to the correct source row. Do not store or show inferred default fallthrough references; an explicitly user-defined fallthrough may be retained. Direct call/jump visualization must use the unified reference projection, and redundant right-side jump-target controls must not crowd the XREF column. Preserve event replay and deterministic ordering while reducing retained reference memory.

The user provided the Ghidra reference architecture document and screenshots. The screenshots show oversized right-side reference cards, many default fallthrough badges, and inline jump-target arrows that crowd the Listing. In a follow-up, the user reported that the frontend showed neither arrows nor XREF controls, asked that relevant tests run before editing, and requested the frontend issue be fixed.

## Execution Timeline

- 2026-10-16 19:53:26 UTC: Created this report before implementation. Began tracing the supplied reference design, ReCode event replay, SQLite projection, RPC, and Listing behavior.
- 2026-10-16 19:57 UTC: Confirmed analyzer references already had a SQLite table, while direct instruction call/jump relationships and both lookup directions were held by a separate in-memory index.
- 2026-10-16 20:00-20:05 UTC: Added exact decimal address keys, deterministic ordering, migration/materialization behavior, and typed SQLite query support.
- 2026-10-16 20:05-20:13 UTC: Removed the persistent reference index, routed bidirectional reads through SQLite, added batched window queries, and wired Listing XREF previews and jump-edge collection to the batch APIs. Updated projection, storage, Ghidra-port, RPC, analyzer, and architecture documentation.
- 2026-10-16 20:13-20:24 UTC: Updated compact XREF rendering and source navigation, built the affected runtime/RPC targets, corrected reference fixtures, capped each read-only snapshot page cache at 512 KiB, and reviewed replay and query call sites.
- 2026-10-16 20:48 UTC: Started the user-reported visibility follow-up. Ran focused frontend tests and the Listing RPC integration test before editing.
- 2026-10-16 20:50 UTC: The pre-fix RPC integration test failed because both incoming XREF results and jump edges were empty. Traced this to SQLite comparing a ROW_NUMBER expression with text-bound page parameters.
- 2026-10-16 20:52 UTC: Cast the batch page boundaries to INTEGER and added frontend regression coverage for compact XREF controls on both instruction and data rows.
- 2026-10-16 21:02 UTC: Re-ran the focused frontend and backend checks, then ran the webview typecheck and diff checks.
- 2026-10-16 21:05 UTC: Ran the required real-backend ready-mode launcher. Its build completed and it reported that the VS Code Extension Development Host started in ready mode.

## Implementation Details

The SQLite references projection is the sole durable/queryable project reference table. Analyzer complete-set events replace only their producer/resource scope, while listing state events materialize direct call/jump rows. Inferred default fallthrough is excluded during writes and migration cleanup; user-defined fallthrough remains queryable. Composite indexes support source and target lookups with deterministic ordering.

[reference_projection.cppm](../runtime/storage/reference_projection.cppm) owns schema migration and event materialization. [sqlite_reference_query.cppm](../runtime/storage/sqlite_reference_query.cppm) reads typed rows and serves bounded pages and batch pages for up to 1,024 addresses. The batch query now explicitly casts offset and end-boundary parameters to INTEGER because the query wrapper binds values as TEXT and ROW_NUMBER has no numeric column affinity; without the cast SQLite discarded the batch rows. [software_model_projection.cppm](../runtime/projections/software_model_projection.cppm) no longer owns or copies a persistent reference index; its read-only SQLite snapshots are pinned to the captured project revision and cap their private page cache at 512 KiB.

[listing.cppm](../runtime/rpc/service/listing.cppm) deduplicates visible destinations and loads bounded XREF previews in a batch. Expanded lists remain paginated. Jump-edge collection uses batched source and target reads from the same projection. [CodeDataListing.tsx](../../re-vscode/webview/src/components/CodeDataListing.tsx) renders compact disclosure controls and resolves clicked XREF sources in the image that owns the XREF page. The frontend already hid disclosures when the backend reported zero XREFs; the visibility symptom came from the empty SQLite batch page, so the follow-up fix corrected the query and added a regression test rather than changing that rendering rule. [codeDataListing.test.tsx](../../re-vscode/webview/tests/codeDataListing.test.tsx) now verifies the compact controls appear on both code and data rows.

The previous implementation also removed [reference_index.cppm](../runtime/projections/reference_index.cppm), updated the RPC/API and architecture documentation, and changed reference fixtures to initialize through SQLite.

## Problems and Resolutions

- The pre-fix backend integration test reproduced the user's report: the incoming XREF was absent from listing/range and listing/edges returned an empty array. The SQL wrapper binds all parameters as text. Since ROW_NUMBER has no numeric affinity, comparing it directly with text page boundaries filtered out the rows. Explicit INTEGER casts fixed the query, and the same integration test passed afterward.
- The pre-fix frontend suite passed 63 tests but lacked a case asserting that XREF controls appeared for populated code and data rows. Added that focused regression case; the suite now passes 64 tests.
- The first frontend test invocation exceeded the command wrapper's 30-second wait and lost its session handle. The exact focused command was rerun with captured output and passed; the first timeout was a tooling issue, not a code failure.
- The first RPC test run had to reconfigure the preserved build from tests-disabled to tests-enabled and compile the RPC test executable. The actual pre-fix assertion failures were code behavior, not a build/environment failure.
- The ready-mode command emitted existing npm configuration and TLS environment warnings, but returned exit code 0, completed its build, and reported that the development host started.

## Validation

- Before the follow-up edit, from the webview directory: **pnpm exec vitest run tests/codeDataListing.test.tsx tests/listingEdges.test.ts --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1** passed 63 tests in two files (53.48 seconds in Vitest).
- Before the follow-up edit, from the backend root: **.\\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ListingQueriesPreserveRowsAndEdges** failed at the incoming-XREF and empty-edges assertions, confirming the defect.
- After the SQL fix and regression test, the same frontend Vitest command passed 64 tests in two files (56.79 seconds total; 54.01 seconds in tests).
- After the SQL fix, **.\\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ListingQueriesPreserveRowsAndEdges** passed. CTest reported 3/3 selected/required cases passed: the filtered runtime RPC suite and two patch SDK suites; the RPC suite took 2.50 seconds and total CTest time was 2.54 seconds.
- **pnpm --filter @recode/webview typecheck** passed (about 14.8 seconds).
- **git diff --check** passed in both worktrees. Git printed only line-ending normalization warnings.
- **pnpm run dev:extension:real:ready** exited 0, completed a 303-action backend build plus frontend/extension preparation, created a temporary analyzed ready-mode fixture, and reported that the real-backend VS Code Extension Development Host started.
- Earlier focused compilation during the unified-reference implementation passed: **build.bat runtime** (about 32.47 seconds), **build.bat rpc** (about 100.67 seconds), then incremental runtime builds (about 16.12 and 13.69 seconds). The RPC build recompiled a broad dependency graph after public contract changes.
- No full-project test suite was run. The focused Listing, edge-layout, and RPC integration checks directly exercised the reported empty-XREF/empty-edge path; the ready-mode launch compiled the integrated frontend/backend path.

## Performance and Process Reflection

Total wall time from report creation to ready-mode launch was approximately 71 minutes 48 seconds, including the interval before the user reported the visible regression. Active work occupied approximately 48 minutes across the initial implementation and follow-up. Initial architecture tracing took roughly 11-13 minutes; implementation and documentation took roughly 13-15 minutes. Follow-up investigation, the test-first reproduction, the SQL correction, and review took roughly 17 minutes.

The original focused builds and typecheck spent about 3 minutes waiting in aggregate. Follow-up validation spent about 7 minutes in command/build waits: the initial frontend run was about 55 seconds, the first tests-enabled RPC build and failing test took roughly 2.5-3 minutes, the post-fix frontend run was 56.79 seconds, post-fix CTest was 2.54 seconds, typecheck was about 14.8 seconds, and ready-mode preparation/build/launch was about 2 minutes 8 seconds. Times are tool wall-time estimates except where the test runner reported an exact duration. Each listed focused validation was run once per milestone. The full-project suite was intentionally skipped because the relevant RPC path, frontend controls, edge layout, typecheck, and integrated ready build were covered without running unrelated tests.

The first command-wrapper timeout cost about 30 seconds and required one clean rerun. Enabling tests in the preserved CMake build triggered an expensive initial dependency build; the resulting configuration was reused for the post-fix check. There were no agent, worktree, rebase, or merge conflicts. For a similar issue, adding an assertion that populated backend XREF data produces visible controls alongside the RPC regression check would have exposed the frontend symptom sooner.

## Final Outcome

Completed the unified SQLite reference projection and the reported Listing visibility fix. Analyzer references and direct call/jump relations share one projection with indexed lookups in both directions; the long-lived RAM reference index is removed. Listing fetches XREFs in batches, omits inferred default fallthrough, retains user-defined fallthrough, displays compact code/data controls, and resolves XREF navigation against the owning image. The batch query now returns its rows and edges instead of silently producing empty pages.

The pre-fix failure was reproduced before editing, and the focused frontend and backend checks passed after the fix. The real-backend ready-mode development host was launched successfully. The analyzer's invocation-scoped address-set scratch structure remains local to analyzer execution and is not a retained project-reference index.

