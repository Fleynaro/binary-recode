# Resolve Imported Function Pointer Globals

## Task Statement

Update materialized global initializer resolution in `C:\RE\wt\materialized-global-init-plan` so globals such as `__imp_LeaveCriticalSection` resolve to the matching imported API function instead of retaining numeric address offsets. Use `::re::imported_api` to obtain the function address, deriving the library and function names from the matching IMPORT function in the project. Identify imports by the stored address/offset and project function entries, not by parsing the global's `__imp_*` name. Add regression coverage and validate the backend change.

The user attached screenshots showing `__imp_*` globals currently initialized with numeric offsets in `globals/default.cpp`, for example `__imp_LeaveCriticalSection` with `0x16140`, while imported functions are present in generated library headers such as `types/libs/kernel32.h`. The desired initializer should use the imported API lookup helper and the IMPORT function's identity.

## Execution Timeline

- 2026-11-22 00:13 UTC — Started implementation in the requested backend worktree and created this report.
- 2026-11-22 00:14 UTC — Inspected the existing migration projection read-only. Confirmed import FunctionSnapshots are marked external and have indexed entry addresses equal to their IAT/global slot addresses (for example `LeaveCriticalSection` at `0x14000c0c8`, namespace `KERNEL32_DLL`); the stored bytes are a different RVA (`0x16140`) into the import-name area. Therefore resolution must query IMPORT functions at the pointer slot's address, not parse the global name or interpret the import-name RVA as an API entry.

## Implementation Details

The backend now batches `function_prototypes_at` lookups for global pointer-slot addresses (64 addresses per query batch). It selects only external IMPORT functions with a library namespace and associates each by the exact entry address. This avoids deriving identity from the global's spelling and avoids treating the IAT's stored import-name RVA as the function address. Ambiguous duplicate import functions at one slot remain unresolved with a diagnostic.

Resolved IMPORTs are included in the generated-source dependency set using their generated library declaration header, for example `types/libs/kernel32.h`. The materialization input carries an explicit imported-function flag and the API's DLL/export names. The initializer planner emits `::re::imported_api<decltype(&::KERNEL32_DLL::LeaveCriticalSection), "KERNEL32.DLL", "LeaveCriticalSection">{}.address()` and casts it to erased pointer types such as `void_t*`. DLL names are normalized from the imported function namespace. The existing `::re::imported_api` helper now exposes `address()` for use in static global initializers while preserving its call operator.

Changed files:

- [`core/domain/source_materialization_input.cppm`](../core/domain/source_materialization_input.cppm) — carries imported API identity in pointer-resolution results.
- [`runtime/rpc/backend_source_rpc_globals.cppm`](../runtime/rpc/backend_source_rpc_globals.cppm) — performs batched import lookup by pointer-slot address and gathers generated-header dependencies.
- [`services/source_materialization/src/global_initializer_planner.cppm`](../services/source_materialization/src/global_initializer_planner.cppm) — renders imported function addresses in global initializers.
- [`services/source_materialization/src/text_builder.cppm`](../services/source_materialization/src/text_builder.cppm) — exposes the helper's resolved address.
- [`services/source_materialization/tests/materialization_service_tests.cppm`](../services/source_materialization/tests/materialization_service_tests.cppm) and [`services/source_materialization/tests/type_rendering_tests.cppm`](../services/source_materialization/tests/type_rendering_tests.cppm) — regression coverage.

## Problems and Resolutions

The first migration-profile run failed when its backend rebuild attempted to replace `recode-backend.exe` and `abseil_dll.dll` while PID 1460, a backend from the same worktree, was still holding those files. The backend build itself had already succeeded. After confirming the executable path, stopped that one process and reran the profile; the retry completed successfully.

The first attempt to pass JSON through `rpc-agent.bat call` lost quotes under Windows argument parsing. Switched to its supported `call-base64` mode, which returned the exact global and generated file metadata.

## Validation

- Passed focused test command from `C:\RE\wt\materialized-global-init-plan\re`:
  `build.bat source_materialization --test --gtest_filter="SourceMaterializationService.ImportedFunctionPointerInitializerUsesAddressResolverAndDependencies:SourceMaterializationTypeRendering.EmitsGhidraFloatingPointPrimitiveAliases"`
  Result: `source_materialization_tests` passed; CTest test time 0.06 s and reported total test time 0.53 s. The command took approximately 4 minutes including CMake/vcpkg configure/setup. Ran once.
- Passed backend compilation command:
  `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat rpc_compile`
  Result: `Build completed successfully`, RelWithDebInfo. Ran once. This rebuilt 461 compilation/link steps after the domain module changed.
- Passed the requested migration profile command from `C:\RE\wt\materialized-global-init-plan\re-vscode`:
  `pnpm run dev:extension:migration`
  Result: frontend build, RPC backend build, package preparation, and real migration Extension Development Host launch succeeded on retry. The initial run failed solely due to the locked executable described above. The frontend build emitted the existing Vite large-chunk advisory (one JS chunk about 998 kB); build completed.
- Used `runtime/rpc/rpc-agent.bat discover`, then `call-base64 ... project/status {}` and `call-base64 ... global/get` / `source/file/get` against the migration backend. The generated artifact was at the fresh temporary migration destination's `recode/globals/default.cpp`.
- Confirmed that file includes `types/libs/kernel32.h`, contains 58 `::re::imported_api<...>.address()` initializers, and has `__imp_LeaveCriticalSection` initialized with `KERNEL32.DLL` and `LeaveCriticalSection`; its previous numeric `0x16140` initializer is absent.
- `git diff --check` passed. No full backend test suite or full generated-project compile was run; this change was covered by focused materialization tests, backend compilation, and a fresh migration profile.

## Performance and Process Reflection

Total wall-clock duration was approximately 38 minutes (from the task start timestamp to the final report update). Time was spent mainly in initial CMake/vcpkg setup and serial C++ module rebuilds; focused test execution itself took under one second. The first migration profile attempt consumed about 1 minute before hitting the locked-file condition; identifying the exact process and retrying cost about 8 minutes including the backend rebuild. The successful profile build/launch and RPC inspection took about 7 minutes. Times are approximate based on command start/end observations.

The build was run with `CMAKE_BUILD_PARALLEL_LEVEL=1` to avoid resource spikes; after the domain interface changed, the broad RPC compile rebuilt 461 graph steps. Reusing the same migration profile directory while a previous backend was alive caused the only avoidable retry; checking the exact executable owner before the profile launch would have saved that attempt. The address batches are capped at 64 entries and use the existing indexed address-query interface, so added query work scales with the bounded pointer-slot set and does not scan all functions. No additional project-wide in-memory index was introduced.

## Final Outcome

Implemented address-based IMPORT function pointer resolution and runtime API address initialization. The regression test, backend compile, fresh migration profile, and artifact inspection all pass. No remaining known limitation affects the demonstrated import case. A full backend test suite and full materialized-project compile remain outside this task's validation; only the focused test and compilation/profile checks listed above were run.
