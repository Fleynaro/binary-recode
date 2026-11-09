# Execution Report: Fix Stale Namespace Types in Function Bodies

## Task Statement

Investigate and fix why renaming namespace `engine` to `eng` in `dev:extension:real:migration` leaves old qualified type names inside generated function bodies. The user reported that functions are recompiled/redecompiled and suspected the old name is still being passed; they asked to inspect recent `tasks/` entries and trace the behavior through Grafana/OTel/Tempo or the source code, then instructed: "fix it."

The user attached a screenshot where function signatures and outer methods use `eng::Ped`, while bodies still contain `engine::Entity*`, `engine::Ped*`, and `engine::Entity::update(...)`; arrows highlight stale casts. The fix must make regenerated and newly decompiled function bodies use the current namespace mapping, preserve canonical type identities and source maps, add focused regression coverage, and validate the affected backend targets.

## Execution Timeline

- 2026-11-09 10:43:32 UTC - Started this implementation follow-up and created the report before source inspection.
- 2026-11-09 10:47-10:54 UTC - Traced source materialization, durable function artifact reconstruction, and native `QueryTypeProvider`. Compared the path with the preceding Grafana investigation.
- 2026-11-09 10:55-11:13 UTC (approx.) - Implemented the qualified-name rewrite, namespace-aware provider lookup/rendering, revision-cached mapping indexes, and regression tests.
- 2026-11-09 11:13-11:20 UTC (approx.) - Built source-materialization, decompiler, and RPC targets. The RPC CTest filter was overridden by the shard environment and ran the full RPC shard suite once; then ran the exact RPC regression directly and corrected its fixture.
- 2026-11-09 11:20-11:29 UTC - Added an indexed reverse namespace-prefix map to avoid scanning every override during each inverse lookup, rebuilt the final targets, and reran all three focused tests directly.
- 2026-11-09 11:29 UTC - Final `git diff --check` and working-tree review passed. Total elapsed time from report creation to final review was approximately 46 minutes.

## Implementation Details

- Grafana evidence from the reported rename operation (`source/renameNamespace`, revision 11827 -> 11828) showed that the refresh coordinator queued six `regenerate_source_file` tasks, including `classes/Ped/Ped.cpp` and `Ped.h`, with `force_native_decompilation=false`. No function rows were processed synchronously, and the latest 50 `decompile_function` tasks contained none for revision 11828. Therefore this rename flow republishes files from durable native artifacts; it does not invoke native decompilation. The artifact builder preserved stale qualified types in those bodies. Separately, native `QueryTypeProvider` rendered `DataTypeDescriptor.namespace_name` as canonical `engine` and performed exact lookup against that old path.
- Added a bounded lexical rewrite for exact qualified namespace prefixes in [source_text_rewriter.cppm](../services/source_materialization/src/source_text_rewriter.cppm), wired through [materialization_service.cppm](../services/source_materialization/src/materialization_service.cppm) and the function text request in [source_materialization_input.cppm](../core/domain/source_materialization_input.cppm). It rewrites code names and casts while skipping comments and ordinary, prefixed, and raw string literals; it leaves unrelated prefixes such as `myengine` unchanged. The rewrite runs once over each bounded source body.
- Passed the revision-pinned sparse namespace map through [text_builder.cppm](../services/source_materialization/src/text_builder.cppm), [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm), and [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm). Durable native artifacts are now rewritten before publication, and the existing source-map generation consumes the final rewritten bytes, so published offsets match the resulting text.
- Updated [decompiler_service.cppm](../services/decompiler/decompiler_service.cppm) so native type names render through the current namespace map and incoming current spellings resolve back to canonical indexed descriptors, including synthetic pointer types. Canonical descriptors, type IDs, and cache identities remain unchanged.
- Added a reverse namespace-prefix map to [source_materialization.cppm](../core/domain/source_materialization.cppm). It keeps inverse lookup bounded by namespace depth rather than the number of sparse overrides. The map snapshot is shared and cached per project revision, not rebuilt for each function.
- Focused regression coverage is in [source_text_rewriter_tests.cppm](../services/source_materialization/tests/source_text_rewriter_tests.cppm), [decompiler_service_provider_tests.cppm](../services/decompiler/tests/decompiler_service_provider_tests.cppm), and [generated_function_artifact_tests.cppm](../runtime/rpc/tests/unit/generated_function_artifact_tests.cppm).

