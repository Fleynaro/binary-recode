# Fix Migration Receiver and Enum Compile Errors

## Task Statement

Fix all materialized C++ compile failures reported for the migration fixture. Investigate the receiver and scoped enum failures together. Use type information and existing source projection rules so the fixes apply to binaries with different names and addresses. Verify the fixes with focused regression coverage and a fresh full migration artifact build.

## Execution Timeline

- 2026-11-20 11:47 UTC. Started from the prior report of 26 compiler diagnostics across five functions.
- Compared the lambda prototypes with the Ghidra oracle and checked how Ghidra selects automatic receiver types in `FunctionDB.java`. Ghidra's C printer emits bare enumerator names in `PrintC::pushEnumConstant`. Traced how ReCode changes those names during C++ publication.
- Updated both paths before starting a fresh migration-profile build with `pnpm run dev:extension:migration` from the frontend checkout.
- The profile rebuilt the backend and opened a new archive migration. `rpc-agent.bat` started the full decompilation run. The queue reported 355/355 scheduled jobs completed for 356 indexed functions, with zero failed, active, pending, or retrying jobs.
- Checked the generated declarations and bodies before building. Both lambda operators use `void * this_`. The enum assignment uses `::crt::cached_ptd_host::locale_status::updated_via_ptd`, and its translation unit includes the generated header that defines the scoped enum.
- 11:59 UTC. The full Release artifact build linked the executable with zero compiler or linker errors.
- 12:00 UTC. Updated the focused RPC regression to wait for the exact implementation publication instead of the deferred source tree. The retest passed.

## Implementation Details

See the [diagnostic baseline](2026-11-20_11-41-07_compile-and-report-migration-errors.md).

- The [prototype provider](../services/decompiler/decompiler_service.cppm) limits receiver inference to a recovered aggregate. A namespace without such evidence keeps the ABI receiver as `void *`. The provider unit coverage includes an unrelated enum with the same qualified name, known aggregate receivers, and the constructor pointer fallback.
- [Implementation publication](../runtime/rpc/backend_source_rpc_function_artifacts.cppm) feeds the native automatic receiver's exact qualified pointee into the existing indexed, deduplicated type-name lookup. The normal descriptor closure then supplies its fields, any transitively required types, and their header owners to C++ rendering. The [migration regression](../runtime/rpc/tests/integration/backend_service_project_tests.cppm) checks that the generated body qualifies an enum member and includes the header that defines it.
- The extra dependency work is bounded by the artifacts in the selected file. It uses the existing SQLite type-name and identity lookups, the 8,192 direct-candidate cap, and the 50,000-identity closure cap. It allocates no project-wide index or persistent cache. At the 200,000-function planning baseline the work for a single function remains proportional to the receiver lookup and its reachable type graph.

## Problems and Resolutions

- Both lambda operators had a namespace where C++ expected a receiver type. The oracle uses an opaque receiver for these lambdas. The pending receiver correction from the previous work was reviewed and completed with an explicit non-aggregate collision check.
- The scoped enum was absent from the implementation renderer's descriptor closure. Header generation already had access to the implicit receiver, but the implementation previously resolved only saved parameters, locals, and casts. Loading the receiver for implementations lets the existing enum rewrite and include handling use the declared enum.
- The separate RPC test target initially failed to relink with MSVC `LNK1104` because the migration profile still held the backend executable open. After verifying that the migration queue had drained, stopped that specific backend process and resumed the incremental build.
- The first RPC regression read the deferred source tree while migration was publishing shared headers. The test now obtains the exact implementation path from `source/refreshEntity` and waits for that file's regeneration task before reading it. An incremental RPC rebuild also logged CMake C++ module-location disagreements. The build exited successfully, relinked the changed test executable, and ran the revised regression.

## Validation

- `build.bat decompiler --test --snapshot-mode=verify --gtest_filter=DecompilerServicePrototypeProvider.UsesVoidReceiverForUnresolvedNamespacedThisPointer:DecompilerServicePrototypeProvider.UsesVoidGlobalThisPointerWhenOnlyCallingConventionIsAvailable:DecompilerServicePrototypeProvider.SynthesizesCollisionRenamedAggregateReceiverForOmittedThisPointer:DecompilerServicePrototypeProvider.ResolvesClassDataTypesNamespaceForSynthesizedReceiver:DecompilerServicePrototypeProvider.TypesConstructorReceiverFromAggregatePointerReturn` passed all five selected GoogleTest cases.
- `build_materialized_sources.bat` from the generated profile's `recode/build` selected 356 function implementations and 953 headers in full manifest mode. The executable target compiled those 1,309 selected artifacts, with a standalone translation unit for each selected header. MSVC Release completed with exit code 0 and produced `recode/build/bin/ReCodeMaterializedSources.exe` (37,888 bytes). The build log contained zero compiler or linker error records. MSVC emitted warnings, including alignment and linkage warnings.
- Built `recode_runtime_rpc_tests` with `cmake --build build --config RelWithDebInfo --target recode_runtime_rpc_tests --parallel 4` from the Visual Studio developer environment. Ran `ctest --test-dir build -R '^recode_runtime_rpc_tests(_shard_[1-3])?$' --parallel 4 --timeout 240 --output-on-failure` with `GTEST_FILTER=BackendServiceIntegrationTest.ProjectMigrationResolvesScopedEnumThroughImplicitReceiver`. Exactly one GoogleTest case ran and passed in 11.7 seconds. The other three CTest shards had no matching case.
- `git diff --check` and `git diff --cached --check` passed.

## Performance and Process Reflection

Wall time was approximately 14 minutes. Investigation, edits, and initial review took about three minutes before the first build. The one migration profile launch took about two minutes, followed by about one minute of startup and queue activity before full compilation. One full artifact build took about six minutes and twenty seconds. The focused decompiler command took 33 seconds including the incremental build. The initial RPC build failed after about 1 minute 47 seconds because the running backend locked the executable. Its incremental retry took about 2 minutes 4 seconds. The first CTest run took 17 seconds and exposed the test's publication timing assumption. Rebuilding the test took 15 seconds, and its focused rerun took 13.5 seconds. The RPC build and test overlapped the artifact build. Checking the backend lock before building the RPC test target would have avoided the linker retry. Existing full-migration coverage was re-used, and only focused backend cases were run for this goal.

## Final Outcome

All 26 previously reported compiler error records were eliminated in a fresh end-to-end build of the fixture. The namespace-only receiver and receiver-owned scoped enum now compile. Both focused validation paths passed. The generated executable remains in the validated migration profile. Its backend process was stopped to release the build executable for RPC integration validation.
