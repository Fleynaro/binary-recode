# Onboarding Fixture Isolation and Analyzer Dialog Dismissal

## Task Statement

Continue work in the existing isolated backend/frontend worktree pair. The `dev:extension:real:onboarding` flow represents a project created from scratch with any user-selected `.exe`. It must not inherit fixture-specific types or generated files from `test_analyzers_integration.exe`; only the generic `primitives.h` type definition should be generated for that fresh project.

Keep the fixtures required by `dev:extension:real:ready` and backend runtime RPC integration tests intact. Move test-binary-specific setup and artifacts out of the general project path into a separately composed test/ready fixture module, so ordinary onboarding does not seed those types while explicit fixture scenarios still do.

Make the analyzer dialog dismissible while analysis is running. Closing it with the title-bar X or Close control must hide the dialog without cancelling backend analysis, which continues in the background as in Ghidra.

Preserve the already implemented onboarding behavior: project creation must not generate function sources before analysis is accepted, and **Analyze project** must open analyzer settings from a reused lifecycle panel.

The user attached a screenshot of the in-progress **Analyze project** dialog. It shows an analyzer list, a disabled Aggressive Instruction Finder detail, `Preparing analysis pipeline...`, progress at `0%`, and Close/Analyze controls. A red arrow points to the dialog's top-right X, identifying that close control as the target for dismissal during analysis.

## Execution Timeline

- 2026-10-10 18:09:39 UTC — Started this follow-up in the existing paired worktree and created this report before investigation.
- 2026-10-10 18:13 UTC — Located unconditional Player and analyzer-fixture type creation in `BackendService::ensure_builtin_type_projection`; descriptors had no fixture opt-in.
- 2026-10-10 18:14 UTC — Confirmed the analyzer modal prevented title-bar dismissal and disabled Close while `analysis/start` was pending. The analysis promise is store-owned, so unmounting the modal does not cancel the request.
- 2026-10-10 18:17 UTC — Moved sample Player and analyzer-integration type definitions into `runtime/rpc/analyzer_test_fixture.cppm`; ordinary projects now seed only primitive aliases and their generated header. Added validated `fixtureProfile` handling and opted ready launchers and fixture-backed RPC tests in.
- 2026-10-10 18:17 UTC — Made X and Close dismiss the analyzer surface during analysis while retaining the request, and updated completion handling to reveal the analyzed workspace after dismissal.
- 2026-10-10 18:31 UTC — Focused backend tests exposed source-generation timing assumptions in two existing tests; added a bounded worker-completion helper for tests that read generated files.
- 2026-10-10 18:36 UTC — The original real type-expression E2E failed because it still expected onboarding to seed `types/player.h`. Kept the product flow fixture-free and added an isolated E2E fixture opt-in over the run-local authenticated RPC endpoint.
- 2026-10-10 18:53 UTC — Real type-expression E2E passed with explicit fixture setup. A separate listing scenario exposed sidebar reset after opening the new project folder; the E2E now explicitly reopens Global Search.
- 2026-10-10 19:06 UTC — Completed focused validation and diff review. The separate listing scenario still stops at a context-gated command palette item; the fixture setup, analysis and search all pass before that point.
- 2026-10-10 19:08 UTC — Reviewed required source comments, corrected the report's recorded build command, reran final worktree checks, and documented the remaining listing E2E and ready-GUI validation limits.

## Implementation Details