## Problems and Resolutions

- The RPC CTest command's command-line `--gtest_filter` did not override the `GTEST_FILTER` environment property assigned to RPC shards. This ran the full RPC shard suite once instead of isolating the requested case. After building, ran the test executable directly with the exact filter; the final focused run passed.
- The first direct durable-artifact regression failed on an extra fixture assertion: it expected the enclosing function namespace to be renamed from `engine`, while the scenario had already updated the wrapper to `eng`. The generated body already showed the desired rewritten types. Updated the fixture to use the current wrapper namespace and reran the test successfully.
- One direct executable invocation used an incorrect relative path and failed immediately; corrected it to the built executable's absolute path.
- During a combined inspection, PowerShell did not provide the Unix `head` command. Repeated the reads using PowerShell-native commands; this did not affect implementation or validation.
- CMake/Ninja printed repeated non-fatal "Disagreement of the location" module-BMI diagnostics during dependency updates. The final build exited successfully and linked all requested targets. The underlying diagnostic was not investigated further because it did not prevent the affected targets or tests from completing.
- `git diff --check` reports only Git's LF-to-CRLF working-copy notice for `source_text_rewriter_tests.cppm`; there are no whitespace errors.
- Follow-up identity review confirmed a model limitation: namespace overrides are keyed by the imported path string, not by a separate namespace identity. After `engine -> eng`, any newly added descriptor whose canonical `namespace_name` is exactly `engine` will also render as `eng`; the system cannot represent it as a distinct new `engine` namespace. The rename path also has no explicit unique-current-path check, while the reverse index is keyed by current path. Supporting independent reuse safely would require stable namespace identities or collision rejection. This is separate from the stale-body fix and was not changed here.

## Validation

- `git diff --check` - passed on final changes; only the line-ending notice above was emitted.
- `.\build.bat source_materialization --test --gtest_filter=SourceMaterializationTextRewrite.AppliesSparseNamespaceRenamesToQualifiedCodeNamesOnly` - passed; approximately 33.5 seconds including initial configure, 1/1 CTest entry.
- `.\build.bat decompiler --test --gtest_filter=DecompilerServiceTypeProvider.ResolvesAndRendersRenamedNamespacePaths` - passed; approximately 87.6 seconds, 6/6 CTest entries.
- `.\build.bat rpc --test --gtest_filter=RuntimeRpcGeneratedFunctionArtifact.RewritesDurableTypeNamespacesThroughCurrentNamespaceMap` - build and wrapper completed successfully, but the CTest shard environment caused the full RPC shard set to run; one RPC test entry reported 195.05 seconds. This was the only accidental broad test run.
- After correcting the durable-artifact test fixture, rebuilt `recode_runtime_rpc_tests` directly with CMake; the narrow rebuild took approximately 10.37 seconds and linked successfully.
- Final target build, after the reverse-map change:
  `cmd /c 'call "C:\Program Files\Microsoft Visual Studio\18\Insiders\Common7\Tools\VsDevCmd.bat" -arch=x64 && cmake --build "C:\RE\re\build" --target source_materialization_tests decompiler_tests recode_runtime_rpc_tests --config RelWithDebInfo --parallel 16'`
  - passed in approximately 196.8 seconds; 420 Ninja steps completed, including the backend and all three test executables. Existing analyzer/test compiler warnings and the non-fatal module-BMI diagnostics were emitted.
