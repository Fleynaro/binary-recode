# Local Variable Rename and Type Assignment

## Task Statement

Implement support for renaming and assigning types to decompiler local variables, in addition to function parameters. Expose both operations through runtime RPC, preserve the edits across source regeneration using a stable local identity, and make them available in VS Code: F2 must rename a local, and the right-click menu must show “ReCode: Change Type” and “ReCode: Rename Symbol” for variables. Add a focused real E2E test that renames and retypes a local, using update_entity_pointer if suitable. Do not run the full E2E suite. Consult Ghidra sources for the relevant behavior.

The user attached a screenshot of the generated update_entity_pointer(engine::Entity* param_1, int4 param_2) function. It shows an int4 iVar1 local declaration with an arrow pointing to it. The user also described Ghidra's Varnode → HighVariable → HighSymbol path and requested mapped-local identity from storage, size, and first use, or dynamic-local identity from PC and DynamicHash, rather than line numbers or instruction addresses alone.

## Execution Timeline

- 2026-10-11 14:43:42 UTC — Started the task and created the paired isolated worktree with scripts/create_agent_worktree.bat local-variable-symbols (about 7 seconds).
- 14:43–14:51 UTC — Traced source-map generation, RPC mutations, frontend action routing, and the existing focused real E2E runner. Compared the identity design with Ghidra's RenameVariableTask, HighFunctionDBUtil, DynamicHash, DynamicEntry, MapEntry, and SymbolEntry.
- 14:51–15:13 UTC — Added native HighSymbol provenance, stable function-scoped local IDs, declaration source-map entries, RPC overlays, frontend type routing, docs, and focused RPC/E2E coverage. The first focused native build exposed a lambda-scope compile error; the next integration run exposed the fixture name and missing declaration mapping. Both were corrected.
- 15:13–15:27 UTC — Ran three real E2E attempts while narrowing the assertions to the real fixture. The first was stopped after environment download/setup; the next two exposed incorrect test assumptions about mutation response fields and the fixture's rendered type.
- 15:28:14 UTC — Started the final local-symbols focused real E2E run.
- 15:33:40 UTC — The focused real E2E passed: one test passed, six unrelated tests were pending. Its logs show successful source/renameSymbol and source/setSymbolType RPC requests for the same stable local ID.
- 15:34–15:42 UTC — Reviewed the final diffs and comment coverage, added explanatory comments for identity serialization and declaration scanning, reran diff checks, and finalized this report.

## Implementation Details

- Captured each native HighSymbol identity before releasing the decompiler graph. Mapped entries include storage address space/offset, size, and first-use address. Dynamic entries include first-use PC and DynamicHash; entries are sorted and length-prefixed before export. The value flows through [decompilation.cppm](../core/domain/decompilation.cppm), [decompiler.cppm](../services/decompiler/src/decompiler.cppm), [decompiler_impl.cppm](../services/decompiler/src/decompiler_impl.cppm), and [decompiler_service.cppm](../services/decompiler/decompiler_service.cppm).
- Built function-scoped local symbol IDs from that identity in [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm). Uses and declaration tokens share the same ID, allowing cursor resolution and F2 on the declaration. Local renames and type overrides are reapplied during source artifact regeneration.
- Added local branches to source/renameSymbol and source/setSymbolType in [mutations.cppm](../runtime/rpc/service/source/mutations.cppm). The handlers validate function scope, reject invalid local types and name collisions, invalidate only the owning function source, and emit telemetry spans and structured outcome logs. Local type selection updates the generated declaration and its source-map metadata.
- Connected the local overlay state through [backend_service.cppm](../runtime/rpc/backend_service.cppm), documented the RPC contract in [API.md](../runtime/rpc/API.md), and documented the source module in [README.md](../runtime/rpc/service/source/README.md).
- Routed local type actions with targetKind: local in [extension.ts](../../re-vscode/extension/src/extension.ts) and expanded the TypeScript request contract in [index.ts](../../re-vscode/contracts/src/index.ts). F2 and the existing variable context actions now resolve the same stable local symbol.
- Added an RPC integration test for update_entity_pointer in [backend_service_integration_tests.cppm](../runtime/rpc/tests/backend_service_integration_tests.cppm). Added a focused real UI test in [real-backend-smoke.test.ts](../../re-vscode/e2e/real-backend-smoke.test.ts), selected by [real-backend-local-symbols.test.ts](../../re-vscode/e2e/real-backend-local-symbols.test.ts) and the test:e2e:real:local-symbols script in [package.json](../../re-vscode/package.json).
- Added port status and known differences to [GHIDRA_PORT.md](../services/decompiler/GHIDRA_PORT.md), with references to the original Ghidra sources.
- Known scope: Local name/type overlays are process-local and survive regeneration while the backend project session stays open; they are not committed to a durable project database and do not survive backend restart. A selected local type changes generated C and displayed metadata; it does not create a type-locked native HighSymbol, so expression and data-flow changes do not match Ghidra's database-backed behavior. Merge-group splitting and storage-conflict resolution remain pending.

## Problems and Resolutions