- Work remains in `C:\RE\wt\onboarding-analysis\re` and `C:\RE\wt\onboarding-analysis\re-vscode`.
- [backend_service.cppm](../runtime/rpc/backend_service.cppm) now seeds ordinary projects with primitive aliases only. It validates an optional `fixtureProfile`, persists it in `.recode/project.json`, and calls the fixture module only for `test-analyzers-integration`.
- [analyzer_test_fixture.cppm](../runtime/rpc/analyzer_test_fixture.cppm) owns Player types, analyzer fixture structures and pointers, and the generated file bindings. [CMakeLists.txt](../runtime/rpc/CMakeLists.txt) composes this module with the runtime RPC library.
- [backend_service_integration_tests.cppm](../runtime/rpc/tests/backend_service_integration_tests.cppm) verifies that a project opened with the test executable but no profile exposes only `types/primitives.h` and no function source. Fixture-dependent RPC tests now pass the explicit profile.
- [ProjectDescriptor](../../re-vscode/contracts/src/index.ts) exposes the optional profile. Ready-mode launchers and real RPC fixture tests include it; the onboarding project form does not.
- [analyzer-integration-fixture.ts](../../re-vscode/e2e/analyzer-integration-fixture.ts) opts fixture-specific real E2E projects in through a run-local RPC discovery directory. It validates the selected test executable and confirms types may be seeded before analysis while function files remain deferred.
- [WorkspaceGate.tsx](../../re-vscode/webview/src/components/WorkspaceGate.tsx) closes the analyzer dialog without cancelling the store-owned `analysis/start` promise. [ui.test.tsx](../../re-vscode/webview/tests/ui.test.tsx) and [project-onboarding.test.ts](../../re-vscode/e2e/project-onboarding.test.ts) cover continued analysis and primitive-only onboarding.
- Updated [API.md](../runtime/rpc/API.md) and [README.md](../runtime/rpc/README.md) to explain the explicit profile and ordinary-project behavior.

## Problems and Resolutions

- A first C++ clean build failed after 248.3 seconds because the new module declared a namespace alias conflicting with its exported namespace. Removing the unnecessary alias fixed compilation; the initial tuple errors were secondary compiler fallout.
- A focused C++ test run then failed in two existing source-reading tests because the source worker had not materialized function files yet. Added `wait_for_generated_source_tree()` and reran the focused selection successfully.
- The first `real-type-expression` E2E run failed after analysis because the test expected a seeded Player header from an ordinary onboarding project. This was a stale fixture assumption. An E2E-only fixture helper now sends an explicit profile request to the current run's backend; the second run passed.
- The real backend smoke/listing E2E first failed because creating a project switches VS Code to its folder and resets the selected sidebar view. Reopening Global Search allowed the scenario to pass project setup, analysis and search. It still does not complete: the command palette hides `ReCode: Open Code/Data Listing` while the extension's `recode.analysisSource` context is false. A source selection attempt did not change that state, so the remaining issue is limited to this E2E navigation/context setup and was not changed further.
- A PowerShell newline-edit attempt failed before execution due JavaScript template-string parsing; retrying with `[Environment]::NewLine` succeeded. One broad patch also failed to match context and was reapplied in smaller patches.
- Two final inspection commands also failed without changing files: a PowerShell expression for checking backslash escaping had a parser error, and a combined `rg` lookup used backend-relative paths while running from the frontend worktree. Both checks were rerun with corrected commands.

## Validation

- Backend focused build and tests:
  - `.\build.bat rpc --clean` (clean configuration/build attempt; failed once after 248.3 seconds from the module namespace conflict).
  - `.\build.bat rpc --test "--gtest_filter=BackendServiceIntegrationTest.OrdinaryProjectInitializationDoesNotSeedFixtureTypesOrFunctions:BackendServiceIntegrationTest.ProjectCreateRejectsUnknownFixtureProfile:BackendServiceIntegrationTest.AnalyzerFixtureStructuresAreSeededAndAssignable:BackendServiceIntegrationTest.BitFieldPointerTypeRendersFixtureReadsAndWrites:BackendServiceIntegrationTest.PdbUniversalResolvesFixtureFunctionAndGlobalNames:BackendServiceIntegrationTest.ProjectLifecycleAndWorkspaceInitialization"` — final focused run passed 6 selected GTests across all 3 RPC CTest targets. An earlier run in the same selection had 2 source-generation race failures; after adding the wait helper, the rerun passed.
