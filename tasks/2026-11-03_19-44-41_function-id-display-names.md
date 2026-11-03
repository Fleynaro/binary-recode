# Execution Report: Function IDs and Readable Display Names

## Task Statement

Change newly generated function IDs from `function-<decimal address>` to `FUN_<uppercase hexadecimal address>`. Find frontend labels that show function IDs where the complete function name, including its namespace, is more readable. In particular, the Dependent Functions view should show names such as `engine::Entity::update` instead of IDs. Keep the generated-source `recode-function` marker's `id` attribute as a technical function ID; do not replace it with a display name.

The user attached a screenshot of the ReCode Dependent Functions view. It shows a result labeled `function-5368717632` and adjacent generated C++ containing `// <recode-function id="function-5368717632">`; the expected dependent-function label is `engine::Entity::update`. The user first requested a read-only audit, then explicitly authorized implementation. They clarified that pre-existing IDs need not be migrated. Accordingly, historical event/projection IDs stay unchanged; the new format applies when assigning new identities.

## Execution Timeline

- 2026-11-03 19:44:41 UTC - Created this report before the initial read-only audit.
- 2026-11-03 19:44-19:49 UTC - Traced ID generation, dependency RPC data, and frontend rendering. Made no code changes during the requested audit-only phase.
- Later turn - The user authorized implementation and confirmed that old persisted IDs can remain unchanged.
- Implementation - Added a canonical address-to-ID helper, updated new-ID construction paths, enriched bounded dependent-function pages with names/namespaces, and changed frontend labels to use qualified names where available.
- 2026-11-03 22:11 UTC - Focused C++, WebView, extension, and type checks passed. The final `pnpm run dev:extension:real:ready` launch succeeded, followed by status, diff, and report checks.

## Implementation Details

- Added `make_function_identifier()` in [`core/domain/identifiers.cppm`](../core/domain/identifiers.cppm), producing `FUN_<uppercase hex>` without a `0x` prefix. Applied it to new function creation in the [primary binary loader](../runtime/project/loading/primary_binary_loader.cppm), [GZF migration promotion](../runtime/project/project_session.cppm), and [legacy analysis promotion](../runtime/project/analysis/legacy_analysis_adapter.cppm). Reanalysis reuses an existing function's durable ID; thunk references likewise reuse an existing target ID when one is present. No history or project-wide identity migration was added.
- Extended [`FunctionIdentityMetadata`](../core/contracts/project_query.cppm) and its [SQLite/in-memory projection implementation](../runtime/projections/software_model_projection.cppm) with the function namespace. `function/dependents` now adds optional `functionDetails` keyed by the exact returned IDs. It looks up only the bounded result page, in batches of at most 64 IDs, with a maximum of eight batches for a 500-result page. The contract and cost are documented in [`runtime/rpc/API.md`](../runtime/rpc/API.md).
- Updated [`DependentFunctionsViewer.tsx`](../../re-vscode/webview/src/components/DependentFunctionsViewer.tsx) to display qualified names while preserving ID-based navigation. Function candidates show their entry address as secondary text, and selected-function headers omit the redundant ID. The function prototype panel title no longer displays an ID; [`FunctionPrototypeEditor.tsx`](../../re-vscode/webview/src/components/FunctionPrototypeEditor.tsx) shows the qualified name alongside the editable simple name. Both prototype-panel title update paths were changed in [`analysisPanels.ts`](../../re-vscode/extension/src/analysisPanels.ts).
- Qualified function labels returned by Global Search and the task queue in [`search.cppm`](../runtime/rpc/service/search.cppm) and [`task_queue.cppm`](../runtime/rpc/service/task_queue.cppm). Generated-source path inference in [`generatedSourceInventory.ts`](../../re-vscode/extension/src/generatedSourceInventory.ts) now maps `FUN_<hex>` paths to the matching canonical ID.
- Added optional `functionDetails` types and runtime validation in [`contracts/src/index.ts`](../../re-vscode/contracts/src/index.ts), [`backendClient.ts`](../../re-vscode/extension/src/backendClient.ts), and [`rpcClient.ts`](../../re-vscode/webview/src/lib/rpcClient.ts). Added focused unit and integration coverage for hexadecimal IDs, qualified rendering, source-path identity inference, and the RPC display metadata.

## Problems and Resolutions