- Native build compile failure: The first focused RPC build reported C3861, address_identity identifier not found, in decompiler_impl.cppm. The helper had been scoped inside a loop but was needed while constructing identities; moving it to the enclosing scope resolved the error.
- Focused RPC integration assertion failure: The initial test assumed the screenshot's iVar1 name, while the actual update_entity_pointer fixture generated xVar1. It also found that use-site markup did not map the declaration token. The test now discovers the local by source shape, and the builder adds a declaration mapping with the same stable ID.
- First real E2E attempt: The command spent about 3 minutes downloading and caching VS Code/ChromeDriver, then was stopped before the scenario began. Later attempts reused the cache.
- Real E2E mutation wait failure: Rename RPC succeeded, but the test waited for a revision property that MutationResponse does not expose. The test now waits for stable generated output and checks the mutation entity ID and source version.
- Real E2E declaration assertion failure: The next run timed out waiting for the literal int4 resultCode;, while the real fixture used another rendered local type. It now waits for the renamed identifier and separately asserts the final selected type.
- Inspection/setup friction: One inline report-writing attempt hit a JavaScript quoting error and was retried. A few searches used paths from the wrong checkout. A recursive listing of the packaged VS Code tree ran for 10.2 seconds and produced excessive output; inspection was narrowed to E2E logs. An attempt to read an earlier generated source file found it had been removed by ExTester cleanup; the preserved test and extension logs were used instead.
- The native build also printed a non-fatal CMake analyzer module-location disagreement; the focused build and CTest command completed successfully. E2E setup emitted existing warnings about the VS Code version, large WebView bundle, and TLS environment configuration; these did not block the test.

## Validation

| Command | Runs and result | Duration |
|---|---|---|
| .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GeneratedLocalSymbolRenameAndTypeAssignmentUsesStableIdentity | 3 runs. Run 1 failed compilation at address_identity. Run 2 compiled but failed the original name/declaration-map assertion. Run 3 passed the focused GoogleTest; CTest reported 3/3 registered executable tests passed. | Run 1 took an estimated 2–2.5 minutes; runs 2 and 3 took about 90 seconds each. The passing selected GoogleTest took 8.28 seconds; the two dependent patch-SDK executables took about 0.04 seconds each. |
| pnpm typecheck | 2 runs. The first triggered dependency installation and its process result was not recovered; it reported 1,477 reused packages. The repeat passed with exit code 0. | Installation reported 1m18.3s; confirmed typecheck took 28.45s. |
| pnpm exec tsc -p e2e/tsconfig.json --noEmit | 2 standalone runs passed; the focused runner also compiled the E2E TypeScript in each attempt. | Standalone checks took about 1.4–1.6s each. |
| pnpm test:e2e:real:local-symbols | 4 focused attempts. The first was interrupted before running a test. Attempts 2 and 3 failed on the test assumptions documented above. Attempt 4 passed: 1 passing, 6 pending. No full E2E suite was run. | Attempts took about 3m05s, 4m47s, 3m16s, and 5m26s. The passing local-variable scenario took 66.3s; the overall command included build, extension packaging, and VS Code startup. |
| git diff --check in each worktree | Ran 3 times in the backend checkout and 3 times in the frontend checkout; all checks passed. | The final paired check completed in under 1 second. |

The final real E2E artifacts are in [test.log](../../re-vscode/test-artifacts/e2e/2026-10-11T15-28-14-242Z-65448/test.log) and [extension.log](../../re-vscode/test-artifacts/e2e/2026-10-11T15-28-14-242Z-65448/extension.log). The extension log records successful RPC requests for both operations on function-5368713984.local.34.mapped.register.0.8.ram.5368713995. The backend test was run with the focused filter above; no full project build or test suite was run. No formatter or static-analysis tool was run.

## Performance and Process Reflection

- Total wall-clock time from the task start through this report was about 58 minutes. Based on milestone timestamps, approximately 8 minutes went to investigation, 15 minutes to active implementation and review, 25 minutes to build/test commands and waiting for their results, and 10 minutes to final review/reporting. These activity buckets are estimates; the E2E command durations above come from artifact timestamps.
- Four real E2E attempts were needed because two test assertions reflected assumptions that the RPC schema and real generated C did not satisfy. Checking the mutation response shape and fixture declaration directly before the first real run would have avoided those reruns. The cached VS Code and ChromeDriver made later attempts faster.
- The first C++ build surfaced a scope error early; subsequent work used the focused RPC mode and one filtered GoogleTest. The requested local-variable E2E was kept in a dedicated focused runner. The full E2E suite was intentionally not run.
- No agents, shared-file collisions, rebases, or worktree conflicts occurred. The paired worktree script kept backend and frontend work isolated as required.

## Final Outcome

Local variables can now be renamed with F2 and renamed/retyped through the ReCode right-click actions. RPC source maps use function-scoped mapped-storage or dynamic-hash identity, and the focused service and real VS Code E2E checks pass. The requested full E2E suite was not run. Durable persistence across backend restarts and native type-locked decompilation behavior remain outside this implementation and are documented as follow-up limitations.
