# GZF Migration Failure: Dirty Listing Rank Scope

## Task Statement

Investigate and fix the GZF migration failure shown in the user's screenshot. The migration reaches 50% after importing entity families, then reports that the event batch was committed to history but the live projection remains at its prior revision because the dirty Listing rank scope is malformed. Trace the failure to its source, preserve event-history and projection consistency, add focused regression coverage, and validate the fix without running e2e tests. After fixing it, launch the real migration frontend session so the user can use it.

The attached screenshot shows the migration progress dialog at 50%; type headers (189), symbols (4,828), source locations (3,429), source files (102), bookmarks (19), relocations (776), and enumeration values (1,675) are already complete. The displayed error is: “The event batch is committed to history, but the live projection is still at its prior revision: Dirty Listing rank scope is malformed.”

## Execution Timeline

- 2026-10-27 00:36:11 UTC — Started investigation from the failed migration dialog; inspected the SQLite rank-scope reducer, migration event projection path, and the existing RPC/runtime tests.
- Correlated the prior failed run with Grafana: migration operation `op_3ddb0df6-595f-429d-80cf-f6816d1efeb6`, trace `42ad79599efdb61d78d105c75cee8af5`. The projection batch failed while rebuilding Listing scope row counts.
- Corrected missing-address symbol persistence and Listing count parity, then added focused regression coverage. A later live run exposed a bounded-cache admission failure in `listing/info`; changed temporary section-scope reads to use transient cache admission.
- Built and ran focused runtime and RPC integration checks, then launched the real migration frontend. The final live migration completed and bounded Listing requests succeeded.

## Implementation Details

- [`runtime/storage/sqlite_projection_store.cppm`](../runtime/storage/sqlite_projection_store.cppm): persist absent symbol addresses as SQL `NULL` with `NULLIF(?, '')`. GZF namespace and similar symbols can have no address; an empty text address had been treated as a real address by Listing dirty-scope triggers and generated a malformed scope with an empty address space. Also align persisted Listing row counts with the interactive Listing visibility rules for non-executable instruction intervals and function-entry symbols.
- [`runtime/projections/software_model_projection.cppm`](../runtime/projections/software_model_projection.cppm): capture function entry addresses before moving function snapshots into Listing rows, then use a sorted bounded vector for entry lookup. The previous code searched moved-from function objects, so its rendered Listing rows could disagree with the persisted rank. Make temporary PE section boundary reads use `bounded_transient` cache admission; `listing/info` should not retain one-shot boundary scopes or fail when normal interactive cache capacity is occupied.
- [`runtime/storage/sqlite_listing_query.cppm`](../runtime/storage/sqlite_listing_query.cppm): add a bounded scope row-family count query used to report actionable expected/actual counts when rendered rows disagree with persisted Listing rank.
- [`runtime/tests/event_projection_runtime_tests.cppm`](../runtime/tests/event_projection_runtime_tests.cppm): add a regression test proving an unaddressed symbol persists with SQL `NULL` and does not dirty a malformed Listing rank scope.
- [`runtime/rpc/tests/integration/backend_service_project_tests.cppm`](../runtime/rpc/tests/integration/backend_service_project_tests.cppm): exercise `listing/info` under controlled cache pressure and assert migrated Listing content. The existing migration integration test also contains queue/report expectations that currently fail later in the test; details are recorded below.

## Problems and Resolutions

- **Malformed dirty scope:** GZF symbols with no address were serialized as an empty string. SQLite's `address IS NOT NULL` trigger consequently queued a rank scope with `space=""`; the rank reducer correctly rejected it. `NULLIF` now stores the value as SQL `NULL`, so such symbols no longer create bogus dirty Listing work.
- **Persisted rank differed from rendered Listing rows:** the model builder moved function snapshots before checking their entries, and the projection count path did not exactly follow interactive filtering for executable memory. Capture entry addresses before moving and align the projection visibility/count rules.
- **Listing info failed under cache pressure:** temporary section scope rows used retained interactive-cache admission. With generated artifacts and Listing groups occupying most of the shared cache, this one-shot metadata read could not reserve capacity. It now uses the bounded transient reserve and releases temporary rows after use.
- **Focused migration test has a later unresolved failure:** `BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` proceeds through the new cache-pressure setup and `listing/info`, then fails its later queue/report assertions. The queue reports 356 enumerated functions while function reports contain 204 body-backed functions; the test currently asserts equality. It also expects completed `no_code:instruction_exceeds_function_body` tasks for entries `0x14000b400` and `0x14000b420`, but those tasks/history are absent. These assertions are downstream of the repaired rank-scope path and remain unresolved; this report does not claim the entire integration test passes.
- **Build retry:** the first RPC test build failed because Windows' `min` macro expanded `std::min` in a new cache-pressure test. Parenthesizing the function name as `(std::min)` fixed compilation.

