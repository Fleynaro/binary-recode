# Full Backend and Frontend Validation

## Task Statement

Run the backend tests and then the complete frontend test suite, excluding frontend end-to-end tests. Fix errors caused by the recent large merge, including changes to entity storage. The user later narrowed backend validation to focused tests only while keeping the frontend run complete. During the work, the user also asked to inspect the commits behind the `void ...()` function metadata optimization, undo that optimization, and use a cache instead. After both test passes, launch `pnpm run dev:extension:real:ready` and verify it started successfully.

## Execution Timeline

- 2026-10-20 16:50:56 UTC — Started the task; backend and paired frontend worktrees were clean. Created this report.
- 16:51–17:13 UTC (approx.) — Ran the initially requested full backend command, `cmd /c build.bat all --test`. The build completed, but CTest reported 59/62 tests passing after 22m47s. The user then explicitly restricted further backend work to focused tests.
- 17:13–17:50 UTC (approx.) — Fixed the unsupported instruction-version fixture and project-wide field-ID collision; investigated and repaired RPC source/prototype refresh failures. Focused runtime, RPC, and architecture checks exposed additional stale expectations and the signature fallback behavior.
- 17:50 UTC onward — Inspected commit `32ba5f41` and its task report. The change intentionally returned a synthetic `void()` prototype without decompiling. Restored recoverable native prototype behavior and introduced revision-scoped signature caching that reuses the generated-source artifact cache.
- 17:50–18:26 UTC (approx.) — Rebuilt and iterated on focused RPC and architecture checks. Recovered the previous unknown-signature fallback semantics; focused RPC and all 357 architecture report cases then passed.
- 18:27–18:36 UTC — Completed frontend typecheck, unit suites, builds, mock and real-backend integration tests, VS Code integration tests, and mock-backend CTest. All passed; e2e was excluded.
- 18:36–18:39 UTC — Ran `pnpm run dev:extension:real:ready` as the final validation command. Its real backend build, ready-project preparation, and detached VS Code launch all completed with exit code 0. Verified the dedicated VS Code profile processes and one `recode-backend.exe` remained running, then checked both repository diffs and finalized this report.

## Implementation Details

- Restored metadata and trace-snapshot signature recovery in [`runtime/rpc/service/backend_source_rpc.cppm`](../runtime/rpc/service/backend_source_rpc.cppm), [`runtime/rpc/service/trace_test_snapshot_rpc.cppm`](../runtime/rpc/service/trace_test_snapshot_rpc.cppm), and [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm). Unknown or failed recovery again leaves the prototype absent and metadata uses the prior name/unknown fallback instead of fabricating `void()`.
- Added a function-ID cache containing the source revision and optional recovered signature in [`runtime/rpc/service/backend_state.cppm`](../runtime/rpc/service/backend_state.cppm). On a cache miss, signature recovery shares generated-function materialization so the native decompilation also warms the bounded artifact cache. Function invalidation and full project reset clear cache entries; source-version matching prevents reuse after edits.
- Fixed source publication and invalidation paths for function prototype/type edits and materialized files affected by global or field rename in [`runtime/rpc/service/functions.cppm`](../runtime/rpc/service/functions.cppm), [`runtime/rpc/service/source/mutations.cppm`](../runtime/rpc/service/source/mutations.cppm), and the backend service wiring. Preserved generated global inventory for scoped source edits.
- Updated the shared structure fixture to give fields project-unique IDs in [`runtime/rpc/tests/integration/backend_service_integration_tests.cppm`](../runtime/rpc/tests/integration/backend_service_integration_tests.cppm). Updated stale source assertions to match the post-merge canonical `int4` ABI in [`runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm`](../runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm).
- Corrected the invalid-version fixture in [`runtime/tests/instruction_chunk_tests.cppm`](../runtime/tests/instruction_chunk_tests.cppm): version 2 is current, so the rejection test now writes version 3.
- Clarified the optional editable prototype contract in the frontend [`contracts/src/index.ts`](../../re-vscode/contracts/src/index.ts).
- CTest VERIFY created three previously missing recording-schema baselines under [`services/test_snapshots/tests/integration/snapshots/schemas`](../services/test_snapshots/tests/integration/snapshots/schemas). These are expected checked-in test snapshots, not runtime data.

## Problems and Resolutions

