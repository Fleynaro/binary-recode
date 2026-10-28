# Integration Fixture Analyzer Trace Parity

## Task Statement

Continue the native/Ghidra analyzer comparison in the analyzer worktree. On the analyzer integration executable, improve parity of the analysis process itself: callback order, callback nesting, inputs, decisions, mutations, and outputs. Compare native JSONL execution traces with the matched Ghidra 12.3 oracle trace, use focused fixture tests before broader runs when changing behavior, and keep the scope on the integration fixture. Do not run the GTA 5 binary during this task.

## Execution Timeline

- **2026-10-28 08:51:50 UTC:** Created this report and started tracing the six-analyzer profile, its native/Ghidra JSONL runs, and the comparison script.
- **09:03–09:13 UTC:** A first headless run was rejected as an oracle because the paired Ghidra runtime had junctions into another checkout. An isolated Ghidra distribution build reached packaging but failed after 211 seconds at the optional Python stubs wheel because offline pip could not obtain `setuptools`; Java analysis modules had compiled. Subsequent comparisons used the isolated 12.3 runtime.
- **09:14–09:33 UTC:** Ran the matched six-analyzer integration profile in Ghidra and native. The valid Ghidra run completed and exported 342 functions. Inspected callback schedules and traced the no-return repair path to `ClearFlowAndRepairCmd` and `AutoAnalysisManager.startAnalysis()`.
- **Later on 2026-10-28 (continuation; exact resume time unavailable):** Implemented a native priority-yield hook for analyzer code that synchronously asks the manager to continue analysis. Added nested-invocation JSONL support and a scheduler fixture. Fixed a compile error caused by comparing private mutation-count records without equality operators.
- **Later on 2026-10-28:** The first post-fix trace test exposed a bad synthetic address that was not decodable. Changed the fixture to use a known exported code entry; the nested-yield test then passed.
- **By 15:49 UTC:** Rebuilt, ran the integration profile, compared fresh native and Ghidra traces, reran focused scheduler/no-return/subroutine tests, and updated module documentation with the yield contract and remaining limits.

## Implementation Details

The implementation change adds `AnalysisContext::yield_to_higher_priority_analyzers()` in [`analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm). `AutoAnalysisManager` installs a scoped yield handler and runs queued analyzer callbacks whose numeric priority is lower than the active callback. Discovered No-Return invokes the hook after flow repair, matching the observable point where Ghidra's [`ClearFlowAndRepairCmd.java`](../../ghidra-12.3-jsonl/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/clear/ClearFlowAndRepairCmd.java) calls `AutoAnalysisManager.startAnalysis()` before returning to [`FindNoReturnFunctionsAnalyzer.java`](../../ghidra-12.3-jsonl/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/FindNoReturnFunctionsAnalyzer.java).

The nested callback runner and output ownership live in [`analyzer_manager.cppm`](../services/analyzers/shared/src/analyzer_manager.cppm). [`analyzer_execution_trace.cppm`](../services/analyzers/shared/src/analyzer_execution_trace.cppm) now keeps a stack of active invocation scopes so JSONL preserves `outer start → yielded start/finish → outer finish`, and writes each callback's detail rows to its own file. Mutation-delta detection compares the individual `MutationCounts` fields explicitly.

Focused coverage was added in [`analyzer_execution_trace_tests.cppm`](../services/analyzers/shared/tests/analyzer_execution_trace_tests.cppm): a higher-priority function callback is required to run between the active analyzer's before/after markers, and JSONL is checked for nested start/finish order and separate parent/child detail files. The discovered no-return tests also cover repair before requeued call discovery in [`non_returning_functions_discovered_tests.cppm`](../services/analyzers/non_returning_functions_discovered/tests/non_returning_functions_discovered_tests.cppm).

Updated [`shared/README.md`](../services/analyzers/shared/README.md), [`shared/GHIDRA_PORT.md`](../services/analyzers/shared/GHIDRA_PORT.md), and the discovered no-return module documentation to describe the behavior and the limitation that deferred commands are not drained inside the new yield.

## Problems and Resolutions

- **Mutation counter comparison did not compile.** `AnalysisContext::MutationCounts` intentionally has no generated equality operator. Replaced whole-map comparison with an explicit comparison of all counter fields. The initial build session had expired before its final duration was available.
- **Synthetic reentry fixture did not create a function.** Its original address was inside executable memory but had no decodable instruction. Switched to the fixture's exported `body_overlap_owner` address; the callback event then exercised the queue yield as intended.
- **Trace names differ for a valid Ghidra phase mapping.** Native calls the priority-202 pass `Create Thunks Early`; Ghidra exposes its `CreateThunkAnalyzer` subclass as another `Subroutine References` callback. The existing comparator normalizes this name mapping, as well as the split native Shared Return and Function Start Search phases. This is a display/registration mapping, not an extra callback.
- **Many raw output rows differ even where semantic coverage matches.** Native records instruction starts and explicit fallthrough relations; Ghidra reports coarser code notifications and models sequential flow implicitly. Code-byte-range and explicit-edge multiset checks are therefore required alongside raw JSONL row comparison. Other output and candidate-decision mismatches remain unresolved.
- **Ghidra runtime isolation initially failed.** The paired runtime contained junctions into a different checkout; the full distribution build then failed at an optional wheel packaging step. The later source-dev oracle run used the isolated runtime and is the trace used here.

## Validation

Validation used only `test_analyzers_integration.exe`; **GTA 5 was not run**.

- `cmd /c "build.bat analyzer --test --gtest_filter=AnalyzerExecutionTraceTest.* > build\integration_trace_parity_focused_test.log 2>&1"` — failed in about 86 seconds because the synthetic fixture could not create a function at its original address. This run executed the trace suite and exposed the fixture error.
- `cmd /c "build.bat analyzer --test --gtest_filter=AnalyzerExecutionTraceTest.RunsHigherPriorityCallbacksInsideTheActiveAnalyzerAndTracesTheNesting > build\integration_trace_parity_nested_test.log 2>&1"` — passed in 13.6 seconds after the fixture correction. CTest started 33 test entries, while the GoogleTest filter selected the one matching case.
- `cmd /c "build.bat analyzer --test --gtest_filter=AnalyzerExecutionTraceTest.* > build\integration_trace_parity_trace_tests.log 2>&1"` — passed after rebuilding shared module dependents; the selected trace suite was then run directly to confirm **8/8 tests passed**. The CTest wrapper's 33 entries include executables for which the filter selects zero cases.
- `build\services\analyzers\non_returning_functions_discovered\analyzer_non_returning_functions_discovered_tests.exe` — **29/29 passed**, including priority registration, reentry, repair ordering, and flow-repair fixtures.
- `build\services\analyzers\subroutine_references\analyzer_subroutine_references_tests.exe` — **21/21 passed**, including early-thunk scheduling and flow-override reentry cases.
- `build\services\analyzers\shared\tests\analyzer_shared_function_body_tests.exe --gtest_filter=AnalyzerManagerSchedulingTest.*` — **7/7 passed**.
- `cmd /c "build.bat analyzer_cli > build\integration_trace_parity_cli_build.log 2>&1"` — passed in about 44 seconds.
- Native profile run using `differential_six_trace.json` — passed in 1.26 seconds. Summary: **342 functions, 10,947 instructions, 5,037 references, 72 strings, 340 data items**. Trace: `build/analyzer_trace_parity_20261028/native-priority-yield/run-1793202092223-0`.
- `python tests/ghidra_analysis_oracle/data/compare_analyzer_jsonl.py build/analyzer_trace_parity_20261028/native-priority-yield/run-1793202092223-0 ../ghidra-12.3-jsonl/build/analyzer_trace_parity_20261028/source-dev-command-parity-3/trace/run-1793199018428-0 --all-divergences --reference-edge-diff --code-range-diff` — completed in about 1 second and wrote `build/analyzer_trace_parity_20261028/compare-priority-yield.txt`. It reports **23 native / 23 Ghidra callbacks**, no callback-input divergence, and no divergence across **21 deferred function-creation commands**. The nested priority-202 callback now finishes before its parent discovered-no-return callback in both traces.
- Semantic checks in the same differential report: Disassemble Entry Points has matching **311 merged code ranges / 40,073 bytes** and **2,556 explicit reference edges**. Its raw event counts differ (native records 10,977 code-added items versus Ghidra 1,666); native additionally records sequential/fallthrough relations. Discovered No-Return's removed code-byte coverage matches at **24 merged ranges / 34 bytes**; explicit removed reference edges match, while native has extra fallthrough-reference rows. Ghidra also emits symbol changes at several entries that native does not currently mirror.
- `git diff --check` — passed; Git reported line-ending conversion warnings for modified CRLF/LF files, not whitespace errors.
- No full backend test suite was run: validation stayed focused on trace scheduling, discovered no-return, subroutine references, and the integration CLI. This matches the current parity task's narrow feedback loop.

## Performance and Process Reflection

The task report began at 08:51:50 UTC and this continuation finished at approximately 15:49 UTC, for roughly 6 hours 57 minutes of elapsed task wall time across context handoffs. The active work represented here was much shorter; exact resume time after the handoff was not available. Recorded build/test/run/comparison command waits in this continuation totaled about 3 minutes 30 seconds; editing and trace inspection were not separately timed. Specific command timings were: failed focused build/test about 86 seconds, corrected one-case build/test 13.6 seconds, later analyzer CLI build about 44 seconds, integration run 1.26 seconds, comparator about 1 second, trace-suite rebuild/test about 60 seconds, and focused native test executables together under 2 seconds. The broader analyzer wrapper rebuilt many dependents because the shared C++ module interface changed; that cost is expected for this dependency shape. The first Ghidra packaging attempt consumed 211 seconds and failed in an optional offline Python wheel step. No parallel agents, worktree conflicts, rebases, or duplicated edits occurred.

The fastest next loop is to keep the six-analyzer profile fixed, retain the current Ghidra trace, and rerun only the native CLI plus the comparator after a focused fixture. Keep separate comparisons for callback inputs, candidate decisions, mutation events, normalized reference edges, and code-byte coverage; raw event counts alone obscure equivalent range/edge state.

## Final Outcome

The native scheduler now reproduces the observed nested earlier-priority callback during discovered no-return flow repair. Focused trace, no-return, subroutine-reference, and manager scheduling tests pass. On the integration fixture, normalized callback order and inputs match across all 23 compared callbacks, and 21 deferred function-creation commands match.

**The overall parity task is not complete:** callback output/mutation traces still diverge, including symbol changes and analyzer-specific candidate decisions. Some differences are event granularity or native-only fallthrough representation, but they have not all been proven cosmetic. No GTA5 run, full backend test, or commit was made. Continue with the first remaining output divergence on this same integration fixture.

## Continuation Addendum — 2026-10-28 17:00 UTC

### Execution Timeline

- **16:xx UTC (resume time unavailable):** Resumed from the saved branch-queue comparison. Confirmed the latest native trace still had 23 analyzer callbacks, but its first discovered-no-return mutation-order mismatch remained.
- **16:xx UTC:** Ran the focused shared-function-body build/test after the flow-queue changes. The build took about 65 seconds; the selected `AnalysisContextFunctionCreationTest.*` cases then passed directly, 30/30 in 0.74 seconds.
- **16:xx UTC:** Re-read Ghidra 12.3 `EntryPointAnalyzer.doDisassembly()`, `DisassemblerQueue`, `Disassembler.endBlockOnCall()`, and the native entry-point seed loop. Found a likely structural source of the remaining order mismatch: Ghidra submits each phase's complete `AddressSet` to one disassembler invocation, while native currently calls `AnalysisContext::disassemble_flow(seed)` separately for every sorted seed and drains that seed's deferred CALL queue before advancing to the next seed.
- **17:00 UTC:** Updated shared and Disassemble Entry Points port/test documentation to describe the actual three deferred queue tiers and the per-seed limitation. `git diff --check` passed.

### Implementation Details

The native queue approximation remains in [`analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm): linear fall-through is traversed inline, then sorted BRANCH, CALL_FALLTHROUGH, and CALL sets are drained. The new fixture `ProcessesQueuedBranchDestinationsInAddressOrder` and [`test_external_entry_boundary.asm`](../services/analyzers/disassemble_entry_points/tests/data/test_external_entry_boundary.asm) validate one local branch-queue case. This change did not fix the integration NFR order mismatch; docs now state that limitation rather than implying full queue equivalence.

