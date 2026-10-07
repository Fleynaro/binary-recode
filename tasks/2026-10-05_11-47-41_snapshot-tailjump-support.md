# Task: Support TTD Snapshots for Terminal Direct JMPs

## Task Statement

Implement support for creating isolated function snapshots when a function ends by directly jumping to a same-image callee instead of reaching a normal p-code return boundary. The failing target is FUN_140001A50; operation op_60e48adc-15ca-45bc-beb8-39fee4d50c08 reports: “The decoded body has no normal p-code return boundary.”

The user-provided screenshot shows FUN_140001A50 storing values through its pointer argument and then appearing as a call followed by return in the decompiled source. The Code/Data Listing shows the terminal JMP at 0x140001A61 targeting FUN_1400019E0. The supplied helper also writes through that pointer and returns to the original caller. Support this terminal direct-JMP pattern while preserving isolated snapshot semantics and rejecting cases that cannot be proven safely.

## Execution Timeline

- 2026-10-05 11:47:41 UTC — Began work in the task worktree and created this report. Recorded the operation, target, screenshot details, and expected behavior.
- Approximately 12:18 UTC — Reviewed proof/replay. Found that extraction requires a p-code RETURN and TTD has no direct-JMP call callback.
- Approximately 12:19 UTC — Added a real optimized fixture; llvm-objdump confirmed its target ends in a direct JMP to its helper.
- Approximately 12:20 UTC — The first focused TTD build found a C++ scope error for the callee ABI result. Hoisted the result for use by the tail-ABI checks.
- Approximately 12:22 UTC — The TTD analysis build and integration test passed with the initial implementation.
- Approximately 12:26 UTC — An RPC build compiled the backend service object and static library, but could not relink the backend executable because a pre-existing process held it open.
- Approximately 12:28 UTC — P-code inspection showed that direct branch targets may be represented in code space rather than const space. Updated the proof to accept the two static forms and exercised the code-space form in the fixture.
- Approximately 12:30 UTC — A rerun used the checked-in older fixture executable after generated binaries had been restored; it failed before the new assertions because expected fixture symbols were absent. Rebuilt the fixture.
- Approximately 12:32 UTC — The final focused TTD analysis build, recorder check, and snapshot extraction test passed with the code-space branch case.
- Approximately 12:39 UTC — Recompiled the latest RPC backend source into its static library. Executable linking remained blocked by the running process. Completed formatting, tidy checks, final diff review, and this report.

## Implementation Details

- [trace_test_snapshot_proof.cppm](../services/debugger/win_ttd/analysis/trace_test_snapshot_proof.cppm) recognizes a straight-line body with one unconditional terminal direct branch and no explicit p-code return. It proves that the p-code branch and decoded flow resolve to the same destination, that the transfer stays in the function's code address space, that the same-image callee has a supported scalar ABI, that caller/callee return ABIs match, and that callee arguments occupy unchanged positional Windows x64 registers from target entry.
- The memory proof treats the terminal branch as a mock boundary. It maps proven target output ranges through the callee's pointer arguments and supported module-global roots. Dynamic pointer displacements that cannot be reconstructed from entry registers remain unsupported.
- [trace_test_snapshot_replay.cppm](../services/debugger/win_ttd/analysis/trace_test_snapshot_replay.cppm) prepares a tail mock when the tested target is entered, capturing positional arguments before the body runs. Because TTD has no direct-JMP call event, the mock uses the tested target's existing caller return address and is finalized at that shared return boundary before the target snapshot completes.
- [trace_test_snapshot_model.cppm](../services/debugger/win_ttd/analysis/trace_test_snapshot_model.cppm) marks statically proven tail-call plans so replay distinguishes them from dynamic CALL mocks without changing snapshot JSON.
- [backend_service.cppm](../runtime/rpc/backend_service.cppm) collects the analyzed prototype of a function reached by the final unconditional direct branch. This supplies the callee ABI required by proof and replay.
- [trace_test_snapshot_extraction_tests.cppm](../services/debugger/win_ttd/analysis/tests/trace_test_snapshot_extraction_tests.cppm), [debugger_snapshot_function.cpp](../services/debugger/win_ttd/tests/data/debugger_snapshot_function.cpp), and [debugger_debuggee.cpp](../services/debugger/win_ttd/tests/data/debugger_debuggee.cpp) add a real optimized TTD scenario. The target writes 31 through its pointer, tail-jumps to a helper that writes 73, and returns through the original caller boundary. Assertions verify the snapshot, callee identity, normalized pointer argument, mock effect, expected output, and void expected return.
- [TTD_FUNCTION_SNAPSHOT_LIFECYCLE.md](../docs/TTD_FUNCTION_SNAPSHOT_LIFECYCLE.md) and [analysis README](../services/debugger/win_ttd/analysis/README.md) document the new boundary and limits.

## Problems and Resolutions

