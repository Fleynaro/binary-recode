# Hypothesis DFG Names for All Registers

## Task Statement

Make every register value in the hypothesis DFG display a readable architecture register name, not only the previously fixed RAX case. Preserve readable source parameter/high-variable labels when those carry semantic identity, and use the active project's register metadata for unnamed storage values so register naming does not depend on a matching native SSA value being present.

The user attached a screenshot of the Simplified hypothesis DFG with arithmetic, cast, and load nodes. RAX is readable in the graph, but another operation result and its edge still show `Register storage at 0x10 (4 bytes)`; the user explicitly asks that this work for all registers.

## Execution Timeline

- 2026-10-08 11:29:21 UTC - Opened a follow-up report after the previous RAX-only fix did not cover every register storage value.
- 2026-10-08 11:30 UTC - Confirmed the backend already exposes exact register-name lookup through the active Sleigh-backed project facade; native-SSA alias matching alone is not a complete source of names.
- 2026-10-08 11:31 UTC - Added optional `registerName` metadata to hypothesis value-page responses, documented the RPC response, and taught the frontend adapter to use the metadata for missing storage labels.
- 2026-10-08 11:32 UTC - Added backend integration coverage requiring every register row in a paged graph to have a name, plus frontend coverage for EDX at offset `0x10` and R8 at offset `0x40` without a native SSA lookup.
- 2026-10-08 11:33 UTC - Frontend regression/viewer tests and typecheck passed after rebuilding the linked contracts package; frontend production build passed. The first RPC test build began compiling the initially unconfigured C++ build tree.
- 2026-10-08 11:35 UTC - `build.bat rpc --test` compiled the changed RPC integration test, then stopped in the unrelated, unmodified snapshot test module due to existing compile errors. Started a compile-only RPC build to validate the backend target.
- 2026-10-08 11:37 UTC - Compile-only RPC build passed. Reran the three affected frontend test files after the generic-register-fallback change; all 19 tests passed. Final `git diff --check` passed in both paired worktrees.

## Implementation Details

- Added optional `registerName` to [HypothesisGraphValue](../../re-vscode/contracts/src/index.ts). The backend computes it for every register-space value row through the active project's `ProjectFacade::register_name`, which uses the loaded Sleigh decoder, and caches repeated `(space, offset, width)` lookups within each page. Resolver failures leave the original graph row intact and are counted on the existing RPC span.
- Updated the [graph page RPC](../runtime/rpc/service/functions.cppm) and [API reference](../runtime/rpc/API.md). The response field is derived display metadata; persisted `highVariableName` and graph identity remain unchanged.
- Updated the [hypothesis DFG adapter](../../re-vscode/webview/src/lib/hypothesisGraphViewerAdapters.ts) to prefer same-function native aliases when available, then use the exact backend-resolved register name before a raw storage fallback. It skips the optional native graph request when direct names cover all unnamed register values.
- Added backend coverage in [backend_service_integration_tests.cppm](../runtime/rpc/tests/backend_service_integration_tests.cppm) to page through a real graph and require a non-empty name on every register value. Added frontend coverage in [hypothesisGraphViewerAdapters.test.ts](../../re-vscode/webview/tests/hypothesisGraphViewerAdapters.test.ts) for distinct register offsets and widths, verifying operation labels `EDX` and `R8` without native graph matching.

## Problems and Resolutions

- The first frontend typecheck exited with TypeScript errors because `@recode/contracts` resolves its generated `dist/index.d.ts`, which still reflected the old interface. Running `pnpm --filter @recode/contracts build` regenerated the linked declarations; the subsequent typecheck passed.
- A few read-only searches initially used paths from the other checkout (`features/`, `new/`, or frontend paths from the backend root) and exited because those paths do not exist there. They completed in under a second each and were corrected by running the searches from the proper paired checkout.
- The first `build.bat rpc --test` run performed first-time vcpkg/CMake configuration and over 1,200 Ninja actions. It compiled the changed `functions.cppm` and `backend_service_integration_tests.cppm`, then failed in untouched `runtime/rpc/tests/backend_service_snapshot_tests.cppm`: `function_name` is used before its declaration and several calls pass seven arguments to the current eight-argument `snapshot_has_memory_record`. A compile-only `build.bat rpc` then passed and linked `recode-backend.exe`. The unrelated snapshot-test errors are not part of this change and were left untouched.
- One combined status command used `&&`, which this worktree's Windows PowerShell parser rejects. The status, diff check, and diff summary were rerun as separate commands and passed. An earlier `rg` invocation also treated a pattern beginning with `--target` as an option; it exited immediately and was corrected with an explicit `-e` pattern.