The initial phase-batching hypothesis was later disproved by closer source inspection. `Disassembler.disassemble(AddressSetView, ...)` iterates address ranges and invokes `disassemble(startAddr, ...)` for each range; each single-start call creates its own `DisassemblerQueue`. The native and Java sides therefore both process seed flows one at a time. A more plausible explanation for the integration event-order delta is that Ghidra parses instructions into an `InstructionSet`, then `CodeManager.addInstructions()` commits blocks in `InstructionSet` graph-iterator order, while native inserts each instruction as soon as it is decoded. The trace confirms this distinction: both sides decode call `0x14000753B` before `0x140007536`, but Ghidra publishes the reference mutation for `0x140007536` first; native publishes `0x14000753B` first. Discovered no-return preserves incoming-reference insertion order, so that upstream commit-order difference appears in its later `flow_changed` rows. This remains a hypothesis until reproduced with a small fixture.

Updated [`shared/README.md`](../services/analyzers/shared/README.md), [`shared/GHIDRA_PORT.md`](../services/analyzers/shared/GHIDRA_PORT.md), [`disassemble_entry_points/GHIDRA_PORT.md`](../services/analyzers/disassemble_entry_points/GHIDRA_PORT.md), and the entry-point fixture READMEs to document ordered BRANCH, CALL_FALLTHROUGH, and CALL tiers and the remaining per-seed gap.

### Problems and Resolutions

- **Queue-tier approximation did not improve the integration mismatch.** The local test proved that pending branch destinations are ordered as intended, but the full trace retained the same first NFR mutation difference. The later source inspection corrected the earlier phase-wide batching explanation: Ghidra processes each `AddressSet` range through a fresh single-seed disassembly call. The queue change stays covered as a local behavior; it is not claimed as an integration fix.
- **An initial log inspection used the parent worktree path and failed to locate the build log** (under one second). Repeated it from the analyzer worktree and confirmed the build/test passed.
- **A prior hypothesis to sort NFR callers by source address was disproved** by reading Ghidra's `ReferenceDBManager`/`RefListV0` iterator implementation: reference iteration preserves insertion order. Native now preserves that order; the remaining issue is upstream reference insertion order, not caller sorting.

### Validation

- `cmd /c "build.bat disassemble_entry_points --test > build\disassemble_entry_points_full_suite_after_trigger_fix.log 2>&1"` — passed; the directly invoked test executable reports **29/29**. The focused queue checks report **2/2**.
- `cmd /c "build.bat non_returning_functions_discovered --test > build\nfr_suite_after_flow_queue.log 2>&1"` — passed; the directly invoked test executable reports **29/29**.
- `cmd /c "build.bat shared_function_body --test --gtest_filter=AnalysisContextFunctionCreationTest.* > build\integration_trace_parity_shared_targeted.log 2>&1"` — passed; direct execution reports **30/30**.
- `cmd /c "build.bat analyzer_cli > build\integration_trace_parity_branch_queue_cli_build.log 2>&1"` — passed (about 42 seconds).
- Latest native integration trace: `build/analyzer_trace_parity_20261028/native-branch-queue/run-1793206564044-0`; report: `build/analyzer_trace_parity_20261028/compare-branch-queue.txt`. Ghidra reference trace: `../ghidra-12.3-jsonl/build/analyzer_trace_parity_20261028/source-dev-command-parity-3/trace/run-1793199018428-0`.
- The comparison reports **23 callbacks on both sides**. For Disassemble Entry Points, normalized code coverage is equal (**311 merged ranges, 40,073 bytes**) and explicit reference edges match (**2,556/2,556**); raw event segmentation differs (**10,977 native code rows vs 1,666 Ghidra**, with native fall-through rows modeled explicitly). For Discovered No-Return, removed code coverage matches (**24 merged ranges, 34 bytes**) and removed explicit reference edges match, but raw event order differs at `flow_changed` (`0x14000753B` native versus `0x140007536` Ghidra). A later Subroutine References candidate-observation discrepancy also remains.
- `git diff --check` — passed; only line-ending normalization warnings were emitted.
- No new Ghidra run, GTA 5 run, full backend suite, or commit was performed in this continuation.

### Performance and Process Reflection

From the report start at 08:51:50 UTC to 17:00:34 UTC, elapsed task wall time is **8 hours, 8 minutes, 44 seconds**, including context handoffs. The exact start of this continuation is unavailable. The measured focused shared build/test command waited about **65 seconds**; its direct 30-case run took **0.74 seconds**. Other focused test/build timings are listed above and in the previous validation section. There was one sub-second wrong-path log lookup. No full-suite or large-binary run was repeated. The failed assumption that NFR should sort by source address was corrected by checking the Java iterator contract; the subsequent phase-batching explanation was also disproved by reading the `AddressSet` overload. The next cycle should reproduce commit-order versus decode-order behavior on a small fixture, then rerun only the integration binary.

### Final Outcome

Current progress is **partial**. The 23 compared analyzer callbacks have matching inputs, early disassembly has matching normalized code/reference coverage, and the fixture's final 342 functions have exact oracle body ranges. Step-by-step trace parity is still incomplete: raw mutation batching and several analyzer decision records differ, and one discovered-no-return flow-change pair is ordered differently. The next concrete action is to reproduce the observed decode/commit ordering distinction with a small fixture before changing analysis behavior. GTA 5 remains out of scope, and no commit was made.

## Continuation Addendum — 2026-10-28 17:44 UTC

### Execution Timeline

- **17:44 UTC:** Answered the user's progress question with measured integration-fixture results: 23 selected callbacks, 10,977 decoded instructions in identical order, and exact final bodies for 342 functions, while clearly stating that strict step parity remains incomplete.
- **17:44 UTC:** Re-read the native profile, both invocation streams, the comparator's callback normalization, and Ghidra 12.3 `Disassembler`, `DisassemblerQueue`, `EntryPointAnalyzer`, `InstructionSet`, and `CodeManager` sources. This disproved the earlier phase-wide queue hypothesis and narrowed the event-order question to staged instruction-set commit order.
- **17:44 UTC:** Inspected the exact call-site records for `0x140007536` and `0x14000753B`. Java decodes `0x14000753B` first but publishes `0x140007536`'s reference row first; native decodes and publishes `0x14000753B` first.

### Implementation Details