- The first WebView test run failed because an existing test expected the selected function's ID in the entity header. The UI now shows the function name there, so the test assertion was updated.
- A second WebView run failed after a test fixture was changed to a qualified name that no longer triggered the component's exact-match auto-selection path. The fixture was restored to the simple search term; a separate test covers qualified-name display. The focused suite then passed.
- Running Prettier across the changed frontend files produced unrelated whole-file formatting churn. Those files were restored from the clean frontend baseline and the intended changes reapplied as narrow patches; the final diff contains only targeted changes.
- The focused RPC C++ build printed non-fatal CMake module-location disagreement diagnostics for `analyzer_pdb_universal` and `analyzer_demangler_microsoft`. Compilation completed, the RPC test executable linked, all three selected CTest targets passed, and the build command returned exit code 0. The diagnostics were not caused by the changed modules and did not block validation.
- The frontend build emitted Vite's existing chunk-size warning for the minified main bundle. The build and ready launch succeeded.
- Earlier path probes briefly ran from the parent directory instead of `C:\RE\re`, and a search expression had invalid regex syntax. They were rerun from the correct checkout with fixed patterns. No source was affected.
- The multi-workspace setup helper encountered its existing-workspace confirmation prompt without an answer; it kept the existing workspace and reported it ready. No workspace file was replaced.

## Validation

- `pnpm --filter @recode/contracts build` - passed, 1 run (about 1.1 s).
- `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/dependentFunctionsViewer.test.tsx tests/functionPrototypeEditor.test.tsx tests/rpcClient.test.ts` - final run passed, 45 tests across 3 files (about 5.7 s). Earlier focused attempts included two failures caused by stale test expectations/fixture behavior; both were corrected and recorded above.
- `pnpm --filter recode-vscode exec tsx --test tests/generatedSourceInventory.test.ts tests/backendClient.test.ts` - passed, 37 tests; final run about 0.7 s of test time (3.7 s including the following typecheck).
- `pnpm --filter @recode/webview typecheck` and `pnpm --filter recode-vscode typecheck` - both passed.
- `build.bat core --test --gtest_filter=CoreDomainTest.FunctionIdentityUsesUppercaseHexEntry` - passed, 1 focused test; build and test took about 23.6 s.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.DependentLookupFindsEngineAggregateTypesAndFields` - passed, including the integration assertions for generated ID format and namespace-qualified `functionDetails`; all 3 selected CTest targets passed. The broad C++ module build and focused test took about 196 s.
- `git diff --check` - passed in both `C:\RE\re` and `C:\RE\re-vscode` after the final edits.
- `pnpm run dev:extension:real:ready` - successful final run. It built the frontend, reused the already built backend, prepared the ready fixture, and started the real VS Code Extension Development Host for `C:\RE\re-vscode`. Final run took about 7.9 s; an earlier successful launch required about 109 s while compiling the backend.
- No full-project test suite was run. The user specifically asked for focused checks; validation was restricted to affected UI tests, client/source-inventory tests, relevant typechecks, and focused C++ targets.

## Performance and Process Reflection

- Overall elapsed time from the initial report timestamp through final checks was about 2 h 27 min. This includes the interval where implementation was paused after the audit while awaiting the user's later authorization. The audit phase itself took 4 min 36 s; active implementation and validation took roughly 25-30 minutes, estimated from tool and command durations.
- Validation/build time included approximately 24 s for the core target, 196 s for the focused RPC target, 109 s for the first prescribed real-ready build/launch, and 8 s for the final incremental ready launch. The RPC build was expensive because the C++23 module dependency graph was rechecked and rebuilt. The first ready launch then performed its own incremental backend compilation; the final launch reused that output.
- Frontend validation included one contracts build (1.1 s), one WebView typecheck (9.3 s), and extension typechecks (2.7 s standalone, plus the final test-and-typecheck command). Each changed test command was run only as a focused subset; the prescribed ready launch performed the production frontend build.
- Focused WebView validation took 5 runs total: two initial failed attempts (about 18.4 s and 4.0 s) due to test expectation/fixture issues, followed by passing runs (about 3.0 s, 5.3 s, and 5.7 s as coverage expanded). Extension tests were run twice and passed both times. Core and RPC C++ focused targets were each built/run once.
- A broad Prettier pass caused avoidable formatting churn and had to be reverted. Avoiding whole-file format writes on these existing files would have saved roughly a minute of inspection and recovery. Wrong-root searches and patch-context retries added under an estimated minute. No parallel agents, worktree conflicts, rebases, or duplicated implementation work occurred.
- Before the C++ build, approximately 36.9 GB was free on `C:`. No large custom benchmark, report artifact, or project-wide data materialization was created. The bounded dependent metadata work is proportional to the requested page size, not the project's total function count.

## Final Outcome

Newly assigned function IDs use `FUN_<uppercase entry address in hex>`. Dependent-function rows, prototype details, Global Search, and task queue labels use qualified names when available. The generated-source marker still stores a technical ID, and navigation continues to use IDs. Historical persisted IDs are intentionally not migrated and may retain the old decimal form. Focused checks passed and the final real-ready VS Code session launched successfully. Remaining limitations: old IDs change only if a new identity is assigned, and list rows fall back to the returned ID when display metadata is absent.
