# Hidden Return Prototype Propagation

## Task Statement

Determine why the decompiler recognizes an ABI hidden return parameter but generated function declarations omit it, then implement a principled fix. The hidden return must be represented as the first ABI parameter, consistent with Ghidra's ordinary function-call model. Replace the spelling-based workaround with structured decompiler metadata, add focused regression tests, and validate the affected declaration and call-generation paths without running the full backend suite.

## Execution Timeline

- 2026-11-19 04:21 +05:00 — Started by inspecting the native prototype capture, service boundary, durable builder input, and source declaration renderers.
- 04:24 — Confirmed `DecompilerImpl` records `ProtoParameter::isHiddenReturn()` in `RecoveredPrototypeDescription`, but `DecompilerService` copied C text and other artifacts without transferring that ABI fact into `core::Decompilation`.
- 04:26 — Added a structured hidden-return flag and recovered name to the runtime decompilation value; changed artifact generation to use those fields rather than searching the function body for `rethidden` spellings.
- 04:29 — Threaded the flag through function header and definition rendering; persisted it in durable build input and generated artifacts. Advanced the build-input version to 2 and artifact presentation schema to 22 so old presentations rebuild.
- 04:31 — First focused RPC build was blocked because `recode-backend.exe` held its output files. Found and stopped that local backend process, then reran the build.
- 04:35 — First focused source-renderer checks passed. Added extra pointer-return coverage after noticing Ghidra's prototype uses both pointer return type and a first pointer parameter.
- 04:39 — The new pointer-return test exposed a type-spelling edge case in the declaration renderer. Fixed pointer detection and parameter construction; reran the focused source materialization tests successfully.
- 04:43 — Rebuilt the RPC library against the updated source-materialization library.
- 04:50 — Clarified the model: the ABI return-storage pointer is automatic and immutable; the ordinary persisted/project signature keeps its five explicit parameters. The hidden parameter is carried separately and prepended during source generation.
- 04:56 — Added an assertion to the native decompiler regression test that its first emitted C parameter is the recovered hidden return parameter (`rethidden`). The focused test passed.
- 05:00 +05:00 — Re-ran final focused source-materialization, decompiler, and RPC validations; updated the report.

## Implementation Details