No analyzer implementation changed in this continuation. Corrected the previous report's phase-batching hypothesis and recorded the remaining testable hypothesis. Ghidra's source path is [`Disassembler.java`](../ghidra-12.3-jsonl/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/disassemble/Disassembler.java), [`InstructionSet.java`](../ghidra-12.3-jsonl/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/InstructionSet.java), and [`CodeManager.java`](../ghidra-12.3-jsonl/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/CodeManager.java). Native flow scheduling and per-instruction insertion are in [`analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm), with the phase seed loop in [`disassemble_entry_points.cppm`](../services/analyzers/disassemble_entry_points/src/disassemble_entry_points.cppm).

The comparator canonicalizes native `Create Thunks Early` as Ghidra `Subroutine References` and native split Shared Return callbacks as Ghidra's combined callback. It excludes native lifecycle-only `analysis_ended` traces. Therefore the measured 23 callback pairs are the selected callbacks after the documented mappings, not the 59 raw native trace files; 36 lifecycle or disabled callback records are not part of that count.

### Problems and Resolutions

- **Earlier report claimed Ghidra performed a phase-wide seed batch.** The implementation actually converts the address set into sorted ranges, then calls the single-start overload for each range. Corrected the report and the next experiment; no code was changed based on the disproved claim.
- **Exact decode order does not imply exact ProgramDB mutation order.** Ghidra stages instructions in `InstructionSet` and commits blocks through its graph iterator. This is a plausible source of the observed call-reference insertion order, but has not yet been verified with a small fixture; treat it as a hypothesis, not a confirmed root cause.
- **One exploratory `rg` command failed due to a PowerShell quoting error** (under one second); reran it with valid quoting. No source or test command failed.

### Validation

- Re-read the existing native and Ghidra traces; no new analyzer run was performed. Relevant files: [`compare-six-streaming.txt`](../build/analyzer_trace_parity_20261028/instruction-order/compare-six-streaming.txt), native D.E.P detail trace `../build/analyzer_trace_parity_20261028/native-instruction-order/run-1793208892954-0/details/00000002_disassemble_entry_points.jsonl`, and the paired Ghidra detail trace under `../ghidra-12.3-jsonl/build/analyzer_trace_parity_20261028/instruction-order/ghidra-trace/run-1793209008168-0/details/00000002_disassemble_entry_points.jsonl`.
- Current measured comparator facts remain: 23/23 selected callback pairs, no callback-input divergence, 10,977/10,977 decode-order match, 40,073/40,073 normalized code bytes, 2,556/2,556 explicit reference edges, and 342/342 final functions with exact body ranges.
- No build or test was run because this continuation corrected a source-level hypothesis and inspected existing trace records only. No GTA 5 analysis or full backend suite was run.

### Performance and Process Reflection

This source-and-trace investigation took only a few minutes of the current turn; exact start time and per-command durations were not captured, so do not count it as a new measured build/test cycle. Work was serial, with no worktree conflicts. One command-line quoting retry cost under one second. The useful efficiency improvement was checking the overload implementation and native/Ghidra trace mapping before editing analyzer behavior; it prevented a phase-wide scheduling change based on a false premise. Next, build the smallest fixture that makes parse order differ from `InstructionSet` commit order and run only its focused test and Ghidra oracle.

### Final Outcome

Status remains **partial**. Final analysis artifacts are exact on this integration fixture, and the explicit decode order matches, but the event/decision trace is not yet step-identical. The strongest next hypothesis concerns Java's `InstructionSet` graph-ordered commit versus native's immediate per-instruction insertion; it needs a focused fixture before any fix. No code change, commit, GTA 5 run, or full test suite was performed in this continuation.

## Continuation Addendum — 2026-10-28 17:53 UTC

### Execution Timeline

- **17:47 UTC (approximate):** Followed the earliest reported callback difference into Ghidra 12.3 `CreateThunkAnalyzer` / `FunctionAnalyzer.added()`. Confirmed `addedCore()` returns `true` after a successful callback even when no mutation was published; its trace's `completed_with_changes` therefore did not mean the same thing as native's mutation-based completion label.
- **17:49 UTC (approximate):** Updated the JSONL comparator to canonicalize completed outcomes from published mutation counts, preserving `failed` and `cancelled`. Added focused unit coverage.
- **17:51 UTC (approximate):** Added a bounded multiset comparison for non-code/reference mutation rows. It separates actual per-callback entity changes from raw event row order; existing range and reference comparisons remain responsible for code and reference outputs.
- **17:53 UTC:** Ran the comparator against the existing matched six-analyzer traces and confirmed all semantic output families match callback by callback. The comparator continues to report the remaining raw event-order and diagnostic-decision differences.

### Implementation Details

Updated [`compare_analyzer_jsonl.py`](../tests/ghidra_analysis_oracle/data/compare_analyzer_jsonl.py) to:

- Normalize `completed_with_changes` / `completed_no_changes` using actual output mutation counts in both detail records and shared invocation records. Ghidra's analyzer boolean remains an API success value; the shared trace outcome now describes committed output changes.
- Compare non-code/reference mutations as a bounded multiset, retaining function names, external status, flow changes, symbol/data changes, and other semantic facts while ignoring record delivery order. The default retained distinct-key cap is 100,000; reaching it reports an incomplete comparison.

Added seven focused standard-library tests in [`test_compare_analyzer_jsonl.py`](../tests/ghidra_analysis_oracle/data/test_compare_analyzer_jsonl.py), covering outcome normalization, failure/cancellation preservation, sequence-insensitive entity mutation keys, semantic-field sensitivity, and delegated code/reference comparisons.

### Problems and Resolutions

- **Completion labels had different meanings across APIs.** Ghidra `FunctionAnalyzer.added()` returns `true` when its callback succeeds, while the native trace used output mutations to classify changes. The comparator now derives its shared completion label from published outputs. The original Ghidra callback result is not changed or represented as an analysis mutation.
- **Raw JSONL row alignment overstated per-invocation output differences.** Ghidra emits code changes in `InstructionSet` blocks, while native emits instruction-level changes; function and flow events also arrive in different raw order. Added an order-independent comparison for the non-code/reference mutation families while retaining the raw first-difference report and the specialized range/edge comparisons.
- **The first comparator test run failed immediately with a Python f-string syntax error** (under one second). Rewrote the formatting expression into a local details dictionary; subsequent tests and comparator execution passed their intended checks.

### Validation

- `python tests\ghidra_analysis_oracle\data\test_compare_analyzer_jsonl.py` — **7/7 passed**.
- Ran the matched six-analyzer comparator with `--all-divergences --reference-edge-diff --code-range-diff`; report: [`compare-six-semantic-output.txt`](../build/analyzer_trace_parity_20261028/instruction-order/compare-six-semantic-output.txt). The command exits 1 because raw mutation order and candidate-decision diagnostics still diverge; this is expected and remains visible.
- On those existing traces, all **23/23** selected analyzer callback inputs match, decoded instruction order matches **10,977/10,977**, and all deferred function-creation commands match **21/21**. For every callback, code ranges, explicit reference-edge multisets, and the new non-code mutation multiset match; there are no semantic mutation-set mismatches. No native or Ghidra analysis was rerun in this continuation.
- `git diff --check` — passed; Git printed existing LF-to-CRLF working-copy warnings only.

### Performance and Process Reflection

From the preceding report update at 17:44 UTC to this update at 17:53 UTC is approximately **9 minutes**. This continuation was source inspection and Python comparator work; no native build, Ghidra build, or analyzer run was needed. The focused Python test completed in under one second. The comparator completed in about one second on the stored integration traces. One syntax-error retry also cost under one second. Work was serial with no worktree conflict. The main efficiency improvement was checking the original Java return contract before treating `completed_with_changes` as an analyzer-output mismatch.

### Final Outcome

Progress is stronger but the goal remains **partial**. On this integration fixture, selected callback order, normalized callback inputs, deferred function-creation commands, decoded-instruction order, and per-callback semantic mutation sets all match. Strict raw trace parity is still incomplete: mutation row order/granularity differs and candidate-decision diagnostics are not aligned across all phases. No analyzer implementation was changed, and the next work should determine which remaining differences reflect actual decisions versus instrumentation coverage, then fix only confirmed behavior differences. No GTA 5 run or commit was made.

## Continuation Addendum — 2026-10-28 17:56 UTC

### Execution Timeline

- **17:54 UTC:** Answered the user's progress check with the latest matched-run measurements and clarified that semantic parity is strong while raw step/diagnostic parity remains incomplete.
- **17:55 UTC:** Compared `Disassemble Entry Points` native and Ghidra decision records by entry address and reason. Confirmed that 40 native `entry_already_defined_before_seed_disassembly` addresses exactly match Ghidra's 40 `entry_point_seed_decision` skipped addresses, despite their different record types.
- **17:56 UTC:** Inspected the Ghidra 12.3 `EntryPointAnalyzer` trace call sites. Its 254 native placeholder-body-rebuild decisions have no directly equivalent Ghidra per-function candidate trace; Ghidra calls `CreateFunctionCmd.fixupFunctionBody` without recording that decision through the differential candidate recorder. This is currently a tracing-coverage mismatch, not evidence of a changed final body.

### Implementation Details

No implementation changed. Current evidence from the paired D.E.P callback detail files:

- Native records **327** function-candidate decisions; Ghidra records **189** function-candidate decisions plus **92** separate entry-point seed decisions.
- Native's 40 unique “already defined before seed disassembly” addresses match Ghidra's corresponding 40 seed-skip addresses exactly.
- Native has **254** unique `provider_placeholder_body_rebuilt` entries. Ghidra's [`EntryPointAnalyzer.java`](../ghidra-12.3-jsonl/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java) invokes body fixup at the end of the analyzer but does not record a matching per-entry candidate-decision record there.
- The remaining Ghidra candidate records are 175 non-external rejections, 6 scheduled external entries, 6 observed function creations, and 2 already-owned rejections. These are retained as an explicit unmatched trace-coverage category until their native phase mapping is demonstrated; they are not silently discarded by the comparator.

This narrows the apparent decision-count gap: at least the 40 address-level skip decisions are the same action with different trace record types, while body-fixup logging is absent on the Ghidra side. It does **not** establish that every remaining decision is merely cosmetic, so step parity remains partial.

### Problems and Resolutions

- **A POSIX `python <<'PY'` snippet was run under PowerShell.** PowerShell rejected the heredoc syntax (the command call took about 10.4 seconds); reran the comparison using a PowerShell here-string piped to Python.
- **An initial Ghidra source lookup used the wrong package path.** The corrected path is under `core/disassembler/EntryPointAnalyzer.java`; the retry succeeded in under one second.
- **Decision totals appeared to imply a large algorithm mismatch.** Address-level comparison showed the 40 “already defined” skip decisions align exactly, and source inspection exposed differing record categories and absent Java per-body-fixup logging. Kept these as trace coverage differences rather than claiming a code fix or hiding the raw divergence.

### Validation

- Read-only comparison of the existing native D.E.P JSONL detail `../build/analyzer_trace_parity_20261028/native-instruction-order/run-1793208892954-0/details/00000002_disassemble_entry_points.jsonl` and Ghidra detail `../ghidra-12.3-jsonl/build/analyzer_trace_parity_20261028/instruction-order/ghidra-trace/run-1793209008168-0/details/00000002_disassemble_entry_points.jsonl` found the **40/40 address intersection** described above.
- Inspected Ghidra `EntryPointAnalyzer.java` around `CreateFunctionCmd.fixupFunctionBody` and the candidate-recording loop; no new build, test, analyzer run, or comparator run was needed.
- Existing broader matched-run validation remains the latest quantitative baseline: 23/23 selected callbacks and inputs match; 21/21 deferred creation commands match; decoded instruction order matches 10,977/10,977; code coverage matches 40,073/40,073 bytes; explicit reference edges match 2,556/2,556; and final function body ranges match for 342/342 functions.
- A mistaken-path source lookup failed and was corrected immediately. No test or build failure occurred in this addendum.

### Performance and Process Reflection

This continuation took approximately **3 minutes** from the previous 17:53 UTC update to 17:56 UTC. Time was spent on trace/source inspection; **0 seconds** were spent waiting for builds or tests because none were run. The PowerShell/POSIX heredoc mismatch cost about 10.4 seconds; the wrong source path cost under one second. Work was serial with no worktree contention. Filtering by record type and joining by address quickly separated a provable one-to-one decision mapping from categories still requiring investigation; future comparisons should normalize category names only after verifying their address and reason semantics.

### Final Outcome

Progress is **partial**. Semantic callback outputs remain fully matched on the stored integration fixture, and the 40 skip decisions now have a demonstrated address-for-address mapping across trace record types. The remaining gap is still real at the strict trace level: Ghidra and native record different decision categories, and raw mutation ordering/granularity differs. No implementation was changed, no GTA 5 run was made, and no commit was created.

## Continuation Addendum - 2026-10-28 18:21 UTC

### Execution Timeline

- **18:19 UTC:** Responded to the progress check with the current parity measurements and clarified that semantic parity is stronger than exact event-by-event parity.
- **18:19-18:21 UTC:** Rechecked the priority-202 callback inputs and the corresponding Non-Returning Functions - Discovered mutation records around source address 0x140007550.

### Implementation Details

No code changed in this continuation. The trace confirms a specific unresolved callback-decision divergence:

- Native and Ghidra priority-202 callbacks both receive the same 32 code_added addresses, including 0x140007550.
- Native records no call-candidate decision for source 0x140007550; Ghidra records 0x140007550 -> 0x140002B38 as an observed unconditional call.
- Earlier Disassemble Entry Points records show the native call reference at that source and target was created.
- The later discovered-no-return callback records flow changes at 0x140007550 in both runs. Native records removal of the call and fallthrough references and removes the instruction bytes in split ranges; Ghidra records removal of the call reference and a coalesced code range covering 0x14000754F-0x140007556.

These facts narrow the investigation to callback-time program state and event-delivery ordering. They do not yet establish why the native callback omits the candidate: per-invocation detail sequence numbers are local to each file, so they cannot prove a cross-file mutation order by themselves.

### Problems and Resolutions

- The first trace lookup used a guessed detail filename and missed the native file because its sanitized analyzer name contains extra underscores. Listed the run directory and reopened the actual file.
- A broad search across the analyzer tree emitted excessive output. Repeated it against the single native implementation and the corresponding Ghidra Java source.
- No root cause or behavior change is claimed yet; callback-time reference availability must be instrumented or demonstrated with a focused fixture before editing analysis logic.

### Validation

- Read-only inspection of the stored native and Ghidra JSONL traces confirmed that the priority-202 input address sets both contain 0x140007550 (32 addresses each).
- Read-only inspection confirmed the one-sided candidate decision and the later no-return repair mutations described above.
- No build, test, new analyzer run, GTA 5 run, or commit was performed in this status continuation. The latest focused test outcomes remain as recorded above; the broader Shared Return suite previously had three failing tests and must be rerun after the next relevant code change.

### Performance and Process Reflection

Approximately 25 minutes elapsed from the previous report addendum to this update; the current trace/source inspection itself took about 2 minutes, with no build/test wait. One wrong trace filename and one overly broad search cost under a minute combined. Work was serial, with no worktree contention. Filtering immediately on invocation id and source address provided stronger evidence than comparing aggregate candidate counts. Next, add or use trace fields that capture callback-entry reference/instruction availability, then reproduce this source-level case in a small fixture before changing analyzer logic.

### Final Outcome

The overall task remains in progress. Semantic results on the matched integration fixture still align strongly, but strict step parity is not achieved. The 0x140007550 callback-time candidate difference is now precisely localized, with the callback inputs proven equal; its runtime-state cause remains unverified. No GTA 5 run or commit was made.

## Continuation Addendum - 2026-10-28 19:07 UTC

### Execution Timeline

- **18:22-18:30 UTC (estimated):** Added an earlier-priority analyzer yield after discovered no-return call-flow changes but before flow-damage cleanup. Added a focused regression that asserts the callback sees the candidate instruction and call reference before repair removes them.
- **18:30 UTC:** Ran the new regression before the implementation change; it failed as intended because the callback observed the candidate after removal. Implemented the new yield and reran the same focused test successfully.
- **18:31 UTC:** Ran the full discovered no-return analyzer test executable; all 30 tests passed.
- **18:32-18:33 UTC:** Built `analyzer_cli` explicitly. The earlier `build.bat analyzer --test` invocation had not relinked the standalone CLI, so its first post-change trace was stale and excluded from evidence.
- **18:34 UTC:** Re-ran the six-analyzer integration profile with the rebuilt CLI and compared its trace to the saved Ghidra 12.3 trace. Updated module port notes and this report with the verified callback boundary and remaining limitations.
- **19:07 UTC:** Answered the user's progress check after reviewing the latest comparator output and worktree state.

### Implementation Details

- [`services/analyzers/non_returning_functions_discovered/src/non_returning_functions_discovered.cppm`](../services/analyzers/non_returning_functions_discovered/src/non_returning_functions_discovered.cppm) now calls `yield_to_higher_priority_analyzers()` after no-return call-flow overrides and evidence reconciliation, but before building and clearing unreachable flow-damage paths. This matches the intermediate Listing state that the higher-priority function callback consumes in the Ghidra run.
- [`services/analyzers/non_returning_functions_discovered/tests/non_returning_functions_discovered_tests.cppm`](../services/analyzers/non_returning_functions_discovered/tests/non_returning_functions_discovered_tests.cppm) adds `ReentersAfterCallFlowChangesBeforeNoReturnFlowRepair`. Its observer captures its first invocation and checks both that the candidate instruction and call reference are still present then, and that the native repair eventually removes the instruction.
- Updated [`services/analyzers/non_returning_functions_discovered/GHIDRA_PORT.md`](../services/analyzers/non_returning_functions_discovered/GHIDRA_PORT.md) and [`README.md`](../services/analyzers/non_returning_functions_discovered/README.md) to state the newly matched intermediate phase and its remaining scheduler limitation.

### Problems and Resolutions

- **The focused regression initially failed.** That was the intended red phase: the earlier-priority observer ran only after the discovered analyzer had already removed the call's Listing instruction/reference. Yielding after flow overrides and before cleanup fixed the observed phase ordering.
- **The first post-change integration command used a stale standalone CLI.** `build.bat analyzer --test` rebuilt analyzer libraries and test targets but did not relink `analyzer_cli`; that run is not used as validation. Explicitly ran `build.bat analyzer_cli` and generated a fresh trace.
- **The full comparator still exits 1.** The remaining differences include D.E.P candidate diagnostic categories/counts (native 327 vs Ghidra 189 comparable candidates in the first callback, with some decisions logged in different categories), Function Start Search reason/category coverage, and later Subroutine References `changed_source_has_no_outgoing_references` diagnostics. These are not hidden or reclassified as fixed; strict per-step parity remains incomplete.
- **A PowerShell command used `&&`, unsupported by the installed Windows PowerShell.** Reissued the independent checks as separate commands; no source state was affected.

### Validation

- Red check before the change: `build.bat analyzer --test --gtest_filter=AnalyzerPipelineTest.ReentersAfterCallFlowChangesBeforeNoReturnFlowRepair` failed on the missing pre-repair visibility, as expected (about **9.8 s**).
- Green focused check after the change: same command passed; CTest reported 100% of selected wrappers passed, and the build/test command took about **22.7 s**.
- Direct discovered-no-return suite: `build/services/analyzers/non_returning_functions_discovered/analyzer_non_returning_functions_discovered_tests.exe` — **30/30 passed**, about **0.65 s**.
- CLI relink: `build.bat analyzer_cli` succeeded in about **38.9 s**; existing MSVC C4251/C4996 warnings remain.
- Fresh integration run: `services/analyzers/tests/data/test_analyzers_integration.exe` with `services/analyzers/tests/cli/differential_six_trace.json`, `--no-oracle --no-telemetry`, and phase cache disabled. Trace: [`run-1793214409901-0`](../build/analyzer_trace_parity_20261029/pre-repair-yield-native-rebuilt/run-1793214409901-0/). It completed in about **1.02 s** with **342 functions, 10,947 instructions, 5,037 references, and 72 strings**.
- Fresh comparison report: [`pre-repair-yield-rebuilt-compare.txt`](../build/analyzer_trace_parity_20261029/pre-repair-yield-rebuilt-compare.txt); compared against saved Ghidra trace [`run-1793209008168-0`](../ghidra-12.3-jsonl/build/analyzer_trace_parity_20261028/instruction-order/ghidra-trace/run-1793209008168-0/). Both sides have **23 callbacks**. The discovered-no-return callback at invocation position 4 now matches **35/35 comparable decisions in order**. The earlier Ghidra-only `0x140007550 -> 0x140002B38` call decision is now in native `Create Thunks Early` invocation 5 with the call still present. The comparison still exits 1 for other remaining trace differences.
- `git diff --check` passed; Git emitted only the existing LF-to-CRLF working-copy warnings. The initial status command using `&&` failed at PowerShell parsing and was immediately retried with separate commands.

### Performance and Process Reflection

From the prior addendum at 18:21 UTC to this update at 19:07 UTC, about **46 minutes** elapsed. Approximate active work was 8 minutes on implementation and fixture setup, 7 minutes building/testing, 2 minutes on the fresh integration/comparison, and about 29 minutes in gaps and follow-up/status communication; these split times are estimates from tool timestamps. The focused test was run twice (one intended red, one green); the discovered-no-return suite ran once; the CLI build ran once; the integration binary ran once after relinking. No full backend suite, Ghidra rerun, or GTA 5 run was done because the focused fixture exposed the precise phase boundary and an existing saved Ghidra trace provided the needed oracle state. One stale CLI run and one unsupported PowerShell separator cost approximately 1-2 minutes combined. Work was serial with no worktree conflict. Next iterations should select one still-mismatched analyzer stage and compare normalized decision keys before changing behavior; every claimed phase fix should have a fixture that proves the intermediate state.

### Final Outcome

The integration-trace parity goal remains **in progress**. A concrete callback-time mismatch around `0x140007550` is resolved, and the two discovered-no-return callback decision sets match exactly for the checked invocation. Final integration entity totals remain unchanged. However, the complete six-analyzer step trace still has unmatched diagnostics and category/order differences, so overall step-by-step similarity is not yet high enough to call complete. No GTA 5 run and no commit were made.

## Continuation Addendum - 2026-10-28 19:11 UTC

### Execution Timeline

- **19:08 UTC:** Re-examined the large `Subroutine References` decision-count difference rather than treating all native-only trace records as algorithm decisions.
- **19:09 UTC:** Confirmed that 8,397 native `changed_source_has_no_outgoing_references` rows and 940 `call_instruction_reference_kind_is_not_call` rows are explanatory diagnostics. After separating them, the actual comparable decision sequence is exactly 1,015/1,015 in the same order as Ghidra.
- **19:10 UTC:** Updated the comparator classification and added a regression test ensuring those no-outgoing-reference records remain in JSONL but do not count as Ghidra-comparable decisions.
- **19:11 UTC:** Reran the comparator and all 13 comparator tests; reviewed the still-unmatched Function Start Search and Disassemble Entry Points decision categories.

### Implementation Details

- [`tests/ghidra_analysis_oracle/data/compare_analyzer_jsonl.py`](../tests/ghidra_analysis_oracle/data/compare_analyzer_jsonl.py) now classifies `changed_source_has_no_outgoing_references` as a native-only explanatory diagnostic, alongside the non-call reference diagnostic. The row remains untouched in native JSONL, and the comparator prints its per-callback diagnostic count separately.
- [`tests/ghidra_analysis_oracle/data/test_compare_analyzer_jsonl.py`](../tests/ghidra_analysis_oracle/data/test_compare_analyzer_jsonl.py) adds a unit test that verifies this diagnostic is preserved in the diagnostic counter and excluded from the comparable decision sequence.
- Inspection of the remaining Function Start Search mismatch found the same **118/118 pattern-hit addresses** on both sides. Native then logs 117 function-creation requests followed by 117 existing-function rejections, plus one accepted existing-function action; Ghidra records 118 `instruction_already_in_function_body` rejections. The later native function-constrained callback logs 118 deferred candidates while the Ghidra trace has no comparable decision rows. This is now the next decision-trace area to inspect; no Function Start Search implementation change was made in this addendum.

### Problems and Resolutions

- **The first comparator unit-test run failed with `NameError: Counter is not defined`** (under one second). Replaced the assertion with `dict(decisions) == {}`; the focused suite then passed.
- **The previous comparator report made the Subroutine References gap look like 8,397 extra algorithm decisions.** Directly counted candidate reasons and compared addresses/order, establishing that these are explanatory rows for changed sources without outgoing references. The comparator now separates them without deleting trace evidence. This changes the interpretation of the earlier report: Subroutine References has matching comparable decisions, while its extra explanations remain visible as native-only diagnostics.
- **The overall comparator still exits 1.** Remaining comparable decision differences include initial D.E.P category/coverage, native-only function-creation lifecycle facts in an early discovered-no-return callback, and Function Start Search lifecycle decisions. The current report still correctly flags these areas for follow-up.

### Validation

- `python tests\ghidra_analysis_oracle\data\test_compare_analyzer_jsonl.py` — **13/13 passed** in about **0.3 s**. The first attempt failed due to the missing `Counter` import and was rerun successfully after the test-only correction.
- Recompared the saved native and Ghidra six-analyzer traces with `--all-divergences --reference-edge-diff --code-range-diff`; report: [`pre-repair-yield-rebuilt-compare-classified.txt`](../build/analyzer_trace_parity_20261029/pre-repair-yield-rebuilt-compare-classified.txt). Comparator exit remains **1** because other decision categories still differ.
- At the Subroutine References callback, comparable decisions now match **1,015/1,015 in order**. The report separately shows native-only diagnostic counts: 940 non-call reference explanations and 8,397 no-outgoing-reference explanations.
- For the primary Function Start Search callback, pattern-hit addresses match **118/118**. Decision/result lifecycle traces remain structurally different and are not currently normalized away.
- `git diff --check` passed with only the worktree's existing LF-to-CRLF warnings. No C++ build, C++ analyzer test, new native analyzer run, Ghidra rerun, GTA 5 run, or commit was performed for this comparator-only correction.

### Performance and Process Reflection

From the 19:07 UTC progress checkpoint to this addendum is about **4 minutes**. Approximately 2 minutes went to parsing the existing traces and comparing decision keys, under 1 minute to the comparator/test edit, and under 1 second to the Python tests and comparator rerun; the split is estimated from tool timestamps. One unit-test attempt failed and was corrected immediately. No expensive analyzer run was needed because all evidence came from the already-matched integration trace. The useful efficiency improvement was separating true decision records from explanatory instrumentation before changing analyzer behavior.

### Final Outcome

The current evidence is better than the raw comparator's earlier summary suggested: callback order/count remains **23/23**, the checked no-return callback is **35/35**, Subroutine References comparable decisions are **1,015/1,015 ordered**, and Function Start Search pattern-hit addresses are **118/118**. Step-by-step parity is still **partial**, not complete: D.E.P diagnostic categories and the Function Start Search request/rejection/deferred lifecycle still differ, plus one early no-return callback has native-only lifecycle records despite matching mutation multisets. No analyzer implementation was changed in this addendum, and no commit was made.

## Continuation Addendum - 2026-10-28 19:38 UTC

### Execution Timeline

- **19:26 UTC:** Rebuilt `analyzer_cli`, generated a new native six-analyzer trace on `test_analyzers_integration.exe`, and compared it against the saved Ghidra 12.3 trace. This confirmed the previous Function Start Search order fix but showed one later `Function Start Search In Functions` callback still emitted a native-only rejection at `0x14000B440`.
- **19:28-19:30 UTC:** Compared that callback's input and detail JSONL with `FunctionStartFuncAnalyzer.java` and `FunctionStartAnalyzer.FunctionStartAction.checkPreRequisites()`. Native replayed all retained `validcode="function"` candidates, while Ghidra's `PreFunctionMatch` property map retains only actions that earlier failed because the exact function entry was absent.
- **19:30-19:32 UTC:** Added a retained per-candidate pre-function-match flag and two regressions: already-existing functions are not replayed; a candidate that first failed the missing-function prerequisite is reconsidered after its function is created.
- **19:32-19:34 UTC:** The first broad `build.bat analyzer --test --gtest_filter=...` run failed because the new regression expected one ordinary-phase decision but the real action emits two (body-boundary rejection and existing-function action). Corrected the test expectation, then the module-focused filtered run passed.
- **19:34-19:36 UTC:** Relinked `analyzer_cli`, ran a fresh native integration analysis, and compared its JSONL to the saved Ghidra trace. Function Start Search's final extra decision disappeared; the matched decision callbacks improved from **20/23 to 21/23**.
- **19:36-19:38 UTC:** Ran the complete Function Start Search executable and comparator unit tests. Investigated the remaining Disassemble Entry Points trace difference by grouping raw decision reasons and comparing the addresses against the Java 12.3 trace.

### Implementation Details

- [`services/analyzers/shared/src/analyzer_types.cppm`](../services/analyzers/shared/src/analyzer_types.cppm) adds `FunctionStartProperties::pending_existing_function_match`, the native equivalent of Ghidra's pre-function-match breadcrumb.
- [`services/analyzers/shared/src/analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm) adds a bounded setter for this flag on an already-retained candidate. The flag is one boolean per candidate, stored inside the existing candidate property map.
- [`services/analyzers/function_start_search/src/function_start_search.cppm`](../services/analyzers/function_start_search/src/function_start_search.cppm) sets the breadcrumb only when ordinary candidate validation fails with `valid_code_requires_existing_function_entry`. The function-constrained phase now skips candidates with no such breadcrumb and clears it when the exact function is available, before applying the action.
- [`services/analyzers/function_start_search/tests/function_start_search_tests.cppm`](../services/analyzers/function_start_search/tests/function_start_search_tests.cppm) adds `DoesNotRecheckExistingFunctionCandidateWithoutMissingFunctionBreadcrumb` and changes `AppliesPatternLabelToExistingFunction` to create its breadcrumb through the ordinary phase before testing the retry.
- Updated [`services/analyzers/function_start_search/README.md`](../services/analyzers/function_start_search/README.md), [`GHIDRA_PORT.md`](../services/analyzers/function_start_search/GHIDRA_PORT.md), and the shared module docs to describe the new state and the remaining callback-set limitation.
- The latest D.E.P raw trace analysis shows that all **183 unique Ghidra candidate addresses** are present in the native trace, but their recorded step categories differ. On **175 shared addresses**, Ghidra records `entry_is_not_external` during dummy-function disassembly while native records `provider_placeholder_body_rebuilt` later. Six external entries also have corresponding but differently named scheduled/created decisions. Native records 98 additional unique addresses, mostly from predecoded seeds and repaired one-byte placeholders. D.E.P function/code mutation multisets and instruction decode order still match; these decision rows need phase-aware instrumentation/source comparison rather than being called output mismatches.

