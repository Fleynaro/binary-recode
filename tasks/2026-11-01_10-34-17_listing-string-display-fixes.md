# Listing String Display Fixes

## Task Statement

Review the current worktree diff and the related task reports, then complete the in-progress listing fixes. In the code/data Listing, show a string's readable contents without the synthetic `s_` symbol prefix (for example, display `Friday` rather than `s_Friday`); show multiple leading bytes for a string instead of a single byte; and correctly render recognized strings whose value currently appears as `??`.

The user supplied two screenshots. The first shows the Global Search Strings tab with `Friday` at `0x14000C8A4`; its Listing row shows `TerminatedCString`, only byte `46`, and value `s_Friday`, followed by `??` rows before the next string. The red arrow points at the one-byte Bytes column. The second screenshot shows string search results such as `LocalAlloc`, `GetSystemTimeAsFileTime`, `ExitProcess`, and `KERNEL32.dll`, while corresponding Listing rows around `0x140015F76` show `TerminatedCString`, one byte, and `??`; red arrows point to the address and value columns. Preserve bounded listing/query behavior and the existing project resource limits.

## Execution Timeline

- 2026-11-01 10:34:17 UTC: Began reviewing the staged worktree diff and related reports in `tasks/` before editing.
- 2026-11-01 10:34 UTC: The first timestamp probe used unsupported Windows PowerShell `Get-Date -AsUTC`; it failed immediately. Used the session UTC clock for the report timestamp instead.
- 2026-11-01 10:34 UTC: Confirmed the worktree already contains a staged multi-file implementation and a modified string-byte-preview report; preserving those changes while tracing the remaining behavior.
- 2026-11-01 10:36–10:38 UTC (approx.): Traced the remaining `??` path to zero-sized dynamic string descriptors. The decorator kept the raw Listing row when `TerminatedCString` had no fixed type size, despite the selected object's address range containing the actual extent.
- 2026-11-01 10:38 UTC: Added range-based extent fallback, direct string-literal rendering without synthetic symbol names or surrounding quotes, and an exact `Friday` GZF Listing regression case.
- 2026-11-01 10:39–10:41 UTC (approx.): Ran a focused RPC build/test. Compilation succeeded, but the first assertion used the ambiguous search term `Entity`, which matched `tick=%d entity=%s score=%u`; moved the regression to the GZF fixture and its exact `Friday` string at `0x14000C8A4`.
- 2026-11-01 10:42–10:44 UTC: Confirmed the migrated `Friday` case, added the second screenshot's `LocalAlloc` import string at `0x140015F76`, and verified both exact strings and the bounded Listing latency assertion.
- 2026-11-01 10:45 UTC: Ran final whitespace/status/disk checks and completed this report.

## Implementation Details

The in-progress change extends [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm) so a string with a zero-sized dynamic type uses the selected `DataObject`'s validated inclusive range for `byteLength` and memory reads. A string-like symbol with no resolvable descriptor can still use its bounded row size. Static string values display the literal text without the generated `s_` symbol identity or quotes; unreadable strings can fall back to their stored value or a conventional `s_` label with the prefix removed. The exact-byte regression is in [`runtime/rpc/tests/integration/backend_service_project_tests.cppm`](../runtime/rpc/tests/integration/backend_service_project_tests.cppm), with the wire behavior described in [`runtime/rpc/API.md`](../runtime/rpc/API.md).

These changes build on the already-staged bounded address lookup in [`runtime/storage/sqlite_entity_query.cppm`](../runtime/storage/sqlite_entity_query.cppm) and [`runtime/projections/software_model_projection.cppm`](../runtime/projections/software_model_projection.cppm). The related earlier task record is [`2026-11-01_09-24-31_string-byte-preview.md`](2026-11-01_09-24-31_string-byte-preview.md); the broader address-backed data and pseudo-global behaviors are documented in [`2026-10-31_23-58-34_listing-address-backed-data.md`](2026-10-31_23-58-34_listing-address-backed-data.md) and [`2026-11-01_01-01-04_exclude-string-pseudo-globals.md`](2026-11-01_01-01-04_exclude-string-pseudo-globals.md).

## Problems and Resolutions

