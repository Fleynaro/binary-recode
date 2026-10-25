# P-Code Debugger Body Memory

## Task Statement

Ensure that debugging a P-Code snapshot exposes the current function's original machine-code bytes in virtual-machine memory across that function's body range. Every P-Code instruction has a corresponding original instruction; those bytes must be written at their original virtual addresses so the listing/debugger does not decode zero-filled memory instead. Add an integration check through runtime RPC for the affected function and verify the bytes across its complete body range.

The user attached a screenshot showing `filler_engine_a` in the code/data listing, stopped at address `0x140001006`. The listing shows `00 00` bytes decoded as `ADD byte ptr [RAX], AL`, while the source pane shows the original operation `engine_state = engine_state + 0x11;`. The user asks that the function's body range in VM memory contain the original instructions corresponding to its P-Code.

## Execution Timeline

- 2026-10-21 02:15:18 UTC — Began investigating snapshot memory initialization and the existing P-Code debugger integration test; created this report before implementation.
- About 02:16 UTC — Traced the path: original instruction bytes were retained in `VmInstructionGroup`, but the synthetic image mapping was independently initialized with zero bytes and an all-false initialization mask.
- About 02:17 UTC — Copied each available instruction's bytes into the corresponding image address and marked only those bytes initialized; added an RPC integration assertion for the complete `filler_engine_a` body range.
- About 02:22 UTC — The focused RPC integration test passed. Review identified that functions outside the bounded 8 MiB image map also need readable code, so added compact exact mappings for contiguous instruction ranges outside the image map.
- About 02:26 UTC — Rebuilt and reran the same focused RPC integration test after the fallback change; it passed. Updated the runtime RPC and integration-test READMEs, reviewed the final diff, and completed this report.

## Implementation Details

- [`pcode_snapshot_rpc.cppm`](../runtime/rpc/service/pcode_snapshot_rpc.cppm#L700) now initializes real machine bytes from the selected VM program in the synthetic image mapping and marks only those bytes initialized. Unknown image bytes remain undefined. If an instruction falls outside the bounded image map, adjacent instruction bytes are combined into exact code mappings; object overlays retain priority over code and image mappings.
- [`backend_service_pcode_snapshot_tests.cppm`](../runtime/rpc/tests/integration/backend_service_pcode_snapshot_tests.cppm#L40) extends the `filler_engine_a` snapshot/debug-session integration test to read the entire body range through `debug/session/memory/read`. It asserts a complete 16-byte read matching the original bytes `8B 05 AE 6A 01 00 83 C0 11 89 05 A5 6A 01 00 C3` at `0x140001000` through `0x14000100F`.
- Updated [`runtime/rpc/README.md`](../runtime/rpc/README.md), [`service/README.md`](../runtime/rpc/service/README.md), and [`integration/README.md`](../runtime/rpc/tests/integration/README.md) to describe the code-memory mapping and new assertion.

## Problems and Resolutions

- The debugger read zero-filled, undefined image memory even though the P-Code program retained its original instruction bytes. The RPC memory initializer now transfers those bytes to guest memory and marks them initialized.
- The first implementation only handled instructions within the existing 8 MiB image mapping. It was extended to create compact contiguous code mappings for instructions outside that range, avoiding a larger zero-filled allocation.
- A timestamp helper command using `Get-Date -AsUTC` failed because this PowerShell version does not support that parameter; the repository clock tool supplied the UTC timestamp. This took less than one second and did not affect implementation or validation.

## Validation

- Ran `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.SnapshotCreationAndPcodeVmExecutesAndStartsDebugSession` twice. The initial focused build/test took about 4m48s; the final incremental build/test took about 1m40s. Both completed successfully with CTest reporting 3/3 registered entries passed. The RPC executable ran the selected GoogleTest case (one test, passed; 5.45s on the first run and 5.39s on the final run). See the [final build/test log](../build/pcode-debugger-body-memory-rpc-test-final.log).
- The two patch SDK CTest entries had no case matching the RPC-only GoogleTest filter and therefore ran zero cases; the runtime RPC executable did run the requested test.
- Ran `git diff --check` on the modified C++ modules twice; no whitespace errors were reported. Git emitted only its existing LF-to-CRLF working-copy warnings.
- No full-project test suite, formatter, or static-analysis run was used; the focused RPC integration check covers the changed memory-initialization and debugger-read path.

## Performance and Process Reflection

- Total task wall time was about 11 minutes 40 seconds from report creation through final review.
- Investigation took about 2 minutes; implementation, documentation, report updates, and diff review took about 2 minutes; focused build/test commands took about 6m28s combined, including approximately 10.8 seconds of selected RPC test execution. The first run configured and built a large set of C++ modules; the second reused the configuration and rebuilt only affected RPC targets and dependent integration objects.
- The focused check ran twice: once after the initial implementation and once after adding out-of-image code mappings. No build/test failure or retry occurred. The only failed command was the sub-second PowerShell timestamp option noted above.
- No agents or additional worktrees were used, and there were no worktree conflicts or duplicated edits. For a similar follow-up, starting from the existing configured build and applying the complete bounded-image/fallback design before the first build would avoid one expensive validation pass.

## Final Outcome

The VM debugger now reads the original machine-code bytes for every available instruction in the selected function, including functions whose code lies outside the broad synthetic image map. The RPC integration test confirms exact bytes for the complete `filler_engine_a` body range. P-Code-only instruction groups that have no original bytes in the source project remain undefined in memory; the checked-in target function has bytes for all four instructions. The out-of-image fallback is implemented but was not separately exercised by this integration fixture.

