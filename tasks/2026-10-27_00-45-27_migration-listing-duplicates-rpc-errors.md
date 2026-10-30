# Migration Listing Duplicates and RPC Failures

## Task Statement

Diagnose and fix duplicate instruction rows that appear in the Listing after project migration. Investigate the Grafana telemetry for operation `op_35e68f29-9994-471f-9ed3-281ddc7439be`, identify and fix its errors, and add focused regression coverage. The user's screenshot shows duplicate rows at identical addresses and with identical bytes/disassembly throughout migrated functions (for example, two `MOV` rows at `0x140001000`, two `ADD` rows at `0x140001006`, and two `RET` rows at `0x14000100F`). The screenshot's visible banner separately shows operation `op_4ced6df7-ef45-43d8-b670-95bf9b0b5452`; distinguish it from the operation ID called out in the message when correlating telemetry.

## Execution Timeline

- 2026-10-27 00:45:27 UTC - Started the investigation and created this report. Plan: inspect the exact Grafana operation, trace Listing candidates back to their canonical source/projection, implement a single-source fix, and validate with focused tests.

- Queried Grafana Tempo and Loki for the requested operation and traced it to `listing/range`.
- Traced the duplicate rows to two active owners for the primary binary's same Listing scope.
- Changed GZF publication to replace the bootstrap candidate and added a regression assertion plus a cache-pressure Listing RPC read.
- The first focused run exposed an over-aggressive synthetic pressure target; lowered it while keeping it above the interactive retained-cache ceiling.
- 2026-10-27 01:01:13 UTC - Focused RPC integration test passed; reviewed the diff and finalized this report.

## Implementation Details

- [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) now publishes imported instructions with the primary artifact ID and the same `sleigh` / `primary-binary` owner as the bootstrap Listing publication. Existing `replace_producer_scope` semantics replace the temporary seed rows, leaving one active Listing source.
- [`runtime/storage/sqlite_listing_query.cppm`](../runtime/storage/sqlite_listing_query.cppm) now allows an interactive Listing read that cannot enter the retained cache to make a bounded transient reservation after normal admission and retries. The scope is not inserted into the LRU, and its lease is released with the query. This is limited to one scope and up to 200 ms of additional retry delay; category and total process cache caps still apply.
- [`runtime/rpc/tests/integration/backend_service_project_tests.cppm`](../runtime/rpc/tests/integration/backend_service_project_tests.cppm) now checks that active instruction rows equal the imported count and that `workspace/load`, `listing/resolvePosition`, and `listing/range` return unique instruction addresses while the shared cache is above the normal retained interactive share.
- The cache fallback adds no persistent data and retains no extra scope after the RPC. Under the 200,000-function / 10-million-instruction planning baseline, it adds no project-wide scan or unbounded RAM structure; its additional working set is one requested scope and remains inside the existing 256 MiB shared cache cap.

## Problems and Resolutions

- Tempo correlated the requested operation to trace `b5f9880ca36ee9d6a4428892d6bafacc`; the failing RPC was `listing/range`. Grafana showed two active publications for the same address scope. The importer used a hash-derived module ID with producer `project-migrator` and candidate `migrated-primary`, while normal project opening publishes the primary-binary seed with producer `sleigh` and candidate `primary-binary`. Their different owners prevented replacement. Publishing GZF data under the canonical owner removes the bootstrap candidate.
- The same trace's `listing/range` handler failed after about 313 ms. Loki recorded `Listing scope admission exceeded the shared cache budget`: a 27,321,348-byte requested scope, 12 interactive admission retries, and about 309 ms spent waiting. The Listing query had no transient fallback when retained caches occupied the interactive share. The bounded transient admission addresses this failure without exceeding the shared cap or retaining the scope.
- The screenshot banner showed operation `op_4ced6df7-ef45-43d8-b670-95bf9b0b5452`, distinct from the explicitly requested ID. No Loki logs or Tempo trace for the screenshot ID were found in the inspected two-hour window, so it could not be correlated to the requested trace.
- The first regression run failed in its synthetic pressure setup, not in deduplication: 235 MiB of reserved cache left about 21 MiB available, below the 26,255,584-byte section scope requested by `workspace/load`. Reducing pressure to 225 MiB still exceeds the 224 MiB retained interactive ceiling and leaves enough bounded transient capacity. The corrected run passed.
- Grafana's initial 24-hour Loki query hit the service cost guardrail; investigation was narrowed to the relevant recent window and operation ID.

## Validation

- `CMAKE_BUILD_PARALLEL_LEVEL=4 .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationUsesCanonicalEntityAndListingProjections` - first run failed after 21.25 seconds because the test's 235 MiB pressure target left too little room for the second Listing scope. The exact instruction count assertion had passed. Build/test command duration was about 2 minutes 54 seconds.
- Re-ran the same focused command after reducing the pressure target to 225 MiB. Build succeeded; CTest passed all 3 selected executables. The RPC executable ran the matching case and passed in 22.98 seconds; the two patch SDK executables had zero matching cases. Command duration was about 1 minute 55 seconds.
- `git diff --check` and `git diff --cached --check` passed. Git printed only LF-to-CRLF working-copy notices.
- CMake/Ninja emitted non-fatal module-location disagreement diagnostics for `analyzer_pdb_universal` and `analyzer_demangler_microsoft`; the build continued and exited successfully.
- No E2E or full backend suite was run. The focused migration/RPC integration test covers duplicate publication, position lookup, bounded Listing rows, and the cache-pressure failure path.

## Performance and Process Reflection

- Wall-clock duration from report creation through final validation: about 15 minutes 46 seconds (2026-10-27 00:45:27-01:01:13 UTC).
- Estimated effort: about 5 minutes investigating Grafana and ownership, 2 minutes editing, 4 minutes 49 seconds in the two build/test commands, and 3 minutes reviewing results and updating this report. Test durations are measured above; command durations are estimates from process start/end times.
- The focused command ran twice. The first attempt exposed an overly aggressive test pressure target; changing only that target made the second run pass. No full suite was repeated, and no parallel agents or worktree conflicts occurred.
- `build.bat rpc --test` was the narrowest available build/test workflow for the changed C++ RPC/storage dependencies. For future cache-pressure tests, calculate headroom against the largest requested scope before choosing synthetic pressure to avoid a predictable fixture-boundary rebuild.

## Final Outcome

- Fixed the duplicate migrated Listing source and the correlated cache-admission failure path, with focused regression coverage passing.
- The screenshot's separate operation ID could not be correlated because Grafana had no matching trace/logs in the inspected window. The requested operation was identified and its failure path is covered by the focused test.
- The full backend suite, E2E suite, and a live VS Code launch were intentionally not run. No commit was made.
