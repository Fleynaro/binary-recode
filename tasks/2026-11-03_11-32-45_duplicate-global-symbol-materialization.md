# Execution Report: Duplicate Global Symbol Materialization

## Task Statement

Investigate why the migration flow can materialize multiple global declarations in generated `.h` files for one physical variable. The user runs `dev:extension:real:migration` from the frontend and reported `engine_state` appearing twice, under `Symbols:306` and `export-26`. Fix this for all equivalent duplicate globals and add an appropriate regression test.

The user attached a screenshot showing the ReCode listing at `0x140017AB4` with `engine_state = 0`; `default_0001.h` contains both `extern uint4 engine_state;` under `Symbols:306` and `extern uint1 engine_state[1];` under `export-26`.

## Execution Timeline

- 2026-11-03 11:32:45 UTC — Started the task and created this report before investigation.
- About 11:34 UTC — Confirmed the frontend checkout is `C:\RE\re-vscode`; the necessary change belongs to backend global-header generation.
- About 11:41 UTC — Traced the duplicate to the global inventory being keyed by durable symbol ID. The imported GZF Data symbol and same-address PE export therefore survived as separate declarations and memberships. Confirmed the generated-global manifest can invalidate headers by renderer schema.
- About 11:41–11:44 UTC — Implemented alias grouping by address space, address, namespace, and name; made typed project data outrank untyped export fallback; normalized old default-shard memberships; bumped the global-header schema; added a migration regression assertion and module documentation.
- About 11:42–11:52 UTC — Ran the focused migration test through `build.bat rpc --test`; CMake regenerated and rebuilt the RPC test target, then CTest passed all three registered targets.
- 2026-11-03 11:54 UTC — Ran the adjacent Global Search/source-file ownership test, checked the final diff and disk space, and completed this report.

## Implementation Details

- [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm) now groups generated globals with the same namespace/name/address key and maps duplicate IDs to one canonical ID. A project symbol with an explicit data type is preferred; primary and source-priority ranks break ties. If no project symbol is available, the largest known extent is preferred. Only canonical IDs receive default shard declaration memberships. Existing memberships are rewritten and duplicates removed during source generation. The global header manifest schema is now 6 so headers produced by the old renderer are refreshed.
- [backend_service_project_tests.cppm](../runtime/rpc/tests/integration/backend_service_project_tests.cppm) extends `ProjectMigrationImportsTheGhidraGzfArchive`: it requires exactly one `extern` declaration containing `engine_state`, requires the typed `uint4 engine_state` declaration to win, and checks manifest schema 6.
- [source/README.md](../runtime/rpc/service/source/README.md) documents alias grouping and canonical type precedence. [integration/README.md](../runtime/rpc/tests/integration/README.md) records the migration regression coverage.
- The merge retains project symbol identities in the generated-symbol inventory while assigning one declaration owner per duplicate group. The added candidate sort is `O(G log G)` for `G` collected globals. It keeps an 8-byte pointer per candidate (about 4 MiB at 500,000 candidates) plus duplicate-only group and alias structures. At an extreme 500,000-candidate case composed of 250,000 duplicate pairs, the temporary group and alias structures could add roughly 60–75 MiB at peak; this is an estimate based on typical 64-bit MSVC container overhead, not a measured maximum. Typical costs depend on the actual duplicate count. No new persistent index or project-wide database scan was added; corrected memberships and the existing manifest remain the persistent state.

## Problems and Resolutions

- An early inspection looked for `CMakeLists.txt` under `runtime/rpc/tests/integration`; the file is at the parent test directory. Corrected the path; no implementation work was blocked.
- One exploratory `rg` command included a nonexistent `runtime/services` path and returned a path error. The relevant builder references were then located under `runtime/rpc/service`.
- The Windows command runner returned the long build as a session after its 30-second maximum yield. Resumed that single build session until completion; no build or test failure occurred.
- The build printed existing MSVC C4251 and D9025 warnings. The changed source and test module compiled and the targets linked successfully.

## Validation

- `CMAKE_BUILD_PARALLEL_LEVEL=2`, `CTEST_PARALLEL_LEVEL=1`; command: `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` — passed. The command took about 10 minutes 10 seconds including CMake regeneration/rebuild. The changed `backend_source_rpc.cppm` and migration test module compiled; CTest passed 3/3 registered targets, including the filtered RPC integration test. The RPC executable test took 22.36 seconds; CTest took 22.91 seconds total.
- `build/runtime/rpc/tests/recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.GlobalSearchReturnsStableEntityCategories` — passed. One test ran; test case duration was 1.219 seconds and the executable reported 2.477 seconds total. This checks that the normal global search result still resolves to a generated-file owner.
- `git diff --check` — passed three times. Git reported only the repository's LF-to-CRLF working-copy notices.
- Free space on `C:` was about 21.0 GB before the build and 20.2 GB afterward. No task-generated large temporary output was deleted; the remaining build tree is project build state and was preserved.
- No representative 500,000-global benchmark was available. The measured test covers the real GZF migration fixture and the duplicate `engine_state` declaration, not the large-binary planning baseline or a standalone `source/tree` latency benchmark.

## Performance and Process Reflection

- Total elapsed wall time: about 21 minutes 37 seconds, from 11:32:45 to 11:54:22 UTC.
- Approximate phase time: investigation 7 minutes, editing 3 minutes, build/rebuild and waiting 10 minutes 10 seconds, final focused validation and report 1 minute 30 seconds. These are rounded estimates; transitions overlap by about a minute.
- The build/test command ran once. CMake regeneration caused a broad rebuild, so a small compile-only check was not available. The focused GZF test was selected to cover the reported migration scenario; the adjacent Global Search test was run once afterward for source ownership coverage. No full RPC test suite was run.
- Two harmless inspection path mistakes cost under a second each. The build runner's 30-second yield limit added interaction overhead while the one build session continued; this is included in the build/wait estimate.
- No agents, worktrees, rebases, blocked files, or duplicated implementation work were involved.
- For a similar task, checking the generated-source migration path and the exact test target before browsing surrounding modules would avoid the two path mistakes. A reusable large-project fixture would make the added `O(G log G)` grouping cost and peak memory measurable rather than estimated.

## Final Outcome

Duplicate globals sharing the same address space, address, namespace, and name now produce one declaration across generated default global shards. The typed GZF project symbol wins over the one-byte PE export fallback for `engine_state`. The migration regression and adjacent Global Search ownership test pass.

The large-binary latency and peak-memory estimates remain unmeasured because no 500,000-global fixture was available. No frontend files changed; the backend migration flow is the only affected area.
