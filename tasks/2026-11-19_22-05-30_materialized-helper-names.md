# Task Statement

Remove the hard-coded inline `CONCAT44` and `CONCAT11` definitions from generated built-ins because the existing concatenation generator should produce them. Rename the materialized subpiece helper to uppercase `SUBPIECE`. Replace long `recode_materialized_` helper prefixes with concise names in the `re::` namespace (for example, `re::subpiece_reference` and `re::array`). Keep generated artifacts and their users consistent, add focused coverage, and run relevant tests.

## Execution Timeline

- 2026-11-19 22:05 UTC - Started by locating built-in generation, source rewrites, current helper names, and repository changes.
- 2026-11-19 22:08 UTC - Removed the separate `CONCAT11`/`CONCAT44` implementations and made the existing width-driven `CONCATxy` generator emit all binary variants, choosing a 16-, 32-, or 64-bit result type as appropriate.
- 2026-11-19 22:10 UTC - Moved materialization-only helpers into `re::`, renamed the writable/read-only subpiece access helper to `re::SUBPIECE`, and changed generated array and square-root references to `re::array` and `re::sqrt`.
- 2026-11-19 22:11 UTC - Bumped generated-header renderer version to 21 so existing projects rewrite their built-ins after regeneration; updated source-materialization and RPC integration expectations.
- 2026-11-19 22:13-22:18 UTC - Ran source-materialization tests and the focused RPC artifact-header test. The first RPC build attempt found the checkout's running backend holding output DLLs; stopped that process (PID 22988), rebuilt, and reran the focused test successfully.

## Implementation Details

 - [text_builder.cppm](../services/source_materialization/src/text_builder.cppm) no longer contains hard-coded typed `CONCAT11` or `CONCAT44` bodies. The existing bounded generator now emits them like other `CONCATxy` names; binary forms return the smallest available unsigned standard type (16, 32, or 64 bits), and existing one-operand fallback overloads remain generated.
 - The built-ins now declare their materialization helpers under `namespace re`: `subpiece_reference`, `SUBPIECE`, `array`, `sqrt`, and `userop_detail`. The corresponding substitutions are in [source_text_rewriter.cppm](../services/source_materialization/src/source_text_rewriter.cppm).
 - Increased `current_generated_header_renderer_version` to 21 in [generated_header_manifest.cppm](../runtime/rpc/service/source/generated_header_manifest.cppm). This makes persisted built-in headers eligible for regeneration under the new names.
 - Updated focused generated-text assertions in [type_rendering_tests.cppm](../services/source_materialization/tests/type_rendering_tests.cppm), rewritten-expression assertions in [source_text_rewriter_tests.cppm](../services/source_materialization/tests/source_text_rewriter_tests.cppm), the RPC artifact integration assertion in [backend_service_source_artifact_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_artifact_tests.cppm), and the [source-materialization README](../services/source_materialization/README.md).

## Problems and Resolutions

 - The initial RPC test build could not replace `build/recode-backend.exe` or `build/abseil_dll.dll`; process inspection found `recode-backend.exe` (PID 22988) from this checkout. Stopped that backend and reran the focused RPC build/test.
 - The RPC rebuild emitted CMake BMI-location disagreement diagnostics for two analyzer modules while Ninja continued. The build ultimately exited successfully and all seven CTest registrations passed; the requested focused integration case was also run directly and passed. No source change was made for those unrelated transient build-graph diagnostics.
 - A direct `cmake --build build --target source_materialization_tests` attempt failed because the standalone shell lacked the MSVC developer environment (`cstddef` was not found). The repository's `build.bat` sets up that environment and its rerun succeeded.

## Validation

 - `cmd /c build.bat source_materialization --test --gtest_filter=SourceMaterializationTypeRendering.EmitsGhidraFloatingPointPrimitiveAliases:SourceMaterializationTypeRendering.EmitsDynamicSleighUserOperationStubsAndSquareRoot:SourceMaterializationTextRewrite.RewritesWiderSubpiecesAsBoundedOffsetReads:SourceMaterializationTextRewrite.UsesScalarCastForIntegralMaterializedSubpieceProxies:SourceMaterializationTextRewrite.RewritesSixteenByteVectorLanesAsSubpieceViews:SourceMaterializationTextRewrite.WrapsFixedUndefinedByteArraysForVectorAssignments:SourceMaterializationTextRewrite.RewritesUnqualifiedSquareRootCalls` - passed; the source-materialization test executable rebuilt and CTest passed.
 - Direct `build/services/source_materialization/source_materialization_tests.exe` with the same GoogleTest filter - 7/7 focused cases passed, including assertions that generated built-ins contain no `recode_materialized_` prefix and emit `CONCAT11/44` through the generic family.
 - `cmd /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GeneratedPrimitiveHeaderDefinesDecompilerCodeFunctionType` - exited 0; build completed and 7/7 CTest registrations passed. Some registrations are shard wrappers, so the test was then run directly for exact confirmation.
 - Direct `build/runtime/rpc/tests/recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.GeneratedPrimitiveHeaderDefinesDecompilerCodeFunctionType` - 1/1 passed (about 7.8 seconds including fixture setup).
 - `git diff --check` - passed. No full backend suite was run.

## Performance and Process Reflection

Wall-clock time from the recorded start to final review was about 13 minutes (including tool turnaround and analysis). Editing and inspection took roughly 4 minutes. The source-materialization rebuild/test took about 59 seconds across the initial build and final focused rerun. The focused RPC build took about 3 minutes 20 seconds of command wait time after the initial file-lock failure; it rebuilt a broad module dependency chain, so this was more expensive than the test itself. The direct integration test took 7.8 seconds. One direct CMake build attempt took under a second and failed on missing MSVC environment setup, then the repository wrapper was used. One initial RPC build attempt took under a second and failed on the active backend's file lock; stopping that process resolved it. No full backend suite was run by design. For similar tasks, run the module-specific wrapper first, then invoke the exact GoogleTest case directly when CTest sharding obscures which case actually executed.

## Final Outcome

Completed. Generated built-ins now use automatically generated `CONCATxy` helpers and concise `re::` names, including uppercase `re::SUBPIECE`. Renderer invalidation ensures existing generated headers are refreshed. The source-materialization regression tests and the exact RPC built-ins-header integration test pass. Full materialized-project recompilation was not repeated for this naming-only change; the focused tests verify generated spelling and the integration path that publishes the built-ins header. The RPC build had unrelated transient BMI diagnostics but exited successfully.
