# Migration Post-Fix Compile Verification

## Task Statement

After the user applied compile fixes, launch `dev:extension:migration`, decompile all eligible functions through `rpc-agent.bat`, refresh the generated source artifacts, and compile the complete materialized source set. Confirm whether compilation succeeds and whether the executable is produced. Under the active migration-stabilization work, also run the full backend suite, inspect regenerated Markdown changes against the Ghidra oracle, fix failures, and rerun only the failed test cases/groups.

## Execution Timeline

- **2026-11-22 13:06:45 UTC** — Started this verification after the user reported fixing the outstanding migration compile errors.
- **2026-11-22 13:06 UTC** — Ran `pnpm run dev:extension:migration` from the frontend checkout. The frontend build succeeded, the unchanged real backend build was reused, and the migration Extension Development Host opened with a fresh temporary project.
- **2026-11-22 13:07 UTC** — RPC discovery became live after the host initialized. `project/status` reported a ready migration project with 356 functions.
- **2026-11-22 13:07 UTC** — `taskQueue/startDecompileAll` returned task 602. Its project task reported 355/355 body-backed function jobs completed, with no decompilation failures; the remaining indexed function has no queued decompilation body.
- **2026-11-22 13:08–13:12 UTC** — Enqueued the complete generated-source inventory through bounded `taskQueue/enqueueSourceFilePage` calls (page size 100): 1,309 `.h` and `.cpp` artifacts total. The queue later reported zero pending, running, and failed `regenerate_source_file` tasks.
- **2026-11-22 13:12–13:18 UTC (approx.)** — Ran the complete materialized-source build. The wrapper selected all 1,309 source/header files and exited successfully after a cold build.
- **2026-11-22 13:20 UTC** — Confirmed zero compiler/linker errors and that `ReCodeMaterializedSources.exe` was emitted. Recorded the linker warnings described below.
- **After the compile check** — Ran `build.bat all --test`. The backend build completed, and CTest ran 71 registered entries: 67 passed and four entries failed. Failures covered runtime-patch artifact expectations, GZF migration source expectations, ASLR-sensitive snapshot goldens, and generated Markdown report snapshots.
- **Focused regression review** — Compared each changed function report with `tests/ghidra_analysis_oracle/data/report/analyzers_integration`. Updated five function reports and three type reports only after confirming the changes were equivalent or removed unused includes. Updated the patch and migration test expectations to match the current typed source output. Snapshot tests now normalize only raw bytes for schema-declared `address_or_bytes` values, and their checked-in values use a zero placeholder so ASLR does not make the goldens machine-dependent.
- **Focused reruns** — The runtime-patch and GZF migration cases passed under `build.bat rpc --test`; the snapshot catalog passed in a separate focused RPC run; and `FunctionReportGenerationWritesAllOracleStyleFiles` passed under `build.bat integration --test`.
- **2026-11-22 14:48–14:58 UTC (approx.)** — Repeated the complete migration artifact build from the saved migration project. It again exited 0 and emitted both executable targets.
- **2026-11-22 15:00–15:07 UTC (approx.)** — The required full backend rerun found eight parameterized snapshot failures across four RPC shards. The generated payload values were already normalized by the schema-aware comparator; seven snapshot fixtures still contained prior-process addresses, including a second occurrence in the qsort fixture. Replaced only those `address_or_bytes` byte payloads with the established zero placeholder.
- **Focused snapshot rerun** — First focused attempt passed 6/7 selected CTest entries and exposed the second qsort occurrence; after updating it, the snapshot suites passed 7/7 selected CTest entries.
- **Final verification** — Repeated the complete migration artifact build (exit 0, no compiler or linker errors), then ran `build.bat all --test` again. All 71/71 CTest entries passed (382.26 seconds aggregate CTest time).

## Implementation Details