### Problems and Resolutions

- **The first regression assertion encoded an incorrect expected count.** It expected one ordinary-phase decision, but when an existing function already has a decoded instruction, Ghidra-compatible tracing reports both the rejected duplicate boundary and the existing-function action. Updating the expectation to two fixed the test; the implementation was not changed to suppress either valid event.
- **The remaining D.E.P callback still has a large decision-count difference (327 native vs 189 Ghidra).** Raw output comparison shows this is concentrated in phase/category instrumentation: placeholder body repair is recorded on the native side after rebuilding, whereas Ghidra records its earlier non-external decision while disassembling missing-entry placeholders. The function mutation multiset remains 274/274, code byte-range additions/removals are 0/0, and ordered decoded-instruction counts are 10,977/10,977. This is not yet resolved as a step trace difference.
- **One earlier Discovered No-Return callback still has two native-only lifecycle decisions at `0x140001340`.** Its callback output mutation multiset remains 63/63 with 62/62 distinct rows. The difference is currently isolated to decision/event reporting; it remains under investigation.

### Validation

- `build.bat analyzer --test --gtest_filter=FunctionStartSearchAnalyzerTest.DoesNotRecheckExistingFunctionCandidateWithoutMissingFunctionBreadcrumb:FunctionStartSearchAnalyzerTest.AppliesPatternLabelToExistingFunction` — **failed once** after about **106 seconds**; the filter selected the desired FSS cases, but the broad analyzer wrapper rebuilt 240 targets and dispatched 33 CTest executables. Thirty-two wrappers passed and the FSS assertion failed on its mistaken expected decision count.
- `build.bat function_start_search --test --gtest_filter=FunctionStartSearchAnalyzerTest.DoesNotRecheckExistingFunctionCandidateWithoutMissingFunctionBreadcrumb:FunctionStartSearchAnalyzerTest.AppliesPatternLabelToExistingFunction` — passed, about **10.4 seconds**.
- `build/services/analyzers/function_start_search/analyzer_function_start_search_tests.exe --gtest_brief=1` — **10/10 passed**, about **0.24 seconds**.
- `build.bat analyzer_cli` — succeeded in about **49.7 seconds**; existing MSVC C4251/C4996 warnings remain.
- Fresh integration CLI run — succeeded in about **0.7 seconds**: **342 functions, 10,947 instructions, 5,037 references, and 72 strings**. New trace: [`run-1793216086291-0`](../build/analyzer_trace_parity_20261029/fss-pending-breadcrumb-rerun/native-trace/run-1793216086291-0/).
- Fresh comparator report: [`native-vs-ghidra.txt`](../build/analyzer_trace_parity_20261029/fss-pending-breadcrumb-rerun/native-vs-ghidra.txt). Comparator exit remains **1**. It aligns **23/23 callbacks**; **21/23** callback decision sets match in order. The FSS In Functions callback now has 0/0 decisions; primary FSS is 236/236 ordered; Subroutine References is 1,015/1,015 ordered; the checked Discovered No-Return callback is 35/35 ordered. Deferred function creation inputs remain **21/21**.
- `python tests/ghidra_analysis_oracle/data/test_compare_analyzer_jsonl.py` — **14/14 passed**, about **0.03 seconds**.
- `git diff --check` passed after the source and documentation edits; Git emitted only the worktree's existing LF-to-CRLF warnings. No full backend suite, fresh Ghidra analysis, or GTA 5 run was performed.

