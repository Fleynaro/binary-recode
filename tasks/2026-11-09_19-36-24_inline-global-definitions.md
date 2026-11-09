# Execution Report: Inline Global Definitions

## Task Statement

In a separate paired backend/frontend worktree, make materialized C++ global variables compile using inline variable definitions supported by C++17. Remove the old global-variable extern generation entirely, including any remaining function-source logic that injects global declarations or definitions. Globals may be placed under recode/globals/default.h or another configured location, but the header must contain their definitions and no matching .cpp storage definition may be required. Do not generate global-variable extern declarations in .h or .cpp files. Review the funcs stash in the main checkout and recent task reports for any remaining legacy function-level feature.

Add filler_engine_a and filler_engine_b to the migration compilation through sdk/patch/materialized_sources.json.in; both use engine_state. Run the integrated pnpm run dev:extension:real:migration profile, compile the materialized sources, and verify that the inline global is shared correctly across translation units. The user also requested the relevant backend tests, including the end-to-end Markdown report-generation test in rewrite mode, and asked that its reports be updated.

The user attached two screenshots. The first shows recode/globals/default.h containing generated extern global declarations. The second shows a generated function .cpp including that globals header and also declaring extern std::uint64_t function_pointers_2.

## Execution Timeline

- 2026-11-09 19:36:24 UTC — Started the task and created this report. Confirmed the main checkout contains the funcs stash and used scripts/create_agent_worktree.bat global-inline-globals to create the required paired worktree.
- 2026-11-09 — Reviewed the funcs stash without applying it to the main checkout. Traced global rendering through source-materialization input/output, service, text builder, function artifact generation, and the materialized-source CMake conversion.
- 2026-11-09 — Implemented inline global definitions, removed function-level fallback declarations and synthetic global-storage .cpp generation, updated schema versions and affected tests/docs, and added both filler functions to the checked-in materialized-source template.
- 2026-11-09 — Ran focused source-materialization tests and the Markdown report-generation E2E in rewrite mode. The rewrite updated 17 report contents; normalized line endings on the other rewritten report files to avoid unrelated CRLF-only changes.
- 2026-11-09 — Ran RPC validation. The broader CTest invocation exposed three stale assertions, which were updated. A direct focused rerun passed all six relevant RPC integration/unit checks.
- 2026-11-09 — Launched the real migration profile, confirmed migration analysis was ready, refreshed both filler function artifacts, and compiled/linked the globals header with both filler translation units.
- 2026-11-09 — Investigated a broader all-header materialized build. It reaches unrelated generated-header errors; the task-specific three-input build succeeds. Final diff and manifest checks completed at 20:50:20 UTC.

## Implementation Details

