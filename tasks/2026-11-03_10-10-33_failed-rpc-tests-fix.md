# Focused Repair of Previously Failed Backend RPC Tests

## Task Statement

Run only the backend tests that failed in the previous full backend run, diagnose and fix those failures, and do not run a full test suite. The three failures covered caller/callee header dependencies, stable parameter source-map identity after a rename, and repeated renaming of an implicit parameter. Keep validation limited to those tests and directly relevant builds or static checks.

## Execution Timeline

- 2026-11-03 10:10 UTC — Started by inspecting the prior filtered failure, the projection snapshot retry path, mutation response path resolution, and shared integration-fixture lifecycle.
- 10:11–10:14 UTC — Confirmed that one parameter rename could commit before response path lookup failed on a transient SQLite/model revision mismatch. The subsequent test then read the name left by the failed test cleanup.
- 10:14–10:17 UTC — Captured generated-source ownership before mutation and added waits for the two tests to finish restoring the original prototype. The first filtered run still exposed the independent missing callee include.
- 10:17–10:19 UTC — Changed the caller/callee regression to refresh only the relevant artifacts. That made the missing callee inventory reproducible and showed that instruction flow facts alone were insufficient for the restored native artifact.
- 10:19–10:22 UTC — Added bounded fallback resolution from persisted P-code call-target provenance and compared those targets when validating a durable function presentation. The exact three-test filtered run passed.
- 10:22–10:24 UTC — Replaced the long-lived pinned query with two copied path strings captured before the write, avoiding a reader transaction across mutation in SQLite RAM mode. The same filtered run passed.
- 10:24–10:26 UTC — Made source-owner lookup errors fail before command commit, reran the exact filtered tests, ran them directly from the RPC test binary, checked the diff, and finalized this report.

## Implementation Details

- Added durable direct-callee dependency metadata to generated function presentations and used current dependencies to reject stale cached presentations. The existing implementation work is documented in [the source-materialization implementation report](2026-11-02_20-15-08_source-materialization-service-implementation.md); relevant code is in [generated_function_artifact.cppm](../runtime/rpc/service/source/generated_function_artifact.cppm), [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm), and [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm).
- The source builder now supplements instruction flow targets with resolved `CALL`/`CALLIND` addresses from native P-code provenance. This is bounded to 32,768 targets per function. Durable presentation validation reads the same bounded target set from `rpcBuildInput`, so a rebuilt caller presentation can subsequently be reused.
- Mutation response paths now copy the affected function's definition and declaration paths from two indexed ownership lookups before committing the command. The SQLite snapshot is released before the write; response construction therefore avoids both the post-commit revision race and a pinned reader blocking writes in SQLite RAM mode. Lookup errors are returned before mutation commit. See [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm) and [mutations.cppm](../runtime/rpc/service/source/mutations.cppm).
- The caller/callee integration case now materializes only the callee and caller under test. The two parameter-rename cases wait for the restoration source run before returning, preventing shared-fixture state leakage. See [backend_service_source_artifact_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_artifact_tests.cppm) and [backend_service_source_mutation_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm).
- These changes examine one requested function's instruction/P-code provenance and two ownership rows. They add no project-wide source scan or persistent cache. The 32,768 direct-target cap bounds the added per-function temporary set; large-project RAM and latency benchmarks were not run in this focused task.

## Problems and Resolutions

- **Parameter rename response raced the projection.** After a command committed, a new path lookup could see SQLite checkpoint 3313 while the in-memory model still represented checkpoint 3312. The response then failed even though the rename had committed. The test's restore block never ran, so the next test observed `renamedObject` instead of the original parameter name. Copying only the two indexed paths before commit removes the post-write lookup; waiting for the restore task isolates the shared fixture.
- **Caller source omitted a direct callee include.** Restored instruction facts did not always retain a usable flow target, even though the native source called the callee. P-code provenance already persists the resolved call target; merging those bounded addresses into caller dependency discovery restored the include and makes the saved dependency list agree with its currentness check.
- **Focused caller refresh initially left the callee header absent from the tree.** The test then failed its header-inventory assertion as well as the include assertion. It now materializes the callee first, then refreshes the caller, keeping the test targeted while verifying an actual generated header and include.
- **SQLite RAM-mode lock risk was found during review.** An initial fix held a pinned reader snapshot while the mutation committed. That can block a shared-cache writer in RAM mode. It was replaced with copied path values whose query snapshot is destroyed before the write.
- Several build attempts emitted non-blocking CMake module-BMI location disagreement diagnostics for `analyzer_pdb_universal` and `analyzer_demangler_microsoft`; Ninja continued and the final filtered builds passed. One PowerShell `rg` invocation had an unterminated quote and was immediately rerun with single-quoted pattern syntax. A patch-context/tool invocation hiccup was corrected without leaving an unintended edit.

