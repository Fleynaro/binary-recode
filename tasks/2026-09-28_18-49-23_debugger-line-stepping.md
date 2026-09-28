# Debugger Step Granularity

## Task Statement

Implement a visible debugger granularity control that lets users choose instruction-level stepping or line-level stepping through decompiled C code. In line mode, Step Over should execute instructions until the current decompiled source line changes. The implementation must handle control flow where the next executed source line is not the next displayed line, must not rely on a temporary breakpoint at a presumed next line, and should keep stepping responsive. Choose a suitable, discoverable UI placement. Complete the work in a separated paired worktree. The task concerns frontend/backend debugger integration around commits `a45de7c` (merge of `re/debugger`) and `2ffb155` (merge of `re-vscode/debugger`).

The user attached a screenshot of VS Code showing the ReCode Listing, a decompiled C editor with consecutive function calls, and the debug toolbar. A red arrow points to the toolbar's stepping controls. The listing is stopped near a call while the C editor highlights one of the sequential calls, illustrating the cost of stepping through register argument setup one machine instruction at a time.

## Execution Timeline

- 2026-09-28 18:49:23 UTC - Task started; verified the main checkout state before creating task worktrees.
- 2026-09-28 18:49 UTC - Created paired worktrees with `scripts/create_agent_worktree.bat debugger-line-stepping`. Backend branch `re/debugger-line-stepping` starts at `a45de7c`; frontend branch `re-vscode/debugger-line-stepping` starts at `2ffb155`. Kept this report only in the backend task worktree.
- 2026-09-28 19:02 UTC - Traced DAP Step Over, backend debugger-session dispatch/worker routing, and source-address resolution. Chose to gather all mapped runtime instruction addresses for the current function and exact zero-based source line, then check the live instruction pointer after each Step Over. This follows branches and avoids temporary breakpoints and per-instruction frontend RPCs.
- 2026-09-28 19:24 UTC - Added the typed `debug/session/stepLine` contract, native handler, worker context propagation, and bounded backend batches. Added frontend source-address selection and began wiring DAP mode and toolbar controls.
- 2026-09-28 19:40 UTC - Completed toolbar/session lifecycle wiring, adapter batching, mapping and DAP tests, live RPC integration assertions, and module documentation. Added a 32-operation batch size and a 16,384-operation/30-second overall line-step cap.
- 2026-09-28 19:42 UTC - Built the shared contracts package. TypeScript checks then exposed and led to fixes for trace-result narrowing, VS Code `Thenable` handling, exhaustive RPC classification, and import order.
- 2026-09-28 19:46 UTC - Focused `rpc_debugger` build/live DbgEng integration passed. The full `build.bat rpc` suite then passed 1/1 CTest targets in 282.19 seconds.
- Later on 2026-09-28 - The broad backend `build.bat all` run passed all 56 CTest tests in 297.96 seconds.
- 2026-09-28 20:00 UTC - Tightened backend failure-span reporting and frontend response validation to enforce the 256-operation maximum. The focused live debugger build, frontend checks, and all 43 extension tests passed again.

## Implementation Details

- Added `debug/session/stepLine` with a typed request/result in the shared frontend contract and matching native API reference. The backend validates a bounded address set and 1-256 step operations per batch. It runs native Step Over and checks the actual next instruction address after every operation. It returns when execution leaves the supplied set or a breakpoint/other stop interrupts it. Intermediate step-complete events are suppressed during the synchronous batch; the RPC result is authoritative.
- Added an aggregate backend span and frontend operation correlation. Worker routing carries the operation context. Frontend batches contain at most 32 Step Over operations so the extension can yield between requests.
- Added current-line address collection from semantic source mappings, using debugger-only coverage mappings only when an instruction has no semantic mapping. Runtime address conversion retains the existing analyzed-module identity checks. See [debugAdapter.ts](../re-vscode/extension/src/debugAdapter.ts), [debuggerAddressMapping.ts](../re-vscode/extension/src/debuggerAddressMapping.ts), [extension.ts](../re-vscode/extension/src/extension.ts), [backendClient.ts](../re-vscode/extension/src/backendClient.ts), and [contracts](../re-vscode/contracts/src/index.ts).
- Added a current-mode Step Granularity button to VS Code's debug toolbar. It opens a Quick Pick for Instruction Level or Decompiled C Line Level. The selection is stored per session and remembered for later live sessions. Trace sessions keep instruction stepping. See [package.json](../re-vscode/extension/package.json) and the [extension README](../re-vscode/extension/README.md).
- Added DAP regression tests for line and instruction modes, source-map tests for function-local exact-line mapping and coverage precedence, malformed response validation, and a live RPC integration assertion. Updated [runtime/rpc/API.md](../runtime/rpc/API.md), [runtime/rpc/README.md](../runtime/rpc/README.md), [extension README](../re-vscode/extension/README.md), and [extension source README](../re-vscode/extension/src/README.md).
- Added module-local review reports: [runtime RPC](../runtime/rpc/REVIEW_REPORT.md), [runtime RPC tests](../runtime/rpc/tests/REVIEW_REPORT.md), [extension](../../re-vscode/extension/REVIEW_REPORT.md), [extension tests](../../re-vscode/extension/tests/REVIEW_REPORT.md), and [contracts](../../re-vscode/contracts/REVIEW_REPORT.md). They record no findings for this task diff.