- [`services/decompiler/decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm) now transfers the native hidden-return flag and recovered parameter name into [`core/domain/decompilation.cppm`](../core/domain/decompilation.cppm). This follows the automatic/immutable ABI model shown in the user's Ghidra screenshot: the project's logical signature retains the five explicit GZF parameters, while the hidden return-storage pointer is stored separately and prepended automatically to generated declarations. It is not a user-editable ordinary parameter.
- [`runtime/rpc/service/source/function_artifact_builder.cppm`](../runtime/rpc/service/source/function_artifact_builder.cppm) now renames the native hidden parameter only when native ABI metadata reports one, and passes that flag to declaration rendering. It no longer guesses from `rethidden->` and `return rethidden;` in the function body.
- [`services/source_materialization/src/source_text_rewriter.cppm`](../services/source_materialization/src/source_text_rewriter.cppm) adds the hidden pointer parameter based on an explicit flag. It emits the result pointer first for both value-return and already-pointer-return declarations, avoiding duplicate `*` on Ghidra-style pointer returns.
- [`services/source_materialization/src/text_builder.cppm`](../services/source_materialization/src/text_builder.cppm) and [`services/source_materialization/src/materialization_service.cppm`](../services/source_materialization/src/materialization_service.cppm) pass the metadata consistently when building declarations, headers, and definitions.
- [`runtime/decompilation_index/decompilation_snapshot.cppm`](../runtime/decompilation_index/decompilation_snapshot.cppm) preserves the flag and recovered name in durable build inputs. Restore now requires build-input version 2. [`generated_function_artifact.cppm`](../runtime/rpc/service/source/generated_function_artifact.cppm) stores the flag and uses presentation schema 22, invalidating old source presentations so they are regenerated.
- Updated source-materialization test documentation and [`services/decompiler/GHIDRA_PORT.md`](../services/decompiler/GHIDRA_PORT.md) with the metadata flow and its scope.

## Problems and Resolutions

- **Missing first parameter:** Native decompilation captured the implicit return parameter, but the service boundary discarded the recovered prototype facts. The source materializer then had no reliable signal and used body-text matching as a heuristic. The fix passes the ABI fact as structured data and uses it during declaration generation.
- **Pointer-return spelling:** The regression test initially showed that pointer return types did not get a hidden parameter. The renderer treated a trailing `*` as a reason to stop and then, after the first adjustment, initially constructed the parameter without its own pointer. It now parses the base type separately, keeps the existing return pointer, and emits a pointer parameter.
- **Build output locked:** The first `build.bat rpc --test` failed with Windows access denied for `recode-backend.exe` and `abseil_dll.dll`. Process inspection found a local `recode-backend.exe` (PID 34380) using the build. It was stopped and the build succeeded.
- **Build environment:** A direct `cmake --build` attempt failed because the shell did not have the Visual Studio compiler environment initialized (`cstddef` was not found). The documented `build.bat` wrapper initializes that environment and was used thereafter.
- **CMake dyndep diagnostic:** One RPC rebuild printed a module-location disagreement for analyzer BMI files during dyndep generation; Ninja completed the build and all registered focused CTest entries passed. No source compile error resulted.
- **Compatibility:** Older development artifacts with build-input version 1 will not restore as current inputs, and older generated presentations are stale under schema 22. Re-decompile/rebuild those artifacts from the current project input if needed; no compatibility reader for old development artifacts was added, following repository guidance.

## Validation

- `cmake --build build --target source_materialization_tests --config RelWithDebInfo --parallel 8` — failed in approximately 0.2 seconds because the shell lacked the MSVC environment; recorded above.
- `build.bat rpc --test --gtest_filter=RuntimeRpcGeneratedFunctionArtifact.EmitsHiddenAggregateReturnStorageAsFirstParameterAndUsesOrdinaryCallAbi:RuntimeRpcGeneratedFunctionArtifact.RebuildsSourceMapsAndHighPcodeFromDurableNativeProvenance:RuntimeRpcRecoveredSignatureSource.*` — passed; 7/7 registered CTest entries. Run twice while iterating; no full backend suite was run.
- `build.bat source_materialization --test --gtest_filter=...` — run seven times while iterating; five successful runs and two regression-discovery failures. The final run passed after fixing the pointer-return edge case.
- Direct `source_materialization_tests.exe` focused run — final 6/6 selected tests passed, covering metadata-gated insertion, no body-spelling inference, existing-parameter preservation, pointer-return preservation, exact-name de-duplication, and first-parameter output in both header and definition.
- Direct `recode_runtime_rpc_tests.exe` focused run — 3/3 passed, including ordinary hidden-return calls and durable metadata round-trip.
- `build.bat decompiler --test --gtest_filter=DecompilerDatatests.PortedSpecialReturnStorage` — passed; the focused test asserts the hidden return parameter is emitted first by the native C printer. Direct invocation passed 1/1.
- `build.bat rpc_compile` — passed; rebuilt the backend RPC library against the final source-materialization implementation.
- `git diff --check` — passed for the touched task files, with only Git's line-ending conversion notice for an existing file. No full backend test suite or migration-profile regeneration was run in this focused fix task.

## Performance and Process Reflection

- Total wall-clock time: approximately 39 minutes, from 04:21 to 05:00 local time.
- Estimated task time: about 10 minutes investigating the metadata path, 10 minutes editing and reviewing, and 19 minutes building/testing/waiting. Estimates are based on the recorded command sequence and wall-clock timestamps.
- The focused RPC wrapper was run twice and passed both times (7/7 registered CTest entries each run). The source-materialization wrapper was run seven times: five passed and two failed while regression tests exposed/fixed pointer-return declaration handling. The focused decompiler wrapper passed once. Focused commands took roughly 10–60 seconds per run, excluding incremental rebuilds; the final `rpc_compile` took about 45 seconds.
- Time lost: one blocked build due to the running backend, one failed direct build due to missing compiler environment, two source-renderer iterations that exposed real pointer-return issues, and one transient CMake dyndep diagnostic. Using the project wrapper from the start and covering pointer-return prototypes in the first test pass would have saved retries.
- No agents or worktrees were used. No full backend suite was run because the requested validation was focused.

## Final Outcome

- Hidden-return ABI metadata now survives the first native decompilation pass, service materialization, durable build-input restoration, generated-artifact caching, and header/definition rendering. No second decompilation pass is needed: the recovered prototype includes this metadata, and the native C printer emits the hidden parameter first.
- The automatic return-storage pointer is kept separate from the five ordinary project parameters and prepended from structured ABI metadata. The prior body-spelling inference is removed.
- Focused materialization and RPC tests pass; the backend RPC library builds successfully.
- The migration profile was not relaunched and all materialized function artifacts were not regenerated in this task. Re-run source generation for a development project so it drops stale presentation artifacts and uses the updated ABI metadata.
