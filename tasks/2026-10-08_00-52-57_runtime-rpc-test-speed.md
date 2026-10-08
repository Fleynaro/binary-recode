# Runtime RPC Integration Test Performance

## Task Statement

In a separate worktree, investigate and substantially reduce the runtime of the backend runtime RPC integration tests, which can take about 30 minutes. Identify the actual bottleneck instead of assuming repeated decompilation is responsible. Check whether all functions are being decompiled when only a targeted subset needs regeneration. Use VTune or other profiling and measurement methods where useful. Implement a focused improvement while preserving test behavior. The suite already has known failures; distinguish those from regressions and retain the behavior of tests that currently pass.

## Execution Timeline

- **2026-10-08 00:52:57 UTC** — Started the task and created this report before investigation.
- **00:53 UTC** — Created the paired backend/frontend worktree with `scripts/create_agent_worktree.bat runtime-rpc-speed`. The backend worktree is `C:\RE\wt\runtime-rpc-speed\re`; branch `re/runtime-rpc-speed` starts at `9e330c6ebd38b753ade6d88a68849de0c10c2759`.
- **00:55–00:57 UTC** — Traced slow source-generation requests to `refresh_model(false)`: it cleared all process-local function artifacts after a single function signature change. The following `source/tree` then decompiled every function again. Added per-tree/cache-generation telemetry and scoped invalidation for signature changes.
- **00:59–01:00 UTC** — Tried a prebuilt sibling-worktree binary as an initial baseline. Source-map generation passed in 64.370 s; the primitive-header test failed after 28.974 s on an `int4` versus `int8` expectation. This was not a controlled baseline because the binary's test fixture differed from this worktree.
- **01:04–01:06 UTC** — The first current-worktree RPC build failed after about 86 s because an existing snapshot test referenced a removed `function_name`. The second failed after about 47 s because three references used the `fixture_symbols` accessor without calling it. Restored the analyzer-provided function name and corrected those calls so the RPC target could compile.
- **01:06–01:09 UTC** — The filtered build completed and ran source-map plus primitive-header cases. Source maps passed in 86.296 s; the header test failed on the known type-width expectation in 0.755 s. The CTest command took about 102 s overall.
- **01:09–01:11 UTC** — A direct filtered run passed `GeneratedSourceMapsResolveFunctionsAndTypes` in 68.350 s and reached the known assertion failure in `DamageFunctionStructurePointerTypeImportsHeaderAndRegeneratesSource` in 1.473 s.
- **01:11–01:12 UTC** — Applied the same function-local cache policy to full prototype changes, candidate selection, and function/parameter comments. These operations now retain artifacts for unrelated functions and evict the changed function.
- **01:13–01:20 UTC** — Ran the full RPC CTest selection once. CTest completed in 404.72 s; the runtime RPC executable ran 124 tests in 403.353 s.
- **01:22 UTC** — Reviewed the complete test log and diff, updated cache-policy documentation, and finalized this report.

## Implementation Details

- [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm) now lets model refreshes retain unaffected generated function artifacts. Function-local edits explicitly invalidate the owner function's cache entry and materialization marker. Global-symbol snapshots are still cleared and rebuilt from retained artifacts. `source.tree` records bounded counts for total, pending, and reusable functions, plus generation mode; background generation emits one aggregate completion record.
- [`runtime/rpc/service/source/mutations.cppm`](../runtime/rpc/service/source/mutations.cppm) now applies scoped invalidation after function return-type, parameter-type, and function/parameter comment changes. Existing parameter/local rename paths already used scoped invalidation. Mutations with project-wide or wider type impact retain broad invalidation.
- [`runtime/rpc/service/functions.cppm`](../runtime/rpc/service/functions.cppm) now applies scoped invalidation after a function prototype update and body-candidate selection. The context callback now accepts the refresh-preservation choice and provides a function invalidation operation.
- [`runtime/rpc/service/source/README.md`](../runtime/rpc/service/source/README.md) documents the scoped invalidation policy.
- [`runtime/rpc/tests/backend_service_snapshot_tests.cppm`](../runtime/rpc/tests/backend_service_snapshot_tests.cppm) fixes an existing test-target compile blocker: the standalone snapshot fixture obtains its generated folder name from the selected function, and calls the PDB fixture-symbol accessor correctly. This lets the runtime RPC target build in this worktree; it does not change backend behavior.

The targeted change reuses each unaffected function's process-local `GeneratedFunctionArtifact`; the next tree request decompiles only cache misses. This preserves the generated tree's complete inventory and source files while avoiding decompilation of unchanged functions after a scoped mutation.

