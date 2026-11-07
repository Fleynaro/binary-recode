# Generated Field Type Token F2 Mapping

## Task Statement

Investigate and fix F2 resolution when the cursor is on a data-type token in a field declaration in a materialized C++ type header. Add focused unit or integration regression coverage below frontend E2E level. Continue in the existing paired `source-action-mapping-fix` worktree, keep the main checkout untouched, and do not use computer-use automation.

The user attached a screenshot showing the `Entity` struct in generated `recode/types/ghidra/engine/engine.h`, with the caret on `int4_1` in `int4_1 id; // offset 8 | No comment`. The diagnostic reports zero-based cursor line 25, character 6, inside token columns 4-10. The source path gate passes; the document is generated and managed; the backend is ready; but `source/resolveSymbol` returns `no-mapping` and editor context reports `no-symbol-mapping`.

## Execution Timeline

- 2026-11-06 18:17:08 UTC: Started the investigation and created this report in the paired worktree.
- About 18:25 UTC: Reproduced the missing mapping through the live backend RPC agent and inspected the correlated Tempo trace. Confirmed the source-map request is bounded and fast, and that the mismatch is in fallback source-name collision resolution.
- About 18:32 UTC: Added a reusable source-spelling collision check, switched the runtime fallback to use it, and added renderer and source-map unit regressions.
- 2026-11-06 18:40 UTC: Both source-materialization test runs passed; RPC runtime compilation passed; reviewed the final worktree diff and confirmed the main checkout was not modified by this task.

## Implementation Details

Updated [type_rendering.cppm](../services/source_materialization/src/type_rendering.cppm) with `TypeRendering::has_duplicate_source_name`, which checks collisions using the source spelling actually emitted for a descriptor. Updated [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm) to use the helper in its bounded, on-demand collision fallback. For the reported case, GZF signed 4-byte `int` emits as `int4`; checking that spelling finds canonical `type.int4`, so the imported type receives `int4_1`, matching the generated header.

Added a renderer regression in [type_rendering_tests.cppm](../services/source_materialization/tests/type_rendering_tests.cppm) for GZF `int` colliding with canonical `int4`. Added a source-map regression in [source_map_builder_tests.cppm](../services/source_materialization/tests/source_map_builder_tests.cppm) that places the cursor inside `int4_1` and asserts it selects the field's `type` edit facet. Updated the source materialization implementation and test READMEs.

## Problems and Resolutions

The descriptor's project name and emitted source name differ: `TypeRendering::source_name` maps a GZF signed 4-byte `int` to `int4`, and the project-wide generated source-name index assigns the imported descriptor `int4_1` because canonical `type.int4` owns `int4`. When the cached metadata index is unavailable, `generated_source_text_context` checked `data_type_by_name(namespace, type.name)`; that queried `int`, missed the collision, and returned `int4`. The source-map builder therefore could not find the `int4_1` token.

The fallback now queries the emitted spelling and retains the existing numeric suffix lookup. The fix is bounded to indexed type-name lookups and does not scan the project type catalog. No frontend changes were needed.

## Validation

Validation completed:

- `.\build.bat source_materialization --test` was run twice. The first run built the service and test target, then passed CTest 1/1 in 0.40 s; command wall time was 30.93 s. After making the source-map regression derive `int4_1` from the collision index, the incremental second run passed CTest 1/1 in 0.07 s; command wall time was 6.95 s.
- `.\build.bat rpc_compile` compiled the changed RPC runtime successfully in 205.53 s. It reconfigured the existing build and processed a 389-action Ninja plan; no tests run in this compile-only mode. The output contained unrelated existing MSVC C4251 warnings in analyzer modules.
- `git diff --check` passed three times.
- Before the fix, the live `source/resolveSymbol` reproduction returned null. The reported request used operation ID `op_915c7a25b0f14fd9af9d67dcff54f1cb` and trace ID `e306f753d36f1bd18ea442a323e5e843`. Tempo showed `source/map` completing in about 41 ms with a three-batch selected-header descriptor prefetch.

The full RPC integration suite and frontend E2E were not run: the RPC contract and frontend were unchanged, and the renderer plus source-map unit targets directly cover the corrected fallback and cursor selection. No computer-use automation was used.

## Performance and Process Reflection

About 24 minutes elapsed from task start through final review (18:17:08 to about 18:41 UTC). Estimated work breakdown: about 8 minutes investigating/reproducing, 7 minutes implementing the helper, regressions, and documentation, about 4 minutes running builds/tests, and about 5 minutes reviewing output and maintaining the report. The focused test command ran twice: 30.93 s for the initial target build/test and 6.95 s for the incremental test rerun; each CTest invocation passed 1/1. The RPC compile ran once and took 205.53 s. The second source-materialization run was appropriate after changing that regression to use the actual collision index. The RPC compile was broad because the existing CMake/Ninja configuration rechecked project inputs and generated a 389-action plan; it compiled the changed RPC module and linked the target successfully. Two exploratory searches failed without changing files: `rg -n "type/create|dataTypeDescriptor|DataTypeDescriptor" runtime/rpc/service/backend_type_rpc.cppm runtime/rpc/service` exited 1 in about 0.48 s because the first path does not exist, and `rg -n "add_library.*source_materialization|source_map_builder_tests|backend_service_type_file_tests|type_file_integration_tests" CMakeLists.txt services runtime build* tests` exited 1 in about 0.82 s because `build*` was passed as an invalid path. One report-patch attempt also failed because a dash in the existing text was misdecoded; the report was rewritten in English and validation was recorded. No parallel agents, worktree conflicts, or code retries occurred. On a similar task, inspect test target and build-cache state before starting the production runtime target to better predict the first Ninja graph size.

## Final Outcome

The F2 failure on a collision-suffixed field type is fixed in the existing paired worktree. Two focused unit regressions cover GZF emitted-name collision lookup and cursor selection on `int4_1`; both test runs passed, and the changed RPC runtime compiled. The final diff is clean under `git diff --check`. No frontend files were changed, no computer-use automation was used, and the main checkout's pre-existing dirty state was left untouched. Full RPC integration and frontend E2E remain unrun because the affected behavior is covered below E2E level and no RPC contract or frontend code changed.