- The initial full backend run had three failing test executables: one runtime serialization assertion, 15 RPC integration failures, and one architecture report failure. The runtime test had written version 2 (the current version), and the shared RPC fixture reused data-type field IDs. Both fixtures were corrected.
- The initial RPC failures included stale source publication after edits and prototype metadata omitting recovered signatures. Targeted source invalidation/publication and signature recovery changes were made. An early 11-case RPC run passed 8/11; a later focused source-edit test passed in 13.07s. The remaining temporary local-type expectation was corrected to the current canonical ABI and reconstructed source.
- One focused build failed after 19.1s because telemetry still referenced a removed `signature_is_known` local. Updated the telemetry status calculation; subsequent focused builds passed.
- The first architecture run used a stale executable and reported 64/357 signature mismatches after 332.884s. A subsequent signature-recovery attempt was intentionally interrupted after about six minutes to switch to sharing generated-artifact materialization. An intermediate run then failed 2/357 after 324.29s because the unknown-signature fallback did not yet match prior name-only metadata semantics. Restoring that fallback produced a passing 357-case report run.
- A broad seven-case RPC run initially failed one assertion because a test still expected pre-merge `int8` parameters and a narrowing cast. Updated it to assert the current canonical `int4` parameters and preserved widened-local condition. The final seven-case run passed.
- The first PowerShell `Tee-Object` typecheck wrapper returned exit 1 when PowerShell treated pnpm's script heading on stderr as a native-command error; no TypeScript diagnostic was reported. Reran with output redirection inside `cmd.exe`, which passed.
- A log setup attempt failed because `build/logs` did not yet exist; created the directory, then reran. A source-inspection command also used a wrong path, and a later `Select-String` invocation had bad PowerShell quoting. These were investigation/tooling errors and did not run or affect tests.
- Frontend build emitted a non-fatal Vite warning that one minified chunk exceeds 500 kB. VS Code integration emitted environment/upstream warnings (including an absent `extension/media/recode.svg` and authentication/model notices); its 12 tests passed and the Extension Host exited with code 0.

## Validation

### Backend

- `cmd /c build.bat all --test` — run once before the user's narrowing instruction. Build succeeded; full CTest reported 59/62 passing, 22m47s wall time and about 859.85s CTest time. Failures were the runtime serialization fixture, RPC integration executable, and architecture report executable. No full backend suite was rerun afterward.
- `cmd /c build.bat runtime --test --gtest_filter=InstructionChunkTest.RejectsUnsupportedVersionsAndMalformedOffsets` — passed in 8.4s.
- Focused RPC runs covered data-type CRUD/impact, global rename publication, implicit parameter rename, prototype metadata recovery, source regeneration, local symbols, pointer/bit-field edits, and trace snapshot metadata. Earlier failed iterations and their reasons are detailed above.
- Final focused RPC command: `cmd /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.FunctionGetRecoversUndefinedDecompilerParametersForEditing:BackendServiceIntegrationTest.SnapshotTargetMetadataRetainsUndefinedEightAbiWidth:BackendServiceIntegrationTest.GeneratedFunctionHeadersImportUsedPrimitiveAliases:BackendServiceIntegrationTest.GeneratedGlobalRenamePropagatesAcrossFunctions:BackendServiceIntegrationTest.GeneratedLocalSymbolRenameAndTypeAssignmentUsesStableIdentity:BackendServiceIntegrationTest.DamageFunctionStructurePointerTypeImportsHeaderAndRegeneratesSource:BackendServiceIntegrationTest.BitFieldPointerTypeRendersFixtureReadsAndWrites` — passed; RPC target 19.29s, command wall time about 84.6s including incremental build. Log: [`focused_rpc_restore_prototypes_artifact_cache.log`](../build/logs/focused_rpc_restore_prototypes_artifact_cache.log).
- `cmd /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.FunctionGetRecoversUndefinedDecompilerParametersForEditing:BackendServiceIntegrationTest.SnapshotTargetMetadataRetainsUndefinedEightAbiWidth` — passed; RPC target 2.88s, command wall time about 59.6s. Log: [`focused_rpc_signature_cache_after_fallback_restore.log`](../build/logs/focused_rpc_signature_cache_after_fallback_restore.log).
- `cmd /c build.bat integration --test --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` — passed all 357 generated report cases in 337.57s. Log: [`focused_arch_native_reports_no_void_fallback.log`](../build/logs/focused_arch_native_reports_no_void_fallback.log).
- `git diff --check` — passed in both backend and frontend worktrees.

