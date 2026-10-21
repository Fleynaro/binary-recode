# SQLite mmap and in-memory projection modes

## Task Statement

Add a separate environment variable that enables SQLite memory-mapped I/O and make it enabled by default. Redefine `RECODE_SQLITE_RAM_MODE` to select a SQLite projection held fully in memory, disabled by default. Implement both modes in `backend/runtime`, keep their behavior distinct, and document the settings.

## Execution Timeline

- 2026-10-20 23:07:38 UTC - Began the task and created this report before investigation.
- 2026-10-20 23:14 UTC — Traced projection writers, live readers, and revision-pinned snapshots. Chose one named shared `mode=memory` SQLite database per projection, with a reader/writer gate because this mode has no WAL snapshot isolation.
- 2026-10-20 23:20 UTC — Implemented independent startup settings, the shared in-memory database location, query-only readers, writer synchronization, and startup telemetry.
- 2026-10-20 23:24 UTC — Updated runtime, RPC, project, test, and environment-variable documentation; added configuration, mmap, and in-memory connection tests.
- 2026-10-20 23:26 UTC — The first runtime build succeeded, but one new test found that `PRAGMA mmap_size` has no scalar result for the memory database. Updated settings readback and made disabled mmap explicitly request a zero mapping limit.
- 2026-10-20 23:29 UTC — Focused SQLite runtime tests passed. Extended read-only opens to preserve explicit mmap limits and avoided applying a smaller reader cache limit to the shared in-memory page cache.
- 2026-10-20 23:31-23:38 UTC - Built the RPC backend and ran its filtered project lifecycle test. CMake emitted transient analyzer module BMI location disagreements during dependency scanning; Ninja continued, compiled those modules, linked successfully, and all selected CTest targets passed. Rebuilt after correcting the telemetry result category for default settings; that build also succeeded.
- 2026-10-20 23:40 UTC - Completed the final report update and whitespace/status review.

## Implementation Details

- [`runtime/storage/sqlite_runtime_configuration.cppm`](../runtime/storage/sqlite_runtime_configuration.cppm) resolves `RECODE_SQLITE_MMAP_ENABLED` (default enabled) and `RECODE_SQLITE_RAM_MODE` (default disabled) independently. Both support process, executable-adjacent `.env`, and working-directory `.env` precedence, accepted boolean spellings, and invalid-value fallback.
- [`runtime/storage/sqlite_connection.cppm`](../runtime/storage/sqlite_connection.cppm) enables SQLite mmap for file-backed writer and reader connections by default and applies explicit mmap overrides consistently. RAM mode creates a unique shared in-memory database, keeps temporary structures in memory, and gives readers query-only handles. A shared gate allows concurrent readers and holds writes until memory readers release their pinned connections. In-memory settings readback reports mmap as zero because that PRAGMA has no row for this database type.
- [`runtime/storage/sqlite_projection_store.cppm`](../runtime/storage/sqlite_projection_store.cppm) uses one stable memory database location for all projection readers and the writer, skips file deletion/checkpoint operations for the volatile database, and records selected storage mode in spans.
- [`runtime/storage/sqlite_reference_query.cppm`](../runtime/storage/sqlite_reference_query.cppm), [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm), [`runtime/project/project_manager.cppm`](../runtime/project/project_manager.cppm), [`runtime/project/runtime_core.cppm`](../runtime/project/runtime_core.cppm), [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm), and [`runtime/rpc/main.cpp`](../runtime/rpc/main.cpp) carry startup settings through backend construction into each project.
- [`runtime/tests/sqlite_ram_mode_tests.cppm`](../runtime/tests/sqlite_ram_mode_tests.cppm) covers configuration precedence/defaults, file-backed mmap behavior, shared in-memory reads, writer blocking behind a pinned reader, query-only enforcement, and memory database lifetime.
- Updated [`AGENTS.md`](../AGENTS.md), [`runtime/rpc/API.md`](../runtime/rpc/API.md), [`runtime/storage/README.md`](../runtime/storage/README.md), [`runtime/project/README.md`](../runtime/project/README.md), [`runtime/tests/README.md`](../runtime/tests/README.md), and [`tests/storage_scaling/README.md`](../tests/storage_scaling/README.md). The docs state that the event log and immutable object files remain on disk and the SQLite projection is rebuilt after restart.

## Problems and Resolutions