- The materialization contracts (../core/contracts/source_materialization.cppm), materialization input (../core/domain/source_materialization_input.cppm), and materialization output (../core/domain/source_materialization_output.cppm) no longer carry the fallback global declaration data or virtual renderer contract.
- The text builder (../services/source_materialization/src/text_builder.cppm) now emits inline definitions in global headers. Unknown-bound global arrays receive a concrete one-element extent so the emitted definition is complete.
- The materialization service (../services/source_materialization/src/materialization_service.cppm) no longer assembles fallback declarations.
- Function artifact generation (../runtime/rpc/service/source/function_artifact_builder.cppm) no longer injects function-local global-variable declarations into generated function source. The function artifact and global-header manifest schema versions were advanced to 12 so existing cached artifacts are regenerated.
- The materialized-source CMake integration (../sdk/patch/recode_materialized_sources.cmake) no longer rewrites global headers into synthetic materialized-global-storage/*.cpp files or filters legacy global declarations.
- The migration source manifest template (../sdk/patch/materialized_sources.json.in) now includes FUN_140001000 (filler_engine_a) and FUN_140001020 (filler_engine_b).
- Updated source-materialization tests, migration/source-map/source-mutation RPC tests, runtime patch artifact tests, and the relevant materialization, RPC, and SDK documentation.
- The rewrite-mode E2E refreshed 17 Markdown function reports to remove obsolete global declarations.
- Implementation, report, and generated report changes are isolated in the paired worktree. No changes were applied to the main checkout.

## Problems and Resolutions

- The first broad RPC CTest invocation ran every registered shard despite a requested GoogleTest filter because the CTest shard configuration replaced the filter. It took about 283 seconds and revealed stale expectations for extern declarations, synthetic global storage, and a hard-coded source-map type ID. Updated those assertions and then ran the focused test executable directly; all six selected checks passed.
- One direct CMake build launched from plain PowerShell lacked the Visual Studio C++ environment and failed to find standard headers. Rebuilding from the Visual Studio developer environment succeeded.
- The default materialized-source manifest selects 545 sources/headers. Its broad build fails on 28 errors in unrelated generated function headers (including CRT and RTTI types). The selected filler translation units did not produce those errors. To isolate this change, used a project-local generated manifest selecting the global header and the two filler sources; that target compiled and linked successfully. The checked-in template retains its existing includeAllHeaders=true behavior.
- A first focused CMake configure with no selected header failed because the generated headers target was empty. Selecting globals/default.h along with the two fillers resolved it. A final rg line-reference lookup also used an incorrect path for generated_function_artifact.cppm and returned path-not-found in under a second; the lookup was rerun with the correct source/ path, with no effect on code or validation.
- Snapshot rewrite initially made all 843 Markdown files appear changed because the writer used LF while the checkout uses CRLF. Restored CRLF line endings and retained only the 17 semantic report updates.
- Migration source refresh reported four failed physical-file regeneration tasks for two other functions (FUN_14000B400 and FUN_14000B420). Both requested filler functions refreshed successfully; the unrelated refresh failures are recorded as a remaining migration-project limitation.

## Validation

Commands and outcomes:

- build.bat source_materialization --test — run once; passed 1/1 test executable in about 54.7 seconds.
- build.bat integration --test --snapshot-mode=rewrite --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles — run once; passed 1/1 selected E2E test (GoogleTest time 58.35 seconds; total build/run about 4.5 minutes). Updated 17 report contents.
- build.bat rpc --test --snapshot-mode=verify --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive:BackendServiceIntegrationTest.GlobalTypeOverlaySkipsFullListingMaterialization:BackendServiceIntegrationTest.GlobalLocationMoveRegeneratesDependentImplementationIncludes:BackendServiceIntegrationTest.GeneratedGlobalRenamePropagatesAcrossFunctions — run once. Because of CTest shard filter behavior this ran the full registered shard set; two of six executables failed on three stale assertions. After updating them, rebuilt and ran the focused executable:
  ~~~
  runtime/rpc/tests/recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive:BackendServiceIntegrationTest.GlobalTypeOverlaySkipsFullListingMaterialization:BackendServiceIntegrationTest.GlobalLocationMoveRegeneratesDependentImplementationIncludes:BackendServiceIntegrationTest.GeneratedGlobalRenamePropagatesAcrossFunctions:BackendServiceIntegrationTest.SelectedGlobalSourceMapUsesIndexedIdentityAndReturnsExactNameRange:RuntimePatchArtifact.InitializesReadOnlySourceExecutableBuildAndBatchScript
  ~~~
  — passed 6/6 in 43.983 seconds.
- pnpm.cmd run dev:extension:real:migration — run once from the paired frontend worktree; frontend and backend builds succeeded and the migration Extension Development Host launched. The full command duration was not separately recorded; the local dependency install took 26.7 seconds. RPC status reported the migration project open and analysis ready.
- Migration materialization — refreshed FUN_140001000 and FUN_140001020; each generated .cpp includes globals/default.h and references engine_state. A generated-source scan found no global-variable extern declarations. Remaining extern "C" occurrences are function-linkage declarations/definitions, not global storage declarations.
- taskQueue/startDecompileAll — completed 354/354 body-backed migration functions; four unrelated physical-source regeneration jobs failed as noted above.
- Default build_materialized_sources.bat all-header build — attempted twice, failed on the same 28 unrelated generated-header errors (about 24.75 and 18.54 seconds). Focused generated-manifest build for globals/default.h plus both fillers — passed compile and link in about 2.5 seconds. An empty-header configure attempt failed in about 0.56 seconds before the manifest was corrected.
- git diff --check — passed on the final report update and final audit. sdk/patch/materialized_sources.json.in parsed as JSON and contains both filler rules. Product-code search confirmed that the removed fallback declaration and synthetic storage mechanisms are absent.

## Performance and Process Reflection

Total elapsed wall-clock time was about 75 minutes, from 19:36:24 UTC through the final verification checkpoint at 20:51:18 UTC (74 minutes 54 seconds at that checkpoint). Estimated time allocation: about 29 minutes investigating stash history and tracing generation/build paths; about 23 minutes editing implementation, tests, docs, and snapshots; about 19 minutes building, running tests, launching migration, and checking generated artifacts; and about 4 minutes waiting on worktree/setup and final checks. These activity estimates are approximate.

Validation used one focused source-materialization run, one rewrite E2E run, one broad RPC CTest run followed by one focused RPC executable run, and one migration-profile launch. The RPC CTest wrapper was unnecessarily expensive because its shard environment ignored the requested test filter; the focused executable rerun avoided repeating that full shard workload. The all-header build was attempted twice to capture and confirm the diagnostics; a focused three-input build then provided direct compile/link evidence for this task. No project-wide test suite was run beyond the requested E2E and relevant backend targets.

Most of the avoidable time came from CTest filter behavior, the missing developer environment on one direct build, and broad generated headers unrelated to the two selected fillers. A similar task would be faster by confirming how CTest propagates GoogleTest filters before invoking a large shard suite, using a Visual Studio developer shell for native builds from the outset, and keeping a task-specific materialized-source manifest available for focused compile/link validation.

## Final Outcome

Inline global definitions are implemented, old function-level fallback declarations and synthetic global-storage source generation are removed, both requested filler functions are included in the migration manifest, and the migration profile and focused compile/link check succeeded. Relevant backend tests passed after updating stale assertions, and the Markdown report-generation E2E was run in rewrite mode with 17 semantic report updates.

The broad default all-header materialized build remains blocked by 28 errors in unrelated generated headers, and migration refresh reported four failures for two unrelated functions. Those limitations do not affect the successful focused build of the globals header and both filler translation units. Generated extern global-variable declarations are absent; extern "C" function linkage remains where needed.



