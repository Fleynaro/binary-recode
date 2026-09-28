# Decompiled Variable Inspection in the Native Debugger

## Task Statement

Implement inspection of local and global variables from decompiled C code during an active debug session. Resolve a generated source symbol to the register or memory location that currently stores its value, so an identifier such as `DAT_14000302c` is not rejected as though it were a register name. Show decompiled locals and globals in VS Code's native Debug Variables pane alongside the existing Registers scope, and allow direct variable-name evaluation from native DAP hover/watch requests. Interpret raw values in useful neutral formats such as hexadecimal, signed and unsigned decimal, and floating point when the byte width permits.

The user attached a screenshot of a paused VS Code debugging session. It shows the Variables pane containing register values while the decompiled editor is stopped on `DAT_14000302c = DAT_14000302c + 1;` in `FUN_140001340.cpp`; an earlier line references `DAT_140003000`. Evaluating the global symbol fails with `Expression is not a supported register name: DAT_14000302c`, and the Debug Console also shows `Register UVAR1 is unavailable`. The expected behavior is to display values for addressable generated source variables in the native Variables tree and resolve their active storage accurately.

## Execution Timeline

- 2026-09-27 16:59:10 UTC - Created this report before implementation in the paired debugger worktree.
- Investigated the DAP adapter and confirmed that it exposed only Registers and treated all evaluate requests as register names.
- Traced the existing `highPcode/get` response, decompiler Varnode provenance, generated source mappings, loaded-module identity checks, and memory/register RPCs.
- Added source symbol metadata to High-Pcode values and the DAP scope/evaluate path for register, stack, and image-backed storage.
- Added TypeScript unit cases for source-value selection, register slicing, stack offsets, x64 prologue stack-base recovery, and neutral numeric formatting.
- 2026-09-27 17:42 UTC - An incremental backend rebuild caught an incorrect C++ rename-pair accessor. Corrected it and verified the native target.
- 2026-09-27 17:56 UTC - The final full RPC integration suite completed successfully after the C++ correction: 1/1 CTest target passed in 263.38 seconds.
- 2026-09-27 18:05 UTC - The final frontend typecheck, unit tests, Prettier check, and ESLint check passed.
- 2026-09-27 18:07 UTC - Ran final C++ formatting and rebuilt the RPC target; the formatted native build passed in 21.64 seconds.
- 2026-09-27 18:09 UTC - Final clang-tidy, diff checks, source-language scan, and execution/review report updates completed.
- 2026-09-27 18:15 UTC - Final source review added an x64 architecture guard for stack-base reconstruction; the last frontend typecheck, 28-test Node suite, Prettier check, and ESLint run all passed.
- 2026-09-27 18:19 UTC - Added a conservative rejection for unrecognized x64 stack-register mutations such as `AND RSP, ...`; the final frontend typecheck, 28-test Node suite, Prettier, and ESLint checks passed again.
- 2026-09-27 18:21 UTC - Verified both worktree diffs and all five module-local self-review reports; task documentation is complete.

## Implementation Details

- Added optional `symbolId`, `symbolName`, and `displayType` to RPC `HighPcodeValue`. The backend projects generated variable identities and best available types with each addressable High-Pcode Varnode; global symbols honor global rename/type overlays and variable names honor generated-source rename overlays. Updated the `highPcode/get` entry in [runtime/rpc/API.md](../runtime/rpc/API.md).
- Added native DAP `Locals` and `Globals` scopes alongside `Registers`. Values come from the selected frame's High-Pcode graph and prefer storage used at the stopped instruction where available. Register-space values are sliced from the matching sampled x64 register. RAM values are read only after mapping the preferred-image address through the loaded module verified against the analyzed executable. Stack-space values use signed offsets and an entry-RSP estimate reconstructed from the function prologue.
- DAP hover/evaluate resolves direct generated C identifiers through the selected frame's decompiler graph while retaining register evaluation. Values display hex, signed/unsigned decimal, and floating-point interpretations where available.
- Added TypeScript storage and formatting helpers and unit coverage in [debuggerVariables.ts](../../re-vscode/extension/src/debuggerVariables.ts) and [debuggerVariables.test.ts](../../re-vscode/extension/tests/debuggerVariables.test.ts). Restricted register-offset mapping and stack-prologue reconstruction to x64/AMD64 architectures. Aligned the address-mapping helper's return type with the native debugger image-mapping contract in [debuggerAddressMapping.ts](../../re-vscode/extension/src/debuggerAddressMapping.ts).
- Added a native RPC integration test checking global symbol image-storage metadata in [backend_service_integration_tests.cppm](../runtime/rpc/tests/backend_service_integration_tests.cppm).
- The value resolver reports storage as unavailable when it cannot prove a supported address/register mapping. It supports direct source identifiers rather than arbitrary C expressions, pointers, or nested field evaluation; those require richer typed-expression evaluation and location-list data than the current RPC graph carries.

## Problems and Resolutions

