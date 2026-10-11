# SQLite SQL Telemetry Instrumentation

## Task Statement

In a separate worktree, investigate and implement SQLite instrumentation so SQL queries produce spans with useful attributes. Prefer an existing library if a suitable option is available, and use online research to check. If no suitable option exists, implement the instrumentation directly. Exercise a request through `runtime/rpc/rpc-agent.bat`, capture its operation ID, and inspect Grafana for SQLite traces.

## Execution Timeline

- 2026-10-10 02:11:38 UTC — Started the task; checked the main checkout and paired-worktree scripts.
- 2026-10-10 02:12 UTC — Created the backend/frontend pair with `scripts/create_agent_worktree.bat sqlite-instrumentation`: backend branch `re/sqlite-instrumentation`, frontend branch `re-vscode/sqlite-instrumentation`.
- 02:14–02:17 UTC — Inspected the SQLite wrapper, telemetry facade, dependencies, and build targets. Online research found no suitable C++ SQLite instrumentation package; selected spans around the existing connection wrapper.
- 02:17 UTC onward — Implemented SQL spans, sanitization, failure attributes, and storage/observability documentation.
- About five minutes after worktree creation — The first fresh `build.bat rpc` completed. A subsequent incremental RPC build also passed.
- During real Extension Host setup — Resolved a pnpm worktree dependency issue and a pre-existing TypeScript notification-map omission so the ready-mode host could start.
- First live RPC/Tempo inspection — `events/facets` produced three SQLite query spans. This exposed an incorrect `BATCH` count for a single statement; fixed the count logic, then hardened error-message privacy and empty-statement handling.
- Final live verification — Rebuilt, launched the paired Extension Host, called `events/facets`, and fetched the resulting complete Tempo trace by trace ID.
- Final validation — `build.bat rpc --test` built the focused RPC mode but 41 of 144 RPC tests failed during shared analysis setup. A rerun filtered to the first failing integration case passed; generated report files were checked and restored after confirming their normalized contents were unchanged.

## Implementation Details

