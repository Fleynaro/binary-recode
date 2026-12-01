# Materialization and MASM Refactor Execution Report

## Task Statement

Complete the materialization work in the designated materialization-research worktree, in the requested order, and commit each point before starting the next:

1. Generate function .asm companions in parallel with .h/.cpp materialization. Derive function signatures and MSVC mangled names from decompiler and typed metadata already available to the service; do not parse generated C++ or repeat decompilation to recover a signature. Run the dev:extension:migration profile, inspect the task queue and Grafana/Tempo traces, decompile all functions through RPC Agent, and compile and link the ASM artifacts selected by materialized_sources.json.in without compiler or linker errors.
2. Reproduce the point-decompilation case where called functions are decompiled but have no ASM companions. Fix the general behavior and add focused regression coverage.
3. Fix the DLL import regression visible in the user screenshot. It shows recode/functions/snapshot/FUN_1400014B0/FUN_1400014B0.asm exporting ?kernel_api@snapshot@@YAHI@Z and emitting CALL qword ptr [14000C008h], despite the __imp_GetTickCount annotation. Compare every .asm artifact under recode/asm and per-function directories between this worktree and the main checkout, with dev:extension:test_analyzers_integration_no_pdb in separate project directories. Correct general MASM regressions and cover them with focused tests.
4. Run the full backend suite once, fix failures, and rerun only the affected cases with focused tests.

Use Grafana/Tempo and diagnostic logs or spans where they help. The screenshot confirms that the call target itself is an absolute IAT address while the expected DLL import symbol appears only in a comment.

## Execution Timeline

- 2026-12-01 01:58:26 UTC - Created this report before implementation, confirmed the worktree baseline at 71e889bfa, and checked approximately 36 GB of free disk space.
- 02:00-02:38 UTC - Traced source refresh and confirmed MASM linkage was available from emitted typed ABI metadata. Implemented bounded per-file MASM task admission, a per-page barrier, payload v5 metadata with v4 in-flight task support, Tempo spans, and focused coverage.
- 02:38-02:41 UTC - Ran dev:extension:migration. The host launched and the project became available through RPC. RPC Agent started full decompilation; the queue later reported 395/395 functions complete, 1,879 completed tasks, no pending, active, retry, or failed tasks, and a completed coordinator. Tempo showed active MASM companion work while source refresh continued.
- 03:04 UTC - Committed point 1 as 7bf6a87c6, Parallelize per-file MASM materialization.
- 03:03-03:50 UTC - Reproduced point 2 through RPC Agent. Refreshing fixture_entry published 27 C++/header pairs but initially only the caller ASM. Queue inspection traced the missing callees to a source-only impact coordinator. Added a deferred, bounded companion pass and committed point 2 as 57642f1d2, Materialize ASM companions for called functions.
- 03:50-07:25 UTC - Compared imported signatures and MASM linkage, exercised focused mangler and renderer cases, and prepared fresh profile output for the full artifact comparison.
- 07:25-08:04 UTC - Fixed opaque GZF pointer encodings and aligned the linkage signature selector with C++ rendering. Ran a fresh migration and full decompilation, inspected SQLite task state and Tempo spans, compared the generated ASM set, and built the selected materialized-source manifest. Committed point 3 as cc03b9507, Fix MASM linkage for rendered C++ signatures.
- Approximately 08:35-09:04 UTC - Ran the full backend suite exactly once. CTest took 1,158.03 seconds; the full wrapper run took about 29 minutes 23 seconds. Five of 74 CTest registrations failed and contained 12 GTests. The other registrations passed.
- 09:04-12:09 UTC - Fixed the reported test and source-generation issues. Used focused builds and reruns only; did not repeat the full backend suite.
- 12:08 UTC - Ran the two migration cases that had not yet had a successful focused rerun. Both passed in a focused RPC build: all seven selected CTest registrations passed in 17.23 seconds.
- 12:17 UTC - Committed the point 4 fixes together with this final execution report.

## Implementation Details