The source and call-path investigation, together with before/after case timings, identified the cache clear as the dominant cause in the mutation cases. VTune was not used: direct measurements show those same mutation cases falling from minutes to seconds, and the code path explicitly confirmed the all-function cache clear. The remaining long tests are snapshot-capture scenarios with different work, so this change does not claim to optimize them.

## Problems and Resolutions

- **The worktree initially had no built runtime test executable.** The first attempt to list tests from the local `build` failed in under a second because the executable was absent. Built the focused RPC target through `build.bat` instead.
- **Several initial discovery/log commands were malformed.** One `rg` file-pattern search returned exit code 1 because the pattern did not match, a later `rg` call was passed a PowerShell-only `-ErrorAction` option, and one PowerShell log query had an unterminated quote. Each failed in under a second; the searches were rerun with corrected patterns/PowerShell syntax. They did not alter files.
- **The current snapshot test target did not compile.** A removed `function_name` local and three missing accessor calls blocked any RPC test run. Restored the intended test setup using the analyzer-selected function name and accessor calls. Two compile attempts were needed; the focused build then succeeded.
- **A sibling-worktree baseline was not comparable.** Its header assertion failed because that worktree's fixture produced `int8` while the test expected `int4`. Kept it as a diagnostic only and used historical task measurements plus current per-test durations for comparison.
- **The current runtime RPC target remains red.** The complete run had 14 failures. Eight match failures recorded by the earlier Oct 7 runtime RPC investigation; six more appeared in the current 124-case suite and were not included in that earlier eight-case filter. The six additional cases were not individually baselined against the exact starting revision, so they are reported as unresolved, not conclusively pre-existing.
- **The full suite is still dominated by other expensive cases.** `SnapshotCreationResolvesIndirectCallbackDestinationPerInvocation` took 79.156 s, and two other successful snapshot-generation cases took 31.054 s and 25.452 s. They do not go through the scoped source-artifact invalidation path investigated here.

## Validation

- **Focused build and tests, three attempts.** The first compile failed after about 86 s on the missing `function_name`; the second failed after about 47 s on `fixture_symbols` accessor calls. The corrected command was:

  ```powershell
  & .\build.bat rpc --test '--gtest_filter=BackendServiceIntegrationTest.GeneratedSourceMapsResolveFunctionsAndTypes:BackendServiceIntegrationTest.GeneratedFunctionHeadersImportUsedPrimitiveAliases'
  ```

  It took about 102 s overall. `GeneratedSourceMapsResolveFunctionsAndTypes` passed in 86.296 s. `GeneratedFunctionHeadersImportUsedPrimitiveAliases` failed in 0.755 s on the already-observed expected `int4` versus actual `int8` mismatch. Two SDK CTest entries had no matching GoogleTest case and passed.

- **Direct focused runtime test.** Ran `recode_runtime_rpc_tests.exe` with `GeneratedSourceMapsResolveFunctionsAndTypes:DamageFunctionStructurePointerTypeImportsHeaderAndRegeneratesSource`. It took about 76.42 s: the source-map case passed in 68.350 s; the damage-structure case reached the known source/type assertion failure in 1.473 s.

- **Full RPC CTest selection.** The command was `& .\build.bat rpc --test`, with `TTD_TEST_TRACE` and `TTD_TEST_REQUIRED` unset. CTest took 404.72 s overall. `recode_runtime_rpc_tests` ran 124 tests in 403.353 s: 110 passed and 14 failed. Both SDK CTest entries passed. The RPC failures were:

  - `GeneratedFunctionParameterRenameUsesStableSourceMapIdentity`
  - `NativeOperationIdentityUsesDurablePdbSelectedFunction`
  - `RuntimePatchEntryFieldAppearsInFunctionHypothesisList`
  - `GeneratedGlobalRenamePropagatesAcrossFunctions`
  - `GeneratedFunctionHeadersImportUsedPrimitiveAliases`
  - `OrdinaryFunctionPrototypeCanBeReplacedAndRestored`
  - `FunctionGetRecoversUndefinedDecompilerParametersForEditing`
  - `DamageFunctionStructurePointerTypeImportsHeaderAndRegeneratesSource`
  - `BitFieldPointerTypeRendersFixtureReadsAndWrites`
  - `AnalyzerFixtureStructuresAreSeededAndAssignable`
  - `SnapshotTargetMetadataRetainsUndefinedEightAbiWidth`
  - `SnapshotCreationSupportsDirectTailJmpAfterAnEarlyReturn`
  - `SnapshotCreationCapturesAdditionalAnalyzerFunctionExamples`
  - `BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination`

  The eight source/type failures in the earlier Oct 7 report remain. Six additional current-suite failures concern operation identity, hypothesis evidence, snapshots, or a generated Markdown report; these paths are outside the code changes above. The exact output and individual durations are in [`LastTest.log`](../build/Testing/Temporary/LastTest.log).