- [`runtime/storage/sqlite_connection.cppm`](../runtime/storage/sqlite_connection.cppm) now starts one nested `CLIENT` span for each `execute`, `scalar_u64`, and `query_text_rows` call, preserving the active operation context. It records `db.system.name`, operation name/summary, sanitized query text, parameter count, returned-row count where applicable, and bounded failure stage/code. `sqlite3_exec` errors also record the SQLite response code.
- Query text is capped at 4 KiB. String, numeric, boolean, `NULL`, blob, and ambiguous double-quoted literals are redacted; SQL comments and bound values are omitted. Database paths are never recorded. Failure spans use a generic status message because SQLite diagnostics may echo tokens from malformed SQL.
- Multi-statement calls are named `BATCH` and carry `db.operation.batch.size`. Statement counting uses SQLite's completeness check and ignores empty statements, including a trailing or repeated semicolon.
- No third-party dependency was added. The implementation uses the existing telemetry facade and vcpkg-managed SQLite. Research found SQLite instrumentation in the OpenTelemetry Registry for Python, but no suitable C++ instrumentation for this direct SQLite C API wrapper. References: [OpenTelemetry C++ instrumentation registry](https://opentelemetry.io/ecosystem/registry/?component=instrumentation&language=cpp) and [database client span semantic conventions](https://opentelemetry.io/docs/specs/semconv/db/database-spans/).
- Updated [`runtime/storage/README.md`](../runtime/storage/README.md) and [`docs/OBSERVABILITY.md`](../docs/OBSERVABILITY.md) with span behavior and data-sanitization rules.
- The paired frontend initially failed TypeScript compilation because the read-only `function/reports/generate` method was missing from its notification map. Added the read-only `null` entry with a comment in [`writeOperationNotifications.ts`](../../re-vscode/extension/src/writeOperationNotifications.ts); this small frontend change allowed the requested real-host RPC validation.

## Problems and Resolutions

- The paired workspace differed from the setup template. The setup prompt was non-interactive, so the script retained the existing workspace and completed.
- A `node_modules` junction was rejected by pnpm with `ERR_PNPM_UNSAFE_TASK_RUN_STATE_PATH`; PowerShell `Remove-Item` then threw a `NullReferenceException` on the verified link. Removed that link with `[System.IO.Directory]::Delete(path, $false)` and completed `pnpm install --frozen-lockfile` successfully.
- The first `pnpm run dev:extension:real:ready` stopped at TypeScript compilation: `function/reports/generate` was missing from `Record<keyof RpcMethods, ...>`. Checked backend method metadata, confirmed it is read-only, added the corresponding `null` notification entry, and the host then built and launched.
- An incremental RPC build initially failed to replace `abseil_dll.dll` because the task-owned backend was still running. Verified the process executable path, stopped that backend, and reran `build.bat rpc` successfully.
- The first trace showed a single `SELECT` incorrectly labeled `BATCH` with size 2 because SQLite considers a lone trailing semicolon complete. Updated statement counting to require an operation token for complete segments; the final trace now shows `SELECT` with no batch-size attribute.
- Grafana Tempo TraceQL search returned no match for the final operation-ID selector, but direct `get_tempo_trace` lookup by the RPC response's trace ID returned the complete trace and all three SQLite spans. The reason for the search mismatch was not established; direct trace retrieval is the confirmed evidence.
- The first `rpc --test` CTest run completed in 165.40 seconds: 103/144 GoogleTests passed and 41 integration tests failed after native analysis reported `An event idempotency key was reused for different event content for ListingStateChanged in instruction`. The later filtered run of `BackendServiceIntegrationTest.FunctionReportGenerationWritesAllOracleStyleFiles` passed (169.49 seconds inside the test, 171.52 seconds for CTest), so the initial collision did not reproduce in isolation. Its relationship to test ordering or fixture state is unresolved; no evidence connected it to the SQLite wrapper change.
- Enabling tests also produced CMake module-location diagnostics for `analyzer_pdb_universal` and `analyzer_demangler_microsoft`; Ninja continued and linked the RPC test binary. The report-generation test rewrote 341 checked-in Markdown reports with CRLF line endings. `git diff --ignore-cr-at-eol` showed no normalized content difference, so those test side effects were restored instead of updating the golden reports.
- One RPC invocation exceeded the command runner's default 10-second wait and returned without captured output. Repeating with a 30-second timeout succeeded. No RPC response or backend error was lost from the final verification.

## Validation

- `cmd.exe /c scripts\create_agent_worktree.bat sqlite-instrumentation` — created paired backend and frontend worktrees.
- `cmd.exe /c build.bat rpc` — fresh build succeeded, then incremental builds succeeded after each final SQLite change. One intermediate invocation failed because the task-owned backend held a DLL; it passed after stopping that process.
- `pnpm install --frozen-lockfile` in the frontend worktree — completed after removing the rejected junction.
- `pnpm run dev:extension:real:ready` — first attempt failed on the missing read-only notification-map entry; after the frontend fix it built and launched the real Extension Host. The Vite bundle-size and local npm/TLS warnings were non-fatal.
- Startup logging check — `.env` contained `RECODE_LOG_LEVEL=TRACE`; the startup record in Grafana Loki reported `process_environment` as the global/component logging source, global `TRACE`, and `storage=TRACE`.
- `cmd.exe /c runtime\rpc\rpc-agent.bat call op_d6c60ae81492403266b2c7512e911f91 events/facets "{}"` — succeeded with operation ID `op_0f0edbefea2340c1bf9d0693d4f79794` and trace ID `5fd5f649a981433b3751c390980b3230`.
- Grafana `ReCode Tempo` datasource — healthy. Direct trace lookup returned `COMPLETE` and three `SPAN_KIND_CLIENT` SQLite `SELECT` spans. Each had `db.system.name=sqlite`, sanitized `db.query.text`, the same operation ID, one bound parameter, and returned-row counts of 13, 10, and 12. No span carried a batch-size attribute.
- `ctest --test-dir build -N` before enabling tests — reported zero tests because the preserved build had tests disabled.
- `cmd.exe /c build.bat rpc --test` — test-enabled 532-step build completed; CTest failed as described above (103 passed, 41 failed; 165.40 seconds).
- `cmd.exe /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.FunctionReportGenerationWritesAllOracleStyleFiles` — passed all three selected CTest targets; the filtered RPC integration case was the only matching case and took 169.49 seconds.
- Reviewed the added helper functions, query/error paths, branches, and comments in the final source diff. `git diff --check` — passed for the final backend and frontend changes after restoring test-generated line-ending changes. No formatter or static-analysis tool was run because none was requested.

## Performance and Process Reflection

- Total wall-clock duration: approximately 45 minutes 50 seconds from 02:11:38 UTC through the final checks at 02:57:28 UTC.
- Initial repository/worktree investigation and online research took about 4 minutes. The initial implementation draft took about 2 minutes; later correctness and privacy refinements took several more short edits.
- The first clean RPC build took about 5 minutes. The first incremental build and three later focused rebuilds took roughly 1–1.5 minutes each; the DLL-lock failure was resolved by stopping only the task-owned backend. The tests-enabled build rebuilt 532 tasks and took several minutes because CMake regenerated the broader test target graph.
- Test execution took 165.40 seconds for the initial RPC suite and 171.47 seconds for the filtered integration case. The second run was retained because it isolated whether the first run's event-idempotency failure reproduced.
- Frontend dependency installation took about 34 seconds. Real-host build/launch and repackaging took about 1–1.5 minutes per full launch, with the final package-and-launch-only path taking about 13 seconds. Three explicit 10-second readiness waits were used before RPC discovery.
- Tooling retries: one rejected pnpm junction and one failed `Remove-Item`; one TypeScript build failure fixed by a read-only map entry; one RPC build blocked by the live backend; one 10-second RPC wait without captured output; and one Tempo search mismatch resolved for verification by direct trace-ID lookup. The tests-enabled build printed module-map diagnostics but completed.
- No parallel agents, worktree conflicts, rebases, or duplicated code edits occurred. The only extra frontend change was required to build the real Extension Host for the user's requested RPC verification.
- For a similar change, a small focused test for query sanitization and statement counting would provide faster feedback than enabling the broad RPC integration target. The live RPC/Tempo check remains the right end-to-end proof that storage spans are exported.

## Final Outcome

- Implemented and built SQLite query spans in the paired worktree, with bounded SQL attributes and literal/bind-value privacy protections.
- Confirmed through `rpc-agent` and Grafana Tempo that a live `events/facets` operation produced three SQLite `SELECT` spans under its operation ID.
- No ready-made C++ SQLite instrumentor was found, so no instrumentation dependency was added.
- The initial full RPC test target had 41 failures caused by a native-analysis event-idempotency collision; the first failure passed in isolation. This test-order/fixture behavior remains unresolved and is recorded as a risk.
- Tempo TraceQL search did not return the trace for the tested selector even though direct lookup by trace ID returned it. Investigating the search-index behavior is follow-up work if query-based trace discovery is required.
