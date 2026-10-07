# TTD Branch and Object-Mutation RPC Snapshot Slice

## Task Statement

Implement a non-overlapping slice of the active TTD snapshot coverage task in the backend worktree `C:\RE\wt\ttd-snapshot-tests\re`. Add production RPC-to-JSON-to-standalone-generated-GTest coverage for a branch-containing, object-mutating target, including a deliberately wrong branch/output implementation that must fail. Prefer the current analyzer fixture's `snapshot_damage` export if its recorded trace contains it; otherwise add only the minimal fixture call needed and rebuild/record through the existing paired-worktree ready-trace helper. Limit changes to `services/analyzers/tests/data/test_analyzers_integration.cpp`, its generated fixture binaries/PDB if the supported build script requires them, `runtime/rpc/tests/backend_service_integration_tests.cppm`, and the owning generated report golden if fixture output changes. Do not edit TTD analysis/proof modules, `sdk/patch`, frontend transform, shared plan, or main task report. Preserve staged changes; do not stage or commit. Do not use VS Code UI/E2E. Add required English comments and this uniquely timestamped execution report under `tasks/`. Avoid builds while shared build work may collide with other agents; if a focused test is run, use the exact current PE's fresh trace and record timings. Return concrete files/tests/results and any remaining plan 147/148 gaps. Do not overclaim full composite stack-pointer/virtual/recursion harness support.

## Execution Timeline

- 2026-10-06 00:29:50 UTC: Began by checking the paired worktree state and scoped files. The working tree already contains extensive staged TTD snapshot work plus independent unstaged edits; preserve all existing staged and unstaged changes.
- 2026-10-06 00:30-00:32 UTC: Confirmed `snapshot_damage` exists but is not called by the analyzer fixture entry point. Located the paired-worktree helper `re-vscode/tools/prepare-ready-ttd-trace.mjs` and a fresh trace made from the unchanged analyzer PE. Its existing invocations cannot cover the newly added calls, so a rebuild and newly recorded trace are required for this test.
- 2026-10-06 00:32-00:33 UTC: Added non-null and null `snapshot_damage` calls to the analyzer fixture and an independent production RPC-to-JSON-to-standalone-GTest case. The generated tests include correct behavior and separately incorrect null-branch and object-output implementations.
- 2026-10-06 00:33 UTC: Ran a scoped whitespace check and reviewed the changed fixture/test regions. Deferred all builds and trace recording because the coordinator reported the shared backend CMake build was actively in use by another worker.
- 2026-10-06 00:34:24 UTC: Repeated the scoped whitespace check after updating this report and confirmed the staged index remains as it was at task start.

## Implementation Details

- [`services/analyzers/tests/data/test_analyzers_integration.cpp`](../services/analyzers/tests/data/test_analyzers_integration.cpp): `fixture_entry` now invokes `snapshot_damage` once with a `Ped` initialized to health 50 and amount 7, and once with a null pointer. The first trace invocation must capture field input/output at byte offset `0x18` and return 43; the second must preserve the `-1` sentinel branch without object outputs.
- [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm): the new integration case calls `traceTestSnapshot/create`, validates both RPC-written JSON records, copies those files and the SDK into an isolated project, and creates three generated GTests. The valid local implementation subtracts the amount; one negative returns the wrong null-branch value, and another adds instead of subtracting so the expected object output and return must reject it.
- No generated fixture binary/PDB was rebuilt and no report golden was changed. The current fresh ready trace predates the new fixture calls and must not be used for this new test.

## Problems and Resolutions

- The target worktree has broad pre-existing staged modifications and existing unstaged changes in the integration test and analyzer fixture. These are not to be reset, staged, or overwritten; inspect staged and unstaged diffs before editing.
- The shared native build is in use by the coordinator's other worker. Resolution: leave the fixture executable/PDB and shared build untouched, and defer fixture rebuild, ready-trace recording, and the filtered RPC/generated-GTest run. A test using the available older trace would not validate `snapshot_damage` because that trace does not contain the new target invocations.
- Two read-only shell attempts failed before doing work: PowerShell 5.1 rejected `&&` in a chained Git-diff command, and a subsequent pipeline could not resolve `rg` from PATH. Reissued the Git diffs as separate PowerShell-compatible commands; no files were changed by either failed attempt.

## Validation

- `git status --short --branch`: confirmed the target branch and extensive pre-existing staged/unstaged changes. The task did not stage or commit any files.
- `git diff --check -- runtime/rpc/tests/backend_service_integration_tests.cppm services/analyzers/tests/data/test_analyzers_integration.cpp tasks/2026-10-06_00-29-50_ttd-branch-object-mutating-rpc-slice.md`: passed; Git emitted only the repository's LF-to-CRLF conversion warnings.
- No C++ build, fixture rebuild, trace recording, focused RPC test, or generated CMake/GTest workflow was run. The correct trace must be regenerated from the rebuilt `test_analyzers_integration.exe` using the paired `prepareReadyTtdTrace` helper before running `BackendServiceIntegrationTest.SnapshotCreationAndGeneratedRunnerRejectWrongObjectMutationBranch`.
- No owning report golden was updated because the integration report test was not run and no generated report delta was observed.

## Performance and Process Reflection

- Wall-clock duration: approximately 4 minutes 34 seconds (00:29:50-00:34:24 UTC). Estimated time: about 2 minutes investigation, about 2 minutes editing/review, under 5 seconds for scoped diff validation, and no build/test/wait execution time.
- Builds/tests: zero invocations. The integration test was not run because doing so without a rebuilt PE/fresh trace would be invalid, while native builds were actively shared by another worker. No expensive validation command was repeated.
- Tool retries: two immediate shell syntax/command-discovery failures described above; both were corrected in the next read-only invocation and cost less than 10 seconds combined.
- Parallel/worktree conflicts: no file conflict occurred, but there is shared backend build contention. Existing staged and unstaged changes were preserved, and no staging, commit, rebase, frontend UI, or E2E operation occurred.
- A faster fully validated pass requires the coordinator to announce the shared CMake build is idle, then compile the fixture once, record one fresh trace with the paired helper, and run only the named RPC filter so the nested standalone project is built once.

## Final Outcome

- Implemented the requested source and test slice, but compilation and execution remain unverified because the shared build was occupied. The changed code is limited to the permitted analyzer fixture, RPC integration test, and this task report; staged work remains untouched.
- Plan item 147 remains open for stack-pointer alias/null/nested mock cases and the composite recursion + dynamic CFG + virtual dispatch + stack-argument harness. This simple `snapshot_damage` branch/object case does not claim that composite support.
- Plan item 148 is advanced but not complete: this slice adds generated standalone-GTest coverage for a wrong branch and wrong object output. Standalone negative coverage for virtual override and mock-identity mutations remains outstanding.