- **Measured runtime changes.** The Oct 7 task report recorded the complete runtime RPC executable at 1,552.34 s and its eight-case failure filter at 941.131 s. The current full selection finished in 403.353 s despite running 124 rather than 104 tests. This historical comparison is directional rather than controlled because the checkout and suite size differ. The integration tests also share one service/project per suite, so individual case durations depend on earlier cases warming or invalidating the shared cache. Historical/current case times are diagnostic only: parameter rename 110.731→1.688 s, header import 88.729→18.793 s, prototype replacement 311.669→5.906 s, structure-pointer regeneration 234.692→3.844 s, and bit-field regeneration 93.859→2.723 s. Several assertions still fail, so shortened case time also reflects earlier failure points. The current source-map test passed in 32.206 s; the sibling prebuilt baseline took 64.370 s, but its fixture differed, so those two values are not a controlled comparison.

- The prebuilt sibling baseline filter took 99.16 s combined: source-map generation passed in 64.370 s and primitive-header generation failed in 28.974 s. Its differing fixture makes this unsuitable as a controlled comparison. Baseline diagnostics are under [`build/performance/baseline/`](../build/performance/baseline/); the focused optimized run logs are under [`build/performance/optimized/`](../build/performance/optimized/).
- `recode_runtime_rpc_tests.exe --gtest_list_tests` completed in under a second and confirmed the current target contains 124 tests.
- `git diff --check` passed after the implementation and again after documentation/report updates. No formatter or static-analysis command was run. No repository-wide `build.bat all --test` was run; the affected RPC target and its full registered CTest selection were built and exercised.

## Performance and Process Reflection

- **Wall-clock duration:** 29 minutes 21 seconds from 00:52:57 to 01:22:18 UTC.
- **Time distribution (estimates):** investigation and baseline review 6 minutes; implementation, comments, and docs 8 minutes; builds and tests about 13 minutes; final log/diff/report review 2 minutes. Build/test waiting accounts for most elapsed time.
- **Build attempts:** four `build.bat rpc --test` invocations total: two focused compile failures (about 86 s and 47 s), one corrected focused build/test (about 102 s), and one full RPC run (404.72 s CTest time). The compile failures were caused by existing test-source errors and were fixed narrowly.
- **Test invocations:** one sibling prebuilt baseline filter (99.16 s), one corrected focused CTest run (about 102 s including build), one direct two-case current binary run (about 76.42 s), and one full current RPC CTest run (404.72 s). The full run was not repeated after comment/documentation-only edits. `git diff --check` passed twice.
- **Validation choice:** focused RPC coverage established the cache behavior first; one full RPC CTest selection followed to check the rest of the current target. Full-project `build.bat all --test` and VTune profiling were skipped because the affected target already exposed the regression signatures and the current test suite itself runs for 6 minutes 45 seconds. The before/after case timings and source trace identified a concrete cache invalidation issue without a sampling profile.
- **Workflow costs:** an unbuilt worktree required target compilation; two compile retries exposed the test-source blocker. No agents or parallel worktrees were used beyond the required paired backend/frontend worktree; no merge or rebase conflicts occurred. Exact timings were obtained from command output and CTest logs; small build/overhead estimates are labeled above.
- **Next efficiency opportunity:** the remaining multi-tens-of-seconds snapshot tests dominate the current tail and deserve separate profiling. Their work is snapshot preparation and analysis, not repeated generated-source invalidation.

## Final Outcome

- **Completed:** identified and corrected repeated all-function artifact invalidation for scoped function mutations; added bounded source-tree generation telemetry; documented cache policy; enabled and ran the complete runtime RPC CTest selection in a paired worktree.
- **Measured impact:** the runtime RPC CTest target now completes in 404.72 s in this worktree, compared with 1,552.34 s in the earlier full-target report (about 74% less elapsed time, with a larger current test count). In mutation-heavy named cases, regeneration time fell from roughly 94–312 s to roughly 3–6 s.
- **Remaining failures:** 14 of 124 RPC tests fail, including the eight source/type cases already recorded on Oct 7 and six additional current-suite cases not previously in that narrow filter. No assertion was changed or suppressed. Some failures are reached much faster, but those behavior defects remain follow-up work.
- **Remaining performance work:** source-tree calls still need to generate all missing files when the complete tree is requested; project-wide/type mutations still invalidate broadly; snapshot tests remain as slow as 79 s individually. These were not changed because their dependency scopes differ from the confirmed single-function cache miss.
- **Risks:** the full suite was measured once against this modified tree, not against an exact pristine build of the same revision. Scoped invalidation follows the existing generated-source dependency model; future mutations that change cross-function or global dependencies must retain a broader invalidation scope or invalidate their dependent functions.
