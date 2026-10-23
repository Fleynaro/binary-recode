# Decompile Functions in Migrated Projects

## Task Statement

After opening a migrated GZF project in VS Code, the Listing is populated but loading a selected function's decompiled source fails with an operation ID. The user expects migrated functions and related project entities to use the existing decompilation and source-generation flow so the selected function's source and dependent views become available. Diagnose the failure across migration, project initialization, RPC, and decompiler data flow; implement the required behavior and regression coverage; preserve the compact migration event history and normal project semantics; and run focused validation.

The user attached a screenshot showing a populated Listing with named function headers marked [unknown] and the banner Unable to load decompiled source with operation ID op_035126a0-31cf-455d-a342-0274c0369e81.

## Execution Timeline

- 2026-10-21 12:40 UTC — Started the investigation in the paired migration worktree and created this report.
- 2026-10-21 12:40–13:05 UTC — Traced the failed operation through the RPC flow and correlated it with backend telemetry. The failure occurred in project.decompile.prepare because neither a canonical function row nor a native decompiler context existed for the migrated project.
- 2026-10-21 13:05–13:25 UTC — Implemented PE/memory reconstruction for migrated projects, snapshot-aware decompilation calls, and initial/reopened-project integration assertions.
- 2026-10-21 13:25–13:36 UTC — Repeated the focused RPC integration test. It exposed a bad test assertion that looked for project.state even though project/create returns state at the top level; corrected the assertion and confirmed initial and reopened decompilation.
- 2026-10-21 13:36–13:40 UTC — Removed temporary diagnostics, reviewed comments and diff, completed the focused RPC build/test successfully, and finalized this execution report.
- 2026-10-21 13:40–13:48 UTC — Reviewed the project module layout and attempted to extract the memory adapter into a dedicated C++ module. A clean and repeated incremental MSVC build hit an internal compiler error in project_session.cppm.
- 2026-10-21 13:48–14:00 UTC — Reverted the extraction after confirming the compiler error persisted with serial compilation. Restored the adapter as a private session helper and reran the focused RPC build/test successfully after CMake regenerated the target graph.
- 2026-10-21 14:00-14:04 UTC — Kept the adapter private in the session module's detail namespace, completed a final incremental build/test, and reconciled the report with the final validation counts.

## Implementation Details

- Added ProjectMemoryOverlaySegment to [project_config.cppm](../runtime/project/project_config.cppm) as a runtime-neutral value for saved initialized memory.
- Added a layered memory provider and ProjectSession::initialize_migration_decompiler in [project_session.cppm](../runtime/project/project_session.cppm). It keeps the PE loader's mapped-region metadata while using imported Ghidra memory bytes where they overlap the image. It also installs the matching bundled x86 or x86-64 Sleigh decoder and decompiler without emitting per-function or per-instruction events.
- Added bounded hexadecimal decoding, validation of migration memory pages, and reconstruction of .recode/runtime/migration-primary.exe from the common memory_file_bytes migration entity in [backend_service.cppm](../runtime/rpc/backend_service.cppm). Native context is initialized after import and when a migrated project is reopened. A project remains open with a diagnostic if the imported artifact cannot initialize native decompilation.
- Updated [project_facade.cppm](../runtime/api/project_facade.cppm), [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm), [functions.cppm](../runtime/rpc/service/functions.cppm), and [mutations.cppm](../runtime/rpc/service/source/mutations.cppm) to pass immutable FunctionSnapshot values through interactive and batch decompilation. This supplies the imported function body when the compact migration event does not create a canonical per-function row.
- Kept imported functions available to ordinary global function search and asserted empty-query and ID-query behavior in [search.cppm](../runtime/rpc/service/search.cppm) and the migration integration test.
- Extended [backend_service_project_tests.cppm](../runtime/rpc/tests/integration/backend_service_project_tests.cppm) to decompile a named imported function immediately after migration, close the project, reopen it through a new backend instance, and decompile that function again. Existing checks continue to verify the compact event history and imported entity counts.
- Updated [project_tests.cppm](../runtime/project/tests/project_tests.cppm) for the snapshot-based batch decompilation interface.
- Updated [README.md](../runtime/project/README.md) to document the migration memory DTO, session adapter, facade boundary, and regression coverage.

## Problems and Resolutions