### Frontend (all non-e2e checks)

- `pnpm typecheck` — passed; contracts, webview, and extension TypeScript checks completed (about 8.2s). Log: [`frontend_typecheck.log`](../build/logs/frontend_typecheck.log).
- `node --test tools/real-backend.test.mjs tools/dev-extension-profile.test.mjs tools/prepare-ready-ttd-trace.test.mjs tools/worktree-display-name.test.mjs` — 20/20 passed (about 0.38s). Log: [`frontend_node_unit_tests.log`](../build/logs/frontend_node_unit_tests.log).
- `pnpm --filter @recode/webview test` — 34 files, 332/332 passed in 184.65s. Log: [`frontend_webview_unit_tests.log`](../build/logs/frontend_webview_unit_tests.log).
- `pnpm --filter recode-vscode test` — 167/167 passed in 68.1s. Log: [`frontend_extension_unit_tests.log`](../build/logs/frontend_extension_unit_tests.log).
- `pnpm build` — passed in 12.2s; contracts, webview, extension, and mock backend built. Log: [`frontend_full_build.log`](../build/logs/frontend_full_build.log).
- `pnpm test:integration` — passed in 0.8s. Log: [`frontend_integration_tests.log`](../build/logs/frontend_integration_tests.log).
- `pnpm test:integration:vscode` — 12/12 passed; Extension Host exited with code 0. Command took 107.6s including build/startup. Log: [`frontend_vscode_integration_tests.log`](../build/logs/frontend_vscode_integration_tests.log).
- `pnpm --filter recode-vscode test:integration:real` — real-backend integration readiness passed in 2.4s. Log: [`frontend_real_backend_integration_tests.log`](../build/logs/frontend_real_backend_integration_tests.log).
- `ctest --test-dir backend-mock/build --output-on-failure` — 2/2 passed in 0.9s. Log: [`frontend_mock_backend_ctest.log`](../build/logs/frontend_mock_backend_ctest.log).
- Frontend e2e tests were deliberately excluded. Lint and formatting checks were not run because they were not requested and repository instructions prohibit running them without an explicit request.
- `pnpm run dev:extension:real:ready` — exit code 0 in 129s. It rebuilt the real backend, prepared the ready-mode analyzed project and TTD trace, packaged the real-backend extension, and reported the Extension Development Host started in `ready` mode. Process inspection found nine Code.exe processes tied to the dedicated ready profile (main process plus children) and one running `recode-backend.exe`. Log: [`frontend_real_ready_launch.log`](../build/logs/frontend_real_ready_launch.log).

## Performance and Process Reflection

- Total elapsed wall time was about 108m44s from the recorded 16:50:56 UTC start. The initial full backend run consumed 22m47s. The completed architecture report attempts consumed about 16m35s total, plus the intentionally interrupted six-minute attempt. Other focused backend builds/tests took several minutes; frontend checks took about 6m25s and the final ready launch took 129s.
- Per-activity editing and investigation timers were not recorded separately. Based on the task timeline and subtracting measured build/test waits, investigation, code edits, diff review, and test-log work accounted for roughly 40–45 minutes; editing versus investigation cannot be separated reliably after the fact.
- The full backend run happened before the user explicitly restricted backend checks. Subsequent backend validation stayed focused. Frontend coverage used every non-e2e script in the repo's `test:all` flow and also ran the separately exposed real-backend integration check. The monolithic `test:all` script was not used because it includes e2e, lint, and format checks.
- No agents or parallel worktrees were used. A few setup/PowerShell issues caused short retries; repeated architecture runs were intentional while signature behavior was being restored and validated.
- For a similar task, capturing per-command start/finish timestamps in the report from the outset and adding an explicit signature-cache regression assertion would reduce reconstruction work and make the performance claim easier to verify.

## Final Outcome

- Backend merge-related focused fixes and signature recovery/cache changes are implemented. Focused RPC/runtime checks and the final architecture report check pass. No full backend suite was run after the user's instruction to use focused tests only.
- Frontend typecheck, full unit suites, build, mock and real integration checks, VS Code integration, and mock-backend CTest all pass. Frontend e2e tests were excluded as requested.
- The final real-ready launch succeeded; its Extension Development Host and real backend processes remained active at verification time. No required work remains.