## Problems and Resolutions

- The first frontend check ran before workspace TypeScript dependencies were built. After package installation, the extension could not resolve `@recode/contracts` because that package's `dist` declarations were absent. Ran `pnpm --filter @recode/contracts build`, corrected the remaining type errors, and reran typecheck successfully.
- The repository's `tidy.bat rpc --check` wrapper explicitly skips 20 MSVC module consumers because clang-tidy cannot read their `.ifc` files. It processed one file successfully and applied no fixes.
- The native VS Code workbench was not launched for a visual toolbar check. The toolbar contribution and context lifecycle were checked in the manifest/source, and adapter behavior was covered by tests.

## Validation

- `pnpm --filter @recode/contracts build` - passed.
- Final `pnpm run typecheck` and `pnpm run build` from frontend `extension` - passed.
- Final `pnpm run test` from frontend `extension` - passed: source mapping script, 10 address-mapping tests, and 43 Node tests; command wall time 3.54 seconds.
- Final focused `pnpm exec tsx --test tests/backendClient.test.ts tests/debugAdapterStepGranularity.test.ts tests/debuggerAddressMapping.test.ts` - 15 tests passed; command wall time about 9.08 seconds.
- Focused ESLint and Prettier checks for changed TypeScript/test/package files - passed. Final command wall times were about 15.06 seconds and 1.49 seconds while C++ compilation was running.
- `cmd /c format.bat rpc` - passed twice; each pass covered 21 RPC files and introduced no unrelated tracked changes.
- Final `cmd /c tidy.bat rpc --check` - passed in about 3.04 seconds; processed one file and skipped 20 module consumers.
- `cmd /c build.bat rpc_debugger` - passed twice. The first fresh worktree build compiled 637 Ninja actions and its live test took 27.29 seconds. The final post-telemetry-change focused run passed in 23.80 seconds.
- `cmd /c build.bat rpc` - passed; the full RPC CTest target passed 1/1 in 282.19 seconds.
- `cmd /c build.bat all` - passed 56/56 CTest tests in 297.96 seconds. This run preceded the final telemetry-only backend adjustment; the post-adjustment focused live debugger build passed afterward.
- `git diff --check` - passed in both worktrees. Git emitted only LF/CRLF working-copy notices for Markdown files.
- No native VS Code GUI/E2E run was made.

## Performance and Process Reflection

- Total elapsed wall-clock time from the recorded task start to the final report update was about 77 minutes.
- Estimated effort: investigation/design about 15 minutes; implementation and documentation about 22 minutes; build/test execution about 19 minutes; environment/tool setup and waits about 17 minutes. These are estimates from milestone times and command durations.
- The first extension typecheck attempt ran into the 30-second command window while pnpm installed the workspace. One later typecheck failed because contracts declarations had not been built; the next exposed three actual type issues, all fixed. Final typecheck passed. ESLint was run three times: first with cascading missing-contract-type diagnostics, then with one `Thenable.catch` diagnostic, then passed after fixes.
- The focused DAP/address test command ran three times: first with the initial dependency setup, second after contract build (12 passed), and final with the backend-client cap test (15 passed). The extension full suite ran twice: first 42 tests passed, then final 43 passed. The C++ `rpc_debugger` command ran twice, the full RPC command once, and the all-target command once. Longer test/build durations are listed in Validation.
- The initial clean worktree native build configured vcpkg/CMake and compiled 637 actions. No build directory was deleted and no `--clean` rebuild was used. The large full-RPC and all-target suites were run once each; the final backend edit was telemetry-only and was rechecked with the focused live debugger test.
- No parallel-agent or paired-worktree conflicts occurred. No dependency or environment variable was added. A future paired-worktree task can save setup time by building contracts before extension typecheck and preserving configured build directories.

## Final Outcome

The requested visible instruction/line mode, actual-address line-step behavior, typed frontend/backend RPC, telemetry correlation, regression coverage, documentation, and paired worktree separation are complete. The backend bounds long same-line stepping and the frontend yields between small batches. The native VS Code toolbar was not visually exercised; the manifest and dynamic context code were inspected. No commits or pushes were made. The paired worktrees remain at `C:\RE\wt\debugger-line-stepping\re` and `C:\RE\wt\debugger-line-stepping\re-vscode`.