# SDK Snapshot Replay Execution Report

## Task Statement

Implement full support for the new schema-driven snapshot format in `sdk/patch`. Provide strict replay, which validates the target state at every mocked call, and non-strict replay, which skips per-call snapshot comparisons and checks the required final state. Non-strict must be the default, and tests must be able to select a mode through the generated `run_snapshot_tests()` helper.

Validate snapshot injection, mock effects and return values against several real functions. Start the frontend with `pnpm run dev:extension:real:ready`, use `runtime/rpc/rpc-agent.bat` to generate snapshots and test projects, compile the generated CMake tests, and run them. Do not use Computer Use. Exclude `qsort`. Deliberately introduce an incorrect implementation change, rebuild, and verify that the test detects it; restore the implementation and verify a passing result.

## Execution Timeline

- 2026-10-15 01:30:13 UTC - Started in the existing paired `snapshot-analysis` worktree and created this report.
- Early investigation - Compared the portable snapshot JSON and recording-schema sidecar with the SDK's historical invocation format, arena model, dispatcher, and generated test harness.
- Implementation - Added portable snapshot adaptation, strict/non-strict replay selection, mock-boundary validation, external import dispatch, and SDK fixture coverage.
- Live validation - Started the real ready frontend, discovered its backend with rpc-agent, recorded snapshots for six functions, and generated a test project.
- Generated-project iteration - Reduced the generated CMake target to three compile-ready functions after unrelated decompiler fixtures failed compilation. Fixed snapshot import identity handling, verified an intentional source mutation is rejected, restored it, and rebuilt after detecting a stale object.
- 2026-10-15 02:32:13 UTC - Final focused SDK tests, generated snapshot CTest, diff check, and report completed. Total wall-clock duration was 62 minutes 0 seconds.

## Implementation Details

- Added [`sdk/patch/snapshot_schema_adapter.cppm`](../sdk/patch/snapshot_schema_adapter.cppm) to adapt portable `recode.schema_function_snapshot` JSON and its linked `recode.snapshot_recording_schema` sidecar to the bounded SDK invocation model. It translates cells, aliases, arguments, mock calls, effects, returns, and target leave values.
- Extended [`sdk/patch/snapshot_test_runtime.cppm`](../sdk/patch/snapshot_test_runtime.cppm) to securely load sidecars, inject base bytes into isolated arena allocations, replay ordered mock effects and results, and compare final writable cells and outputs. Portable replay defaults to non-strict; strict mode also checks caller deltas, callee input cells, and positional arguments at each mock boundary. Historical snapshot records preserve their existing strict behavior.
- Added named external import replay. For a schema identity such as `KERNEL32.dll!GetTickCount`, the adapter validates the module qualifier and the runtime locates matching named imports in the generated executable's standard PE import table. It temporarily redirects matching IAT slots through the ordered mock trampoline and restores their original values and page protections after replay.
- Updated [`runtime/rpc/service/runtime_patch.cppm`](../runtime/rpc/service/runtime_patch.cppm) so generated `run_snapshot_tests()` exposes the default non-strict mode for users to change.
- Added portable snapshot SDK coverage in [`sdk/patch/tests/patch_sdk_tests.cppm`](../sdk/patch/tests/patch_sdk_tests.cppm), including array injection, mock effect/return replay, selectable strictness, final-state failure, and an external `GetTickCount` import that is restored after the mock run. Updated SDK and test READMEs.
- The generated CMake test project compiled and exercised `scale`, `snapshot_kernel_api`, and `snapshot_nested_leaf`; these covered a global write, a strict mocked Windows import, and nested control flow. The generated executable ran 11 recorded invocations across these three functions. The SDK unit tests additionally cover the broader portable and historical cases.

## Problems and Resolutions

- The first external-import cleanup implementation used a `std::scope_exit` form unsupported by the configured compiler. Replaced it with explicit exception-safe cleanup, then the focused SDK build passed.
- The recorder stores imported identities as qualified names such as `KERNEL32.dll!GetTickCount`, while the IAT matcher needs the bare export name plus module. The adapter now validates and separates those components. The generated CTest's initial identity mismatch then passed.
- An attempt to compile every function in the generated project failed on unrelated emitted fixture code, including an invalid `this` parameter, missing `CONCAT44` and `engine_callbacks`, a missing Windows import declaration, and conflicting PDB type declarations for `_CONTEXT` and `_Mbstatet`. The target was narrowed to three compatible functions; the generated scale fixture was adapted to use the SDK's `data_reference` for its global cell and the Windows import fixture included its declaration. These adaptations were made only in the temporary generated project.
- A first final CMake command used the wrong build-directory path and exited in 0.16 seconds. The actual directory was `build/.cmake-tests`; rerunning from the corrected path built and passed.
- The deliberate `snapshot_nested_leaf` return-value mutation failed as expected. After restoration, one build reused a stale object because the restored file timestamp was older; touching the restored source forced recompilation and the test passed.
- MSBuild emitted warning MSB8029 because the generated test project was under the Windows temporary directory. This did not affect the build or test results.
- No RPC snapshot-creation request failed, so there was no failed operation requiring Grafana investigation. The recorder reported nine snapshots scanned for `snapshot_nested_leaf`, zero unsupported snapshots, and no diagnostics.

