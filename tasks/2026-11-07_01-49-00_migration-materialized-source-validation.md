# Migration Workflow and Materialized Source Validation

## Task Statement

Complete the user's four requested validation tasks sequentially in the current worktree, use `runtime/rpc/rpc-agent.bat` for real backend access, and commit each completed task before proceeding.

1. Launch `dev:extension:real:migration`, run `decompile_all_functions`, move 20 function definitions into one `.cpp` file without function declarations, then move 10 globals and 10 types into generated source files. Verify the moves, fix defects, add focused tests, perform any additional entity moves useful for coverage, and commit Task 1.
2. Launch the migration profile, decompile all functions, and run Group Methods for `engine::Entity`, `engine::Ped`, and `engine::Vehicle`. Fix defects, validate with focused tests, and commit Task 2.
3. Launch the migration profile, decompile all functions, and use `sdk/patch/materialized_sources.json.in` to compile `filler_engine_a`, `add`, `scale`, `recursive_score`, `mutual_alpha`, `mutual_beta`, and all headers into an executable. Fix defects, validate with focused tests, and commit Task 3.
4. Run the full backend tests and fix failures, then run frontend unit and integration tests, followed by real E2E tests. Fix failures and commit Task 4.

Preserve compileability, symbol navigation, bounded backend work, disk space, and project documentation requirements. Record commands, outcomes, and remaining limitations. No screenshots accompanied the task.

## Execution Timeline

- 2026-11-07 01:49 UTC - Started the goal and created this report in the current worktree. Confirmed the initial worktree was clean and inspected the RPC, migration, source-location, and Group Methods interfaces.
- 01:49-01:54 UTC - Launched `pnpm run dev:extension:real:migration`; frontend and backend builds succeeded, and the Extension Development Host opened a ready migration project. `taskQueue/startDecompileAll` completed 356/356 body-backed functions in 8.231 seconds.
- 01:52-02:30 UTC - Investigated source ownership and type-file reconciliation. An initial runtime pass moved 20 function definitions, 10 globals, and 10 type bindings. An exploratory `source/collectStructureMethods` call on `engine::Entity` was issued during Task 1 diagnostics; it is not counted for Task 2, which uses a fresh migration project.
- 02:30-03:15 UTC - Added bounded type-file owner reconciliation and regression coverage. Repeated focused RPC builds/tests, fixed compile and runtime test failures, then reached a passing 7-test type-file/layout filter. Closed that backend through `project/close` before rebuilding its locked DLLs.
- 03:15-03:28 UTC - Relaunched the migration profile with the updated backend. `taskQueue/status` confirmed 356/356 completed, zero pending/failed tasks, and current source readiness. Repeated the 20 function-definition moves and removed all 20 declarations; RPC calls took 0.61-1.44 seconds each. `source/file/get` confirmed exactly 20 definition members in the shared `.cpp`.
- 03:28-03:34 UTC - Moved 10 globals into one generated header and 10 types into one generated header. A selected zero-sized array type had no emitted source marker, so it was replaced with a concrete `engine::Entity` type for the final 10-member validation.
- 03:34-03:39 UTC - Runtime validation exposed that `type/file/update` could leave an omitted type in generic source membership after replacing a binding's `typeIds`. Implemented detachment/removal behavior and extended the regression test. The first focused run had 6/7 passing because the assertion expected an absent `fileBinding` property instead of JSON `null`; corrected the assertion.
- 03:39-03:47 UTC - The focused 7-test filter passed. Relaunched the migration profile, waited for initial function indexing, then retried `taskQueue/startDecompileAll`; the second request succeeded and `taskQueue/status` confirmed 356/356 completed.
- 03:47-03:52 UTC - Repeated the 20 function moves and verified canonical `Symbols:*` global markers. Five initially selected globals had unknown zero-sized types and no emitted declarations; returned them to `globals/default.h` and replaced them with five typed RTTI globals. The final globals header had 10 members and 10 markers, with zero matching markers in the default header.
- 03:52-03:55 UTC - Moved 10 types into the destination header, then added one extra function-signature type through `type/file/update`. The target header had 11 members and 11 markers; all 11 markers were absent from the original header.
- 03:55-03:58 UTC - Extended the test to cover adding and removing members through `type/file/update`, formatted only changed C++ ranges, rebuilt the focused target, and reran the 7-test filter successfully. Task 1 runtime checks and focused tests passed; final review and commit follow.

