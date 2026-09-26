# Interactive Global Declarations

## Task Statement

Make global variables declared in `runtime/rpc` generated headers interactive in the same way as generated type and function declarations. Users must be able to rename a global and change its data type from F2 and the right-click/context-menu actions, with the updated name/type reflected in `globals/default.h` and generated function references. Add focused backend and editor-host tests; real end-to-end tests are not required.

## Execution Timeline

- 2026-09-26 08:00 UTC: Started inspection of generated-source symbol mapping and existing rename/type-mutation UI flows.
- 2026-09-26 08:06 UTC (approx.): Confirmed generated headers had no editable global map ranges and `source/setSymbolType` did not accept global targets; the generic editor already supplies reusable F2 and context-menu commands.
- 2026-09-26 08:18 UTC (approx.): Added generated global name/type mappings, global target handling in type mutation, global-header source resolution, and extension analysis-path/context support. Extended native, mock, and host tests.
- 2026-09-26 08:25 UTC (approx.): Fixed a compile error caused by passing `string_view` to the JSON object's string-keyed `at()` API and corrected the host fixture's declaration expectation.
- 2026-09-26 08:32-08:38 UTC: Verified the host contexts, actual F2/right-click rename commands, F2/right-click Change Type commands, native type override and rename, and mock CTest mutations.
- 2026-09-26 08:40 UTC: Repeated final format, static-analysis, test, and diff checks; appended module-local self-review records and removed test-generated fixture settings.

## Implementation Details

- [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm) now emits editable source-map entries for both the name and type token of every `globals/default.h` declaration. `source/resolveSymbol` uses those ranges, and `source/setSymbolType` accepts `targetKind: global`, applies a type override, regenerates the global header, and includes that header in the returned invalidation paths.
- Global type overrides are process-local, matching the existing global rename-overlay lifecycle; project close clears them. Primitive-width types and canonical pointer/array/custom types use the existing type-header dependency generator.
- [`extension/src/sourceMapping.ts`](../../re-vscode/extension/src/sourceMapping.ts) recognizes global headers as analysis documents. The generic rename/type contexts and actions now activate on their respective global declaration ranges; type assignment sends `targetKind: global`.
- The mock backend now maps, renames, and retypes its global fixture. The extension-host test verifies rename/type context enablement, executes the F2 rename command and Change Type context-menu command, and checks backend results.
- Updated [`runtime/rpc/API.md`](../runtime/rpc/API.md), [`runtime/rpc/README.md`](../runtime/rpc/README.md), and [`backend-mock/README.md`](../../re-vscode/backend-mock/README.md).

## Problems and Resolutions

- The first focused RPC compile failed because `JsonValue::object().at()` requires a `std::string` key; converting the key resolved compilation.
- The first extension-host run failed because its assertion expected `Struct1*` while the refactored mock declaration intentionally emits `Struct1`; corrected the fixture assertion to match the generated declaration.
- Full RPC CTest failed three suite-level scenarios: `HighPcodeQueryExposesStructuredSsaForKnownFunction`, `GeneratedCallInstructionMapsToCallExpression`, and `GeneratedFunctionIncludesUseRootRelativePaths`. All three passed together when rerun with a focused filter. The full suite was not compared with a baseline-at-HEAD run, so pre-existing status is not proven.
- VS Code host tests append generated readonly globs to the tracked fixture settings file; removed those test-generated lines after each final host run and verified the fixture is unchanged.

## Validation