- TypeScript initially rejected the adapter-only `supportsVariableType` capability; removed the invalid response field. Memory-reference inclusion now follows the client's `supportsMemoryReferences` initialize flag.
- An early extension typecheck rejected loading an ESM runtime helper across the CommonJS extension boundary. Kept shared byte interpretation within the extension module and used a type-only contract import in the new helper.
- After adding asynchronous stack-base reconstruction, TypeScript reported that optional frame fields were no longer narrowed inside the closure. Captured the validated function ID, static address, and stack pointer before creating the closure.
- A final C++ compile caught use of `rename.second.second` even though the rename map stores a pair of strings. Corrected this to `rename.second`; the final native target and integration suite passed.
- The first attempt to filter the RPC test unexpectedly ran the full RPC suite because [build.bat](../build.bat) initializes `GTEST_FILTER` to empty before processing the mode. The full suite passed, but this cost the same time as a full run. The wrapper needs a dedicated filter option or focused RPC test mode if faster validation is desired.
- `ctest --test-dir build -N` listed 56 registered targets and warned that unrelated executables were absent from the preserved focused build. The RPC mode builds its own target; the final RPC integration test run passed.
- An initial targeted ESLint run flagged an error-typed image mapping assignment and an unnecessary assertion in the same adapter file. Using the native `DebugImageMapping` contract type in the shared mapping helper and removing the redundant assertion made the final targeted lint pass.
- Final code review found that accepting any architecture string containing `x86` would incorrectly apply x64 Sleigh offsets to 32-bit x86. Restricted the mapper and added a regression assertion.
- The pre-existing untracked `build-debugger/` directory was present at task start and was left untouched.

## Validation

- `pnpm --filter recode-vscode typecheck` - final run passed in 2.23 seconds. The command ran ten times; three intermediate runs exposed invalid capability/module-boundary or async narrowing types, all resolved.
- `pnpm --filter recode-vscode test` - final run passed in 2.65 seconds: 5 address-mapping tests and 28 Node tests, plus the source-mapping script. The command ran eight times, all successfully after the relevant helper coverage was added. Tests cover variable selection, current-instruction storage preference, x64 register offsets/sub-registers and rejection of 32-bit x86, supported architecture names, signed stack offsets, standard prologue stack-base recovery, conservative rejection of unsupported stack mutations, and numeric representations.
- `build.bat rpc` - full RPC integration suite passed twice during this task. The final post-correction run passed 1/1 CTest target; its test executable took 263.38 seconds.
- `build.bat rpc --no-test` - the final build passed in 21.64 seconds after formatting. One earlier compile failed on the rename-pair accessor in 13.24 seconds and was corrected; a successful incremental build also passed in 21.52 seconds.
- `format.bat rpc` - passed three times; the final run took 1.67 seconds and formatted 21 files. Earlier run durations were not captured.
- `tidy.bat rpc --check` - passed twice; the final run took 1.59 seconds. The MSVC wrapper processed one file and skipped 20 module consumers because clang-tidy cannot parse their MSVC IFC modules.
- `pnpm exec eslint` on the modified adapter/helpers/tests - final run passed in 4.18 seconds after intermediate lint findings were corrected.
- `pnpm exec prettier --check` on modified TypeScript/package files - final run passed in 1.03 seconds after an earlier format check identified an unformatted adapter file.
- `git diff --check` passed in both worktrees. The changed source scan found no non-English source text.
- `ctest --test-dir build -N` completed as a diagnostic in 0.5 seconds; it was not used as test validation because the shared CTest manifest includes targets absent from the focused build.
- Runtime RPC discovery found no live Extension Host/backend instance for manual evaluation. No real frontend end-to-end test was run.

## Performance and Process Reflection

- Total elapsed wall time was approximately 81 minutes 56 seconds, from 2026-09-27 16:59:10 UTC to 18:21:06 UTC.
- Investigation and implementation occupied approximately 43 minutes through the first final native compile; review, fixes, validation, and reporting occupied the remaining 39 minutes. These phase estimates come from observed milestones; editing and investigation time were not instrumented separately.
- Native test waiting was the main cost: two full RPC CTest runs took 264.41 and 263.38 seconds respectively. The final post-format build took 21.64 seconds. Final frontend typecheck, unit tests, Prettier, ESLint, format, and clang-tidy each took under five seconds.
- Frontend typecheck ran ten times (three intermediate type failures and seven passing runs); the frontend unit test command ran eight times and passed each time after the relevant helper coverage was added. The RPC build/test workflow ran five times: one earlier full-suite pass, one failed incremental compile, one successful incremental compile, one final full-suite pass, and one post-format no-test build.
- Targeted ESLint ran six times: the first exceeded a 30-second initial wait and reported two issues, follow-up runs isolated the mapping type issue, and the final three runs passed after correction and the x64 stack guard. Prettier check ran six times; the first found formatting drift and the final five passed. `format.bat rpc` ran three times; the final run took 1.67 seconds.
- The frontend checks ran in parallel with independent backend validation where safe. No agents or worktree conflicts occurred. The task used the required paired backend/frontend worktree.
- The accidental full-suite run after the filter reset consumed 263.38 seconds; a dedicated filtered test mode would have reduced this cost. The focused RPC build and test were still appropriate because this change alters the native RPC response contract.

## Final Outcome

The native Variables pane now exposes Locals, Globals, and Registers. Direct decompiled identifiers resolve to their High-Pcode storage, with globals mapped through the exact analyzed PE module, x64 register slices read from sampled registers, and x64 stack values derived from signed offsets and supported prologues. Hexadecimal, signed/unsigned decimal, and floating-point views are provided where meaningful. All final targeted frontend and native RPC validations passed. Arbitrary C expressions, nested fields, optimized-out variables without storage provenance, unusual stack layouts, and live real-debuggee DAP behavior remain outside the implemented coverage; no real frontend e2e was run.

Module-local self-review reports: [RPC](../runtime/rpc/REVIEW_REPORT.md), [RPC integration tests](../runtime/rpc/tests/REVIEW_REPORT.md), [VS Code extension](../../re-vscode/extension/REVIEW_REPORT.md), [extension tests](../../re-vscode/extension/tests/REVIEW_REPORT.md), [contracts](../../re-vscode/contracts/REVIEW_REPORT.md).