- The initial PowerShell UTC timestamp command failed because this PowerShell version does not support `Get-Date -AsUTC`. Resolved by reading the execution session's UTC clock; no project files were affected.
- A dynamic `TerminatedCString` descriptor can have size zero. The original in-progress decorator then stopped before reading bytes or replacing the raw `??` value, even though the selected object's persisted range had a usable extent. The renderer now falls back to that validated range; unresolved string-like symbol rows use their bounded base-row extent.
- The first test assertion searched for `Entity`, which is also a substring of the longer fixture string `tick=%d entity=%s score=%u`. It failed on the wrong result rather than exposing a product defect. The ambiguous assertion was removed and an exact `Friday` case from the migrated GZF fixture was added instead.

## Validation

Validation commands and outcomes:

- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GlobalSearchStringsFilterUsesIndexedSqlitePage`: run 3 times. First run took about 127 seconds and its filtered RPC test failed in 976 ms because `Entity` matched the longer `tick=%d entity=%s score=%u`; two other registered patch SDK tests passed. After correcting that test assumption, runs 2 and 3 passed all 3 registered CTest targets in 9.56 and 5.91 seconds. The final small-project assertion verifies the Listing range RPC is below 1,000 ms and below the hard 3,000 ms limit.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive`: run 2 times; both passed all 3 registered CTest targets. The first took 15.25 seconds under CTest and verified `Friday` at `0x14000C8A4`; the final took 12.68 seconds and verified both `Friday` (`46 72 69 64 61 79 00`, value `Friday`, length 7) and `LocalAlloc` at `0x140015F76` (`4C 6F 63 61 6C 41 6C 6C 6F 63 00`, value `LocalAlloc`, length 11).
- `git diff --check`: run twice; both passed. Git emitted only existing LF-to-CRLF working-copy warnings.
- Validation stayed focused on the two screenshot strings and the bounded analyzer-string Listing path; the full RPC suite was not run because the native target rebuild was broad and the focused integration cases exercise the changed behavior directly.
- The first focused build compiled 445 Ninja steps in about 127 seconds because the user's staged module changes invalidated a broad dependency set; later builds reused that work and completed in about 19–30 seconds. Build output contained nonfatal CMake module-location disagreement diagnostics for `analyzer_pdb_universal` and `analyzer_demangler_microsoft`, plus an unrelated `C4834` warning in `backend_service_source_map_tests.cppm`; compilation and linking completed.
- Address work remains page-bounded: one indexed lookup handles at most 512 listing root addresses, each image read is capped at 64 KiB, and a page's aggregate image reads are capped at 256 KiB. No large-binary baseline project was available for a 200,000-function/10-million-instruction/500,000-reference benchmark; this task did not change the indexed lookup or its query plan.

## Performance and Process Reflection

Total wall-clock duration was approximately 10 minutes 42 seconds, from 2026-11-01 10:34:17 to 10:44:59 UTC. About 1 second went to the failed timestamp probe; approximately 4 minutes 15 seconds went to diff, task-report, and code-path investigation; approximately 2 minutes 20 seconds went to implementation and test correction; and approximately 3 minutes 53 seconds went to five build/test command invocations. Their wall times were approximately 127, 30, 26, 30, and 19 seconds; the corresponding CTest durations were 6.44, 15.25, 9.56, 12.68, and 5.91 seconds. The first RPC test itself took 976 ms. Free space was about 69.99 GB before native validation and 68.84 GB afterward; the existing build tree was retained. No agents or other worktrees were used. The first broad `rg` search was truncated by historical task matches; later inspection was narrowed to directly relevant code and reports. The staged changes caused a broad 445-step rebuild, while later iterations were incremental. A similar task would be faster by using the exact migrated screenshot strings on the first test attempt and accounting for staged module invalidation before choosing a build target.

## Final Outcome

The Listing now shows `Friday` and `LocalAlloc` as readable literal values without the synthetic `s_` symbol prefix, displays their NUL-terminated bytes, and uses persisted object ranges when dynamic string types have no fixed size. The focused RPC search and GZF migration tests pass, the Listing request stays under 1 second in the small fixture, and `git diff --check` passes. The bounded per-page/per-object memory limits remain in force. Large-binary baseline latency and memory measurement was not run; no SQL query or index changed in this task. Existing user-staged changes remain staged, while this task's edits are unstaged.