- `& .\\format.bat rpc`: passed twice; formats the affected native RPC sources/tests.
- `$env:GTEST_FILTER='BackendServiceIntegrationTest.GeneratedGlobalRenamePropagatesAcrossFunctions'; & .\\build.bat rpc`: initial attempt failed compilation on the string-key issue above; rerun passed and covered both editable map targets, resolution, changing `type.uint4` to `type.uint8`, header invalidation, rename, and function-reference regeneration.
- `& .\\build.bat rpc` without a filter: 28/31 passed; the three named suite-level cases failed. Filtered rerun containing exactly those three cases passed 3/3.
- `pnpm test:integration:vscode`: five runs total; the first failed the stale `Struct1*` fixture assertion and the next four passed all four host tests. The final host test invoked F2 and right-click commands for both rename and Change Type with deterministic UI-input stubs.
- `pnpm --filter recode-vscode typecheck`: passed once. `pnpm --filter recode-vscode test`: passed once.
- `ctest --test-dir backend-mock/build --output-on-failure`: passed three runs, each 2/2; the final run includes mock global type import and rename regeneration assertions.
- `pnpm exec prettier --check` for modified extension TypeScript files: passed. Prettier writes were used during iteration.
- `& .\\tidy.bat rpc --check`: wrapper completed but skipped all 15 MSVC `.ifc` module consumers and analyzed zero files.
- `git diff --check` passed in both repositories. No real E2E suite was run.
- Self-review reports: [`runtime/rpc/REVIEW_REPORT.md`](../runtime/rpc/REVIEW_REPORT.md), [`extension/REVIEW_REPORT.md`](../../re-vscode/extension/REVIEW_REPORT.md), [`contracts/REVIEW_REPORT.md`](../../re-vscode/contracts/REVIEW_REPORT.md), and [`backend-mock/REVIEW_REPORT.md`](../../re-vscode/backend-mock/REVIEW_REPORT.md).

## Performance and Process Reflection

- Wall-clock duration was approximately 40 minutes 14 seconds, from `2026-09-26 08:00:12 UTC` to `08:40:26 UTC`. Active-time estimates: investigation 7-10 minutes, implementation/editing 20-25 minutes, and review/reporting 3-5 minutes; timing is estimated from milestones and shell timestamps, not instrumented per action.
- Build time was approximately 2-3 minutes across CMake/TypeScript rebuilds; test execution and tool waits added approximately 3-4 minutes. Exact per-call native build durations were not retained, so these are estimates from command boundaries. The full native RPC suite dominated waiting; the filtered failure diagnosis took about 30 seconds. Mock CTest itself reported 0.33-0.86 seconds per run; VS Code host reported 3-4 seconds of test execution per final run, excluding build/launch overhead.
- The first RPC compilation failure took an estimated 1-2 minutes to reach the bad JSON key call; the first host assertion failure took about 3 seconds of test execution plus its short package build. Their exact wall-clock durations were not available in retained tool output.
- `build.bat rpc` was run four times: one compile failure, one focused pass, one full-suite run with 3 failures, and one 3-test isolated pass. `pnpm test:integration:vscode` was run five times: one assertion failure and four passes. Mock CTest ran three times and passed all tests each time; TypeScript typecheck, extension unit tests, `tidy.bat rpc --check`, and final Prettier check each ran once.
- One compile retry and one host assertion retry were straightforward; no downloads, worktree conflicts, or parallel-agent conflicts occurred. Repeating root host runs validated the actual UI routing after changing contexts; repeating all RPC tests was not done because the exact three failures passed in isolation and the focused global test passed.
- A similar task would be faster by adding editable source-map ranges and mutation support in the first implementation pass, and by making the mock's declaration type expectation derive from its renderer rather than a hard-coded pointer spelling.

## Final Outcome

- Complete. Global name and type tokens in `globals/default.h` now resolve to editable global IDs. F2 rename and right-click rename/type actions use the existing commands; global type changes regenerate the declaration and report invalidation. Native and mock tests cover mutation behavior, and the editor-host test exercises F2 and Change Type without real E2E.
- Intentionally omitted: real end-to-end tests.
- Remaining risks: global type overrides are process-local, and source-driven custom type inference still depends on canonical typed-data metadata being available. Full RPC suite retains three failures in suite context despite passing isolated reruns; no baseline comparison was run.