## Validation

- Exact filtered build/test command, run five times as fixes evolved:

  ```powershell
  $env:CMAKE_BUILD_PARALLEL_LEVEL='4'
  $env:CTEST_PARALLEL_LEVEL='1'
  .\build.bat rpc --test --gtest_filter="BackendServiceIntegrationTest.GeneratedCallerAndCalleeHeadersOmitUnknownCallingConvention:BackendServiceIntegrationTest.GeneratedFunctionParameterRenameUsesStableSourceMapIdentity:BackendServiceIntegrationTest.RepeatedImplicitParameterRenamePreservesCanonicalName"
  ```

  The first filtered run failed only the caller/callee include case (RPC target 21.29 s); both rename tests passed. The second filtered run failed the caller case because the callee header was not in the inventory (RPC target 29.80 s); both rename tests passed. After adding P-code target fallback, the third run passed (RPC target 30.21 s). After removing the long-lived SQLite reader, the fourth run passed (RPC target 29.70 s). After making lookup errors fail before mutation commit, the fifth run passed (RPC target 29.86 s). Each run used the exact three-name GoogleTest filter; no full suite ran. CTest also invoked two registered patch SDK wrappers under that filter; they completed in 0.01–0.03 s and ran no matching RPC cases.
- Direct test-binary verification used the same exact three-test filter twice after the corresponding fixes. The intermediate direct run of the caller test alone passed (14.97 s wall clock). The later exact three-test runs passed in 29.63 s and 29.73 s wall clock; their GoogleTest bodies took 14.81 s and 15.05 s respectively. The final run reported `3 tests from 1 test suite ran` and `3 passed`.
- Final `git diff --check` passed. Git emitted only existing LF-to-CRLF normalization notices for modified working-tree files.
- Full backend, frontend, and unrelated focused suites were not run, as requested.

## Performance and Process Reflection

- Wall-clock duration was approximately 16 minutes 12 seconds (10:10:33–10:26:45 UTC).
- The five filtered build/CTest commands took approximately 91, 41, 116, 122, and 116 seconds (about 8 minutes 6 seconds total). Their RPC test targets took 21.29, 29.80, 30.21, 29.70, and 29.86 seconds. Three direct test commands took 14.97, 29.63, and 29.73 seconds. Investigation and code/document edits took an estimated 6 minutes 50 seconds total; roughly 4 minutes were investigation, 1 minute 40 seconds editing, and the remainder reporting and static checks.
- The RPC C++ module build recompiled/relinked a large portion of the test executable after source-module changes, even though the GoogleTest filter remained narrow. Subsequent build times fell when the affected targets were up to date. The five filtered build/test iterations were justified by successive distinct failures; no full-project test command was repeated.
- `git diff --check` ran three times and passed. One unrelated PowerShell quoting error and one patch-context/tool hiccup each cost less than a minute. No agents, worktrees, rebases, or parallel-edit conflicts occurred. No large-binary benchmark or peak-RAM measurement was run because these fixes affect one requested function's dependencies and pre-write ownership lookups, not project opening or bulk SQLite queries.
- For similar work, isolate the first failure with its exact case, then rerun the three related cases in sequence after each lifecycle fix. Avoid holding pinned SQLite readers across write commands, especially when shared-cache RAM mode is supported.

## Final Outcome

- All three previously failed RPC tests pass in both the final filtered CTest target and a direct exact-filter test-binary run.
- The caller include is derived from both instruction flow and persisted native P-code call-target provenance. Mutation response paths are copied before commit, and the rename fixtures await restoration before the next test.
- No full backend or frontend test suite was run. The wider source-materialization service extraction remains incomplete and paused; this focused repair does not complete or reactivate that broader goal.