- The initial runtime test run failed in `SqliteMemoryProjectionTest.SharesRowsAndWaitsForPinnedReaderBeforeWriting`: SQLite returned no scalar row for `PRAGMA mmap_size` on the in-memory database, which the generic settings reader treated as an error. The settings reader now reports zero mmap for in-memory databases; the focused tests pass.
- A first combined Git inspection command used `&&`, which this PowerShell version does not accept. The shell rejected the command before running it; subsequent inspections ran as separate PowerShell statements.
- The first RPC test build printed CMake "Disagreement of the location" diagnostics for the `analyzer_pdb_universal` and `analyzer_demangler_microsoft` module BMI files during dependency scanning. The build continued, compiled both modules, linked the backend and RPC tests, and exited successfully. A later RPC build also succeeded. No source-level root cause was established.
- Switching the build wrapper between `--test` and no-test RPC configurations caused an additional dependency reconfiguration/rebuild. The final required target build nevertheless completed successfully.

## Validation

- `cmd /c build.bat runtime --test` - completed compilation, then ran the full runtime executable (110 tests): 108 passed, one intentionally skipped, and the new memory test failed on the mmap settings readback described above. Wall time was about 60 seconds; CTest reported 16.41 seconds for the test executable.
- `cmd /c build.bat runtime --test --gtest_filter=SqliteRuntimeConfigurationTest.*:SqliteMmapConnectionTest.*:SqliteMemoryProjectionTest.*` - passed after the first fix (one CTest target, 0.16 seconds reported by CTest; about 56 seconds including reconfiguration and compilation).
- The same focused runtime command was run again after propagating explicit mmap limits to readers and adjusting memory reader cache policy - passed (one CTest target, 0.22 seconds reported by CTest; about 66 seconds including compilation).
- `cmd /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectLifecycleAndWorkspaceInitialization` - passed. CTest ran the selected RPC test plus the two patch SDK test targets; all three passed, with the RPC test taking 11.10 seconds and total CTest time 11.61 seconds. The full command took about 148 seconds including the RPC dependency build.
- `cmd /c build.bat rpc` - succeeded after the final telemetry adjustment; compile-only, about 99 seconds.
- `git diff --check` - exit code 0. Git reported expected working-tree line-ending normalization warnings for the two new `.cppm` files; no whitespace errors were reported.
- No full-project build, formatting, static analysis, or performance benchmark was run. The runtime and RPC modes cover the changed targets; no empirical speedup is claimed.

## Performance and Process Reflection

- Total wall-clock duration was approximately 33 minutes 11 seconds, from 23:07:38 to 23:40:49 UTC. The five build/test commands occupied approximately 7 minutes 10 seconds in aggregate; the remaining approximately 26 minutes covered investigation, edits, diff review, report writing, and tool handoffs. Active editing time was not separately instrumented.
- The initial runtime build/test command ran once and took about 60 seconds. It compiled the focused runtime target but initially ran the full runtime GoogleTest executable because no filter had yet been supplied. That executable took 16.41 seconds and exposed the missing in-memory PRAGMA case.
- The focused runtime command ran twice, taking approximately 56 and 66 seconds including dependency compilation; their CTest executions took 0.16 and 0.22 seconds. Repeating the focused check after the final connection API adjustment was useful because it changed read-only connection setup.
- The RPC test build took about 148 seconds and ran three CTest targets. The final compile-only RPC rebuild took about 99 seconds because changing the wrapper's test configuration triggered broad dependency regeneration. Keeping the same `--test` setting for the final filtered build would have avoided that reconfiguration.
- One shell syntax retry cost less than one second. The CMake BMI diagnostic did not cause a failed build or require a clean rebuild. No agent, worktree, merge, or rebase conflicts occurred.
- For a similar task, identify the GoogleTest filter before the first runtime run and keep the same build-wrapper test mode across incremental builds. That would avoid the full initial test run and the extra RPC configuration rebuild.

## Final Outcome

Implemented both independent SQLite modes and documented their defaults and trade-offs. File-backed projection reads request mmap by default; `RECODE_SQLITE_MMAP_ENABLED=0` disables it. `RECODE_SQLITE_RAM_MODE=1` keeps the SQLite projection in a process-local in-memory database; the authoritative event log and immutable objects remain on disk, so the projection is replayed after backend restart. Memory mode uses SQLite's `MEMORY` journal and makes projection writes wait for pinned memory readers. The focused runtime tests and RPC project lifecycle validation pass. No performance benchmark was run, so the change makes no quantified speedup claim.
