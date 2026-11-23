# Resolve Image-Relative Global Initializers

## Task Statement

Fix materialized global initialization in `C:\RE\wt\materialized-global-init-plan` so image-relative RTTI offsets that already have project references resolve to generated global addresses. Preserve the target global's namespace, use its generated declaration and dependency information, add regression coverage, and validate the backend change.

The user attached a screenshot showing `Base_Class_Array` initialized from the numeric RVA `0x13b78`, while a generated global named `Base_Class_Descriptor_at__0_1_0_64` exists at the corresponding image address. The expected result is a C++ address expression for that global rather than a numeric cast.

## Execution Timeline

- 2026-11-21 23:08 UTC — Began investigation in the requested backend worktree and created this task report.
- 2026-11-21 23:10 UTC — Inspected the migration fixture's SQLite projection with bounded address/identity queries. Confirmed a data reference from `Base_Class_Array` at `0x140013b68` to `Base_Class_Descriptor_at__0_1_0_64` at `0x140013b78`; the stored value is the 32-bit RVA `0x13b78`.
- 2026-11-21 23:12 UTC — First resolver change allowed exact image-base-relative values, but a migration still produced numeric initializers. Follow-up inspection showed the RPC layer discarded these slots because it assumed every pointer occupied the 8-byte target ABI width.
- 2026-11-21 23:20 UTC — Changed pointer-slot metadata and capture to retain and use the pointer type's storage width. Added focused tests for a 32-bit slot in an x64 target and for resolving its RVA to a namespaced global.
- 2026-11-21 23:24 UTC — Focused source-materialization tests passed.
- 2026-11-21 23:25–23:36 UTC — Rebuilt the backend through `rpc_compile`; the broad rebuild was required by the changed core C++ module contract. All 405 build steps completed successfully.
- 2026-11-21 23:37–23:40 UTC — Ran `pnpm run dev:extension:migration` from the paired frontend worktree. The profile rebuilt the backend and launched the Extension Development Host with a fresh migration destination.
- 2026-11-21 23:42 UTC — Inspected the newly materialized `globals/default.cpp`; the RTTI initializer now names the generated target global, with the expected namespace. Re-ran the focused tests after restoring an unrelated existing test fixture to its original 64-bit shape; they passed.
- 2026-11-21 23:57 UTC — Strengthened the image-relative regression to assert the generated header include and global dependency metadata, then reran the focused tests successfully.

## Implementation Details

- [`core/domain/source_materialization_input.cppm`](../core/domain/source_materialization_input.cppm) now records each collected pointer slot's declared storage width. This can differ from the target ABI width for encodings such as PE `ImageBaseOffset32`.
- [`runtime/rpc/backend_source_rpc_globals.cppm`](../runtime/rpc/backend_source_rpc_globals.cppm) now uses that slot width both to keep slots whose storage is narrower than the target pointer size and to read their initialized value. It marks a resolved target as image-relative only when the exact raw value equals `target_address - preferred_image_base`.
- [`services/source_materialization/src/global_initializer_planner.cppm`](../services/source_materialization/src/global_initializer_planner.cppm) retains the existing absolute-address consistency rule and additionally accepts the verified RVA representation. It emits the resolved generated entity expression and continues recording declaration-header and entity dependencies.
- [`services/source_materialization/tests/global_initializer_planner_tests.cppm`](../services/source_materialization/tests/global_initializer_planner_tests.cppm) verifies a 4-byte pointer slot is preserved on an 8-byte target.
- [`services/source_materialization/tests/materialization_service_tests.cppm`](../services/source_materialization/tests/materialization_service_tests.cppm) verifies a 32-bit RVA initializer resolves to a generated global in `game` namespace, includes the target declaration header, records both the included generated file and global-entity dependency, and does not report a bytes/reference mismatch.

## Problems and Resolutions

