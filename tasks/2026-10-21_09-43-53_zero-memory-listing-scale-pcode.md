# Zero-Memory Listing And Scale P-Code

## Task Statement

Implement two related improvements. First, when the live P-Code debugger has zero or undefined memory for machine-code addresses, display the normal offline PE listing instructions for those addresses instead of misleading zero-byte instructions such as `ADD byte ptr [RAX], AL`. Visually distinguish those fallback rows with a slightly lighter instruction-row background to indicate that the displayed instructions come from the offline listing because VM memory is zero. Limit this fallback to zero-memory rows so real VM memory and instruction state continue to take precedence.

Second, fix P-Code emulation of `scale(int4 param_1)`, whose body computes `engine_state = param_1 * 3` and returns `param_1 * 3`; it currently fails while executing a `LEA` instruction. Add a runtime RPC integration test that captures a snapshot for `scale`, runs the emulator, and verifies successful execution.

The user attached a screenshot showing real machine bytes and P-Code state for `mutual_alpha` at `0x140001180`, followed by `mutual_beta` and `switch_mode` rows rendered as `00 00` and `ADD byte ptr [RAX], AL`. A red arrow points to the zero-filled `mutual_beta` instruction rows. The visible `mutual_alpha` row is darker/red as the current execution region, while ordinary listing rows use a lighter charcoal background. The user requests offline PE instruction fallback specifically where VM memory is zero and a slightly lighter background for those fallback rows. The accompanying text reports that `scale(int4)` currently stops/fails on a `LEA` instruction and asks for an integration test for it.

## Execution Timeline

- 2026-10-21 09:43:53 UTC — Began the investigation and created this report in the active P-Code worktree.
- 2026-10-21 09:45–09:50 UTC (approx.) — Traced debug listing overlay in `BackendService::listing_range`: the VM's undefined-memory read returns a full zero window, which was being decoded as x86 `ADD`; identified that leaving the static entry untouched preserves the offline PE decode.
- 2026-10-21 09:46–09:50 UTC (approx.) — Added a `zeroMemoryFallback` response flag and bounded telemetry count, subtle row styling and a focused UI assertion. Extended the existing RPC snapshot/debugger test to compare a zero-filled adjacent function with its offline PE row, and added a `scale` snapshot execution test.
- 2026-10-21 09:50 UTC — Built the contracts package successfully and ran the focused Listing test file. All 49 cases completed, including the new case, but Vitest's worker reported an `onTaskUpdate` timeout after the 146.26-second full-file run.
- 2026-10-21 09:45–09:53 UTC — Ran `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.SnapshotCreationAndPcodeVmExecutesScaleLea`. The preserved build needed a broad first-time module rebuild (612 Ninja actions); CTest then ran the RPC integration binary.
- 2026-10-21 09:53 UTC — First RPC run found the integration test's fixture lookup used the display name `scale`, while the PDB helper indexes the exact qualified static method `demangle_fixture::Calculator::scale`. Corrected both test target selection and function resolution.
- 2026-10-21 09:54 UTC — The corrected test reproduced the emulator error `The binary P-Code operation requires equal-width inputs`. Traced it to the LEA-derived `SUBPIECE` with an 8-byte source and 4-byte offset; added a narrow exception that continues to use Ghidra's imported behavior while preserving equal-width checks for other binary operations. Consulted Ghidra's `OpBehaviorSubpiece.java` and native `opbehavior.cc`; its second input is a byte offset.
- 2026-10-21 09:57 UTC (approx.) — The post-fix RPC snapshot integration test passed, including TTD capture, P-Code execution, and oracle comparison. The original filler/zero-memory listing integration test also passed.
- 2026-10-21 10:00–10:04 UTC (approx.) — Ran `pnpm run dev:extension:real:ready` in the paired frontend checkout. It rebuilt the integrated frontend/backend and opened a real-ready Extension Development Host for the task worktree; the command exited successfully.
- 2026-10-21 10:06 UTC — Re-ran the focused Listing case and webview typecheck after tightening the test helper typing; both passed. Reviewed final diffs and ran `git diff --check` in both worktrees.

## Implementation Details

The debug-session overlay in [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm) now checks the complete runtime decode window before re-decoding an instruction. If every byte is zero, it keeps the existing analyzed instruction fields, sets `zeroMemoryFallback`, and increments an aggregate span/log attribute. Nonzero windows continue through the existing runtime decoder. [`runtime/rpc/API.md`](../runtime/rpc/API.md) documents this behavior.

The shared listing contract adds the optional flag in [`contracts/src/index.ts`](../../re-vscode/contracts/src/index.ts). [`CodeDataListing.tsx`](../../re-vscode/webview/src/components/CodeDataListing.tsx) marks only flagged instruction rows and gives them a subtle lighter background and explanatory hover title; [`codeDataListing.test.tsx`](../../re-vscode/webview/tests/codeDataListing.test.tsx) asserts the flag, visual cue, PE bytes, and mnemonic.

The RPC integration coverage in [`backend_service_pcode_snapshot_tests.cppm`](../runtime/rpc/tests/integration/backend_service_pcode_snapshot_tests.cppm) now checks that the adjacent zero-filled `filler_engine_b` row matches the offline listing, and adds a snapshot capture plus `pcodeSnapshot/test` scenario for `scale`. The focused scenario covers the fixture's `INT_MULT`/`INT_ADD` sequence generated for the scaled-index `LEA` calculation. Its module overview is updated in [`runtime/rpc/tests/integration/README.md`](../runtime/rpc/tests/integration/README.md).

