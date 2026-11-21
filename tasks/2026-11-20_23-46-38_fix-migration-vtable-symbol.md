# Execution Report: Migration Vtable Symbolization

## Task Statement

Fix the migration-profile decompiled C++ for `FUN_140001ED0` so the store of the Ped vtable uses the project global `__7Ped_engine_6B` instead of the numeric address `0x14000c348`. Trace the migration path, correct the responsible layer, preserve analysis-profile behavior, and add focused regression coverage. Validate with the requested `dev:extension:migration` profile and compile/test checks appropriate to the change.

The user attached a Ghidra screenshot showing `engine::Ped::vftable` at `0x14000c348`, the mangled name `??_7Ped@engine@@6B@`, and the constructor's vtable assignment. The checked-in analysis report already renders `engine::Ped::vftable`; this task specifically requires migration output to name the existing materialized global `__7Ped_engine_6B`.

## Execution Timeline

- 2026-11-20 23:46:38 UTC — Began in the existing paired worktree `materialized-global-init-plan`.
- Investigated the migration representation and service symbol-resolution path. Migration labels can be `SymbolKind::label` with the actual extent/type stored on an exact-start `DataObject`; the decompiler only accepted data symbols and therefore lost those labels during global resolution.
- Updated the service to treat only labels backed by an exact `DataObject` as global data, recover their type and extent, and query labels at covered data-object root addresses in bounded range batches.
- Added a focused regression test for the imported Ped vtable label, including exclusion of an unrelated code label without a backing `DataObject`.
- Ran the migration development profile, inspected its migrated project and generated global header, then rebuilt and reran the focused C++ checks after strengthening the regression test.
- 2026-11-21 00:05:30 UTC — Final validation and report update.

## Implementation Details

- [`services/decompiler/decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm): recognize typed imported labels as native global data symbols only when backed by an exact-start data object; use the data object's type and extent when the label has no direct type; query labels alongside named data symbols for the bounded set of accessed data-object roots.
- [`services/decompiler/tests/decompiler_service_provider_tests.cppm`](../services/decompiler/tests/decompiler_service_provider_tests.cppm): cover `Symbols:2896` / `__7Ped_engine_6B` at `0x14000c348`, its typed array extent, authoritative imported type, and rejection of an unbacked code label.
- The existing analysis snapshot was left unchanged. The implementation reuses the same native symbol-resolution path for both profiles and preserves its handling of ordinary data symbols.

## Problems and Resolutions

- The first two build attempts failed because the label-query block had been inserted twice, causing a local `root_labels` redefinition. Removed the duplicate block; subsequent builds succeeded.
- The migration profile imports the fixture and generates project globals but does not automatically open/decompile `FUN_140001ED0`. The generated migration global header contains `__7Ped_engine_6B`; decompiled rendering is covered by the focused service regression, but the profile itself did not produce a function report for direct visual comparison.
- The first migration profile run performed a clean full backend build in this worktree and staged the extension's Python runtime; this was setup work, not a code failure.

## Validation

- `cmd /c build.bat decompiler --test --gtest_filter=DecompilerServiceSymbolProvider.ResolvesTypedImportedLabelAsGlobalDataSymbol` — final run passed. `build.bat` built the decompiler targets and CTest ran all 6 decompiler test executables; 6/6 passed. Total CTest time: 0.67 seconds.
- The focused build/test command was run 4 times: 2 attempts failed on the duplicate local declaration, then the corrected test passed, and the final strengthened test passed. The final incremental invocation took about 30 seconds including build setup; its CTest run took 0.67 seconds.
- `pnpm run dev:extension:migration` from the paired frontend worktree — exited successfully and started the real VS Code migration development host. Frontend build succeeded (Vite emitted its existing large-chunk warning); the full backend RPC build also succeeded.
- Inspected the isolated migration project's `project.json`: `analysisComplete` is `true`; backend logs record a successful `project/migrate` response. The generated `recode/globals/default.h` contains `inline void_t *__7Ped_engine_6B{};`.
- `git diff --check` — passed.
- The profile does not automatically decompile the target constructor, so no claim is made that its live UI rendering was directly inspected.

## Performance and Process Reflection

- Total elapsed wall-clock time: approximately 18 minutes 52 seconds (from UTC timestamps above).
- Estimated effort: investigation 7 minutes; editing 3 minutes; C++ build/test iterations 2 minutes 6 seconds; migration profile build/package/launch about 3 minutes 40 seconds; final artifact/log inspection and reporting about 3 minutes; remaining tool and environment overhead about 3 minutes.
- Four focused C++ command invocations were used. The initial clean build and the migration profile each had to compile a large portion of the backend because this worktree lacked ready artifacts. Later focused runs reused the build and kept validation narrow.
- No parallel agents or worktree conflicts occurred. The only retries were the two compile failures from the duplicated query block; removing the duplicate resolved both.
- A similar change would be faster with a prebuilt paired worktree and a migration-profile option that requests a selected function's decompilation report automatically.

## Final Outcome

- Implemented migration-aware vtable label resolution and added focused regression coverage.
- The migration profile builds, launches, imports its fixture, and materializes the expected Ped global. The analysis report remains unchanged.
- C++ decompiled rendering is covered through the symbol-provider regression because the profile does not automatically decompile `FUN_140001ED0`; a direct function-report assertion remains a possible follow-up if automatic migration-profile function reporting is added.
