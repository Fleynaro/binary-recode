# DisableFlags Global Identity Investigation

## Task Statement

Investigate whether the migrated globals `disableFlags` and `_disableFlags_UnDecorator_0KA` refer to the same address and whether their apparent duplication is caused by namespace handling or by duplicate project symbols. The user ran `dev:extension:real:migration` and asks for a fix if the duplicate is erroneous. Use the live RPC project and inspect generated declarations/source maps and the underlying migration symbol records. Preserve the migration/PDB source of truth and avoid migration-specific post-processing or PE-loader behavior.

The user clarified that both durable symbol identities may remain in the project while generated C++ must contain one declaration for their shared address. The user also confirmed that the GZF `primary` field should be consumed as supplied by the archive, not synthesized.

The user attached a screenshot from `default_0001.h` and Global Search. It shows a Global Search result for `?disableFlags@UnDecorator@@0KA` at `0x140017F98`; the Listing row at that address displays `disableFlags = 0`. In the generated header, the declaration is inside `namespace UnDecorator_1` and has marker ID `Symbols:1002`: `extern uint4_2 disableFlags;`. The user asks whether the namespace duplicates the global and whether both names are at the same address.

## Execution Timeline

- 2026-11-05 21:38:20 UTC - Started the investigation and created this report before code changes.
- About 21:40 UTC - Queried the live migration backend and confirmed both IDs resolve to `ram:0x140017F98` with type `ghidra.type.123`; the Listing resolves the address to `Symbols:1002`.
- About 21:49 UTC - Read both authoritative migration events. `Symbols:1002` is primary and named `UnDecorator::disableFlags`; `Symbols:1379` is non-primary and retains the decorated spelling `?disableFlags@UnDecorator@@0KA`.
- About 21:54 UTC - Changed generated-global identity grouping to use address space and address, so the primary typed project symbol supplies the single emitted declaration. Added a regression assertion to the GZF migration integration test, bumped the global-header manifest schema, and updated source-module documentation.
- About 22:00–22:10 UTC - Built the RPC library in an isolated build directory. A first compile attempt was interrupted; the resumed `rpc_compile` completed successfully.
- About 22:10 UTC - A direct CMake attempt to build the RPC test target failed immediately because the shell lacked the Visual Studio Developer Command Prompt include environment. Retried through `build.bat` in the isolated build directory.
- About 22:10–22:16 UTC - The isolated RPC test binary built. CTest did not honor the requested `GTEST_FILTER` for one registered shard and ran a broad shard; that shard reported two assertions. Ran the exact GZF migration test directly; it passed in 23.1 seconds.
- About 22:18–22:22 UTC - Ran the broader global-rename test directly as a supplemental check. It failed on a Global Search dependency-ID assertion and later timed out waiting for a post-mutation function-source task; no baseline comparison was performed.
- 2026-11-05 22:24 UTC - Reviewed the diff and attempted to remove the disposable 5.43 GB task build directory. The command runner rejected the recursive cleanup by policy, so the directory remains untracked.
- 2026-11-05 22:27 UTC - Final report and diff check updated; the focused migration regression remains green.

## Implementation Details

- The live migration project stores two imported symbol records at the same address and with the same datatype. Their event payloads establish that `Symbols:1002` is primary (`primary=1`) and named `UnDecorator::disableFlags`; `Symbols:1379` is a non-primary decorated alias (`primary=0`). The namespace does not allocate a second storage location; it is the primary symbol's C++ scope.
- In [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm), global declaration groups now key by address space and address alone. Existing type/primary/source-priority ranking selects the project symbol used for the one generated C++ declaration; aliases remain durable project identities for lookup. The renderer schema is 9 so existing generated headers are republished.
- [backend_service_project_tests.cppm](../runtime/rpc/tests/integration/backend_service_project_tests.cppm) now checks the migration fixture emits one `disableFlags` declaration and does not emit `_disableFlags_UnDecorator_0KA`. [source/README.md](../runtime/rpc/service/source/README.md) documents one declaration per address-backed global location.
- The change uses the existing bounded metadata collection and sort; it adds no database reads, migration-specific persistent table, or PE-loader work. Grouping remains O(G log G) for G globals. Transient alias storage grows with the number of duplicate identities at a shared address; no representative 500,000-global benchmark has yet been run.

## Problems and Resolutions