## Implementation Details

- [types.cppm](../runtime/rpc/service/types.cppm) resolves selected types through bounded identity batches, updates exact previous bindings and affected headers, batches generic source ownership writes, and reconciles surviving or emptied old headers. Type-file updates detach omitted members that still belong to the edited binding and remove their generated-source memberships.
- [backend_service_type_file_tests.cppm](../runtime/rpc/tests/integration/backend_service_type_file_tests.cppm) covers moving declarations across headers, updating a binding to add a moved type, detaching a removed member from both type binding and generic file layout, retaining unrelated declarations, and renaming the target header.
- [API.md](../runtime/rpc/API.md) documents complete `typeIds` replacement semantics and expected work proportional to the old/new member sets and affected owners.
- Task 1 runtime destinations are one function `.cpp`, one globals `.h`, and one types `.h`; globals and types remain in declaration headers to keep generated C++ file roles valid. The requested 20 functions are the only members of the `.cpp`, all with role `definition`.
- Task execution report: [this report](2026-11-07_01-49-00_migration-materialized-source-validation.md).

## Problems and Resolutions

- The Computer Use helper failed to activate the migration window on two attempts. Resolution: stopped UI retries and used the real backend through the required RPC agent. The UI command itself has not been invoked.
- A broad `workspace/load` response was truncated by the command output limit. Resolution: used bounded workspace pages, indexed global search, exact `source/file/get`, and `taskQueue/status` requests.
- Initial type-file moves left old generated declarations and used repeated full binding enumeration. Replaced this with exact lookups and bounded selected-member batches, then added a focused regression test.
- A focused RPC build without the Visual Studio developer environment failed to find `<cstdint>`. Resolution: rebuilt under `VsDevCmd.bat`.
- `build.bat rpc --test` could not refresh a backend DLL while the migration host held it open. Resolution: closed the exact project session with RPC, then closed only that session's host process before rebuilding.
- A `type/file/update` validation replaced a binding list while leaving the omitted type in generic membership. Resolution: implemented detachment and membership removal, then tested both adding and removing members through the endpoint.
- Five candidate globals had an imported `unknown` type with size zero and no emitted source declaration. Resolution: restored them to the default header and selected five typed RTTI globals instead. The final requested set has one emitted marker per global.
- A `Start-Process` wrapper attempt did not create its requested logs and exited in 0.3 seconds. Resolution: invoked the finite-timeout build script directly through `cmd.exe`; Ninja completed successfully despite non-fatal CMake dyndep location diagnostics.
- Two PowerShell inspection commands had invalid pipelines after a `foreach` block and failed in about 0.3 seconds each. Corrected the syntax and the exact type metadata queries succeeded.
- Initial `clang-format --dry-run --Werror` checks flagged changed ranges in about 0.2-0.3 seconds. Formatted only the changed C++ ranges; the final focused dry-run checks passed.

## Validation