- Frontend checks:
  - `pnpm build:contracts` — passed once in 1.49 seconds.
  - `pnpm --filter @recode/webview typecheck` — first attempt failed on the new deferred-promise test's inferred type; fixed with `Promise<unknown>`. The rerun passed in 6.37 seconds.
  - `pnpm --filter recode-vscode typecheck` — passed once in 3.56 seconds.
  - `pnpm exec tsc -p e2e/tsconfig.json --noEmit` — passed after adding the fixture helper and again after the final E2E edits; the E2E runner also successfully recompiled the sources during its subsequent runs.
  - `pnpm --filter @recode/webview test -- tests/ui.test.tsx` — passed 31 tests in 44.88 seconds, including dismissing the analyzer dialog while analysis remains pending and completes.
  - `pnpm test:integration:real` — passed once in 11.37 seconds with the explicit profile in `workspace/initialize`.
- Real VS Code E2E:
  - `node tools/run-real-e2e.mjs --test-file project-onboarding.test.js` — passed once in about 129.8 seconds. It confirmed only `primitives.h`, no fixture profile, no pre-analysis functions, analyzer dialog routing, X dismissal and continued source generation.
  - `node tools/run-real-e2e.mjs --test-file real-type-expression.test.js` — first run failed after about 202.8 seconds because the stale test expected Player data from onboarding; after isolated fixture setup, the rerun passed in about 217 seconds.
  - `RECODE_REAL_E2E_SCENARIO=project node tools/run-real-e2e.mjs --test-file real-backend-smoke.test.js` — attempted three times (about 144, 136 and 172 seconds). Each run passed explicit fixture setup and analysis; the final test still failed at the conditionally hidden listing command described above. The failed E2E did not include any discovery credential in output.
- Final `git diff --check` passed in both worktrees. No full-project build, full test suite, formatter or static analyzer was run.

## Performance and Process Reflection

- Total wall-clock duration was about 59 minutes 18 seconds, from 18:09:39 UTC to 19:08:57 UTC. Approximate time distribution: 14 minutes investigation, 20 minutes implementation and diff review, 12 minutes focused builds/tests, and 13 minutes waiting for real VS Code E2E runs; phases overlapped, so these estimates are not additive.
- The initial C++ clean build was the longest single failure at 248.3 seconds. The final focused RPC build/test command took about 57 seconds. The first focused RPC test run also waited for an asynchronous source-generation race; one bounded test helper resolved it without broadening test scope.
- Six real VS Code E2E runs were made: one onboarding pass, two type-expression attempts (one stale-assumption failure and one pass), and three listing attempts that did not pass their final context-gated command. The listing command was expensive to retry because the runner packages and launches an isolated VS Code host each time; two diagnostic retries isolated the remaining failure, and no further broad retry was run.
- One frontend typecheck needed a test-generic correction. A patch-context mismatch and a shell quoting attempt added a small amount of setup time. No parallel agents, rebase, worktree conflict or duplicated implementation occurred.
- A similar task would be faster if fixture-only E2E helpers existed before changing onboarding defaults, and if the listing E2E established and asserted its required extension context before launching VS Code.

## Final Outcome

- Ordinary onboarding now starts with only generic primitive aliases and does not seed Player or analyzer fixture headers based on executable name. Function sources remain deferred until analysis.
- Ready launchers and runtime RPC integrations explicitly opt into the isolated analyzer fixture module.
- The analyzer X and Close controls dismiss the dialog during analysis while the backend operation continues.
- Contract, focused WebView tests, onboarding E2E, real RPC integration, type-expression E2E, and focused C++ RPC tests passed. One real listing E2E remains incomplete because its command palette action is hidden by an unset source-context key; this is documented as a test-navigation limitation.
- The ready-mode launcher was not started as a separate GUI session. Its explicit marker path was reviewed, and the real RPC integration and fixture-backed E2E exercised the same profile contract.
- No commits were created, and the paired worktree remains available for review.