- **Migrated projects had no native decompiler context.** Their primary input path is the .gzf archive, so ordinary PE loading was skipped. The migration event stores normalized entities compactly, and those entities do not populate the normal event-backed function index. This left both the PE memory provider and decoder unset. The runtime now reconstructs the saved executable and initialized memory, installs native services, and passes the selected imported function snapshot into decompilation.
- **An integration assertion initially threw invalid map<K, T> key.** The test treated project/create as if it returned a nested project.state; its actual response exposes state at the top level. The assertion now follows the existing RPC response contract, and the test verifies the reopened decompilation result itself.
- **The new overlay DTO was initially not visible to the RPC module.** It was moved from the session implementation module to exported project_config.cppm, where both the project facade and RPC layer can import it.
- **A separate module for the memory adapter triggered an MSVC internal compiler error.** Clean, incremental, and single-job builds all failed with C1001 in the large project session module after importing the adapter module. The adapter was restored as an internal ProjectSession helper; this avoids the compiler failure while keeping the provider private to the session.
- **Incremental module scanning repeatedly printed CMake BMI location disagreements for the PDB analyzer modules.** Ninja continued through compilation and linking; the final focused build and tests exited successfully. These diagnostics are recorded as build-graph/tooling noise rather than a code failure.
- **A broad build.bat rpc --test attempt made no useful progress for about three minutes.** It was interrupted and replaced with the repository's supported focused GoogleTest filter. The broad run was not counted as a passing validation.

## Validation

| Command or check | Runs | Result and duration |
|---|---:|---|
| build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive, CTest executions | 11 | Six passed (runtime RPC test durations: 14.80 s, 9.98 s, 17.08 s, 10.62 s, 13.67 s, and final 10.00 s); five failed while diagnosing the test's incorrect reopened-project response assertion (13.45 s, 28.14 s, 9.42 s, 35.05 s, and 14.14 s). The final run passed; selected CTest entries took 10.05 s total. |
| Focused RPC build attempts that stopped before CTest, including build.bat rpc --clean --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive | 5 | MSVC C1001 at project_session.cppm after trying to import the separate memory-provider module. Reverting the extraction resolved it; the subsequent final incremental build/test passed. |
| Final successful focused RPC build after making the adapter private | 1 | Rebuilt the affected project and RPC module graph in about 95 seconds; recode_runtime_rpc_tests took 10.00 s. |
| build.bat project --test --gtest_filter=ProjectRuntimeTest.RealExecutableCompletesNativePipeline | 1 | Passed; recode_project_tests took 3.58 s. |
| git diff --check | Final check | Passed with no whitespace errors. |
| build.bat rpc --test | 1 | Interrupted after about three minutes without useful test-suite progress; not a validation pass. |

The focused RPC wrapper also ran its two small patch SDK dependency tests; both passed in the final run. Formatting/static-analysis tools and the full project suite were not run, consistent with the repository instructions and the focused scope.

## Performance and Process Reflection

- Total wall-clock duration was approximately 84 minutes, from 12:40:08 UTC to 14:04 UTC.
- Estimated time allocation: about 25 minutes investigating telemetry, migration storage, and project/decompiler call paths; 26 minutes editing and reviewing; 16 minutes in focused builds and tests; and 17 minutes waiting on compilation, test processes, and tool output. These are estimates from command timings and the task timeline.
- Eleven focused migration tests reached CTest: six passed and five exposed the test assertion issue before it was corrected. Five additional build attempts stopped before CTest with the reproducible MSVC C1001; extracting the helper was reverted before the successful final builds/tests.
- The final successful incremental rebuild after the private-namespace adjustment took about 95 seconds; the migration integration test took 10.00 seconds.
- The one broad RPC run consumed about three minutes before interruption. Narrowing to the migration test avoided repeating that delay.
- No parallel agents, worktree conflicts, rebases, or duplicated edits occurred. The task changed backend files only; the frontend checkout was not modified or relaunched.
- A similar task would be faster by checking the response contract immediately when adding reopen assertions and by retaining the focused-test filter from the first run. The separate-module extraction was abandoned after repeatable compiler crashes; future module-boundary changes should be tested with the supported compiler before investing in a clean rebuild. Temporary stage markers were removed after diagnosis.

## Final Outcome

Migrated GZF projects with a supported x86 or x86-64 PE image and preserved File Bytes/memory entities now initialize native decoder and decompiler services after import and after reopening. Decompilation uses imported function snapshots when no event-backed function row exists, so the normal decompiler RPC can return source for selected migrated functions. The regression test proves this both immediately after migration and after reopening, while retaining the compact migration event. Other executable architectures still require a matching configured Sleigh specification; imported projects remain open and expose a diagnostic when native setup is unavailable.