- Updated [project_session.cppm](../runtime/project/project_session.cppm) so a successful .cpp publication admits its companion MASM task immediately. The task retains the source revision, overlay revision, restart/force token, and scheduling priority. The bounded page barrier waits only for companion tasks belonging to that page; the coordinator does not build a project-wide in-memory queue.
- Added the source-file page MASM barrier span with page size, companion count, queued count, active count, and settlement result. The migration traces confirmed MASM work overlapped source publication. No C++ parsing or repeat decompilation is used to get signatures.
- Added same-function instruction-label relocation for absolute LEA targets in [masm_materialization.cppm](../services/source_materialization/src/masm/masm_materialization.cppm), with focused coverage in the MASM test suite.
- For point-decompilation, the caller refresh now publishes its bounded called-function C++ closure first and then materializes the associated MASM companions. It suppresses early per-file companions in this dependency mode so all required linker identities exist before MASM generation. Added the isolated RPC regression in [backend_service_source_artifact_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_artifact_tests.cppm).
- For mangling, shared the opaque GZF pointer rendering predicate between C++ rendering and the MSVC mangler. Linkage selection now follows the same effective signature priority as C++ emission: canonical function snapshot, function artifact, then recovered decompilation signature. The fix is covered by mangler, type-rendering, and linkage tests.
- The repaired DLL import output declares and calls __imp_GetTickCount instead of leaving an absolute IAT address in the call operand.
- Compared 369 ASM files from each generated project against the main-checkout baseline. The projects had no missing or extra ASM paths; 85 files differed. Every changed function retained the same instruction mnemonic sequence. The differences were in names, linkage references, and section relocations.
- Added a test for source publication generations restored from the indexed maximum generation in the runtime dependency index. The access is indexed and does not add a project-wide in-memory scan.
- Point 4 fixes in [project_session.cppm](../runtime/project/project_session.cppm) refresh the decompilation progress denominator after coverage reconciliation when a new coordinator has not yet admitted its first function page.
- Corrected asynchronous source-publication expectations in RPC tests. The PDB test explicitly refreshes the source file it reads and checks namespace invalidation and stable identity without waiting for unrelated generated files. Dedicated namespace-refresh coverage continues to verify source-map publication.
- Updated migration integration cases to discover current symbols and addresses rather than assume stale fixture offsets. The tests still assert pointer targets and types, covered listing bytes, callback invocation, direct/tail calls, and indirect dispatcher control transfers.
- Report generation tests now wait for backfill enumeration to match the current project revision before starting bulk decompilation. The coordinator publishes its reconciled progress denominator. Report snapshot normalizers cover equivalent type/cast formatting; the type renderer also avoids trailing indentation before strict diagnostics. Added the renderer regression and updated the affected FlsSetValue report snapshot.

## Problems and Resolutions

- The source-task payload initially rejected positive JSON priorities because they were represented as unsigned values. The parser now accepts bounded signed and unsigned priorities and validates the int32 range. The existing v4 in-flight payload remains readable.
- The first materialized-source build exposed an invalid absolute LEA to an instruction in the same function. The MASM renderer now relocates that target to its local label, with focused unit coverage. The complete selected ASM manifest then compiled and linked.
- The first called-function repro showed only caller ASM because dependency refresh deliberately disabled companion regeneration before C++ ABI/linkage rows were committed. The coordinator now performs a bounded companion phase after the C++ closure settles.
- Initial mangling still disagreed for some GZF opaque pointers because C++ output used the canonical snapshot signature while linkage used a stale artifact signature. Sharing the rendering rule and effective signature selection resolved the mismatch.
- Several full-suite RPC expectations used fixed imported addresses or expected immediate files from asynchronous refresh. They were updated to discover symbols from current imported metadata and to wait only for the publication the test consumes.
- The report-generation case waited for a ready signal before starting the operation that reconciles coverage; this could time out with pending coverage even though enumeration had completed. It now waits for current-revision enumeration, starts the coordinator, and verifies its progress total.
- Focused builds printed CMake module-location disagreement diagnostics during Ninja reconfiguration. The later target links and CTest registrations completed successfully. One raw CMake attempt failed in 23.66 seconds because the expected Visual Studio developer environment was not initialized; the supported build.bat wrapper was used thereafter.
- The manifest link emitted 33 LNK4006 duplicate-definition warnings and one LNK4088 /FORCE:MULTIPLE warning, but no MASM compiler errors, linker errors, or unresolved symbols. These warnings come from the configured mixed ASM/global-C++ validation link and remain visible in the logs.