### Performance and Process Reflection

From the 19:11 UTC addendum to 19:38 UTC, about **27 minutes** elapsed. The FSS-specific diagnosis took an estimated 3 minutes; the broad analyzer build/test wrapper consumed about 106 seconds and surfaced a test-expectation mistake; the module-focused build/test took about 10 seconds; CLI relink took about 50 seconds; the fixture analysis and comparison each took under 2 seconds. The rest was source/trace inspection, documentation, and progress reporting. The broad root test mode was unnecessarily expensive for two focused FSS regressions; the module mode should be preferred. There was no worktree contention or duplicated work. The first trace comparison exposed a real retained-candidate reprocessing issue, and the next useful improvement is to compare phase-level D.E.P steps rather than only flattening all candidate decisions into one callback list.

### Final Outcome

The trace-parity effort remains in progress. One FSS callback mismatch was fixed against Ghidra's `PreFunctionMatch` behavior and covered by local tests; callback decision parity improved from **20/23 to 21/23**. The current run is not fully equivalent: the initial D.E.P decision trace and one early discovered-no-return decision trace still differ, although the D.E.P mutation/decode results and the NFR mutation multiset match. No GTA 5 analysis or commit was made.

## Continuation Addendum - 2026-10-28 19:44 UTC

### Execution Timeline

- **19:40 UTC:** Re-read the saved comparator output and verified the current worktree and trace paths. No source or fixture changes were made.
- **19:42 UTC:** Inspected native and Ghidra D.E.P trace records at `0x140001000` and `0x1400010C0` to separate seed-discovery/validation events from later candidate lifecycle decisions.
- **19:44 UTC:** Inspected the discovered-no-return trace at `0x140001340` and confirmed that its native-only candidate lifecycle rows accompany function mutations also present in Ghidra's trace.

### Implementation Details

- The current integration run still compares **23/23 analyzer callbacks**, with **21/23 callback decision sets matching in order**. Primary FSS remains **236/236**, Subroutine References **1,015/1,015**, and the checked discovered-no-return callback **35/35**.
- At D.E.P seed `0x140001000`, Ghidra records a discovery event (`code_label_in_new_memory`) and one validation skip (`entry_already_defined_before_seed_disassembly`). Native records the same decoded instruction/reference effects but records the predecoded rejection twice in later candidate-processing phases. At `0x1400010C0`, Ghidra records discovery, pseudo-subroutine validation, scheduling, and creation; native records the corresponding decoded effects and function creation using different lifecycle event names.
- At discovered-NFR entry `0x140001340`, native records `function_creation_requested` and `function_body_committed`; Ghidra's saved trace has no corresponding candidate-decision rows, but both sides contain the function/symbol mutations. This specific mismatch is currently instrumentation coverage, not evidence of a different final analyzer effect.
- D.E.P still has **327 native vs 189 Ghidra** comparable candidate-decision rows. Its code byte ranges, decoded instruction order, non-code/reference mutations, and deferred function-creation commands match. The unresolved work is phase-aligned tracing and checking whether the event timing differences hide any real decision-order behavior difference.

