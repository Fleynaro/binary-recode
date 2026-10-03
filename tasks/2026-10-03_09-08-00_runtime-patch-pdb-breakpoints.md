# Runtime Patch PDB Breakpoints

## Task Statement

Fix the editable runtime-patch source breakpoint that remains unverified even though the injected DLL and its PDB files are present. Report the runtime-patch PDB state and whether DbgEng successfully resolves and installs a source breakpoint in the Debug Console. Verify the behavior against the real `test_analyzers_integration.exe` runtime-patch example and add appropriate regression tests. Frontend end-to-end tests are excluded.

The user attached a screenshot showing `recode/build/bin/ReCodePatch.dll`, `ReCodePatch.pdb`, and `ReCodePatch-compile.pdb` in Explorer. The Debug Console reports that `test_analyzers_integration.exe` launched, the runtime-patch DLL loaded, and patch initialization succeeded. Despite that, the breakpoint at line 24 of `functions/FUN_140001000/build/FUN_140001000.cpp`, on `DAT_14000302c_ = DAT_14000302c_ + 0x11;`, remains hollow/unverified. The ReCode Listing shows `filler_engine_a` code at addresses inside the injected image. The screenshot also suggests surfacing PDB and symbol-loading outcomes in the Debug Console.

## Execution Timeline

- 2026-10-03 09:08 UTC — Inspected the screenshot and traced DAP breakpoint routing, backend source-map behavior, PDB artifact paths, and DbgEng's module symbol state.
- Approximately 09:10 UTC — Started `pnpm dev:extension:real:onboarding` in the paired frontend checkout (14.9 seconds); discovered its live real-backend RPC instance for the fixture checks.
- Approximately 09:20–09:30 UTC — Confirmed against the live RPC backend that the patch module was loaded and that DbgEng resolved line 24 of the exact editable source path to one runtime address. A direct native breakpoint request at that address was verified.
- Approximately 09:30–09:47 UTC — Updated the extension adapter to route editable patch translation units to native PDB resolution before querying generated source maps; added module scoping and Debug Console diagnostics for artifact and line-resolution state.
- Approximately 09:47–09:58 UTC — Added context-propagated OpenTelemetry operation spans/events for native breakpoint resolution, including the PDB resolver, breakpoint install, and deferred module-state refresh RPCs.
- Approximately 09:58–10:03 UTC — Added a collision regression, reran the full frontend unit suite, TypeScript build, lint, and diff checks; terminated the assistant-created real-debugger smoke session after clearing its temporary breakpoint group. No frontend E2E suite was run.

## Implementation Details

- [`debugAdapter.ts`](../../re-vscode/extension/src/debugAdapter.ts) recognizes the generated `functions/<name>/build/<name>.cpp` source layout and routes it directly through DbgEng's native PDB source resolver. This bypasses an empty-but-valid `source/map` response that otherwise incorrectly selected analyzed-image mapping. Native lookups are constrained to the requested runtime-patch DLL when its path is known. After resolving lines, the adapter refreshes module symbol state and reports changed breakpoint outcomes once per source line.
- The native source-breakpoint operation creates one extension telemetry root and propagates its operation ID through source resolution, breakpoint installation, and module-state refresh. Completion/failure events use bounded counts, symbol-state booleans, and error classes; they exclude paths and source contents.
- [`debugStartupOutput.ts`](../../re-vscode/extension/src/debugStartupOutput.ts) formats separate linker-PDB and compiler-PDB file status, DbgEng's deferred/loaded state, and line lookup/breakpoint verification status. File presence is kept distinct from confirmed symbol loading.
- [`debugAdapterNativePdb.test.ts`](../../re-vscode/extension/tests/debugAdapterNativePdb.test.ts) uses a truthy empty generated-source map to prove editable patch sources bypass `source/map`, then covers successful line-to-address resolution and a helpful pending-breakpoint diagnostic when no PDB line records are returned.
- [`debugStartupOutput.test.ts`](../../re-vscode/extension/tests/debugStartupOutput.test.ts) covers linker/compiler artifact reporting, deferred symbols, successful PDB line resolution, missing line records, module mismatch, and failed native breakpoint verification.
- [`extension/README.md`](../../re-vscode/extension/README.md) documents the native-PDB route for editable patch sources and the new Debug Console statuses.

## Problems and Resolutions

