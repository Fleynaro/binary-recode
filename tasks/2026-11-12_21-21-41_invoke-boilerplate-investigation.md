# Execution Report: Invoke Boilerplate Investigation

## Task Statement

Investigate why the source materializer emits repeated `function_pointer_traits` and `invoke` helper definitions into generated per-function `.cpp` files whenever an indirect call needs `invoke`. Determine where the behavior should be changed to define the helper once, assess whether moving it into a built-in/shared source is viable and whether it introduces compile or symbol-navigation problems, and identify the relevant implementation and validation locations. Do not make implementation changes.

## Execution Timeline

- 2026-11-12 21:21:41 UTC: Started repository investigation; confirmed current worktree has a pre-existing untracked task report unrelated to this request.
- 2026-11-12 21:22 UTC: Located the call rewrite in the source materialization service and the adapter text in the runtime function artifact builder.
- 2026-11-12 21:23 UTC: Traced generated function include composition, the shared generated builtins header, and existing focused rewrite coverage. No product code was edited.

## Implementation Details

- No product files changed. The request was investigation-only.
- [source_text_rewriter.cppm](../services/source_materialization/src/source_text_rewriter.cppm) rewrites resolved direct calls whose supplied argument count does not match the recovered callee signature to `::recode_materialized_call_detail::invoke(...)`. This is a narrow call-arity adaptation; it is not applied to every indirect call or every call site.
- [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm) contains `recovered_call_arity_adapter_source()` and, when at least one such rewrite occurred in a function, prepends that helper text to that function's generated `.cpp`. The block appears once per affected translation unit, regardless of how many adapted calls that function contains.
- [text_builder.cppm](../services/source_materialization/src/text_builder.cppm) adds `types/builtins.h` as a direct include of every generated function declaration header. Function `.cpp` composition includes its own function header through `own_header_path` in the normal runtime path ([materialization_service.cppm](../services/source_materialization/src/materialization_service.cppm)). This makes the existing per-project builtins header a plausible shared physical home for the helper; alternatively, a new dedicated support header could be created, but its publication, generated-file inventory, include dependencies, and VS Code discovery would need to include it.
- [generated_header_manifest.cppm](../runtime/rpc/service/source/generated_header_manifest.cppm) currently inventories headers under `types/` plus `globals/default.h`. A new support-header path would require updating this lifecycle/inventory path. Putting the helper in `types/builtins.h` avoids introducing a new generated file/path, though it broadens that prelude beyond primitive declarations.
- Factoring a function template into a shared header is safe under normal C++ ODR rules when its definition is identical and available in each translation unit. It removes repeated generated source text, but does not mean the compiler sees the template only once: each translation unit includes and may instantiate it. A single separately compiled non-template implementation cannot replace this generic helper without changing its design because signatures and calling conventions are compile-time types.
- The move itself should not change call behavior or add a linker dependency. Integration conditions: every rewritten `.cpp` must reach the shared header; the generated header must be published and present in the C++ workspace; compiler defines must preserve the existing MSVC calling-convention branches; and the source tree/index must expose the helper for navigation. The existing `reinterpret_cast` to a variadic function-pointer type is ABI-sensitive behavior already present today; moving it does not validate or alter that behavior.
- Current focused coverage in [source_text_rewriter_tests.cppm](../services/source_materialization/tests/source_text_rewriter_tests.cppm) verifies source rewriting, but does not cover relocating the adapter or compiling a generated translation unit that uses it. A future implementation should test one shared helper include and compile an adapted generated call under the declared target configuration.

## Problems and Resolutions

- Broad initial search matched many unrelated runtime uses of `std::invoke` and `reinterpret_cast`; narrowed follow-up to generated-source materialization code.
- One exploratory read used the mistaken path `services/rpc/service/source/function_artifact_builder.cppm` and returned file-not-found; repository search identified the actual path under `runtime/rpc/service/source/`.
- One CMake search named a nonexistent top-level `cmake/` directory and returned exit code 1; the relevant target definition was found in `services/source_materialization/CMakeLists.txt`.

## Validation

- No builds or tests run; this is an investigation-only task and the user explicitly asked not to fix anything. The focused suite is registered as `source_materialization_tests` in [CMakeLists.txt](../services/source_materialization/CMakeLists.txt), but running it would not validate the proposed include relocation without implementation changes.
- Repository status was checked at the beginning and end. At the end, `runtime/rpc/tests/integration/backend_service_source_map_tests.cppm` had a tracked 37-line addition; it was not present in the initial status output, this investigation did not edit it, and it was left untouched. The unrelated untracked report `tasks/2026-11-13_02-18-46_migration-source-mapping.md` was also preserved.

## Performance and Process Reflection

- Wall-clock duration: approximately 3 minutes 27 seconds (2026-11-12 21:21:41–21:25:08 UTC).
- Time was spent investigating and documenting; no product editing, builds, tests, waits, retries, or parallel agents were used. Search commands completed in under 6 seconds each; no long-running validation was needed for this read-only request.
- One broad `rg` search produced truncated output; narrower searches located the exact rewrite, composition, and include paths. A wrong-path read and a search naming a missing `cmake/` directory each failed once and were corrected using paths discovered in the repository. A tracked source change appeared between the initial and final status checks; its diff was inspected to verify this task had not produced it, then it was preserved.
- For a follow-up implementation, a focused source-materialization test plus generated-source compile check is the right first feedback loop; a full project build is not needed for each iteration.

## Final Outcome

- Investigation complete; no fixes made. The repeated code is currently one helper copy per generated function `.cpp` that contains at least one adapted direct call.
- A shared generated header is feasible. The lowest-scope candidate is the already-included `types/builtins.h`; a dedicated support header is cleaner by responsibility but requires generated-file publication, inventory, include, and editor-discovery changes.
- No fundamental compile or link problem is expected from moving the inline template definition into a shared header, provided all affected translation units include it and the supported target compiler configuration is preserved. The present ABI cast remains an independent behavior/risk.
- Follow-up work, if requested: move the helper into the selected shared header, replace per-function prepending with a conditional include or rely on the existing function-header include, test the generated source shape, and compile a representative generated translation unit with an adapted call.