### Problems and Resolutions

- **The callback-level 21/23 score can overstate process parity.** Inspection confirmed that one remaining callback has missing/categorized-differently lifecycle trace events even where mutations match. The status should therefore be reported as strong output parity on the fixture but incomplete step-trace parity; no event categories were suppressed to improve the score.

### Validation

- Read-only inspection commands: `Get-Content ...native-vs-ghidra.txt`, targeted PowerShell JSONL filtering for D.E.P addresses and discovered-NFR address, and `rg` against native and Ghidra source locations. All completed successfully.
- No build, test, fresh native run, or fresh Ghidra run was performed in this status/investigation pass; the last validated run remains native trace `run-1793216086291-0` compared to saved Ghidra trace `run-1793209008168-0`.

### Performance and Process Reflection

This status pass took about **6 minutes** from the 19:38 UTC update to this report entry. It consisted of targeted trace/source inspection; no build/test wait occurred. One initially guessed native NFR filename did not exist because the logger normalizes the analyzer name to triple underscores; listing the run's detail directory resolved it immediately. The next efficient step is to improve phase coverage in D.E.P traces and compare those explicit phase events, rather than flattening seed validation and post-repair candidate events into one list.

### Final Outcome

The broader parity task remains in progress. Current evidence supports exact D.E.P output/decode effects and matching NFR mutations for the inspected callbacks, but not exact step sequence. The outstanding trace differences are D.E.P decision category/phase alignment and missing Ghidra candidate lifecycle rows for discovered NFR; no new correctness fix is claimed in this pass.

## Continuation Addendum - 2026-10-28 20:03 UTC

### Execution Timeline

- **19:44-19:52 UTC (estimated):** Updated D.E.P's registered trigger set to match Ghidra's `memory_added` trigger and excluded external address-space range anchors from PE code seeds. Added a focused regression for the external range boundary.
- **19:52 UTC:** Re-ran the focused D.E.P tests. The earlier build session handle had expired, so the exact command was rerun; it completed successfully in 3.1 seconds.
- **19:53-19:54 UTC:** Rebuilt `analyzer_cli`; the build completed successfully after 43 seconds across the command's initial wait and one continuation. Existing compiler warnings were emitted.
- **19:55 UTC:** Ran a fresh native six-analyzer integration trace, producing 59 native callback records and the aggregate benchmark summary.
- **19:56-20:03 UTC:** Compared that trace with the fresh Ghidra 12.3 trace generated after adding Java-side D.E.P placeholder-repair events. Ran the comparator across all paired callbacks and classified the remaining mismatches.

### Implementation Details

- [`services/analyzers/disassemble_entry_points/src/disassemble_entry_points.cppm`](../services/analyzers/disassemble_entry_points/src/disassemble_entry_points.cppm) now advertises only `memory_added`, matching Ghidra's registered callback trigger. The analyzer also ignores an event point when it is merely the start of an external address-space range, unless PE metadata explicitly marks that address as a seed.
- [`services/analyzers/disassemble_entry_points/tests/disassemble_entry_points_tests.cppm`](../services/analyzers/disassemble_entry_points/tests/disassemble_entry_points_tests.cppm) covers the external range anchor and the `memory_added`-only trigger declaration.
- A fresh Ghidra trace includes the new `fixDummyFunctionBodies` candidate records from the Java-side D.E.P instrumentation. Native trace: [`run-1793217718508-0`](../build/analyzer_trace_parity_20261029/trigger-alignment/native-trace/run-1793217718508-0/). Ghidra trace: `C:/RE/wt/analyzer-oracle-min/ghidra-12.3-jsonl/build/analyzer_trace_parity_20261029/external-anchor-fix/ghidra-trace/run-1793217527829-0/`.
- Comparator output: [`native-vs-ghidra.txt`](../build/analyzer_trace_parity_20261029/trigger-alignment/native-vs-ghidra.txt). Its comparable callback counts are **23/23**; **21/23** callback decision sets match exactly in order. The two remaining callbacks are D.E.P and one early Discovered No-Return invocation.
- D.E.P output effects remain aligned on this run: **274/274** non-code/reference mutation rows, **10,977/10,977** decoded instructions in the same order, and identical added/removed code byte coverage. Its detailed candidate records still differ (**326 native vs 443 Ghidra**) because native's seed rejection/lifecycle records do not yet use Ghidra's discovery, validation, and placeholder-repair phases consistently.
- The early Discovered No-Return callback has **2 native-only candidate lifecycle decisions** and no matching Ghidra candidate rows; its separate matching callback still has **35/35** ordered decisions. This is currently a trace coverage/category difference; the comparator shows matching mutations for the affected function.
- The fresh native aggregate remains **342 functions, 10,947 instructions, 5,037 references, and 72 strings**.

### Problems and Resolutions

- **Expired test session handle:** Polling the previous session returned `Unknown process id`. Re-running the focused module command confirmed the test executable and build were already current and the selected tests passed; no code issue was found.
- **The first parser attempt rejected the comparator report encoding:** PowerShell redirected output as UTF-16, while the quick Python parser assumed UTF-8. Reading the report as UTF-16 succeeded and confirmed exactly 21 ordered-decision matches out of 23 comparable callbacks. This did not affect the analyzer run or comparator.
- **The D.E.P callback trigger mismatch is corrected, but full step parity is not:** The new trace now has matching callback totals and the other output/decode comparisons remain exact. Candidate-decision categories and phases still differ substantially, so the overall result cannot be called exact process parity.

### Validation

- `services\analyzers\disassemble_entry_points\build.bat --test --gtest_filter=DisassembleEntryPointsAnalyzerTest.TriggersOnlyOnMemoryChanges:AnalyzerPipelineTest.IgnoresExternalMemoryRangeAnchorAsCodeSeed` — **passed**, 1 CTest executable, GoogleTest duration 0.20 s; wrapper total 3.1 s.
- `build.bat analyzer_cli` — **passed**, about 43 s total; MSVC C4251/C4996 warnings remain.
- Fresh native CLI fixture run with `differential_six_trace.json`, `--no-oracle --no-telemetry --no-dashboard` — **passed**, 1.30 s wall time, 342 functions / 10,947 instructions / 5,037 references / 72 strings.
- `python tests/ghidra_analysis_oracle/data/compare_analyzer_jsonl.py <native-run> <ghidra-run> --all-divergences --reference-edge-diff --code-range-diff` — expected exit **1** because two callback decision sets still differ. It reports **23/23** comparable callbacks and **21/23** exact ordered decision sets; the per-callback output is in the linked comparator report.
- Analyzer-specific comparisons on the same fresh traces: Function Start Search **236/236** ordered decisions and **21/21** deferred function-creation inputs; Subroutine References **993/993** ordered decisions. The early Discovered No-Return callback still has 2 native-only lifecycle records while its mutation multiset matches **63/63**.
- The first attempt to parse the PowerShell UTF-16 report as UTF-8 failed in 0.4 s; the UTF-16-aware parse succeeded in 0.5 s. No full backend suite, GTA 5 run, or commit was performed.

### Performance and Process Reflection

This continuation took about **20 minutes** from the prior 19:44 UTC checkpoint to 20:03 UTC. The test wrapper took 3.1 seconds, `analyzer_cli` rebuild about 43 seconds, fixture analysis about 1.3 seconds, and JSONL comparison about 1.5 seconds. Most remaining time went to interpreting the two trace mismatches and checking callback ordering. One stale session poll and one encoding-assumption failure cost under a second each. The build's large compiler-warning stream obscured its final status; the process handle was polled once and completed successfully. No parallel-agent or worktree conflicts occurred. Future iterations should compare phase-tagged candidate records separately from function mutations and decode events, rather than treating every D.E.P lifecycle row as one undifferentiated decision sequence.

### Final Outcome

Progress is good at callback and result boundaries: all **23 comparable callbacks** are present in both runs, **21/23 decision sequences** match exactly, and D.E.P's decoded instruction order and measured output mutations match. Step-by-step equivalence is still incomplete because D.E.P has a **326 vs 443** candidate-record difference and one early Discovered No-Return callback has two native-only lifecycle records. The trigger and external-range-seed fixes pass the focused D.E.P tests. Continue with the D.E.P phase/category mismatch and the remaining NFR trace event; do not proceed to GTA 5 yet.

## Continuation Addendum - 2026-10-28 20:33 UTC

### Execution Timeline

- **20:16 UTC:** Reviewed the current D.E.P comparator findings and scoped the 326-vs-443 difference by Ghidra phase.
- **20:17-20:20 UTC:** Added a context callback and JSONL writer for Entry Point seed discovery/validation records. Extended the comparator to compare those records separately and include analyzer phase in candidate-decision identity. Added writer and comparator unit coverage.
- **20:20-20:23 UTC:** Added native phase-tagged D.E.P candidate records for CodeMap, placeholder flows, do-now scheduling/creation, and body repair; removed duplicated predecoded-entry candidate rows and retained them as seed-validation events.
- **20:23-20:26 UTC:** The first analyzer build/test pass rebuilt the analyzer target and ran all **33** analyzer CTest executables successfully. Its `--gtest_filter` did not narrow CTest target selection, so this was broader than intended.
- **20:26-20:29 UTC:** Rebuilt `analyzer_cli`, ran the integration fixture, compared D.E.P traces, removed an extra repeated set of 40 candidate rows, and aligned seed-validation ordering with the original seed-set population size.
- **20:29-20:31 UTC:** Ran focused JSONL trace and D.E.P tests; both passed. Rebuilt the CLI and generated a fresh six-analyzer trace.
- **20:31-20:33 UTC:** Compared the complete 23-callback trace with the paired Ghidra 12.3 run, saved the comparator output, reviewed the remaining D.E.P ordering and validation differences, and updated the port documentation.

### Implementation Details