## Validation

- Ran pnpm run dev:extension:migration, then used RPC Agent taskQueue/startDecompileAll. The completed queue contained 395/395 functions and zero failed or outstanding tasks. The profile log is [dev-extension-migration.log](../build/dev-extension-migration.log).
- Ran dev:extension:test_analyzers_integration_no_pdb in separate project directories for this worktree and the main checkout. Compared all 369 ASM paths on each side: no missing or extra paths, 85 byte-different files, and no changed instruction-mnemonic sequences.
- Grafana/Tempo showed task_queue.source_file_page.masm_barrier spans with active companion work while source refresh was still processing, followed by settled barriers. Completed queue state showed no failed task spans.
- The point-2 RPC repro used fixture_entry: it had 26 called-function includes, and caller-only refresh materialized 27 C++/header pairs. After the fix, the focused integration regression passed twice and verified the callees received ASM companions.
- Focused point-1 and point-3 checks passed:
  - build.bat source_materialization --test --gtest_filter=MsvcNameMangler.*:MasmMaterialization.*:SourceMaterializationService.ResolvesFunctionLinkageFromTypedEmittedAbi - 41.21 seconds.
  - build.bat project --test --gtest_filter=ProjectRuntimeTest.DeferredBackfillRequiresExplicitBulkDecompilationStart - final run 18.29 seconds.
  - build.bat source_materialization --test --gtest_filter=MasmMaterialization.RelocatesAbsoluteLeaToAnInstructionInTheSameProcedure - 21.3 seconds; the direct test binary passed the regression.
  - build.bat source_materialization --test --gtest_filter=SourceMaterializationService.UsesTheEffectiveRenderedSignatureForFunctionLinkage:MsvcNameMangler.MatchesCppEmissionForOpaqueGzfVoidPointers:SourceMaterializationTypeRendering.RendersGzfOpaquePointersAsVoidPointers - 13.94 seconds; [focused log](../build/point3-effective-signature-focused-rerun.log).
  - pnpm build:real-backend passed in 95.73 seconds; [backend build log](../build/point3-backend-build-effective-signature.log).
- The selected materialized_sources.json.in manifest compiled ASM candidates under asm, functions, classes, globals, and types, plus selected generated global C++ definitions. It linked ReCodeMaterializedSources.exe successfully in 30.65 seconds. There were zero Axxxx MASM errors and zero LNKxxxx linker errors. The final link emitted 33 LNK4006 and one LNK4088 warning. Logs: [manifest stdout](../build/point3-v5-manifest.stdout.log) and [manifest stderr](../build/point3-v5-manifest.stderr.log).
- The fresh generated ASM declared and used __imp_GetTickCount for FUN_1400014B0. The v5 ABI-sensitive functions matched emitted C++ signatures, including void_t* pointer encodings. The full ASM comparison found no instruction-mnemonic sequence differences.
- Full backend command: build.bat all --test. It ran once. CTest reported 93% passing, with five failed registrations and 12 GTests; CTest duration was 1,158.03 seconds. Log: [full backend suite](../build/point4-full-backend-suite.stdout.log).
- All 12 GTests from those five failed registrations passed in focused reruns: ProjectMigrationResolvesScopedEnumThroughImplicitReceiver, GeneratedCppFileDefaultsToAndTogglesMasmCompanion, GeneratedFunctionParameterRenameUsesStableSourceMapIdentity, PdbUniversalResolvesFixtureFunctionAndGlobalNames, GzfListingPointerTypeSurvivesDataDecoration, SourceBreakpointMappingSeparatesConditionAndBodyCommands, ProjectMigrationUsesCanonicalEntityAndListingProjections, ProjectMigrationImportsTheGhidraGzfArchive, MigratedControlTransfersPreserveCallbacksAndSharedReturns, ProjectMigrationMapsVtableStoreToBodyAssignment, ReportSnapshotCanonicalizationTest.RedundantWriterReturnCastNormalizesConsistently, and NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles.
- Final focused evidence:
  - build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationResolvesScopedEnumThroughImplicitReceiver:BackendServiceIntegrationTest.ProjectMigrationUsesCanonicalEntityAndListingProjections - 17.23 seconds of CTest time, seven of seven registrations passed; [log](../build/point4-missing-migration-focused.log).
  - PDB identity and source-map case: 186.86 seconds, seven of seven registrations passed; [log](../build/point4-pdb-source-map-focused-final5.log). The namespace source-map refresh case also passed in the full run.
  - Report snapshot canonicalization and full generation: 181.97 seconds, one of one registration passed; [log](../build/point4-report-generation-final-review.log).
  - Migrated control transfers: 15.64 seconds, seven of seven registrations passed; [log](../build/point4-control-transfers-focused-rerun.log).
  - GZF import: 49.95 seconds, seven of seven registrations passed; [log](../build/point4-gzf-import-focused-rerun.log).
  - MASM companion toggle: 14.75 seconds, seven of seven registrations passed; [log](../build/point4-masm-toggle-focused.stdout.log).
  - Vtable refresh: 15.18 seconds, seven of seven registrations passed; [log](../build/point4-vtable-refresh-focused.stdout.log).
  - Unknown-field formatting regression passed; [log](../build/point4-unknown-field-format-focused.log).