- The breakpoint stayed hollow even though the PDB worked. The adapter called `source/map` first; the backend returned a valid `SourceMapDocument` with empty instruction mappings for the editable patch copy. Because the document was truthy, the adapter treated it as an analyzed source file and never asked DbgEng for the native PDB line entry. Editable patch paths now take the native PDB route first.
- DbgEng reports module symbols as deferred before source information is requested. The extension now prints that deferred state separately from the local PDB file check, then refreshes module state after source lookup and reports whether symbols loaded and whether the requested line yielded addresses.
- A PDB can contain the same source path for more than one module. The adapter now supplies the requested DLL's module base and filters returned entries by its normalized image path. Symbol-load reporting is also pinned to that requested module rather than the first module sharing source-file entries.
- The first direct `rpc-agent.bat call` attempt with nested JSON quotes was rejected by the script's argument parser before reaching the RPC endpoint (under one second). Following `runtime/rpc/API.md`, the check was retried using `call-file` with a temporary JSON file in the ignored build directory.
- An intermediate telemetry edit passed the operation object as the optional workspace snapshot to `loadModules`, producing a TypeScript type error; the focused adapter test also caught the missing operation ID on the module refresh. The method was corrected to pass the operation as its second argument. A subsequent focused test and typecheck passed.
- An initial frontend source search was run from the backend checkout and could not find the frontend files (under one second). The frontend files were then inspected and edited in the paired `C:\RE\re-vscode` checkout.

## Validation

- Live real-backend smoke check against the existing `test_analyzers_integration.exe` session (`live-1`): `debug/session/modules` showed `ReCodePatch.dll` at `0x7ffc83a60000` with `symbolsLoaded: true`. `debug/session/source/resolve` for line 24 of `functions/FUN_140001000/build/FUN_140001000.cpp`, scoped to that module base, returned `0x7ffc83a610f4`. `debug/session/breakpoints/set` reported `verified: true` for that address. The temporary diagnostic breakpoint group was then cleared successfully.
- `pnpm dev:extension:real:onboarding` — passed in 14.9 seconds and provided the live Extension Host/backend used by the RPC smoke check. The earlier pre-start discovery returned no live instance; discovery succeeded after startup completed.
- The same live backend returned a valid empty generated `source/map` for the editable `.cpp` (`entries: []`, `instructionMappings: []`), reproducing the adapter-routing failure condition.
- `debug/session/close` terminated the assistant-created `live-1` smoke-test target after the temporary diagnostic breakpoint group had been cleared.
- `pnpm exec tsx --test tests/debugAdapterNativePdb.test.ts tests/debugStartupOutput.test.ts` — run five times; one intermediate run failed on the module-refresh operation ID assertion, and the final run passed all 11 focused tests in 0.77 seconds.
- `pnpm test` — run four times as routing, module identity, and telemetry refinements landed; all four runs passed all 114 frontend unit tests. The final run took 18.51 seconds. Repeating the full suite was justified by changes to the source provider, module scoping, and operation context propagation.
- `pnpm run typecheck` — run three times; two passed (2.09 and 2.01 seconds), while the intermediate run failed because of the incorrect `loadModules` argument and was corrected.
- `pnpm run build` — run four times; final TypeScript build passed in 2.30 seconds.
- `pnpm run lint` — run four times; final ESLint pass succeeded in 7.75 seconds.
- `git diff --check` and `git diff --cached --check` — passed in both checkouts. Git printed existing LF-to-CRLF normalization warnings for unrelated staged C++ runtime-patch project files; no whitespace errors were reported.
- Frontend E2E and the backend C++ build were not run: this change is confined to the VS Code adapter, formatter, tests, and extension documentation; the real backend was exercised through `rpc-agent.bat`.

## Performance and Process Reflection

- Total wall-clock duration: approximately 57 minutes 8 seconds, from 09:08 to 10:05 UTC. Investigation took about 22 minutes, implementation and review about 26 minutes, and final build/test/tool waits about 9 minutes; these phase splits are estimates based on the task timeline.
- Final validation durations: focused adapter/formatter tests 0.77 seconds (5 runs total, including one failed intermediate run); full `pnpm test` 18.51 seconds (4 runs, all passed); typecheck 2.01 seconds on its last successful explicit run (3 runs including one corrected failure); TypeScript build 2.30 seconds (4 runs); lint 7.75 seconds (4 runs). The full suite and wrappers were repeated as module scoping and operation correlation were refined. No full C++ project build or frontend E2E was run.
- The real RPC checks each completed in about one second. One malformed shell-quoted RPC invocation failed locally; using the prescribed JSON-file invocation fixed it without retries against the backend.
- Work was split between the backend checkout for task reporting and RPC validation and its paired frontend checkout for implementation. No worktree conflict, rebase, blocked file, or parallel-agent contention occurred. Existing staged modifications in both checkouts were preserved.
- For a similar report, use `call-file` on the first Windows RPC query with nested string fields and include the empty `source/map` versus successful native line-resolution comparison in the initial diagnosis.

## Final Outcome

Editable runtime-patch source breakpoints now bypass generated source maps, resolve against the exact loaded patch DLL's PDB, and report PDB artifacts, deferred/loaded symbol state, resolved runtime addresses, and breakpoint verification to the Debug Console. Resolution/install/module-refresh RPCs share a correlated telemetry operation. The real fixture's line 24 resolved to `0x7ffc83a610f4`, and DbgEng verified a breakpoint there. All 114 frontend unit tests, TypeScript build, typecheck, and lint passed. Interactive VS Code UI verification and frontend E2E remain unperformed by design; the DAP routing behavior is covered by regression tests and the real backend resolver/breakpoint contract was verified through RPC.