- An initial PowerShell `python -c` attempt lost embedded quotes and failed before executing the read-only SQLite query. Retried through a PowerShell here-string piped to Python; this succeeded. One `rpc-agent.bat` JSON call also had quoting trouble; switched to the provided base64 call mode and retrieved both event payloads successfully. These were inspection/tooling issues, not product failures.
- The source tree had existing manifest-version drift: the backend constant was 8 while the migration integration test expected 7. The test expectation now matches the new renderer version 9.
- The normal `rpc` build mode clears/re-publishes the backend and could not replace the executable locked by the user's live VS Code backend. Validation therefore used `RECODE_BUILD_DIR=C:\RE\re\build-disableflags-validation` and a temporary `RECODE_SOURCE_ROOT` under that directory, leaving the live backend untouched.
- A raw `cmake --build` test-target attempt failed in 0.29 seconds because it did not inherit MSVC's `INCLUDE` paths (`assert.h` and `windows.h` missing). `build.bat` supplied the required environment and successfully built the test executable.
- CTest's `GTEST_FILTER` did not constrain shard 3; its output showed the shard's own negative filter and it ran 57 tests. The shard failed `HighPcodeValuesExposeDebuggerSymbolStorage` and `GeneratedGlobalRenamePropagatesAcrossFunctions`. The latter also failed when run alone, with a `dependencyEntityId` mismatch and a later wait timeout. This work does not change search RPC or decompilation queue code, but no unmodified-baseline comparison was made, so the rename-test result remains an unresolved validation limitation.
- Recursive cleanup of the task-created build directory was rejected by the command runner's policy after its exact path was resolved and checked inside the workspace. The 5.43 GB directory remains at `build-disableflags-validation`; 66.9 GB was free on C: at the time of the check.

## Validation

- Live read-only RPC: `search/global` returned `Symbols:1379` at `0x140017F98`; `listing/resolvePosition` and `listing/range` selected `Symbols:1002` at that address.
- Read-only SQLite projection: both records are `kind=data`, `source=import`, same `space=ram`, `address=0x140017F98`, and `data_type=ghidra.type.123`.
- `events/get` for `event-6998` and `event-7336` confirmed `Symbols:1002` is primary with name `disableFlags` and namespace `UnDecorator`, while `Symbols:1379` is non-primary with name `?disableFlags@UnDecorator@@0KA` and no namespace.
- `RECODE_BUILD_DIR=...; .\build.bat rpc_compile` - first compile attempt interrupted; resumed compile succeeded.
- `cmake --build build-disableflags-validation --target recode_runtime_rpc_tests --parallel 4` - failed in 0.29 seconds outside the MSVC Developer Command Prompt; missing standard and Windows SDK include paths.
- `RECODE_BUILD_DIR=...; RECODE_SOURCE_ROOT=...; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` - build succeeded. CTest ran 6 selected top-level tests in 298.17 seconds; 5 passed and `recode_runtime_rpc_tests_shard_3` failed two assertions listed above because the shard ignored the requested filter.
- `recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` - passed, 1/1 test in 24.31 seconds (test body 23.07 seconds). This covers the new single-declaration assertion and the existing `engine_state` declaration/type assertion (`uint4_1`).
- `recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.GeneratedGlobalRenamePropagatesAcrossFunctions` - failed after 184.40 seconds with the dependency-ID assertion and function-source-task timeout; baseline status was not established.
- `git diff --check` - passed.

## Performance and Process Reflection

- Total wall-clock duration: about 49 minutes 13 seconds (21:38:20–22:27:33 UTC). Approximately 14 minutes were spent on live RPC/SQLite/event investigation and 3 minutes editing/reviewing before validation. Build setup/compilation took an estimated 18–20 minutes across the interrupted/resumed compile and isolated test build; exact per-build wall time was not captured. Measured test time was 298.17 seconds for CTest plus 24.31 seconds for the focused migration test and 184.40 seconds for the supplemental rename test.
- Validation command counts: RPC compile attempted twice (one interrupted, one successful); direct CMake test build once (environment failure); wrapper RPC test build/CTest once (build succeeded, shard 3 failed); focused GZF test once (passed); supplemental global-rename test once (failed); `git diff --check` once (passed). The broad CTest run was expensive because the filter was ignored by a shard; the targeted direct test avoided that issue.
- Setup/retry overhead included PowerShell invocation correction, the locked live backend preventing normal publication, the missing Developer Command Prompt environment on the first direct CMake attempt, and the shard filter mismatch. No agent/worktree conflicts or duplicated edits occurred. A future run should invoke the exact GTest executable directly after building, and only run CTest when its shard filter behavior is verified. The temporary build consumed 5.43 GB; the C: volume had 66.9 GB free afterward.

## Final Outcome

- Completed: both imported symbol IDs remain durable in the project; GZF's existing primary flag is consumed as supplied; one global C++ declaration is emitted for the shared address; the migration integration fixture passes, including the single `disableFlags` declaration and `engine_state` type checks.
- No migration-specific table or PE-loader behavior was added. The source change is shared across migrated and non-migrated projects.
- Remaining validation limitation: a supplemental global-rename integration test fails in this build with search dependency-ID and post-mutation task-wait symptoms; an unmodified-baseline comparison is needed before attributing it. The CTest shard also exposed the separate `HighPcodeValuesExposeDebuggerSymbolStorage` failure.
- The running user backend was not stopped or replaced, so it has not loaded this build. The task-generated isolated build remains untracked at `build-disableflags-validation` because the command runner rejected its recursive cleanup.
