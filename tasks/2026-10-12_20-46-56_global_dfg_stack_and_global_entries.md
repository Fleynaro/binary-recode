# Global DFG Stack and Global Entry Inputs

## Task Statement

Investigate whether the Global DFG service models function-entry values from stack arguments and global memory in addition to register inputs. Determine whether their absence from `services/global_dfg/tests/reports/MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument.md` is only a report presentation gap or a model limitation. The user attached a screenshot of the report's “Local entry-read certainty by storage range” table, which shows RCX, RSP, R8, R9, XMM0, and XMM1 for `fastcall_B` but no stack-passed argument rows. The user asks whether stack-entry and global-memory behavior are implemented and whether the report simply omits them.

## Execution Timeline

- 2026-10-12 20:46:56 UTC — Began the investigation and created this report in the active Global DFG worktree.
- Traced local entry construction, memory access indexing, call-input resolution, and the design plan's sparse-entry policy. Confirmed that raw `LOAD` contents use the memory-query layer, while stack-slot correspondence is resolved on demand at a call boundary.
- Added typed call-input observations to the Markdown report generator. The fastcall report now links callee LOAD identities, requested stack slots, resolved values, and caller STORE locations in one table.
- Added a call-boundary test for global memory: an exact caller STORE resolves to its constant, while an unwritten address remains Unknown.
- Reviewed generated-versus-golden diffs before updating the report baseline. The diffs contained only the intended new table and its more accurate column heading.
- 2026-10-12 20:58:33 UTC — Final Global DFG suite passed after adding the slot assertion; reviewed the working diff and ran `git diff --check`.

## Implementation Details

- Added [`GlobalDfgCallInputReportObservation`](../services/global_dfg/tests/global_dfg_report_generator.cppm), which carries the full requested `GlobalDfgLocation`, resolver result, callee LOAD reference, and call-site identity. The renderer displays the resolved value and guard, `M# / O# LOAD`, and exact caller STORE address when that STORE is in the selected report graphs.
- Updated the six-argument Microsoft x64 integration fixture to pass its actual `resolve_call_input` results into the report. Its new table shows:
  - `fastcall_B` M1/O6, `stack:0x28:8` → `fastcall_A` O6 STORE at `[RSP + 0x20]` → `0x55`.
  - `fastcall_B` M2/O9, `stack:0x30:8` → `fastcall_A` O8 STORE at `[RSP + 0x28]` → `0x66`.
- Updated the golden report at [`MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument.md`](../services/global_dfg/tests/reports/MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument.md). The new section distinguishes demand-driven memory resolution from local entry-read summaries.
- Added [`GlobalDfgCallBoundary.GlobalMemoryInputResolvesFromCallerStore`](../services/global_dfg/tests/global_dfg_tests.cppm). It verifies exact global contents flow from a caller STORE across a call and that an unwritten global address remains an Unknown alternative.
- The service implementation itself was not changed. Existing stack-frame mapping is in [`resolve_call_input_locked`](../services/global_dfg/src/global_dfg_service.cppm); local entry construction and summaries are in [`global_dfg_builder.cppm`](../services/global_dfg/src/global_dfg_builder.cppm). The design plan explicitly says not to eagerly create all potential stack entries and to resolve forwarded stack/memory values on demand in [Section 2.2](../todo/global-dfg/RECODE_GLOBAL_ISOLATED_DFG_DESIGN.md).

## Problems and Resolutions

- The first report-generator compile failed because I treated `FunctionKey` as if it had a `.key` member. The core type is itself the key; comparison now uses the graph's `FunctionKey` directly. The next focused build compiled successfully.
- The first two report comparisons failed because the checked-in golden predated the intended new table. I inspected each generated-versus-golden diff; the first added only the two stack-input rows, the next added their callee LOAD identities, and the final diff changed only the header to “Requested callee location.” I updated the golden after those reviews, then reran the test in comparison mode.
- Two early broad `rg` commands passed wildcard paths in a PowerShell-incompatible form. They returned a path error; I repeated the searches using explicit paths and direct `rg` patterns.
- The first patch context that included an em-dash line did not match the file's actual text. No file was changed by that attempt; I reapplied the patch using ASCII-only context.
- `git diff --no-index` returned its normal exit code 1 while showing expected golden differences. These were report-content comparisons, not source or test failures.

## Validation

- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument:GlobalDfgCallBoundary.GlobalMemoryInputResolvesFromCallerStore`
  - Invoked four times: **failed at compile time** after 21.95 seconds due to the incorrect `FunctionKey.key` access; corrected.
  - The next two runs **compiled**; the global-memory test passed, while the report test correctly exposed a stale golden. The generated diffs were reviewed before baseline updates. The runs took about 30 seconds and 23.8 seconds respectively.
  - The fourth run explicitly updated the reviewed golden and **passed** in 10.1 seconds; both selected tests passed.
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument`
  - Invoked twice: the pre-update comparison exposed only the revised table heading (27.1 seconds); after reviewing and updating that golden line, the focused test passed in 10.2 seconds.
- `.\build.bat global_dfg --test`
  - Ran three times; all service-suite runs passed. The first took 16.6 seconds with 6.39 seconds in CTest, the second 18.5 seconds with 7.65 seconds in CTest, and the final run after the slot assertion took 26.9 seconds with 5.72 seconds in CTest.
- `git diff --check` — passed. Git emitted only the repository's LF-to-CRLF working-copy warnings.
- No full-project build, formatter, or static-analysis command was run; the focused Global DFG mode covers the changed module and tests.

## Performance and Process Reflection

- Total task duration was about 11 minutes 37 seconds, from 20:46:56 to 20:58:33 UTC.
- Approximate effort: 4 minutes investigating contracts, source, tests, and plan; 3 minutes editing and reviewing the report/test changes; 3 minutes 5 seconds across the nine build/test commands; the remainder was golden-diff inspection and report upkeep.
- The nine build/test commands took approximately 185 seconds combined. The first compile failure cost 21.95 seconds. One incremental run returned a live command session at 30 seconds and needed one completion check; other commands were run synchronously with bounded waits.
- The first build reconfigured CMake and checked the existing vcpkg installation. Later focused builds were incremental. The final full check was run after the last source and golden changes; two earlier full service runs served as intermediate milestones.
- No parallel agents, worktree conflicts, rebases, blocked files, or duplicated implementation work occurred. No unrelated test suite was run.
- A similar investigation would be faster if the report observation schema were designed to retain the full `GlobalDfgLocation` and both sides' LOAD/STORE provenance before the first golden regeneration; an early compile of the report module would also catch key-shape mistakes before the test executable is linked.

## Final Outcome

- Confirmed that stack arguments are supported by the interprocedural call-input resolver. For a normal call, the resolver applies the established stack-pointer transform and return-address width, then queries caller memory for the corresponding bytes.
- Confirmed that global memory is handled by the same demand-driven memory layer when the address space and location are explicit. Exact reachable stores can resolve; an unwritten incoming global value remains Unknown. This is bounded memory resolution, not enumeration of every global variable or complete alias analysis.
- Clarified the report semantics: “Local entry-read certainty” describes local SSA entry-storage slices. A stack/global `LOAD` content is not a persistent register-style entry node; its address dependency appears in the local graph and its bytes are resolved by a query. The report now renders the stack query chain directly.
- No service/runtime contract was changed. A separate global-memory integration Markdown report was not added because the reviewed report fixture exercises stack-passed arguments; the new focused unit test covers global-memory resolution.
- Residual precision limits remain those documented by the service: unknown initial memory, ambiguous aliases, unsupported stack transforms, or query budgets remain explicit Unknown/partial results.
