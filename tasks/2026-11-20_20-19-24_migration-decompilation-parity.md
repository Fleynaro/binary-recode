# Migration Decompilation Parity

## Task Statement

In the `imported-api-runtime` worktree, investigate and fix the substantive discrepancies in the [Ghidra comparison report](../review/2026-11-20_16-11-21_migration-ghidra-comparison.md) with general fixes. Start by inspecting the decompiler inputs. Add regression coverage first and demonstrate that it fails on the documented behavior. Then fix the defects and pass the relevant tests. Afterward, launch `dev:extension:migration`, regenerate all 356 functions through `rpc-agent.bat`, and check the output against Ghidra.

Revised scope: finish the source changes and regression tests in this worktree. The user owns compilation, test execution on the final revision, and runtime verification. Use the results of the previously started run as evidence and record the final handoff.

## Execution Timeline

- 2026-11-20 20:19:24 UTC: Confirmed the requested backend and frontend worktree and began reviewing prior findings and existing coverage.
- 20:26 UTC: Confirmed the new RPC regression failed on the unfixed archive. All fourteen cases were represented in its failure output.
- 20:28 UTC: Confirmed the separate provider regression failed on the namespace projection, then began the production changes.
- Follow-up: The previously started RPC check completed. The focused fourteen-address regression passed. The broader GZF test exposed two stale source-shape expectations. Updated those expectations and tightened the wrapper checks in High P-code without starting any new build.

## Implementation Details

- Added a narrow real-GZF RPC regression in [backend_service_project_tests.cppm](../runtime/rpc/tests/integration/backend_service_project_tests.cppm). It checks guarded calls and their recovered High P-code operands, the four missing continuations, and the three dispatcher bodies.
- Added a focused provider regression in [decompiler_service_provider_tests.cppm](../services/decompiler/tests/decompiler_service_provider_tests.cppm) for a compiler intrinsic whose prefix was projected as a namespace, with a negative case for another namespace.
- Added exact namespace-aware CFG dispatch identity recognition in the decompiler provider, prioritized that verified target over generic indirect tail handling, and added a bounded retry for exact direct entry jumps whose body expansion still reaches missing flow.
- Added request-local recovery of a complete terminating x86 instruction in a truncated imported entry range. It checks ownership and saved listing rows for the trailing bytes before extending the decompilation request.
- Preserved the Windows SDK's generic procedure type as an unprototyped native code type. This leaves argument recovery enabled for calls to addresses returned by a dynamic resolver while retaining explicit zero-argument types in other scopes.
- The direct-tail regression checks for a call to the exact saved destination in High P-code or visible expansion of the corresponding implementation. It also requires a forwarded operand for the named call. The three dispatcher checks require an indirect control transfer at the actual entry in addition to a nonempty C body.

## Problems and Resolutions

- Read the previous migration projection and original PE without modifying either. The function projection uses `guard::dispatch_icall_` and the symbol at the same address uses `guard::dispatch_icall`. The service only recognizes the flat compiler names. Ghidra's Windows x64 compiler spec confirms the expected intrinsic passes through RAX.
- The PE confirms a two-byte register-indirect JMP and a six-byte memory-indirect JMP at the two entries the archive represents as one-byte functions. The durable request currently drops the native body for these when it cannot borrow an adjacent function.
- The unresolved direct wrappers have exact in-image JMP targets. The flow provider still permits bounded target-body expansion. When expansion cannot complete, it retains a call to the verified local target.
- The durable projection exposes the event producer as `FunctionSnapshot::source`, so the first patch's importer-name check did not run. The terminal decode, bounded ownership lookup, and saved-instruction guard already establish whether the request can be extended. The updated check uses those facts.
- The first post-fix run recovered the seven indirect calls. CorExitProcess still had no arguments because the native adapter locked the SDK's opaque procedure pointer to the saved empty parameter list. LCMapStringEx already had all nine forwarded arguments. The generated warning mentioned `dispatch_icall` even after the actual call was correctly replaced, so the test now distinguishes a call expression from the warning.
- The broader migration test expected literal `0` where materialization emits a null cast to the correct locale-pointer type. It also expected an inline qsort callback declarator where the source uses a named function type. Updated the locale assertion to require the typed null. The qsort assertion now verifies both the parameter's use of the alias and the generated alias's signature.

## Validation

- Red: `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.MigratedControlTransfersPreserveCallbacksAndSharedReturns` compiled successfully and failed as expected. The new test took 13.97 s and exposed all 14 report addresses. The test-enabled build had to configure and compile the RPC test graph.
- Red: `build.bat decompiler --test --gtest_filter=DecompilerServicePrototypeProvider.PreservesGuardDispatchFixupAfterNamespaceProjection` failed on the missing call-fixup for the namespaced symbol.
- First post-fix RPC test (21.47 s): the three direct wrappers and the non-null FlsGetValue path no longer emitted `halt_missing`. The refined check uses the exact native address of each indirect call, including both signal-handler branches. Started another RPC check with the type and truncated-range changes and the existing GZF integration test.
- Completed prior run: `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.MigratedControlTransfersPreserveCallbacksAndSharedReturns:BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive`. The focused regression passed (28.04 s). The broad test ran for 108.37 s and failed only on the two expectations described above. CTest reported one failed shard out of seven. This run predates the final test edits.
- `git diff --check HEAD` passed. The final edits were reviewed without compiling or running tests. The frontend profile was not launched in this task.
- Follow-up provider check: `build.bat decompiler --test --gtest_filter=DecompilerServicePrototypeProvider.PreservesGuardDispatchFixupAfterNamespaceProjection:DecompilerServiceTypeProvider.KeepsWindowsGenericProcedureTypeUnprototyped:DecompilerDatatests.WindowsGuardDispatchFixupEmitsIndirectCall`.
- Follow-up end-to-end check: `build.bat integration --test --gtest_filter=ArchitectureIntegrationTest.DecompilesKnownFixtureFunctionsToC:NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles`.
- Once those checks pass, run `pnpm run dev:extension:migration` in the paired frontend checkout, select that worktree's instance with `rpc-agent.bat discover`, and start `taskQueue/startDecompileAll`. The migration corpus baseline from Downloads matched 356/356 oracle files with the repository comparator in fast-scan mode. Compare the fresh source tree with the same oracle root and inspect the reported transfer sites, treating similarity scores as triage.

## Performance and Process Reflection

Approximately 25 minutes elapsed before the handoff. The first RPC build enabled the test graph in the existing build directory. Subsequent edits to the provider and project runtime required rebuilding RPC module dependents, which accounted for most of the wait. The initial integration test took 13.97 s and the first post-fix execution took 21.47 s. The baseline 356-function comparison took 21.39 s without re-running migration. One worktree was used throughout implementation. No agents were delegated and no duplicate build tree was created.

## Final Outcome

The worktree contains the provider fixes, bounded flow recovery, and regression coverage for all fourteen addresses in the comparison. The prior focused run confirmed the recovered call paths, including the non-null FlsGetValue arm. The exact argument list for that dynamic call remains unrecovered in the Ghidra oracle. Compilation, validation of the final test edits, and the fresh migration run are handed back to the user.

Follow-up validation later completed the backend and frontend profile builds, reran the focused service and GZF migration tests, launched `dev:extension:migration`, and regenerated all 356 eligible function artifacts. The final outputs and remaining representation differences are documented in [the follow-up validation report](2026-11-20_20-52-57_migration-parity-validation.md); that report supersedes this interim handoff for overall task status.
