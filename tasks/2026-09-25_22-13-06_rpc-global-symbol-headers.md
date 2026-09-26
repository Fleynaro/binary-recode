# RPC Global Symbol Headers

## Task Statement

Add generated global-variable declarations to the runtime RPC decompiled-source output. Create a `globals` directory alongside generated `functions` and `types`, initially using a single `globals/default.h` file. Ensure each generated function `.cpp` includes the global declaration header whenever that function uses global variables, so global names are defined and F12 can navigate to their declarations. The global header must itself include any generated type headers needed by its `DAT_xxx` declarations. Add appropriate tests, excluding real end-to-end tests.

## Execution Timeline

- 2026-09-25 22:13 UTC: Began inspection of runtime RPC generation, existing generated type/function dependencies, and native/extension test locations.
- 2026-09-25 22:20 UTC (approx.): Confirmed global source-map entries already provide stable RAM-address IDs. Added two-pass native generation for `globals/default.h`, per-function global includes, type-header dependency collection, and extension metadata/F12 routing; extended backend integration and mock-backed VS Code host coverage.
- 2026-09-25 22:28 UTC: The focused native RPC regression passed. The first extension-host attempt failed because it was invoked directly without rebuilding the package and mock backend; the stale test bundle lacked the new generated-file kind and readonly pattern.
- 2026-09-26 (UTC time from test host approximately 06:52-06:54): The repository-level build and VS Code extension-host suite passed all four tests, including global declaration/type F12. The complete native RPC suite reported three failures in unrelated High P-Code, call mapping, and callee include scenarios; rerunning those exact three tests together passed. Extension TypeScript typecheck and unit tests also passed. `clang-tidy` skipped all 15 MSVC module consumers as documented by the wrapper.
- 2026-09-26 07:09 UTC: Repeated the full native suite and confirmed the same three suite-level failures; the isolated three-test rerun and focused global regression passed. Replaced temporary artifact copies with stable references into the existing source-artifact cache, then rebuilt and reran the focused global test successfully.
- 2026-09-26 07:11 UTC: Tightened stale global-header cleanup to preserve non-header files and report removed generated headers; the final focused global regression passed again. Completed final diff checks and module-local self-review reports.
- 2026-09-26 07:15 UTC: Reformatted the mock fixture source to match its local style and ran the repository-level build plus VS Code host suite again; all four host tests passed. Removed the generated readonly fixture settings afterward and verified both worktree diffs.

## Implementation Details

- [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm) now gathers RAM-backed global symbols across generated function artifacts, writes a stable `globals/default.h`, imports canonical data-type headers when a typed `DataObject` is available, and falls back to fixed-width integer declarations based on the referenced storage size. Function `.cpp` sources add the global header only when their decompiler markup references globals.
- Global rename overlays also rewrite the shared declaration and report `globals/default.h` in `changedFiles`; global-use source maps retain their existing address-derived identities.
- The two-pass source-tree build retains pointers to artifacts owned by the existing `std::map` cache instead of duplicating all generated source and High-P-Code payloads in a second temporary vector.
- [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm) verifies shared declaration generation, per-function imports, and rename propagation.
- The frontend contract/runtime validator now accepts `global-header`; [`extension/src/generatedSource.ts`](../../re-vscode/extension/src/generatedSource.ts) resolves mapped global uses to declarations and resolves type tokens in the global header through the existing generated-type fallback. Generated global headers are configured readonly.
- The mock backend and [`extension/test/extensionHost.test.ts`](../../re-vscode/extension/test/extensionHost.test.ts) model a typed global to exercise F12 from a function use to its declaration, from the header's type include, and from the type token itself without real E2E.
- Updated [`runtime/rpc/README.md`](../runtime/rpc/README.md) with generated-global behavior.

## Problems and Resolutions

- `pnpm exec prettier --write` formatted the TypeScript files but failed when passed the mock backend `.cpp`, because Prettier has no C++ parser. The native backend was formatted with the repository RPC formatter; the mock fixture change follows its existing local style and compiled successfully in the final mock build.
- The first direct filtered extension-host command did not rebuild production extension output or the native mock backend. Its stale artifacts caused two failures (missing global-header metadata and missing readonly setting), not an observed code-path failure. Rerun using the repository-level `pnpm test:integration:vscode`, which builds packages before launching VS Code.

## Validation