- Added `EntryPointSeedDecisionHandler` and `AnalysisContext::report_entry_point_seed_decision()` in [`analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm). The JSONL observer writes `entry_point_seed_decision` rows with stage, outcome, reason, and facts in [`analyzer_execution_trace.cppm`](../services/analyzers/shared/src/analyzer_execution_trace.cppm).
- D.E.P now emits phase-aware candidate rows for the integration fixture: **1 CodeMap**, **176 placeholder**, **12 do-now** (six scheduled and six creation results), and **254 body-repair** decisions. Generic function-creation lifecycle records remain in JSONL as explanatory diagnostics.
- The comparator compares entry-point discovery/validation separately, keeps phase as part of candidate identity, and retains native generic creation lifecycle rows while excluding them from the canonical Ghidra-decision count. Coverage is in [`test_compare_analyzer_jsonl.py`](../tests/ghidra_analysis_oracle/data/test_compare_analyzer_jsonl.py) and [`analyzer_execution_trace_tests.cppm`](../services/analyzers/shared/tests/analyzer_execution_trace_tests.cppm).
- Paired runs: native [`run-1793219433993-0`](../build/analyzer_trace_parity_20261029/entrypoint-phase-facts/native-trace/run-1793219433993-0/) and Ghidra [`run-1793218306044-0`](../../ghidra-12.3-jsonl/build/analyzer_trace_parity_20261029/entrypoint-phase-facts/ghidra-trace/run-1793218306044-0/). Full comparison: [`full-compare.txt`](../build/analyzer_trace_parity_20261029/entrypoint-phase-facts/full-compare.txt).
- Of **23/23** paired callbacks, **22** compare without a detail mismatch. Function Start Search has **236/236** candidate decisions in the same order. Subroutine References has exact ordered streams of **993/993** and **1,015/1,015** in its paired invocations. The earlier Discovered No-Return lifecycle-only mismatch no longer diverges after generic native lifecycle rows were classified as explanatory diagnostics.
- D.E.P's decision multiset is **443/443**, but the ordered sequence still differs within `do_now`. Ghidra's scheduled order begins `0x140001610, 0x140001100, 0x140001B40`; native begins `0x140001610, 0x1400010C0, 0x140001100`. The current native helper models hash spreading, capacity growth, and list-bin order, but Java treeifies collision bins.
- Seed decisions total **92/92** per side: 46 discoveries, 40 validation skips, and six accepted external entries. Discovery and skip rows match. The six accepted rows expose a real algorithm gap: Ghidra records `pseudo_subroutine_valid` after `PseudoDisassembler.isValidSubroutine()`, while native currently reports `external_entry_decoded_and_unowned` after weaker decode/ownership checks. Native has not ported this proof yet.
- Output checks remain exact for this fixture: **10,977/10,977** successful decode rows in the same order, **274/274** non-code/reference mutation rows, identical code-byte coverage, and **21/21** deferred function-creation commands. Native final entities remain **342 functions, 10,947 instructions, 5,037 references, and 72 strings**.
- Updated [`GHIDRA_PORT.md`](../services/analyzers/disassemble_entry_points/GHIDRA_PORT.md) with these trace results and remaining tree-bin/pseudo-validation gaps; updated the shared analyzer [`README.md`](../services/analyzers/shared/README.md) with the seed-decision record contract.

### Problems and Resolutions

- **CLI profile-path mistake:** the first fresh native run exited in 0.8 seconds because `differential_six_trace.json` was resolved from the repository root. Re-running with `services/analyzers/tests/cli/differential_six_trace.json` completed.
- **Repeated 40-row candidate decisions:** native emitted the predecoded-entry rejection both while traversing seeds and again during promotion. The promotion duplicate was removed; seed validation now has its own record type. Candidate rows went from 483 native to **443**, matching Ghidra.
- **Java collection ordering:** phase counts and candidate multisets now match, but Java treeified HashMap collision-bin traversal still differs in the `do_now` order. The comparator keeps this visible.
- **Pseudo-subroutine validation:** native still does not run Ghidra's proof for six external entries. The trace records the native decision honestly rather than manufacturing Ghidra's acceptance reason.

### Validation

- `python tests/ghidra_analysis_oracle/data/test_compare_analyzer_jsonl.py` — **18 tests passed**, about 0.09 seconds.
- `build.bat analyzer --test --gtest_filter=AnalyzerExecutionTraceTest.*:AnalyzerPipelineTest.ReportsUnchangedProviderPlaceholderBodyAsUnrepaired` — **all 33 analyzer CTest executables passed**, about 117 seconds. CTest ran the analyzer mode's full target filter; the GoogleTest filter did not reduce the CTest executable list. This broader pass was not repeated.
- `build.bat analyzer_execution_trace --test --gtest_filter=AnalyzerExecutionTraceTest.*` — **1/1 CTest executable passed**, test runtime 0.61 seconds; wrapper/build elapsed about 40 seconds.
- `build.bat disassemble_entry_points --test --gtest_filter=AnalyzerPipelineTest.*` — focused D.E.P suite passed twice; one incremental run took 0.68 seconds, and the run after the HashSet-population change completed in about 52 seconds including module rebuild, with the test itself under 1 second.
- `build.bat analyzer_cli` — **passed** on three incremental rebuilds, about 48–58 seconds each. Existing MSVC C4251/C4996 warnings remain; no new compile error occurred.
- Native CLI on the integration fixture with `differential_six_trace.json`, `--no-oracle --no-telemetry --no-dashboard` — **completed**; final entity counts were unchanged. The latest fresh run took 3.13 seconds.
- Full six-analyzer comparator — **23/23 callbacks paired**, 22 with no detail mismatch. It exits **1** as expected because D.E.P still has ordered-decision and six pseudo-validation differences. Full output is retained at [`full-compare.txt`](../build/analyzer_trace_parity_20261029/entrypoint-phase-facts/full-compare.txt).

### Performance and Process Reflection

This continuation took about **17 minutes wall-clock** from the 20:16 UTC checkpoint to this 20:33 UTC report update. Roughly 6 minutes went to builds/tests: the first broad analyzer build/test took 117 seconds; the focused trace build/test took 40 seconds; D.E.P module/test rebuilds took about 52 seconds; and three CLI rebuilds took roughly 48–58 seconds apiece. Python tests took under 0.1 seconds. Fixture analyses took 1–7 seconds and the full comparator about 1.3 seconds. The rest was source/trace analysis and report updates. The first profile-path mistake cost under a second. The broad analyzer test was more expensive than necessary because root `analyzer` mode selected every analyzer CTest executable; future iterations should use `analyzer_execution_trace` and `disassemble_entry_points` module modes. No parallel worktree conflict or duplicated edits occurred.

### Final Outcome

D.E.P's phase-tagged candidate multiset, successful decode order, mutation multiset, code-byte coverage, and deferred creation commands now match the integration oracle. Overall trace similarity improved: **22/23 callbacks** compare without detail mismatches, and the remaining failure is isolated to one D.E.P callback. Full step equivalence is not achieved: native still needs Ghidra's `PseudoDisassembler.isValidSubroutine()` gate for six external seeds, and Java treeified HashMap iteration order remains different for `do_now` decisions. No GTA 5 run or commit was made.

## Continuation Addendum - 2026-10-28 20:37 UTC

### Execution Timeline

- **20:33-20:37 UTC:** Re-read the exact Ghidra 12.3 `EntryPointAnalyzer` and `PseudoDisassembler` seed-validation paths, checked the six accepted seed records in paired JSONL traces, and calculated Java `HashMap` bucket populations for the 46 external-entry candidates. No implementation changes or new test runs were made during this status-focused investigation.

### Implementation Details

- Native and Ghidra discover the same **46/46** external-entry seeds, and both produce the same **40** already-defined skips and **six** accepted entries. However, native currently labels the six as `external_entry_decoded_and_unowned`; Ghidra calls `PseudoDisassembler.isValidSubroutine(entry)` and records `pseudo_subroutine_valid` plus an instruction count. Thus the sets match, but the validation operation and trace facts are not yet equivalent.
- The six accepted entries are `0x140001610`, `0x140001100`, `0x140001B40`, `0x1400010C0`, `0x1400010F0`, and `0x1400010E0`. Ghidra's proof counts are respectively **9, 4, 49, 4, 3, and 2** instructions.
- The 46 candidate addresses occupy Java HashMap buckets with populations **12, 9, 14, and 11** at capacity 64. Each bucket exceeds the treeification threshold; the current native helper models bucket order and insertion order but not tree-bin list reordering. This explains the observed `do_now` ordering mismatch without implying a different set of candidate addresses.
- Ghidra source inspected: [`EntryPointAnalyzer.java`](../../ghidra-12.3-jsonl/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java) and [`PseudoDisassembler.java`](../../ghidra-12.3-jsonl/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java). The native approximation currently available in [`reference.cppm`](../services/analyzers/reference/src/reference.cppm) is private and was written for Reference's code-pointer gate; reusing it directly would need a compatibility audit because its traversal and termination rules are not a proven one-to-one port of this Entry Point check.

### Problems and Resolutions

- **Remaining validation difference confirmed at source level:** Ghidra validates candidate subroutines before promoting them; native's current `instructions.contains(entry)` and ownership checks are weaker. No fix was applied yet, so the mismatch remains visible and must not be described as resolved.
- **Remaining ordering difference explained:** multiple large same-bucket groups treeify in Java's HashSet, while native stable-sorts by bucket. The exact iterator sequence is an implementation detail of the Java collection, but it is currently part of the differential trace and remains unmatched.

### Validation

- Read-only source and JSONL inspection only; no build, test, or fresh analyzer run was performed. The latest validated paired run and test results remain those recorded in the preceding addendum.

### Performance and Process Reflection

This continuation took approximately **4 minutes wall-clock** (20:33-20:37 UTC), mostly source and trace inspection. No tests were rerun because no code changed. The prior addendum already provides timings for the comparator, fixture, build, and test commands; repeating those expensive checks would not have added evidence for this read-only pass. The main next efficiency improvement is to use a focused helper/fixture to test pseudo-subroutine decisions and Java-set iteration independently before regenerating the complete paired trace.

### Final Outcome

The status is confirmed: callback pairing and final output streams are strong, but exact step parity is still incomplete in one D.E.P callback. The unresolved details are the native pseudo-subroutine validation for six entries and Java tree-bin traversal order. No implementation, test, or commit status changed in this continuation.

## Continuation Addendum - 2026-10-28 20:56 UTC

### Execution Timeline

- **20:53-20:56 UTC:** Rechecked the latest native/oracle trace comparison after implementing Java-compatible `HashSet` traversal and adding an early pseudo-subroutine validation gate. Reviewed comparator normalization and scope so the status reflects only events the two trace formats can meaningfully compare.

### Implementation Details

- The latest native fixture trace is [`run-1793220884978-0`](../build/analyzer_trace_parity_20261029/pseudo-validation/native-trace/run-1793220884978-0/); its paired Ghidra 12.3 trace is [`run-1793218306044-0`](../../ghidra-12.3-jsonl/build/analyzer_trace_parity_20261029/entrypoint-phase-facts/ghidra-trace/run-1793218306044-0/).
- The comparator now reports **no divergence across all 23 comparable analyzer callbacks**. In D.E.P, ordered candidate decisions match **443/443**, entry-point seed discovery/validation matches **92/92**, successful instruction decode order matches **10,977/10,977**, output mutations match **274/274**, and deferred function-creation commands match **21/21**.
- Other detail checks in the report also show matching code-byte ranges and mutation multisets. The native fixture's final counts remain 342 functions, 10,947 instructions, 5,037 references, and 72 strings.
- This is a scoped trace-parity result: the comparator omits lifecycle-only `analysis_ended` callbacks that Ghidra does not have, maps native scheduler phase names to their corresponding Ghidra analyzer names, treats native-only explanatory diagnostics separately, and does not compare API-specific deferred-command policy fields. Therefore “zero divergence” means zero divergence under the documented canonical comparator, not byte-for-byte identity of every emitted JSONL line.

### Problems and Resolutions

- The prior known D.E.P gaps—the six external seed validation labels/counts and Java collision-bin iteration order—are now represented by the native pseudo-subroutine validation path and the Java-compatible collection-order simulator. The paired integration fixture comparison confirms their recorded outcomes/order now match the Ghidra trace.
- The worktree contains numerous staged and unstaged changes from the ongoing analyzer-parity work. They were left intact; this status check made no source edits and no commit.

### Validation

- Re-ran `python tests\\ghidra_analysis_oracle\\data\\compare_analyzer_jsonl.py <native-run> <ghidra-run> --all-divergences --reference-edge-diff --code-range-diff` against the paths above — **exit 0**, zero comparable divergences. Captured output: [`recheck.txt`](../build/analyzer_trace_parity_20261029/pseudo-validation/recheck.txt).
- Latest focused native validation remains passing: `build.bat disassemble_entry_points --test --gtest_filter=AnalyzerPipelineTest.CreatesFunctionsOnlyForExternalEntries` and `build.bat disassemble_entry_points --test --gtest_filter=AnalyzerPipelineTest.MatchesGhidraRepairSetOrderForSharedBackwardBody`. Both completed after the HashMap-order and seed-validation changes. No full backend suite or GTA 5 run was performed.

### Performance and Process Reflection

This status continuation took about **3 minutes wall-clock** (20:53-20:56 UTC). The comparator recheck took **1.7 seconds** and read the existing paired traces; no build or test was rerun because no source changed in this status pass. Inspecting the comparator's normalization rules took under a minute and prevented overstating the result as raw JSONL identity. No retries, environment failures, agent conflicts, or duplicate edits occurred. A future efficiency improvement is to have the comparator print its exclusions/canonicalizations in the compact final summary so these scope boundaries are visible without source inspection.

### Final Outcome

The current integration fixture trace similarity is strong: **all 23 comparable analyzer callbacks match**, including order and the compared input/output/detail streams; the previously mismatching D.E.P callback now passes. This is not a claim that every raw JSONL record or every Ghidra-only lifecycle behavior is identical. Continue validating the new pseudo-subroutine gate and collection-order simulation with focused fixtures, then test any other remaining unverified analyzer phases on this same integration fixture before considering GTA 5.

## Progress-Reporting Check - 2026-10-28 20:57 UTC

- Ran the D.E.P-only comparison with `--include-work-progress`. As expected, it exits **1** on the progress row: native reports `phase="disassembling PE CodeMap entry", completed=3397, total=0`; Ghidra reports `phase="Ghidra TaskMonitor", completed=0, total=0`. All D.E.P decisions, seed outcomes, instruction decode order, and mutation checks still match in that same run.
- This is a progress-reporting model difference, not evidence that the algorithm processed different instructions. The native callback explicitly publishes its visited-address counter; Ghidra's JSONL bridge reads `TaskMonitor.getProgress()/getMaximum()/getMessage()`, which are zero/empty for this callback. Ghidra's own [`AnalyzerIntegrationReport` README](../../ghidra-12.3-jsonl/Ghidra/Extensions/AnalyzerIntegrationReport/README.md) says progress rows are excluded from parity by default because the two runtimes report different progress models; its `--compare-progress` option is diagnostic only. The native code publishing this counter is in [`disassemble_entry_points.cppm`](../services/analyzers/disassemble_entry_points/src/disassemble_entry_points.cppm), and Ghidra's monitor bridge is in [`AnalyzerJsonlTrace.java`](../../ghidra-12.3-jsonl/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalyzerJsonlTrace.java).
- Validation command: `python tests\\ghidra_analysis_oracle\\data\\compare_analyzer_jsonl.py <native-run> <ghidra-run> --only-analyzer "Disassemble Entry Points" --include-work-progress --all-divergences --reference-edge-diff --code-range-diff` — first progress difference is recorded in [`dep-progress-compare.txt`](../build/analyzer_trace_parity_20261029/pseudo-validation/dep-progress-compare.txt). This is intentionally not treated as an algorithm parity failure.
- Investigation took about **1 minute**; comparator runtime was **1.2 seconds** and source inspection under **1 second**. No code changed and no build/test rerun was needed.

## Continuation Addendum - 2026-10-28 21:24 UTC

### Execution Timeline

- **About 21:00-21:24 UTC:** Rechecked the reported single deferred-command difference, added a focused thunk-name regression, compared its behavior against the exact Ghidra 12.3 implementation, fixed the native event contract, and regenerated a native trace against the existing oracle trace.
- The first hypothesis was that `0x1400015C0` kept an imported name equal to its thunk target. A focused test confirmed that Ghidra's name-source reset rule was missing in native, so that compatibility rule was added. The full differential trace still had the same one-event mismatch, showing this was not the cause of the reported address.
- Parsing the integration PE with a small Python standard-library reader showed that `0x1400015C0` is exported as `snapshot_kernel_api_tail` and jumps through IAT slot `0x14000C010` to `KERNEL32.dll!GetCurrentProcessId`. The explicit wrapper label and target name differ.
- A second focused test reproduced the actual issue: Ghidra publishes `SYMBOL_RENAMED` for the new thunk record even though the explicit export name remains unchanged; native only emitted the corresponding event when the display name changed. Native now emits `function_name_changed` for every successfully resolved thunk creation. The dynamic name/source normalization rule remains covered separately.

### Implementation Details

- Updated [`analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm) to mirror the name-equality normalization in `FunctionManagerDB.createFunction()` and to emit the thunk rename event unconditionally after thunk-record creation, before `function_added`, as Ghidra does.
- Added small regression coverage in [`function_body_tests.cppm`](../services/analyzers/shared/tests/function_body_tests.cppm) for both the unchanged explicit export label at `0x1400015C0` and the case where a supplied imported thunk name equals its target.
- Updated [`README.md`](../services/analyzers/shared/README.md) and [`GHIDRA_PORT.md`](../services/analyzers/shared/GHIDRA_PORT.md) to document the event behavior and its regression coverage.
- A temporary attempt to attach thunk-name facts to candidate-decision rows did not appear in deferred-command traces because that trace handler is not active while the manager executes queued commands. That temporary diagnostic code was removed; no unused trace behavior remains.