- Product implementation files were not changed during this verification; it exercised the user's current staged code and the fresh migration project. Test assertions and generated baseline documents were updated after reviewing the observed output.
- The migration profile was launched with `pnpm run dev:extension:migration`.
- All eligible decompilation work was requested via `taskQueue/startDecompileAll` on the discovered live RPC instance.
- All generated source files were refreshed using the paginated `taskQueue/enqueueSourceFilePage` API described in [runtime/rpc/API.md](../runtime/rpc/API.md). The compile wrapper consumed the selected artifact manifest from [materialized_sources.json.in](../sdk/patch/materialized_sources.json.in).
- Complete build log: `%TEMP%\recode-migration-after-user-fix-20261122.log`.
- Backend test failure log from the initial full run: `build/Testing/Temporary/LastTest.log` (replaced by focused reruns as expected by CTest).
- The focused test assertion updates are in [backend_service_project_tests.cppm](../runtime/rpc/tests/integration/backend_service_project_tests.cppm), [backend_service_source_artifact_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_artifact_tests.cppm), [runtime_patch_artifact_tests.cppm](../runtime/rpc/tests/unit/runtime_patch_artifact_tests.cppm), and [backend_service_snapshot_tests.cppm](../services/test_snapshots/tests/integration/backend_service_snapshot_tests.cppm). The corresponding report and snapshot baselines are under [native-function-report-generation](../tests/integration/reports/native-function-report-generation) and [snapshot fixtures](../services/test_snapshots/tests/integration/snapshots).

## Problems and Resolutions

- The first immediate `rpc-agent.bat discover` ran before the profile had published its discovery manifest and returned no instances. A later discovery found the new live instance; no restart was needed.
- One parallel RPC status command was accidentally run from `C:\RE` instead of `C:\RE\re` and failed to resolve `runtime\rpc\rpc-agent.bat`. It was rerun successfully from the repository root.
- The first paginated source-refresh attempt passed a path-containing JSON string through PowerShell argument splitting, which invalidated the JSON. Retried using `rpc-agent.bat call-base64`; all remaining pages were accepted.
- The generated executable linked with five linker warnings, including duplicate CRT symbols and `LNK4088` (`image being generated due to /FORCE option; image may not run`). The complete source set compiled and linked with exit code 0, but this check does not establish that the binary is safe to run or behaviorally correct. The task requested compile verification, so runtime execution was not attempted.
- The first full backend run exposed stale expectations rather than new compiler failures. The runtime-patch output correctly accesses typed `data_reference` wrappers through `.get()`. The GZF assertions were pinned to old pointer spacing and to literal-pool declarations that belong to file scope, not the decompiler body. The report snapshots differed only in a Ghidra-aligned argument (`param_3`), explicit namespace/global spelling, equivalent `void_t` spelling, shortened in-namespace function qualification, and removed unused type includes. These were reviewed and reflected in the narrow test/report baselines.
- Snapshot goldens contained absolute addresses for bindings classified by their schema as `address_or_bytes`. Those values change with ASLR. The test now canonicalizes only the raw hex value for those explicitly ambiguous bindings; it still compares their kind and every other snapshot/schema field. This resolves flaky fixture data without guessing whether an untyped integer is a code pointer.
- The next full run found seven remaining stale byte payloads in snapshot fixtures (eight failed parameterized cases because fixtures are reused across scenarios). They were corrected to the same zero placeholder. The focused snapshot rerun then passed across all four RPC shards, and the final full backend run passed.
- A direct `cmake --build` focused attempt failed in 0.7 seconds because it bypassed the repository's MSVC developer-environment setup and could not find `<cstddef>`. The failure was environmental, not a source diagnostic; subsequent builds used `build.bat` and succeeded.
- Two brief PowerShell helper commands also failed before changing files: one had an invalid pipeline placement while listing temporary build directories, and another passed an unquoted `|` inside an `rg` pattern. Both were corrected; their effects were limited to those diagnostic commands.

## Validation