- The initial RVA comparison was not enough: the RPC capture code filtered out a pointer slot if `target_pointer_size` (8) exceeded its 4-byte storage extent. It also decoded the slot as 8 bytes, combining the RVA with adjacent bytes. Both behaviors came from treating ABI pointer width as the per-slot encoding width. The slot collector now carries the current pointer descriptor's width, and capture uses it consistently.
- The first build command used POSIX environment assignment syntax in PowerShell and failed immediately. Re-ran with `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'`.
- A migration command was first run from the extension package directory, which does not define the profile script. Re-ran from the paired frontend repository root.
- An earlier profile instance held the backend executable during rebuilding. Stopped the exact backend process (authorized by the user earlier in this session), then rebuilt and launched the migration profile successfully.
- The first migration after adding only the planner RVA check still showed numeric values. This was useful contrary evidence and directly exposed the narrow-slot capture bug. The final migration after the storage-width fix produced global references.

## Validation

- `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat source_materialization --test --gtest_filter="GlobalInitializerPlanner.RetainsNarrowPointerStorageWidthForImageRelativeSlots:SourceMaterializationService.ImageRelativeGlobalPointerUsesTheResolvedGeneratedGlobal"` — final two invocations passed: 20.5 seconds after the test-fixture correction, then 13.6 seconds after adding include/dependency assertions. An earlier invocation also passed before those final adjustments. CTest reported the source-materialization test executable passed.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat rpc_compile` — passed, compiling the backend RPC static library and all transitive C++ modules. Command wall time was approximately 11 minutes; serialized module compilation was used to avoid known MSVC IFC collisions.
- `pnpm run dev:extension:migration` from `C:\RE\wt\materialized-global-init-plan\re-vscode` — the final invocation passed: frontend build, backend build, extension preparation, and migration-profile launch completed. An earlier migration after the first resolver change still emitted numeric values and helped expose the slot-width bug.
- Fresh generated output: `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-YB5Ixa\recode\globals\default.cpp`, line 47:
  `::RTTI::BaseClassDescriptor_32____image_base_relative Base_Class_Array[1] = {static_cast<::_s__RTTIBaseClassDescriptor__*>(&::std_::exception::RTTI::Base_Class_Descriptor_at__0_1_0_64)};`
  The same output resolves other `Base_Class_Array` entries to generated globals in `::std_::bad::exception::RTTI` and `::type::info::RTTI`. The generated translation unit includes `globals/default.h`, which declares the target globals.
- No full backend test suite was run; validation was scoped to the affected source-materialization tests, a complete backend compile, and a real migration-profile materialization.
- The frontend build emitted its existing non-fatal Vite warning that one minified chunk exceeds 500 kB.

## Performance and Process Reflection

- Total wall-clock duration was approximately 49 minutes, from report creation at 23:08 UTC through final verification at 23:57 UTC.
- Estimated effort: investigation and projection inspection ~8 minutes; implementation and test updates ~10 minutes; compile/test/build waiting ~25 minutes; profile launch and output verification ~4 minutes; shell and process setup/retries ~2 minutes.
- The focused source-materialization command was invoked four times: once failed immediately due to PowerShell environment-assignment syntax, then three passed (one before final test adjustments, and two after). The last two took 20.5 and 13.6 seconds. The final `rpc_compile` was run once and took approximately 11 minutes. The migration profile produced one earlier counterexample and one successful final run; a separate wrong-directory `pnpm` invocation failed immediately because that directory lacks the script.
- `rpc_compile` rebuilt hundreds of module steps because a core module contract changed. The targeted source-materialization test executable was used for fast feedback before that broader compile.
- No agents or parallel worktrees were used. One prior profile backend had to be stopped to release the executable lock. A wrong-directory profile invocation failed immediately and was rerun from the repository root.
- A reusable helper or backend-level fixture for pointer slot extraction would make future encoding-width regressions cheaper to isolate; the real migration check remains valuable for validating persisted references, namespace lookup, and generated source together.

## Final Outcome

Completed. Image-relative pointer slots are now read at their declared width, verified against the referenced target's preferred-image-base-relative address, and emitted as generated global address expressions with the correct namespace. Focused regression tests, the backend compile, and a fresh migration-profile materialization all passed. No known task-specific limitation remains; a full backend test suite and compilation of the entire migrated output were outside this focused validation.