The emulator now lets `SUBPIECE` pass the narrower offset varnode to Ghidra's imported scalar behavior while retaining equal-width validation for other binary operations. The compatibility note and partial-support matrix are updated in [`services/pcode_emulator/README.md`](../services/pcode_emulator/README.md) and [`services/pcode_emulator/GHIDRA_PORT.md`](../services/pcode_emulator/GHIDRA_PORT.md), with references to Ghidra's Java and native implementations.

## Problems and Resolutions

The first frontend run selected the whole 49-case Listing file. Although all assertions completed successfully in 110.07 seconds, Vitest emitted an unhandled worker `Timeout calling "onTaskUpdate"` and exited 1 after 146.26 seconds. The focused case passed on each of four filtered runs. A small existing test-helper typing issue also prevented typecheck from passing: retaining the inferred mock type with `satisfies WorkspaceApi` fixed the test harness without changing runtime behavior.

The RPC target triggered a substantial initial rebuild (612 Ninja actions) before CTest could start. A later emulator edit caused another 108-action scanner/build phase and dependent RPC rebuild. These were build-environment/setup costs; the source compiled successfully.

The first RPC test attempt failed before snapshot capture because it requested the undecorated display name `scale`, which is not an exact symbol key in the fixture PDB. The test now uses the fixture's qualified static method name, `demangle_fixture::Calculator::scale`.

With symbol lookup corrected, the RPC test reproduced the reported emulator failure: `SUBPIECE` carries a narrower byte-offset varnode than its source value, but the generic binary-operation path rejected all differing input widths. The session now allows that one opcode's documented input shape and continues to execute it through the imported Ghidra behavior; the RPC snapshot test then passed. One intermediate UI typecheck during the test-helper adjustment also failed because the wrong test destructuring was changed; the destructuring was corrected, and the final typecheck passed.

## Validation

Validation performed:

- `pnpm --filter @recode/contracts build` — passed (`tsc -p tsconfig.json`), once.
- `pnpm --filter @recode/webview exec vitest run tests/codeDataListing.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` — run once; 49/49 assertions completed in 110.07 s, but the process exited 1 after 146.26 s because Vitest reported one worker `onTaskUpdate` timeout.
- `pnpm --filter @recode/webview exec vitest run tests/codeDataListing.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 --testNamePattern='marks offline PE instructions when the active VM returned only zero bytes'` — run four times; all passed (1 selected, 48 filtered). Command durations were 3.21 s, 4.22 s, about 5.9 s, and 5.16 s; the final Vitest duration was 3.66 s.
- `pnpm --filter @recode/webview typecheck` — run four times. First attempt failed in 15.92 s on the pre-existing `api.request.mock` type issue; the next attempt failed in about 8 s while the helper destructuring was temporarily inconsistent. Final two attempts passed in 5.76 s and about 35.73 s after preserving the spy's inferred type.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.SnapshotCreationAndPcodeVmExecutesScaleLea` — run three times. The first cold build (612 Ninja actions, about eight minutes estimated from the run window) failed because the test used the wrong PDB name. The corrected-symbol run took 23.03 s and reproduced the unequal-width `SUBPIECE` error. The post-fix run passed all 3 CTest targets in 167.66 s overall; the RPC integration case took 14.60 s. See [cold-run log](../build/pcode_scale_rpc_test.log), [reproduction log](../build/pcode_scale_rpc_test_retry.log), and [passing log](../build/pcode_scale_rpc_test_subpiece.log).
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.SnapshotCreationAndPcodeVmExecutesAndStartsDebugSession` — run once; all 3 CTest targets passed in 44.02 s overall, with the RPC integration case taking 23.03 s. This exercises the zero-memory PE listing fallback through RPC; see [passing log](../build/pcode_zero_listing_rpc_test.log).
- `pnpm run dev:extension:real:ready` — run once in `re-vscode`; exited 0 in 204.57 s, built the integrated frontend/backend, prepared the real-ready trace and workspace, and started the VS Code Extension Development Host. The backend build completed 319 Ninja actions and the setup installed 85 packages in 36 s. See [launch log](../../re-vscode/build/pcode_vm_dev_ready.log).
- `git diff --check` — run twice in each worktree; passed both times. Git printed only existing LF/CRLF conversion notices. Required comments and final diffs were reviewed.
- Formatting and static-analysis tools were not run, as the project instructions prohibit them unless explicitly requested.

## Performance and Process Reflection

Total wall time was approximately 23 minutes 31 seconds, from 09:43:53 to 10:07:24 UTC. Hands-on investigation, implementation, and report edits took approximately 9 minutes; builds, test runs, package setup, and waits consumed about 14 minutes, with some waiting overlapped by independent investigation. The first RPC build was the main cost at about eight minutes for 612 Ninja actions. The post-fix RPC build/test took 167.66 seconds, the zero-listing RPC run 44.02 seconds, and the required real-ready launch 204.57 seconds. The full Listing file took 146.26 seconds and hit a worker timeout despite all cases completing; filtering to the one new assertion reduced final validation to 5.16 seconds. Three scale RPC attempts were needed to move from fixture-name failure to reproducing the emulator defect to a passing regression. There were no parallel-agent or worktree conflicts. A test typecheck ran concurrently with the real-ready build and added CPU contention but no source conflicts. No formatting or static-analysis tools were run.

## Final Outcome

Both requested changes are implemented and validated. Zero VM instruction windows retain the PE decode and receive a subtle lighter row cue; `scale` now executes through the RPC-captured snapshot because `SUBPIECE` accepts its narrower byte-offset operand. The scale and zero-memory RPC integration tests, focused Listing test, webview typecheck, and real-ready Extension Development Host launch all passed. The only failed checks were resolved setup/run issues recorded above; no follow-up work remains for this request.