- git diff --check passed. No large-project performance benchmark was run, consistent with the earlier instruction to defer large-project measurements.
 ## Performance and Process Reflection

- Total elapsed time from report creation through final review was approximately 10 hours 19 minutes through commit. Exact wall-time division between editing and investigation was not instrumented. Point 4 occupied about 3 hours 34 minutes; roughly 1 hour 50 minutes was spent in test/build waits and the remainder in diagnosis, code review, and edits.
- The full backend suite ran once: 29 minutes 23 seconds wall time including setup/build, of which CTest accounted for 1,158.03 seconds. It was not repeated.
- The first grouped focused RPC run took 682.48 seconds and exposed several independent test assumptions. Iteration then used targeted cases. The PDB source-map case ran six times across diagnosis and repair, for about 2,100.75 seconds total; the final run passed in 186.86 seconds. Report generation ran six times, for about 1,151.29 seconds total; the final combined run passed in 181.97 seconds. Those repeated long cases were the main avoidable cost; source-publication waits and migration setup made the tests slow.
- Other final focused durations were 17.23 seconds for the missing migration pair, 15.64 seconds for control transfers, 49.95 seconds for GZF import, 14.75 seconds for MASM toggle, and 15.18 seconds for vtable refresh. Focused canonicalization and renderer tests completed in under one second each.
- A raw CMake attempt failed after 23.66 seconds due to an uninitialized developer environment. A separate early RPC test build failed while Ninja regenerated module dependencies; subsequent build.bat runs completed successfully. No source conflicts, rebases, agent worktrees, or duplicated implementation work occurred.
- A faster approach would be to classify async-publication and fixture-address failures from the first focused output, fix the shared test helpers once, then rerun the PDB and report-generation cases once each. The single full suite run was kept as the final broad check; only affected focused cases were rerun afterward.

## Final Outcome

- Point 1 is complete and committed as 7bf6a87c6.
- Point 2 is complete and committed as 57642f1d2.
- Point 3 is complete and committed as cc03b9507. Mangling uses emitted typed signatures, the DLL import resolves to __imp_GetTickCount, the 369-file ASM comparison found no instruction changes, and the selected ASM manifest compiled and linked with zero errors.
- Point 4 fixes and this final report are committed together. Focused reruns passed for all 12 GTests found in five failed registrations from the one full backend suite run. The full suite was not repeated; post-fix acceptance is based on those focused reruns.
- The selected manifest link retains 33 LNK4006 warnings and one LNK4088 warning under the existing /FORCE:MULTIPLE policy. No MASM or linker errors remain. Large-project benchmarking remains intentionally deferred.