## Validation

- Passed focused runtime regression:
  `.\build.bat runtime --test '--gtest_filter=RuntimeInfrastructureTest.SqliteProjectionTreatsUnaddressedSymbolsAsNullAddresses'`
  The focused CTest case passed in 0.86 s; build and command wall time was approximately 44 s.
- Ran the GZF migration integration test:
  `.\build.bat rpc --test '--gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive'`
  Compilation passed after the `min` macro correction. The test did not pass: it reached later task queue/no-code expectations and failed on the 356-vs-204 count and missing no-code tasks described above. The cache-pressure and migrated `listing/info` assertions were passed before those later failures.
- Passed focused canonical migration projection test:
  `.\build.bat rpc --test '--gtest_filter=BackendServiceIntegrationTest.ProjectMigrationUsesCanonicalEntityAndListingProjections'`
  All three selected CTest entries passed; the migration RPC test took 21.40 s and the command took 21.45 s after build/relink.
- Passed `git diff --check`.
- Frontend launch succeeded from the sibling VS Code checkout:
  `pnpm run dev:extension:real:migration` (exit code 0). It built the extension/backend and opened the Extension Development Host. A live backend was discovered at `http://127.0.0.1:57361/rpc` (instance `op_e1f04a5fb5b968b3a9243f5d36ce61b3`).
- Live Grafana telemetry for migration operation `op_b926cacc-dd0b-41a7-a9a5-cb2fe869c38b`, trace `36438a4a2ce310e566f6d4e2f4324273`, shows success in about 20.02 s, zero failed projection batches, and 73,228 imported entities. GZF extraction took about 2.92 s. The live `project/status` returned `open` / `ready`; `listing/info` returned 71,622 entries and the bounded `listing/range` request returned section/function/instruction rows successfully.
- The selected backend `.env` contains `RECODE_LOG_LEVEL=TRACE` and TRACE overrides. The migration spans and structured logs were available in Grafana; startup configuration-source confirmation was not captured in this report.
- No e2e tests or full test suites were run, as requested.

## Performance and Process Reflection

- Measured command time totals at least about 6 minutes: focused runtime build/test ~44 s; the initial RPC build attempt ~90 s; the compiled focused GZF integration run ~99 s including ~57 s in the test; canonical integration validation ~21.45 s after build/relink; frontend build/launch ~110 s. Investigation, source edits, telemetry inspection, and manual RPC checks add unmeasured time, so total wall-clock duration is not claimed more precisely.
- The first RPC build attempt was wasted on the Windows `min` macro issue. The CMake module build also performed broad dependency/BMI work (hundreds of build tasks) and emitted non-fatal BMI-location warnings. A smaller focused build target or an earlier compile-only check for the new test would have shortened feedback.
- Focused tests were used instead of full backend/frontend suites because the task concerns SQLite projection and migration. The migration integration test was run once after the fix and its remaining assertions are reported rather than hidden. No agents, parallel worktrees, or merge conflicts were involved.

## Final Outcome

- The screenshot's malformed Listing rank failure is fixed at its cause: unaddressed GZF symbols no longer create empty-address dirty scopes. Rank generation follows the same visibility rules as rendered Listing rows, and transient section reads work under bounded cache pressure.
- The real migration frontend is running, and a fresh migration plus live `project/status`, `listing/info`, and bounded `listing/range` checks succeeded.
- Remaining: resolve the separate downstream task-queue/no-code assertions in `ProjectMigrationImportsTheGhidraGzfArchive`; the focused migration test is therefore not fully green. Full suites and e2e were intentionally not run.