- `pnpm run dev:extension:migration` — passed; frontend build completed, backend build was reused, and the extension development host launched.
- `runtime\rpc\rpc-agent.bat discover` — confirmed the live instance after startup.
- `project/status` — project state `open`, analysis `ready`, architecture `x86:LE:64:default`.
- `taskQueue/startDecompileAll` and `taskQueue/status` — task 602; 355/355 queued function jobs complete, 356 eligible/indexed functions, zero decompilation failures.
- Fourteen `taskQueue/enqueueSourceFilePage` requests in total (one 100-file page followed by thirteen more) — 1,309 artifacts accepted. Subsequent indexed queue queries found 0 running, 0 pending, and 0 failed source-regeneration tasks.
- `%TEMP%\re-real-migration-<profile-id>\recode\build\build_materialized_sources.bat` — exit code 0; selected 1,309 read-only source/header files in `all` mode; zero compiler or linker errors; emitted `ReCodeMaterializedSources.exe` (57,856 bytes) and `ReCodeImportedApiFixture.exe` (122,880 bytes).
- The log contains 973 warnings, including five linker warnings. In particular, `LNK4088` says the image was generated because `/FORCE` was used and may not run. No executable runtime test was performed.
- `build.bat all --test` — initial full backend run; the build succeeded and CTest ran 71 entries, 67 passed and four RPC shard entries failed due to stale snapshot fixtures. The CTest aggregate time was 406.59 seconds.
- `build.bat rpc --test --gtest_filter=RuntimePatchArtifact.PreservesNamespacedTypesAndRewritesOnlyMappedFunctionCallRanges:BackendServiceIntegrationTest.RuntimePatchArtifactRpcCreatesCallbackSourceAndSnapshotAdapter:BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` — focused rerun after test/baseline fixes; 7/7 selected CTest entries passed in about 74 seconds.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.SnapshotCreationNativeReportCatalogContainsFiftyTraceExecutedFunctions` — focused snapshot rerun; 7/7 selected CTest entries passed in about 30 seconds.
- `build.bat integration --test --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` — regenerated report verification rerun; 1/1 CTest entry passed in about 49 seconds.
- `build.bat rpc --test --gtest_filter=AdditionalAnalyzerSnapshotExamples/SnapshotExampleIntegrationTest.SnapshotCreationExample/*:RestoredSnapshotScenarios/SnapshotRestoredIntegrationTest.SnapshotCreationRestoredCase/*` — after fixing all affected snapshot baselines, 7/7 selected CTest entries passed across the four RPC shards and support targets in 23.41 seconds.
- Final `build.bat all --test` — exit code 0; all 71/71 CTest entries passed, with 382.26 seconds aggregate CTest time. The run covered the corrected migration and snapshot integration cases as well as all other registered backend tests.
- `build_materialized_sources.bat` — repeated after the test-baseline corrections; exit code 0, zero compiler/linker errors, both executables emitted. The five linker warnings including `LNK4088` remain.
- `cmake --build build --target architecture_end_to_end_tests recode_runtime_rpc_tests --parallel 4` — failed in about 0.7 seconds before compilation because the command did not initialize the MSVC environment; the correct project wrapper subsequently compiled the changed test modules successfully.

## Performance and Process Reflection

- Total wall-clock time: approximately **2 hours 24 minutes** (13:06:45–15:30:50 UTC). Investigation, report/oracle review, and repair work after the initial full suite accounted for roughly 90 minutes, including two focused snapshot runs and the required repeat build/test milestone.
- Profile command: one run, approximately **11.4 seconds**. It reused the existing backend build.
- Decompilation: one project-wide request; the queue completed 355 body-backed functions. RPC status and discovery calls completed within roughly 0.5–10 seconds each.
- Source refresh: 14 bounded page requests for 1,309 files; one initial JSON-quoting attempt failed and was replaced with base64 transport. One accidental wrong-working-directory RPC command also failed and was rerun.
- Full artifact builds: one initial cold build (about **6 minutes**) and two repeat builds on the same 1,309-file set (about **10 minutes** and **4 minutes 20 seconds**); all three exited 0.
- Full backend validation: two full `build.bat all --test` runs (CTest aggregate times **406.59** and **382.26 seconds**); the first exposed stale baselines, and the second passed all 71 entries. Four focused runs covered runtime-patch/GZF, snapshot catalog, report generation, and all parameterized snapshot examples. The direct CMake attempt took under a second and was discarded in favor of the repository wrapper.
- Source-tree inventory RPC returned a multi-megabyte response and took about **24.5 seconds**; the bounded page API and indexed queue filters were more efficient for the required refresh and completion checks.
- No user product-source files were edited, no user-staged changes were reset or committed, and there were no worktree or parallel-agent conflicts. Test expectations and generated baselines were edited. A future validation could avoid the large inventory response by proceeding directly from the known project source paths to paginated refresh; using `build.bat` from the outset also avoids the brief MSVC environment failure.

## Final Outcome

- **Passed:** the migration profile launched, all 355 queued function decompilations completed, all 1,309 generated `.h`/`.cpp` artifacts were refreshed, repeated full artifact builds produced both executables with zero compiler/linker errors, and the final backend suite passed all 71/71 entries.
- **Remaining qualification:** the linker emitted five warnings, including `/FORCE`-related `LNK4088`; therefore the result proves compile/link completion under the configured wrapper, not runtime correctness of the produced executable. The executable was not run.
- Initially failing backend assertions and snapshot baselines were corrected and focused reruns passed; the subsequent complete CTest suite passed. The separate no-PDB compileability phase remains follow-up work.
- No commit was made because the workspace contained user-staged product changes alongside this verification work.