## Validation

### Live frontend and RPC

Started `pnpm run dev:extension:real:ready` twice in the paired frontend worktree: the initial startup/build took about 124 seconds and a subsequent startup took about 37 seconds. Used `runtime/rpc/rpc-agent.bat discover` and RPC snapshot/test-generation methods; no Computer Use was used.

Successful snapshot operations:

| Function | Operation ID | Trace ID |
|---|---|---|
| `add` | `op_69a6c992ac154ff49644160db75de6b6` | `89115cdb318169ed7dd4654ccfbd12c4` |
| `scale` | `op_909e77cc97eb4aaea5f6d39a152c9e4d` | `db10b1c7758120a37a6d6c8954bae545` |
| `update_entity` | `op_d175c02cc34c48b4a31a3399f6afe18d` | `97d294b3088f4057aac64cd5078b1436` |
| `snapshot_nested_control_flow` | `op_21bbf70aedb3449ab6684bb91e25a37c` | `114d80a5d9ce4b06fd4bda954ce7693a` |
| `snapshot_kernel_api` | `op_e1c012aff2e54a6a92cff2b4af088ba0` | `8e77feb960582dded8e0cfe7dcf3bc8f` |
| `snapshot_nested_leaf` | `op_20d680acde544205bef5294af8756e24` | `a7abf05f62417a7882213e09414be802` |

### SDK and generated project

- `.\build.bat patch --clean --test` - run once; passed both CTest targets in 0.88 seconds; command duration about 30.9 seconds.
- `.\build.bat patch --test` - run six times after the clean baseline: one compiler failure (18.6 seconds) from unsupported cleanup syntax, three passing incremental builds (about 22.3, 30.2, and 27.2 seconds), one run whose output capture was truncated and could not be independently timed, and a final passing no-op run (2.34 seconds; CTest 2/2, 0.23 seconds).
- `git diff --check` - passed in both the initial final-build check and the final review.
- Generated-project CMake/build iteration - one 30-second build attempt timed out while compiler/vcpkg setup continued, followed by a 30-second process wait; subsequent attempts exposed generated-fixture compile/link issues. After narrowing the target, successful builds took about 7, 18.5, 2.5, 2.1, and 2.4 seconds. The first restored-source build took 2.1 seconds but reused a stale object; touching the source and rebuilding took 2.4 seconds and corrected the result.
- Generated `ReCodePatchSnapshotTests` CTest - run six times: initial import identity failure; passing run (about 0.14 seconds); expected failure after the deliberate source mutation (about 0.12 seconds); stale-object failure after restoration (about 0.13 seconds); passing run after forced recompilation (about 0.13 seconds); final passing run against the latest SDK runtime (0.15 seconds).
- Final generated-project command `cmake --build build/.cmake-tests --config Release --target ReCodePatchSnapshotTests` completed in 12.2 seconds and rebuilt the updated SDK runtime plus all three function fixtures. The following `ctest --test-dir build/.cmake-tests -C Release --output-on-failure` passed 1/1.
- The initial generated all-functions workflow and direct build were also attempted; they failed on the unrelated generated-fixture issues described above. No full-project build or full CTest suite was run because this change is scoped to the Patch SDK and generated snapshot replay.

## Performance and Process Reflection

- Wall-clock duration: 62 minutes 0 seconds, from the report's UTC start and final timestamps.
- Estimated task time: about 15 minutes investigating formats and behavior, 20 minutes implementing and reviewing, 7 minutes on ready-mode startup and RPC snapshots, 7 minutes building/running tests, 3 minutes on final report/review, and 7 minutes in setup/tool waits not captured by command execution durations. The estimates are approximate because several long command and frontend startup intervals were observed through the tool runner.
- The frontend ready command was run twice (about 124 seconds and 37 seconds). The focused SDK build/test command was run seven times counting the clean baseline build; the generated CTest executable ran six times. The final generated CMake compile took 12.2 seconds and CTest 0.15 seconds.
- Several generated-project retries were necessary to isolate compiler defects in unrelated fixture outputs, and one stale incremental object required a source timestamp update. Restricting the generated CMake target to three representative compile-ready functions provided useful live coverage without spending time fixing unrelated decompiler output.
- No parallel agents, worktree conflicts, rebases, or duplicated implementation occurred. For a similar task, preparing a small explicit list of compile-ready RPC fixtures and their required global/import declarations before generating the CMake target would reduce test-project iteration time.

## Final Outcome

- Implemented portable snapshot loading, arena injection, strict and non-strict replay, final output verification, and named external import mocking in the SDK.
- Added SDK tests and documentation; default mode is non-strict and can be changed in generated `run_snapshot_tests()`.
- Verified six real RPC snapshots and compiled/ran generated tests for three functions. A deliberately incorrect function return was detected, and the restored implementation passes.
- Ordinal imports and delay-load import tables remain unsupported; unsupported cases fail closed. `qsort` was intentionally excluded as requested.





