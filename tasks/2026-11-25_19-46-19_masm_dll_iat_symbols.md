# Task Statement

Update generated MASM companions so DLL calls use their import-address-table linker symbols directly, with declarations such as `EXTERN __imp_GetTickCount:QWORD` and indirect calls such as `CALL QWORD PTR [__imp_GetTickCount]`. Review the latest commit and preserve its import-library and `.def` changes. Keep the handling generic rather than tied to individual APIs. Build and launch the `dev:extension:analysis` profile, decompile all eligible functions, and inspect every generated `.asm` file for correct `__imp_*` declarations and import calls; fix issues and repeat validation as needed.

## Execution Timeline

- 2026-11-25 19:46 UTC: Started by checking the worktree, latest commit, and import/MASM generation paths.
- 2026-11-25 20:01 UTC: Launched `dev:extension:analysis` and confirmed the fixture exposes `GetTickCount` and `OutputDebugStringA` as PE import symbols at their exact IAT slot addresses, but migrated instruction rows have no reference edges for their absolute memory operands.
- 2026-11-25 20:04 UTC: Replaced the flow-only IAT association attempt with exact absolute bracketed-memory-operand extraction. Candidate addresses are resolved through the existing indexed symbol query and only a unique `SymbolKind::external` / `SymbolSource::import` match becomes an `__imp_*` MASM reference.
- 2026-11-25 20:06 UTC: `cmd /c build.bat rpc` completed successfully (17.7 seconds). Stopped only the prior task-owned Extension Development Host before rebuilding because its backend held the executable.
- 2026-11-25 20:07 UTC: Ran `pnpm run dev:extension:analysis` in the frontend checkout. Frontend and real backend build/package steps succeeded; the isolated profile launched with a fresh ready fixture.
- 2026-11-25 20:08 UTC: Started complete decompilation through `taskQueue/startDecompileAll`; task ID 20 covers all 46 eligible functions.
- 2026-11-25 20:09 UTC: `taskQueue/status` reported `completed`, 46/46 eligible functions, zero pending and zero failed tasks. Inspected all 55 generated `.asm` files against the fixture's 58 indexed PE imports.
- 2026-11-25 20:10 UTC: A final incremental build was initially blocked by a locked backend executable/DLL. The first retry exceeded the command's 30-second foreground window while Ninja continued; the subsequent incremental `cmd /c build.bat rpc` completed successfully in 9.8 seconds.
- 2026-11-25 20:12 UTC: Re-ran `pnpm run dev:extension:analysis` (19.7 seconds) against the rebuilt backend, confirmed the new profile's all-functions task completed 46/46, and repeated the full 55-file import scan with the same clean result.

## Implementation Details

- In [`runtime/rpc/backend_source_rpc_masm.cppm`](../runtime/rpc/backend_source_rpc_masm.cppm), the bounded MASM capture now extracts only complete absolute addresses from bracketed instruction memory operands (MASM `...h` and `0x...` forms), then resolves those addresses against the indexed symbol projection. It creates an import-pointer relocation only when the exact address maps to one unambiguous PE external import. This covers migrated rows that preserve the operand text but omit Listing reference edges and avoids API-specific names or nearest-global guesses.
- Existing import linker-name handling remains: imported symbols become undecorated `__imp_<name>` references, and [`services/source_materialization/src/masm/masm_materialization.cppm`](../services/source_materialization/src/masm/masm_materialization.cppm) renders them as `EXTERN ...:QWORD` and substitutes them into the instruction text.
- The full-profile inspection found 11 import transfers across 55 `.asm` files (10 indirect `CALL`s and one tail-call `JMP`), all with QWORD import declarations; there were zero decorated import declarations and zero remaining bracketed numeric operands matching known IAT addresses.

## Problems and Resolutions

- The first implementation attempted to rely on `flow.indirect_target`; live migration output showed those fields and indexed references absent for the affected call rows. It did not change the generated numeric operands. Replaced that inference with address extraction from the decoded instruction's memory operand text and exact PE import-symbol lookup.
- The ready fixture's prior profile host held the backend executable during rebuilding. Stopped the process tree identified by the unique task-owned VS Code user-data directory, then rebuilt successfully.
- A later cleanup/build attempt encountered an executable/DLL lock. The retry's initial foreground window elapsed while Ninja was still compiling; its follow-on incremental build finished successfully, and the profile was relaunched afterward to validate the rebuilt output.

## Validation

- `cmd /c build.bat rpc` — passed after the implementation change (17.7 seconds).
- `pnpm run dev:extension:analysis` — frontend build, backend build, package preparation, and profile launch passed twice (20.3 seconds and 19.7 seconds); the second launch followed the final successful RPC build.
- RPC `taskQueue/startDecompileAll` — task ID 20 completed; `taskQueue/status` confirmed 46/46 eligible functions complete and zero failed.
- Inline Python scan of every generated `.asm` against exact PE import symbol addresses — run twice, each time inspecting 55 files and 58 imports; each pass found 11 valid import `CALL`/tail-`JMP` transfers, zero mangled `?__imp_` declarations, zero declaration/call mismatches, and zero remaining absolute operands matching known IAT slots.
- Final whole-file `__imp_` audit — 55 `.asm` files, 20 import-related lines, zero decorated or otherwise unexpected spellings.
- One final `cmd /c build.bat rpc` retry initially reported an output-file lock in about one second; the next run exceeded the 30-second foreground window while Ninja continued, then a follow-on incremental build passed in 9.8 seconds. This was an environment/process-lock delay, not a compile error.
- `git diff --check` — passed. Focused renderer tests `MasmMaterialization.*` passed 21/21 in the existing build output; the broader source-materialization suite previously reported 487 passing and one unrelated pre-existing CString/data-section expectation failure.

## Performance and Process Reflection

- Total wall-clock time: about 29 minutes from the recorded UTC start. Editing and review took about 5 minutes; investigation and live-profile diagnosis about 12 minutes; the initial RPC build took 17.7 seconds, and the final incremental build took 9.8 seconds after a file-lock retry and one 30-second foreground window; the integrated profile build/launch ran twice in 20.3 and 19.7 seconds. Both decompilation checks completed in under one minute. The flow-only attempt failed to resolve migrated rows, prompting one implementation replacement; the second build sequence lost about 38 seconds to process/file locks and command-window handling. No parallel agents or worktree conflicts were used. A small fixture-level test for absolute operand-to-import resolution could make future diagnosis faster.

## Final Outcome

- Completed. The analysis profile fully decompiled all 46 eligible functions, and all 55 generated `.asm` files passed the import-symbol scan. Generated DLL import transfers use undecorated `__imp_*` symbols declared `QWORD`; no `?__imp_*` names or numeric operands for known IAT slots remain. The latest RPC backend build and profile startup succeeded.