### Problems and Resolutions

- **Initial hypothesis was incomplete:** resetting a name when it equals the target is real Ghidra behavior and needed porting, but the observed wrapper had a different explicit export name. Retaining that change alone left the trace mismatch unchanged. The source-level check identified the actual cause: Ghidra emits `SYMBOL_RENAMED` unconditionally after creating a thunk record.
- **PE inspection helper unavailable:** `pefile` is not installed in this environment. The attempted import failed immediately; a standard-library PE directory reader provided the export and IAT names without installing dependencies.
- **Focused build cost:** the shared-module build wrapper recompiled much of the analyzer C++ module dependency graph even though only one shared-context test was selected. The exact red/green regression was still useful; repeated broad validation was avoided after the focused suite passed.
- **Strict raw-trace comparator still reports representation differences:** without counter filtering, its first difference is the initial loaded `data` count (native 340, Ghidra 1880; symbols initially 2 vs 440). With artifact counters ignored, its first row difference in D.E.P is native `mutation/code_added` for `0x140001C30-0x140001C34` versus Ghidra `disassembly_instruction` at `0x140001C30`. Native records code mutations inline with decode records; Ghidra's trace separates these representations. The native comparator excludes mutation rows from the ordered detail zipper and checks their ranges and addresses semantically, so this row-shape difference is not treated as an algorithmic mismatch.

### Validation

- `services\analyzers\shared\build.bat --test --gtest_filter=AnalysisContextFunctionCreationTest.ClearsImportedThunkNameWhenItMatchesItsTarget` first failed as expected before the name-source fix; after the fix, the focused shared test target passed.
- `services\analyzers\shared\build.bat --test --gtest_filter=AnalysisContextFunctionCreationTest.PublishesThunkRenameEventForUnchangedExportName` failed before the event fix specifically because the `function_name_changed` event was missing.
- `services\analyzers\shared\build.bat --test --gtest_filter=AnalysisContextFunctionCreationTest.*` passed after the fix: **1/1 CTest target**, GoogleTest execution completed in **0.37 seconds**.
- `build.bat analyzer_cli` passed after the final source change. Existing MSVC C4251/C4996 warnings remain.
- Native integration-fixture analysis completed in **3.11 seconds** and wrote trace [`run-1793222598367-0`](../build/analyzer_trace_parity_20261029/thunk-name-event-fix/native-trace/run-1793222598367-0/); the paired Ghidra 12.3 trace is [`run-1793218306044-0`](../../ghidra-12.3-jsonl/build/analyzer_trace_parity_20261029/entrypoint-phase-facts/ghidra-trace/run-1793218306044-0/).
- `python tests\ghidra_analysis_oracle\data\compare_analyzer_jsonl.py <native-run> <ghidra-run> --all-divergences --reference-edge-diff --code-range-diff` now exits **0**: **23/23 comparable analyzer callbacks and 21/21 deferred function-creation commands** have no normalized divergence. Within those callbacks, D.E.P has **443/443** ordered candidate decisions, **92/92** seed decisions, **10,977/10,977** decode-order records, **2,556/2,556** explicit references, and identical **40,073-byte** code coverage across **311** merged ranges. Deferred command output event sets now match, including the rename at `0x1400015C0`.
- `python tests\ghidra_analysis_oracle\data\test_compare_analyzer_jsonl.py` passed **23 tests** in **0.268 seconds**.
- Ghidra's strict `compare_analyzer_jsonl.py` exits **1** on the initial artifact count; with `--ignore-artifact-counters`, it still finds the raw D.E.P mutation/decode row-shape difference described above. These results are recorded separately from the normalized semantic comparison.
- No GTA 5 analysis, full backend test suite, or commit was performed.

### Performance and Process Reflection

This continuation spanned about **24 minutes wall-clock** from the preceding 20:57 UTC report checkpoint to 21:24 UTC, with some time spent on source and trace inspection. The four focused shared test builds took approximately **44, 44, 67, and 75 seconds**; the last was the green suite. Three `analyzer_cli` rebuilds took about **43, 67, and 59 seconds** because shared C++ modules caused broad dependency rebuilds. The latest fixture run took **5.7 seconds** at the process level and reported **3.11 seconds** analysis elapsed; the final native semantic comparison took **16.7 seconds**. The Python comparator unit suite took **0.268 seconds**. Two strict Ghidra comparator checks each completed in under a second. The missing `pefile` import and two PowerShell date-format attempts each failed in under a second; the PE facts were recovered without setup or network work. There were no agent/worktree conflicts or duplicated implementation changes. A faster next iteration would retain a focused build target that avoids rebuilding all analyzer module dependents when only shared context code changes.

### Final Outcome

The scoped goal is complete at analyzer-step semantic level: the six-analyzer integration fixture has **23/23 canonical callback pairs** and **21/21 deferred function-creation commands** with zero normalized divergences. Native emits 59 raw callback records because its scheduler records internal phases and no-op callbacks; canonical phase mapping yields the same 23 Ghidra analyzer callbacks. The remaining strict raw-JSONL differences are representation-level: Ghidra counts all Listing-defined data and SymbolTable symbols, while native counts materialized `DataObject` and `symbols_` entries; native also writes `code_added` mutation rows inline with decode rows while Ghidra's trace keeps those record shapes separate. Ordered analyzer decisions, decode order, explicit references, code-byte coverage, command inputs/results, and command output event sets match. No GTA 5 run was made because the active scope remains the integration fixture. A future request for raw JSONL row identity would be a separate trace-normalization task.
