# Task Execution Report

## Task Statement

Correct the real-backend instruction p-code rendering in `CodeDataListing.tsx`:

- Replace `UNKNOWN` p-code operation names with the real opcode names.
- Replace unattractive storage identifiers with readable register names, unique-variable names, `ram[...]` forms, and literal constant values, following the mock backend and Ghidra's p-code display conventions.
- Preserve operand interactivity and hover popups.
- Inspect the user's two screenshots as formatting references.

The first screenshot shows the current listing rendering mnemonics such as `UNKNOWN` and storage labels such as `register[0/4]`, `unique[361216/4]`, and `ram[5368712452/4]`. The second screenshot shows Ghidra's Edit Code Layout with p-code expressions such as `$U66e0:4 = COPY 0x43c18:4`, `ESI = COPY ESI`, `STORE ram[ESP], $U66e0`, and `CALL *[ram]0x41f54:4`; registers, unique values, memory, and constants use compact symbolic values rather than generic space/offset/size tokens.

## Execution Timeline

- 2026-09-26 08:15 UTC: Began in the existing `pcode-instructions` paired worktrees and confirmed the previous backend/frontend changes remain uncommitted.
- 2026-09-26 08:15-08:17 UTC: Inspected both supplied screenshots, the previous listing DTO/renderer, the core opcode map, and Sleigh's native register lookup. Found that `pcode_opcode_name()` recognizes only a few opcodes, causing `UNKNOWN`; the existing Sleigh translator exposes exact register-name lookup, which can replace generic storage labels.
- 2026-09-26 08:17-08:24 UTC (estimated): Compared the mock listing (`RAX = *:8 RCX + 0x10`, `tmpN = RAX`) with Ghidra conventions; added complete opcode mappings, Sleigh-backed register-name lookup through the project facade, readable varnode and LOAD/STORE rendering, and symbolic-token parsing ahead of address linking.
- 2026-09-26 08:24-08:27 UTC (estimated): Expanded frontend/backend assertions. The first typecheck found a potentially undefined regex capture; guarded the optional capture and reran validation.
- 2026-09-26 08:27-08:32 UTC (estimated): The focused RPC build completed; the new opcode-name and native-listing tests passed. Ran final frontend checks, formatting/static-analysis wrappers, diff checks, and updated the report.

## Implementation Details

- The mock's symbolic example is `RAX = *:8 RCX + 0x10` followed by `tmpN = RAX`. Ghidra's supplied layout screenshot uses `$U...:size`, `0x...:size`, named registers, and `ram[...]`; the real formatter now follows these conventions.
- Expanded [`core/domain/pcode_opcode.cppm`](../core/domain/pcode_opcode.cppm) to map the full canonical p-code opcode range.
- Exposed exact `(address space, offset, size)` register lookup through [`services/sleigh/sleigh_runtime.cppm`](../services/sleigh/sleigh_runtime.cppm), the Sleigh service, project session, and facade. The real formatter now uses native register names, `$U<hex>:<size>` unique names, compact decimal/hex constants, and `ram[...]` memory operands.
- LOAD/STORE hide the internal address-space selector and render the address expression as `ram[...]`; register/constant/memory tokens retain their hover metadata. In [`CodeDataListing.tsx`](../../re-vscode/webview/src/components/CodeDataListing.tsx), p-code varnode tokens are matched before address linking, so address-shaped constants still open their storage popup rather than navigating away.
- Added core opcode-name and real RPC formatting assertions in [`backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm), and expanded [`codeDataListing.test.tsx`](../../re-vscode/webview/tests/codeDataListing.test.tsx) to verify Ghidra-style registers, unique, constant, and RAM tokens remain interactive.

## Problems and Resolutions

- The first frontend typecheck failed with `TS2532` because strict TypeScript did not prove that regex capture group 1 existed. Using an empty-string default for the optional separator fixed it; the final typecheck passed.
- Three other RPC integration assertions remain failing outside this p-code display change: the high-p-code query still has empty output, a generated-call fixture lacks its expected direct `CALL`, and a generated-function test expects a different function path. The complete RPC suite ran once for this follow-up with these same unrelated failures; no clean baseline run was performed during this follow-up.
- The core formatter rewrote two unrelated lines in `core/contracts/bsim.cppm` and `core/events/symbol_events.cppm`; those formatting-only changes were reversed. Git still reports the files as modified due worktree line-ending metadata, but `git diff` contains no hunks for either file.

## Validation

- `cmd /c build.bat rpc`: native build completed. CTest ran 33 GoogleTests: 30 passed, including `ListingRangeFormatsStoredPcodeWithInteractiveStorageMetadata` and `PcodeOpcodeNameTest.FormatsArithmeticAndFloatingPointOpcodes`; the 3 failures are documented above. Test duration was 176.17 seconds; total CTest duration was 176.49 seconds.
- `pnpm --filter @recode/webview test -- tests/codeDataListing.test.tsx`: passed twice, 24/24 tests. The final run took 2.60 seconds.
- `pnpm typecheck`: first run failed on the regex capture issue; final run passed, building contracts and typechecking webview and extension.
- `pnpm exec prettier --check webview/src/components/CodeDataListing.tsx webview/tests/codeDataListing.test.tsx`: passed after formatting.
- `cmd /c format.bat core`, `cmd /c format.bat sleigh`, and `cmd /c format.bat runtime`: completed. Unrelated formatter-only line changes were reversed as described above.
- `cmd /c tidy.bat core --check`, `cmd /c tidy.bat sleigh --check`, and `cmd /c tidy.bat runtime --check`: completed, but the wrappers skipped module interfaces because clang-tidy cannot parse the MSVC `.ifc` consumers; each scope processed zero files.
- `git diff --check` passed in both backend and frontend worktrees. Real-backend E2E was not run.

## Performance and Process Reflection

Total wall-clock duration was approximately 16 minutes 32 seconds (08:15:48-08:32:20 UTC). Estimated effort: comparison/investigation 2 minutes; implementation and tests 7-8 minutes; compile and test wait 4-5 minutes; frontend validation, formatting, and report review 2-3 minutes. Exact durations were captured for CTest (176.17-second test run, 176.49 seconds total) and final Vitest (2.60 seconds). The focused frontend test ran twice (both passed), typecheck ran twice (one TS error then a pass), and the RPC integration target ran once (30/33 passed). Formatter and tidy wrappers ran once in each selected scope; they do not report duration. No worktree conflicts occurred. The complete webview suite and real-backend E2E were intentionally omitted in favor of the affected component suite and project typechecks.

## Final Outcome

The real listing now uses full opcode names, Sleigh-resolved register symbols, `$U<hex>:<size>` unique labels, compact constants, and `ram[...]` operands. LOAD/STORE use Ghidra-like memory expressions, and hover metadata remains attached to symbolic tokens, including address-shaped constants. The updated targeted frontend tests and typecheck pass; both new backend checks pass. The RPC suite remains at 30/33 due to three unrelated high-p-code/source fixture assertions. No E2E run was performed.