- Ran the exact tests directly after the final build to avoid CTest shard filters; each passed (each process took roughly 0.12-0.17 seconds):
  - `& 'C:\RE\re\build\services\source_materialization\source_materialization_tests.exe' --gtest_filter=SourceMaterializationTextRewrite.AppliesSparseNamespaceRenamesToQualifiedCodeNamesOnly` - 1/1 passed.
  - `& 'C:\RE\re\build\services\decompiler\tests\decompiler_tests.exe' --gtest_filter=DecompilerServiceTypeProvider.ResolvesAndRendersRenamedNamespacePaths` - 1/1 passed.
  - `& 'C:\RE\re\build\runtime\rpc\tests\recode_runtime_rpc_tests.exe' --gtest_filter=RuntimeRpcGeneratedFunctionArtifact.RewritesDurableTypeNamespacesThroughCurrentNamespaceMap` - 1/1 passed.
- No VS Code migration profile was relaunched: the change is in backend materialization/decompiler code and does not modify the frontend. The affected publication and provider paths are covered by the final focused tests; an end-to-end live UI rerun remains unperformed.
- The existing shared build directory was reused and left intact. After the build, the C: volume had approximately 36.7 GiB free; no task-generated large artifacts needed cleanup.

## Performance and Process Reflection

- Total wall-clock duration was about 46 minutes (10:43:32-11:29 UTC at final review). Approximate allocation from the timeline: 10-12 minutes investigation, 9-12 minutes editing, 22-24 minutes builds/tests and waiting, and about 2 minutes final review/reporting. These categories are estimates because shell and build durations were recorded more precisely than editing intervals.
- Source-materialization and decompiler focused build/test commands ran once each (33.5 seconds and 87.6 seconds). The RPC build/test command ran once and unintentionally exercised the full shard suite (one reported test duration: 195.05 seconds); after fixing the fixture, its target was rebuilt once in 10.37 seconds. The final three-target build ran once (196.8 seconds). The source-materialization and decompiler test cases each ran twice total (once through their focused CTest command and once directly after the final build). The RPC regression ran four times total: once in the broad shard suite, once with the initial failing fixture, once after the fixture correction, and once directly after the final build. The initial fixture failure and wrong-path invocation were each corrected and retried once.
- The broad RPC run was an avoidable validation cost. Future RPC filtering should invoke the focused executable directly when shard-level `GTEST_FILTER` environment settings override CTest command-line filters.
- The reverse map adds one hash index proportional to the sparse namespace overrides (at most 4,096 entries per the existing RPC namespace-override contract); disk cost is zero. Its expected benefit is reducing inverse type-namespace lookup from scanning up to 4,096 mappings per lookup to work bounded by the namespace path depth. The index is constructed and retained once per project revision and shared across decompile requests. Durable-body rewriting uses one bounded pass over only the affected source artifact; it does not scan unrelated functions, types, or instructions. No large-binary benchmark was warranted for this narrow mapping-path change, and no project-wide query or materialization was introduced.
- Reusing the existing build tree avoided a clean rebuild, though C++ module BMI dependency propagation still required 420 final build steps. A future focused build target or reusable module cache with stable BMI locations would shorten validation; the observed non-fatal BMI location diagnostics also merit a separate build-system investigation if they recur.

## Final Outcome

- Fixed both propagation paths: regenerated durable function bodies now use current namespace spellings, and native decompiler type resolution accepts/renders those spellings while retaining canonical type identities.
- Added and passed focused regression tests for lexical rewriting, provider resolution/rendering, and durable artifact rebuild. The final affected targets compiled successfully.
- The reported rename flow's trace explains why observing regenerated files did not prove native decompilation had run. A live VS Code migration session was not rerun, and the CMake module-BMI diagnostic remains unexplained; neither prevented focused validation.
- Namespace rename identity remains path-based. Reusing an original path such as `engine` for a distinct namespace is not supported by the current overlay; stable namespace IDs or explicit collision rejection are follow-up design work.