- `git diff --check` - clean after the final edits.
- `pnpm run dev:extension:real:migration` - run three times. Frontend/backend builds succeeded each time and a fresh Extension Development Host started. The final run used the backend containing the type-file update fix.
- `runtime\rpc\rpc-agent.bat discover` and `project/status` - confirmed the intended real backend and an open, analysis-ready migration project; independent worktree instances were left untouched.
- `taskQueue/startDecompileAll` / `taskQueue/status` - final migration run completed 356/356 functions, with zero failed or pending tasks and current source readiness. One initial start request returned promptly while function indexing was active; retry succeeded after indexing completed.
- Function moves through `source/entity/location/set` - 20 definitions assigned to `functions/materialized_move_validation.cpp`; each declaration was removed through the empty declaration path. Exact `source/file/get` returned 20 definition members and no declaration roles. Forty calls took about 44.7 seconds total (0.629-1.406 seconds each, about 1.12 seconds per client-observed call including process startup).
- Global moves through `source/entity/location/set` - final destination `globals/materialized_move_validation.h` contains 10 declaration members. Each canonical source marker appears once in the destination and zero times in `globals/default.h`.
- Type moves through `type/file/create` / `type/file/update` - 10 requested types plus one additional type were moved. The destination contains 11 members and 11 matching markers; the original `engine.h` contains none of those markers. The additional type was added through `type/file/update` as an extra move check.
- `cmake --build build-disableflags-validation --target recode_runtime_rpc_tests --parallel 4` under the Visual Studio developer environment - eight target build invocations. The latest full module rebuild took about 108 seconds; the previous post-test-edit incremental build took about 11 seconds. CMake printed module dyndep location disagreement diagnostics, but Ninja completed with exit code 0. The existing `backend_service_search_tests.cppm` C4834 warning also appeared.
- Focused executable filter `BackendServiceIntegrationTest.TypeFile*:BackendServiceIntegrationTest.TypeUpdateCreatesOrReusesHeaderAndRemovesEmptyOldHeader:BackendServiceIntegrationTest.GeneratedFileLayoutLookupResolvesLegacyTypeFileByIdOrPath:BackendServiceIntegrationTest.GeneratedLayoutMergesLegacyTypesIntoGenericFileMembership:BackendServiceIntegrationTest.GeneratedLayoutShowsTypesDeclaredInTheMaterializedHeader:BackendServiceIntegrationTest.GeneratedLayoutRetainsZeroSizedFunctionSignatureAliases` - eight focused executable invocations in total (two single-test runs and six 7-test runs). The latest run passed 7/7 tests in 3.327 seconds of suite time and 5.71 seconds process time.
- `clang-format --dry-run --Werror` on the changed `types.cppm` ranges and new type-file test - passed after formatting only those ranges. `git diff --check` - clean.
- No representative project matching the 200,000-function/10-million-instruction/500,000-reference planning baseline was available. The real migration fixture has 356 functions, 9,286 types, and 992 globals. The 10/11-type operations completed in under one second on that fixture and use exact selected-member/file-owner lookups; baseline-scale latency remains unmeasured.

## Performance and Process Reflection

- Wall-clock elapsed at this update: about 129 minutes (01:49-03:58 UTC). Estimated breakdown: roughly 40 minutes investigation, 25 minutes editing/review, 18 minutes measured build and test execution/wait, 25 minutes migration/RPC work, and about 21 minutes setup, report maintenance, and tool recovery. No parallel agents, worktree conflicts, or rebases occurred.
- Eight RPC test-target builds took approximately 15 minutes total; individual full rebuilds ranged from 105 to 346 seconds, while incremental builds took 7.6-11.1 seconds. Eight focused test executable runs took about 45 seconds combined; the final 7-test run took 5.71 seconds including process startup.
- The `type/file/update` implementation avoids a project-wide type-file scan. Its expected cost is proportional to the existing/proposed member lists and their exact owners; runtime checks involved 10 or 11 selected types and completed below one second per mutation. The approach adds request-sized temporary maps/sets, no persistent cache, and only normal SQLite projection/event updates; no project-sized RAM index or broad disk artifact was added.
- Two computer-use attempts, an oversized workspace response, a locked-DLL build attempt, a missing-toolchain compile, one unsuccessful `Start-Process` wrapper, two malformed PowerShell inspection commands, and transient CMake module diagnostics added setup time. The final workflow uses `rpc-agent.bat`, bounded response parsing, and the direct Developer Command Prompt build wrapper.
- Focused tests were used because Task 1 changes only type-file ownership behavior; the full backend/frontend suites are reserved for Task 4.

## Final Outcome

- Task 1 is complete: the real migration project completed decompilation, all requested and additional entity moves passed exact source-layout/marker checks, the ownership fix and API documentation are covered by a passing 7-test focused suite, and `git diff --check` is clean. This report is the final Task 1 report update; the task commit follows immediately. Tasks 2-4 and their commits remain pending. No full suite or Task 3 executable compile was run in Task 1.
