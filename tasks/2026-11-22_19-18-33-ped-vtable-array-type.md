# Change Ped Vtable Global Type

## Task Statement

Change the global `__7Ped_engine_6B` to the type `void_t*[2]` in the `C:\RE\wt\materialized-global-init-plan` worktree. If the edit produces an error, diagnose it with Grafana/Tempo and fix the cause. Relaunch the `dev:extension:migration` profile after the change.

## Execution Timeline

- 2026-11-22 19:18:33 UTC — Started the task and created this execution report.
- 2026-11-22 — Launched the migration profile, found `__7Ped_engine_6B` (`Symbols:1390`) and its existing pointer type, then created a two-element array descriptor with 16-byte size and 8-byte alignment.
- 2026-11-22 — The first `source/setSymbolType` request returned `Unknown global variable`. Inspected its Tempo trace and the mutation path; the validation incorrectly required the symbol to have been entered into the generated-global name cache by a prior source operation.
- 2026-11-22 — Confirmed the immediate workaround (same-name rename followed by type assignment) generated the expected declaration/definition. Fixed the shared setter to resolve project-backed globals directly and added a regression test that edits the GZF vtable global without a preceding rename.
- 2026-11-22 — Focused backend integration build/test passed all 7 CTest targets. Relaunched the migration profile with the fix, registered the declaration and definition paths, assigned the array type directly, and checked the generated `.h` and `.cpp` files.

## Implementation Details

Created the data type `type.recode.ped_vtable.void_ptr_array2`: an array of two elements whose element type is the migrated `void_t *` type (`ghidra.type.288230376151711746`), with size 16 and alignment 8. Assigned it to global `Symbols:1390` (`__7Ped_engine_6B`) in the active migration project. The declaration and definition layouts are `globals/default.h` and `globals/default.cpp`.

`runtime/rpc/service/source/mutations.cppm` now falls back to `SourceMutationContext::resolve_project_global` when a global type edit has no generated-global name-cache entry. The setter records the resolved stable project identity/name and uses that canonical identity for the type override, global-header publication, and dependent invalidation. This lets a project-backed GZF data symbol be edited without an unrelated rename first.

`runtime/rpc/tests/integration/backend_service_project_tests.cppm` now exercises the vtable global type mutation without the prior same-name `source/renameSymbol` call, so the test covers the failure mode directly.

## Problems and Resolutions

The initial setter rejection was `Unknown global variable: Symbols:1390`. Tempo traces `e87145e78b9555d05d7565fc4c12bd33` and `fdae078a53fa31a69b90e83b516d3fd8` show the handler rejected the request in about 4 ms after pinning the project snapshot; the trace has no deeper failing storage operation. Source inspection identified the check against `global_symbol_names` as the cause. A same-name rename registered the symbol and let the edit work, confirming the missing cache entry was the blocker. The permanent fix resolves the Ghidra symbol through the existing indexed project-global resolver instead.

The migration profile starts with an empty generated-source catalog. For the live profile, registered the global's declaration in `globals/default.h` and its definition in `globals/default.cpp` before applying the type. This uses the existing global source-layout RPCs and left both paths at the requested default layout.

## Validation

- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationMapsVtableStoreToBodyAssignment` — passed; all 7 registered CTest targets passed (CTest-reported 14.28 seconds). The changed regression now applies the type directly without the former rename workaround.
- `pnpm run dev:extension:migration` in the paired frontend worktree — passed after the backend fix; rebuilt frontend/backend and opened the migration Extension Development Host. The Vite build reported its existing large-chunk advisory.
- Live RPC on the final migration instance — project reached `ready`; `type/create` returned an array with two elements and size 16; `source/setSymbolType` succeeded without a rename and invalidated `globals/default.h`.
- Checked the generated files under the live profile's temporary `recode/` root: `globals/default.h` contains `extern void_t *__7Ped_engine_6B[2];`; `globals/default.cpp` contains `void_t *__7Ped_engine_6B[2] = {...};`.
- `git diff --check` — passed.

## Performance and Process Reflection

Elapsed wall time from report creation to final validation was about 24 minutes (19:18–19:42 UTC). The initial profile/backend configuration rebuild and final profile rebuild accounted for most waiting; the focused CTest phase took about 14 seconds. The focused command was run once after changing the regression test and passed. The migration profile was launched twice: first to reproduce and inspect the original edit error, and again after the backend fix for final live validation. One type-set call failed twice before diagnosis; both Tempo traces were inspected. A brief missing-`imageId` diagnostic RPC call was a caller-parameter mistake; the retry succeeded. No UI automation was used. The task added no file walk or unbounded index; direct global resolution reuses the existing indexed project-symbol lookup.

## Final Outcome

The live migration profile now shows `__7Ped_engine_6B` as `void_t *[2]` in both its generated declaration and definition, and the setter no longer needs a prior rename to recognize a project-backed global. Backend regression test and all registered CTest targets pass. The type override and generated project files belong to the currently running temporary migration project; restarting or closing that profile creates a fresh migration destination and resets this session-local edit.
