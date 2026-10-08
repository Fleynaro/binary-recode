# Task Execution Report: Resolve Sparse Mode Breakpoint Overlap

## Task Statement

Fix breakpoint synchronization for the generated function `sparse_mode`. Setting a breakpoint on source line 17 currently also shows one on line 16. Line 17 represents the `CMOVNZ` instruction at address `0x140001277`. Resolve the overlapping source mapping so the breakpoint belongs to the intended source statement and listing instruction without a duplicate. The work is in the existing isolated backend/frontend worktree pair used for the preceding breakpoint fix.

## Screenshot Context

The user attached a screenshot with the Code/Data Listing beside `FUN_140001260.cpp`. It shows `sparse_mode(int4 param_1)`, line 16 testing `param_1 != 1000`, and line 17 assigning `xVar1 = 0`. Both source lines have breakpoint gutter markers. The listing shows `CMP` at `0x140001271` and highlights `CMOVNZ` at `0x140001277`; the screenshot's red arrow points to the duplicated source markers.

## Execution Timeline

- 2026-10-07 23:38:09 UTC: Started in the existing paired worktree and created this report before investigation.
- Located the analyzer fixture for `sparse_mode` and added an RPC integration regression for `CMP`, `CMOVNZ`, and `source/resolveAddress`.
- The initial shortest-token-span attempt failed: `CMOVNZ` still mapped to `xVar1 = 3;` on zero-based line 14.
- A debugger statement-anchor attempt also failed. Added High P-code and markup-node details to the test diagnostics.
- The diagnostics showed that `0x140001277` has several primary operations: an earlier operation maps to `xVar1 = 3;`, while the last operation in sequence order maps to `xVar1 = 0;`.
- Updated the owner selection to use exact primary operation references, choose the last distinct operation sequence at an address, and keep the first generated-source occurrence when that same operation is repeated.
- Extended the same regression to cover the preceding LEA case in `add`, then ran the focused RPC target successfully.
- 2026-10-08 00:04:05 UTC: Final report update; elapsed wall time from task start was approximately 25 minutes 56 seconds.

## Implementation Details

- [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm) now keeps the narrowest exact markup occurrence instead of unioning all source spans for an address. For canonical instruction ownership it first matches each markup node's `primary_operation_ref` to its P-code address and source statement. If an address has multiple distinct primary operations, the last sequence is selected; repeated occurrences of the same operation keep the first source occurrence. Debugger statement anchors and narrow markup spans remain fallbacks for partial provenance.
- [backend_service_integration_tests.cppm](../runtime/rpc/tests/backend_service_integration_tests.cppm) adds `SparseModeInstructionMappingsUseExactOperationStatementOwners`. It checks that `CMP` `0x140001271` resolves to the `if` line, `CMOVNZ` `0x140001277` resolves only to the `xVar1 = 0;` line, and `source/resolveAddress` returns those same lines. It also checks that LEA `0x140001070` maps to the first `param_2 + param_3` occurrence in `add`, not the later return expression.
- [API.md](../runtime/rpc/API.md) documents the source-map ownership and tie-breaking behavior.
- The previous frontend fix remains in the paired frontend worktree; this follow-up required backend mapping changes, so no frontend files changed.

## Problems and Resolutions

- The initial PowerShell invocation of `build.bat` failed because the current directory is not searched for commands; the correct invocation is `.\build.bat` (a dot followed by a backslash).
- During initial investigation, several `rg` calls used paths from the other repository root, and one `Select-String` command had an unbalanced quote. These were corrected in under about 1.5 seconds each; no project files were changed by them.
- Two early implementation choices were disproved by the focused integration test. Narrowest token spans and then debugger statement anchors both mapped `0x140001277` to `xVar1 = 3;` instead of `xVar1 = 0;`. High P-code/markup diagnostics exposed multiple operations at the same address and identified the correct last sequence. The final exact-operation rule passed both overlapping-mapping fixtures.
- Even exact primary operation references needed a tie-break: the first operation at `0x140001277` maps to `xVar1 = 3;`, while the last sequence maps to `xVar1 = 0;`. Keeping the first distinct operation failed the test in 67.47 seconds; choosing the last sequence passed.
- Two `apply_patch` attempts missed the test's exact surrounding comment while inserting the test. The context was corrected; no partial edits remained from those attempts.

## Validation

- `git diff --check` passed before the final regression run and was repeated after the final edits; both checks passed.
- Focused build and test command, run four times while refining the selection rule:
  - `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.SparseModeInstructionMappingsSelectTheirMostSpecificSourceOrigin` failed twice. The first failed test took 63.20 seconds and the second took 81.98 seconds; both exposed an incorrect line-14 mapping.
  - `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.SparseModeInstructionMappingsUseExactOperationStatementOwners` failed once in 67.47 seconds with the first-operation tie-break, then passed once in 66.59 seconds with the final last-sequence rule.
- The final run passed all three CTest entries selected by the RPC wrapper: the one filtered RPC integration case, `recode_patch_sdk_tests`, and `recode_patch_sdk_runtime_tests`. The focused case verifies both `sparse_mode` and `add` mappings plus `source/resolveAddress`.
- The first build used a fresh worktree build directory and took approximately 3 minutes 51 seconds including its filtered test. Later reconfigure/build/test invocations took approximately 2 minutes each. Overall build/configure time was about 5 minutes 19 seconds and test execution time was about 4 minutes 40 seconds, estimated from the command and wait-call durations.
- No full-project test suite or format/static-analysis command was run. The focused RPC mode compiled the affected backend target and exercised the regression; unrelated project tests were outside this change's scope. The successful build emitted existing MSVC analyzer warnings and a non-fatal CMake unused-toolchain-variable warning.

## Performance and Process Reflection

- Total wall-clock duration: approximately 25 minutes 56 seconds (from the recorded start time to this final report update).
- Estimated active investigation and editing time: about 16 minutes. Build/configure work took about 5 minutes 19 seconds; the four focused integration runs took about 4 minutes 40 seconds. The build/test split is estimated from `exec_command` and `write_stdin` wall times.
- The initial clean build was the most expensive setup step because this worktree had no build directory. The RPC fixture analysis made each focused test take 63 to 82 seconds. The three failed iterations consumed about 3 minutes 33 seconds in test execution and roughly 2 minutes 30 seconds in subsequent rebuilds.
- The full High P-code and markup diagnostic output was added after the second failure. That exposed the multiple-operation ownership case and avoided further speculative changes.
- No agents or parallel worktrees were used, and no worktree conflicts or duplicated edits occurred. The existing frontend paired worktree remained clean.
- A similar task can be faster by including primary operation IDs, P-code sequence order, and markup statement ranges in the first regression failure message, then running the focused fixture test before trying span-based heuristics.

## Final Outcome

- `sparse_mode` line 17 now maps to `CMOVNZ` at `0x140001277`; `CMP` at `0x140001271` remains on the condition line 16, with one source owner for the conditional move address.
- The earlier `add` overlap remains correct: LEA `0x140001070` resolves to the assignment occurrence and not the repeated return expression.
- Regression coverage and API documentation are included. No backend build or test failures remain.
- Residual risk: the last-sequence tie-break for multiple primary operations at one machine address is validated against these two overlapping fixtures; other decompiler shapes with multiple distinct operations at one address are not exhaustively covered.