## Validation

- Focused frontend suite, run twice: `pnpm --filter @recode/webview exec vitest run tests/hypothesisGraphViewerAdapters.test.ts tests/hypothesisGraphViewers.test.tsx tests/hypothesisDfgOwnerApp.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1`. Both runs passed 3 files / 19 tests. First run: 14.01 s command time (12.97 s Vitest); final run after the generic `reg_0xNN` fallback change: 6.82 s command time (5.94 s Vitest).
- Focused adapter test after the final fallback-label change: 11 tests passed (2.47 s command time, 1.42 s Vitest).
- `pnpm --filter @recode/webview typecheck`: first run failed on stale generated contract declarations (10.99 s); after `pnpm --filter @recode/contracts build` (4.14 s), typecheck passed (11.79 s). A second typecheck after the final adapter change passed (6.82 s).
- `pnpm --filter @recode/webview build`: passed twice; the final run took 1.56 s. It emits an approximately 873 kB JS chunk and prints the existing configured >500 kB size advisory.
- `build.bat rpc --test`: failed after compiling the changed backend integration test, due to the existing unrelated errors in `backend_service_snapshot_tests.cppm` described above. The full command took an estimated 3 minutes based on its start and completion calls during cold configuration/compilation.
- `build.bat rpc`: compile-only build passed and linked `recode-backend.exe`; estimated duration about 2 minutes based on the synchronous command and final completion call.
- `git diff --check` passed separately in both worktrees. Git emitted only the existing Windows line-ending conversion warnings for modified backend files.

## Performance and Process Reflection

- Total wall-clock time was 7 minutes 50 seconds (11:29:21-11:37:11 UTC). Approximate activity split: 1 minute 30 seconds investigating the Sleigh facade path, 1 minute editing implementation and focused coverage, 5 minutes in C++ builds and waits for compilation, and 1 minute 20 seconds for frontend validation, diff review, and report updates. These activities overlap where frontend checks ran while Ninja continued; durations are estimates from command boundaries, as no file-level editor timer was available.
- Frontend commands consumed about 61 seconds measured across typechecks, contracts build, two focused suite runs, the adapter-only run, and two production builds. Each individual duration and run count is listed above.
- The cold RPC test build took an estimated 3 minutes and the successful compile-only RPC build about 2 minutes. Both estimates use the elapsed interval between their tool calls because the command runner yielded while Ninja continued; there were no repeated polling loops beyond the minimum session continuation needed to retrieve completion.
- A few path/pattern mistakes and the PowerShell `&&` parse error cost under several seconds total; each was corrected immediately. No agents, rebases, worktree conflicts, blocked files, or duplicated implementation work occurred. For a similar change, rebuilding contracts before the first webview typecheck and checking the current shell syntax before batching status commands would remove the only avoidable retries. The cold C++ setup cost is intrinsic to this new worktree's unconfigured build directory.

## Final Outcome

- Hypothesis DFG register values now receive architecture names from the active Sleigh metadata at exact storage offset and width, covering all resolvable registers rather than only RAX. The viewer uses those names when native SSA aliases or source variable names do not provide a readable label; generic storage labels remain as fallback only when the processor metadata cannot resolve that range.
- API documentation, backend integration coverage, and frontend adapter coverage are updated. Frontend typecheck, production build, and focused tests pass; the RPC backend target compiles successfully.
- The RPC integration-test executable could not be run because the test build fails in an unrelated pre-existing snapshot test source. That limitation is recorded above; the changed RPC integration test source itself compiled before the failure.