- The first compile failed because callee ABI data was introduced in an if-initializer and used outside that scope. The result now lives throughout the proof block; the focused TTD build passed.
- A const-only branch-target check would reject p-code that represents the direct branch operand in code space. The proof now accepts const space or the instruction's code space, and still checks the operand against the decoded flow target. The integration fixture exercises the code-space case.
- Restoring tracked fixture binaries after an earlier build left an old executable in place. A later test therefore failed its pre-existing symbol lookup before reaching the tail-JMP assertions. Rebuilding the fixture from source restored its expected exports; the final TTD run passed.
- The RPC build could not replace build/recode-backend.exe because a pre-existing backend process held it and copied runtime files open. The latest backend_service.cppm object compiled and the RPC static library linked, but the executable relink failed with LNK1168. The wrapper nevertheless proceeded to CTest and printed success; those RPC results came from an older test executable and are not counted as validation. The process was left running to avoid interrupting the active extension session.
- Editing/tooling retries: an initial git apply attempt failed in approximately 0.3 seconds; several exact-text PowerShell replacements failed in approximately 0.2–0.4 seconds because line endings/snippets differed; Set-Content -Encoding failed in approximately 0.4 seconds because that parameter is unavailable; and one documentation interpolation plus a here-string finalization failed in approximately 0.2 seconds each. These attempts did not alter source; regex and .NET UTF-8 writes resolved the edits. The dumpbin inspection command failed in approximately 0.4 seconds because dumpbin was unavailable; llvm-objdump replaced it. The RPC formatter rewrapped existing module-purpose comments in unrelated files; those changes were restored.

## Validation

- Fixture build, run 1: cmd /c build.bat from services/debugger/win_ttd/tests/data — passed in 2.34 seconds.
- Fixture inspection: llvm-objdump -d --demangle debugger_debuggee.exe — passed in 0.5 seconds. Confirmed snapshot_direct_tail_jump ends with a JMP to snapshot_direct_tail_effect.
- Focused TTD build, run 1: cmd /c build.bat ttd_analysis — failed in 13.03 seconds on the callee ABI scope error.
- Focused TTD build, run 2: cmd /c build.bat ttd_analysis — passed in 26.89 seconds, including ttd_recorder_tests and win_ttd_analysis_tests.
- RPC build/test attempt: cmd /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.SnapshotTargetMetadataRetainsUndefinedEightAbiWidth — ran for 56.82 seconds. The changed source compiled into the library, but backend linking failed because the executable was locked. CTest ran pre-existing binaries, so this is not counted as a passing RPC test.
- Format wrappers: cmd /c format.bat debugger and cmd /c format.bat rpc — each ran twice after relevant edits; all invocations exited successfully. Unrelated RPC formatting changes were restored.
- Tidy wrappers: cmd /c tidy.bat debugger --check — passed in 1.20 seconds, with 0 files processed and 35 module consumers skipped. cmd /c tidy.bat rpc --check — passed in 4.25 seconds, with 2 files processed and 86 module consumers skipped. clang-tidy skips the changed C++ modules because it cannot parse MSVC .ifc module consumers; compilation validates those modules.
- Focused TTD build after the p-code address-space adjustment initially failed in 24.42 seconds because the restored fixture executable lacked expected symbols. The fixture was rebuilt in 2.11 seconds.
- Final focused TTD build: cmd /c build.bat ttd_analysis — passed in 8.35 seconds; ttd_recorder_tests passed in 0.48 seconds and win_ttd_analysis_tests passed in 1.82 seconds. The direct tail-JMP snapshot assertions passed.
- Latest RPC build: cmd /c build.bat rpc — ran for 23.78 seconds. backend_service.cppm compiled and recode_runtime_rpc.lib linked; recode-backend.exe again failed to link with LNK1168 because the same process held the output open. No RPC test result is claimed from this run.
- git diff --check — passed after the final source changes.
- No full-project build was run; the focused TTD mode covers proof/replay, while the RPC mode was used to compile the backend change. No end-to-end VS Code extension run was performed.

## Performance and Process Reflection

Wall-clock duration at this report update is approximately 51 minutes 29 seconds (11:47:41–12:39:10 UTC). Estimated active time was about 22 minutes investigating, 21 minutes editing, 3 minutes building/testing/waiting for commands, and 5 minutes reviewing/cleaning/reporting. The listed build/format/tidy command durations total about 3 minutes; the rest was source and contract review. Estimates are based on recorded command wall times and UTC clock readings.

Each fixture build ran twice. The focused TTD mode ran four times: one compile failure, one pass before the final address-space refinement, one stale-fixture failure, and one final pass. RPC mode ran twice; both runs compiled the modified backend module, but executable linking remained blocked. Formatting ran twice for each affected module area because the proof/backend changes were refined after the first pass. Tidy ran once per affected area. A full-project pass was intentionally skipped because it would not add coverage beyond the TTD integration test and would still encounter the locked backend output.

No parallel agents or worktree conflicts occurred. The separate worktree remained isolated. Time lost to retries was about one minute for the scope fix, stale fixture rebuild, and shell/tool adjustments; about one minute of RPC build time reached the locked linker after unrelated dependencies. Future RPC validation would be faster if the active extension backend were stopped before publishing, or if the build workflow supported a non-publishing output directory.

## Final Outcome

Terminal direct-JMP snapshots are supported for the proven same-image scalar ABI case. The final real TTD integration fixture confirms the mock argument, final memory effect, expected output, and shared return boundary for an optimized direct JMP.

The active RPC backend executable could not be relinked while its running process held the output files. Source and static-library compilation succeeded, but RPC runtime behavior and the user-provided operation in the live extension remain unverified. After the active backend is stopped and rebuilt, verify FUN_140001A50 with the user's trace. Conditional/internal branches, indirect tail jumps, self tail recursion, changed callee argument registers, mismatched return ABIs, and unbounded/dynamic tail effects remain fail-closed.