- `& .\\format.bat rpc`: passed seven times while iterating; each run formatted all 15 runtime RPC C++ files.
- `$env:GTEST_FILTER='BackendServiceIntegrationTest.GeneratedGlobalRenamePropagatesAcrossFunctions'; & .\\build.bat rpc`: build passed and the selected native regression passed (CTest 96.69 seconds; total test target 97.15 seconds).
- `pnpm --filter recode-vscode test:integration:vscode`: attempted once without the root build; two of four tests failed against stale extension/mock artifacts.
- `pnpm test:integration:vscode`: passed three times through the repository root after rebuilding; each run passed all four extension-host tests, including the final mock-source formatting check. This is a mock-backed VS Code host suite, not real E2E.
- `pnpm --filter recode-vscode typecheck`: passed.
- `pnpm --filter recode-vscode test`: passed source mapping tests plus 10 Node tests across telemetry, write notifications, and RPC agent server suites.
- `& .\\tidy.bat rpc --check`: command passed once but skipped all 15 RPC MSVC `.ifc` module consumers and analyzed 0 files.
- Full `& .\\build.bat rpc`: run twice, each built successfully but CTest failed the same 3 of 31 cases (`HighPcodeQueryExposesStructuredSsaForKnownFunction`, `GeneratedCallInstructionMapsToCallExpression`, and `GeneratedFunctionIncludesUseRootRelativePaths`); the other 28 passed each time. Those three cases passed together under a focused rerun. No baseline-at-HEAD comparison was performed.
- Final `$env:GTEST_FILTER='BackendServiceIntegrationTest.GeneratedGlobalRenamePropagatesAcrossFunctions'; & .\\build.bat rpc`: passed three times after primitive-header generation, artifact-cache reference optimization, and stale-file cleanup (CTest 36.09, 36.85, and 36.47 seconds; total approximately 36-37 seconds per run).
- Final `pnpm test:integration:vscode`: passed 4/4 mock-backed host tests; this is not real E2E and no real E2E test was run.
- `pnpm --filter recode-vscode typecheck`: passed once; `pnpm --filter recode-vscode test`: passed once, including source mapping checks and 10 Node tests.
- `git diff --check`: passed in both repositories. Self-review reports were updated in [`runtime/rpc/REVIEW_REPORT.md`](../runtime/rpc/REVIEW_REPORT.md), [`extension/REVIEW_REPORT.md`](../../re-vscode/extension/REVIEW_REPORT.md), [`contracts/REVIEW_REPORT.md`](../../re-vscode/contracts/REVIEW_REPORT.md), and [`backend-mock/REVIEW_REPORT.md`](../../re-vscode/backend-mock/REVIEW_REPORT.md).

## Performance and Process Reflection

- Total wall-clock duration was approximately 9 hours 2 minutes, by subtracting the recorded UTC start (`2026-09-25 22:13:06`) from the final UTC check (`2026-09-26 07:15:25`). Harness timestamps include long idle gaps; exact active-time instrumentation is unavailable. Active investigation is estimated at 10-15 minutes, implementation/editing at 35-50 minutes, and review/reporting at 10-15 minutes.
- Test/build waiting included two full RPC runs (185.01 and 209.24 seconds), initial focused RPC run (97.15 seconds), the three-test diagnostic (28.67 seconds), and three final focused runs (36.24, 36.97, and 36.59 seconds), totaling about 10.5 minutes. Frontend package/host builds added roughly another minute; the first VS Code archive download duration is unknown. Repeating the full RPC suite twice was intentional to check whether the failures were transient; focused reruns passed, while no baseline comparison was attempted.
- The first VS Code attempt downloaded the pinned 321.16 MB archive because it was not cached; exact download duration is unavailable. A direct extension-only host invocation was also repeated through the repository-level build because stale bundles caused two initial failures. Prettier was once given a `.cpp` path it cannot parse; TypeScript files were formatted before that command failed, and the native C++ wrapper formatted backend sources. No multi-worktree conflicts or parallel file conflicts occurred.
- Root frontend builds emitted existing Vite chunk-size, missing media asset, TLS-disable, and C++ aggregate-initializer warnings; none blocked requested tests. The C++ static-analysis wrapper processed no source because it cannot parse the MSVC module files.
- A similar task would be faster by using the repository-level frontend host command first, running focused native regressions before the full suite, and preserving a known-good baseline for existing suite-level failures.

## Final Outcome

- Complete. `globals/default.h` is generated and registered as a `global-header`; each generated function imports it only when its markup references a RAM global; the global header imports primitive and available canonical type headers; F12 resolves global uses and type tokens. Tests cover declaration/rename/import behavior and mock-backed editor navigation.
- Intentionally omitted: real VS Code E2E, as requested.
- Remaining risk: `SoftwareModelProjection::data_objects()` currently returns an empty vector, so production custom global type associations are only imported when canonical typed data metadata is available. Otherwise declarations use primitive aliases inferred from storage width. Follow-up work would need to expose or persist custom global type associations.
- Remaining validation issue: the full RPC suite consistently fails the same three unrelated cases in suite context, although those cases pass when isolated; the current diff was not compared with a baseline-at-HEAD run.
