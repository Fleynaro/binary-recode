# Global DFG Implementation Review

## Task Statement

Perform a comprehensive code review of the standalone Global DFG service in the existing isolated worktree. Compare the implementation with `todo/global-dfg/RECODE_GLOBAL_ISOLATED_DFG_DESIGN.md`, identify the most important remaining correctness and architecture problems, and distinguish completed requirements from incomplete or missing requirements. Rank findings and remaining work by importance using an explicit numerical scoring system. Produce a detailed Markdown review report with source evidence and relevant validation. The original implementation scope includes reusable core contracts, Low P-code local and interprocedural DFG/CFG analysis, the complete planned test matrix, separate integration tests and visual Markdown reports, detailed OpenTelemetry instrumentation/logging, and English code documentation. Runtime integration remains outside that scope.

The user subsequently asked to continue the review, check whether the integration-test reports are correct, and propose additional Markdown visualizations that make the analysis as understandable as possible. The review must also account for the original request to reuse challenging Low P-code decompiler fixtures and add an independent multi-function integration case with each function's CFG/DFG visualized. The deliverable is review documentation and reproducible evidence; implementing fixes is follow-up work.

## Execution Timeline

- 2026-10-12 15:48:27 UTC: Recorded the review start, verified the existing worktree, and identified reviewed HEAD `d868ecd927ba12ce02aa5f6df9d34801841861b6`. The worktree was clean before review artifacts were created.
- Read repository review/report rules and the earlier implementation execution report. Subsequent commits add report presentation changes and additional edge/x64 tests; review conclusions will use current code rather than the earlier report's test counts.
- Initial focused build passed in 31.602 seconds; the executable confirmed 44 tests across eight suites.
- 2026-10-12 16:19 UTC: Resumed after the user explicitly requested review of integration-report correctness and proposals for more informative Markdown visualizations. HEAD had advanced to `c449be03e2add936fe90081b0d079e9df68857b7`; inspected its delta, which adds two integration reports/tests and does not change production service/contracts.
- Added temporary diagnostic assertions only inside the ignored build directory, appended them to the existing test module for compilation, and restored the original test source in a `finally` block. The first 10-case probe run took 35.943 seconds; all ten semantic assertions failed as predicted. Source SHA-256 matched after restoration.
- Expanded the diagnostic batch to 15 cases (10.291 seconds), then 17 cases (approximately 9.6 seconds, estimated from command wall time). All 17 assertions exposed the documented counterexamples. No production code or golden baseline was modified.
- 2026-10-12 16:28 UTC: Rebuilt restored sources and ran the focused suite successfully in 9.194 seconds; direct executable output confirmed 46 tests across eight suites. Reviewed all seven checked-in integration reports, including the new discriminator fixtures.
- 2026-10-12 16:44 UTC: Completed the main review text, all 50 required-case classifications, phase scoring, seven report audits, remediation priorities, and proposed global/contextual diagrams.
- 2026-10-12 16:47 UTC: A read-only artifact audit confirmed seven generated/baseline matches, 12 functions, 24 Mermaid blocks, 331 emitted edges with no undefined endpoints under a simple source parser, and the four invalid empty PHI rows. Corrected the audit's initial heading/table-column classification. Added unresolved contract questions and retained the exact 17-case diagnostic source in a collapsible report appendix.
- 2026-10-12 16:51:39 UTC: Final document audit passed: 96 relative file/line references, 18 unique finding IDs, 17 retained diagnostics, balanced code fences and actual details blocks. `git diff --check` passed; only the two Markdown reports are modified. Elapsed review time at this validation cutoff: **63 minutes 12 seconds**, including the unmetered user interruption.

## Implementation Details

The review is performed in the existing backend worktree, without changing service behavior. The detailed deliverable is [Global DFG plan review](../services/global_dfg/review/2026-10-12_15-48-27_global-dfg-plan-review.md). Relevant inputs are the [design](../todo/global-dfg/RECODE_GLOBAL_ISOLATED_DFG_DESIGN.md), [service](../services/global_dfg/README.md), [contracts](../core/contracts/global_dfg.cppm), and [earlier implementation report](2026-10-12_12-54-31_global-isolated-dfg.md).

The review contains 18 stable findings: zero critical, 12 high, four medium and two low. Each includes source references, expected/actual behavior, impact, recommended correction and regression coverage. The weighted phase rubric yields 37.5, rounded to 38/100; it is an engineering completion estimate, not a statistical test success rate. The mandatory matrix classifies 17 cases Covered, 16 Partial, seven Failing and ten Missing. Visualization proposals include global call bindings, bidirectional query slices, contextual field/layout matrices, PHI slots, stack frames, register byte composition, memory-effect timelines, target revisions and deterministic telemetry summaries.

## Problems and Resolutions

- An initial broad inventory returned excessive output. Switched to bounded, targeted reads; no source changes or validation results were lost.
- The reviewed branch advanced during the interruption. Compared the intervening commit, inspected its two new integrations and goldens, and reran the restored normal suite at the final reviewed revision. Production source/contracts did not change; no merge, rebase or file conflict occurred.
- The diagnostic assertions intentionally failed. In the final batch, PowerShell also surfaced CTest's nonzero exit through its native-command error handling. The `finally` restoration still executed; source state and the subsequent successful normal build verify restoration. This is a test-discovered code problem, not a compiler/dependency failure.
- The initial Markdown audit counted the inventory heading as a function and used an incomplete empty-PHI row pattern. Corrected both patterns and obtained 12 functions/four empty PHIs; no report baseline was changed.
- Two final document-check attempts produced audit-harness false positives: an inline code example of `<details>` was counted as an open HTML block, then C++ lambdas in the diagnostic appendix were interpreted as Markdown links. Excluded code spans/fences from structural/link checks. The corrected check passed; neither failure indicated a source/report defect.
- Source checks cannot certify Mermaid layout. Browser/CLI rendering was deliberately left as an explicit limitation, with a pinned-renderer validation proposal in the review.

## Validation

Completed validation:

- `cmd /c build.bat global_dfg --test`: two normal focused runs passed, in 31.602 and 9.194 seconds. Owner CTest body durations were 0.08 and 0.10 seconds; full CTest durations were 0.16 and 0.12 seconds.
- `build\services\global_dfg\tests\global_dfg_tests.exe --gtest_brief=1`: two count checks passed, initially 44 tests/29 ms and finally 46 tests/38 ms, each across eight suites. These times are GoogleTest body times.
- `build.bat global_dfg --test --gtest_filter=GlobalDfgReviewProbe.*`: three temporary filtered build/test runs compiled successfully and failed intentionally on 10, 15, and 17 diagnostic cases, in 35.943, 10.291, and approximately 9.6 seconds. The last duration is estimated from the tool's 9.82-second enclosing call. The final diagnostic test body took 7 ms.
- Original test bytes were restored after each batch. SHA-256 matched in the first two runs; a clean implementation diff and the final passing normal suite establish final restoration. The exact final probe source is retained as Markdown evidence in the review appendix.
- Two read-only Python Markdown audits took 0.220 and 0.138 seconds, confirming generated equality, balanced fences/details, graph endpoint presence, empty PHIs, and the 50-case classification totals. The audit result remains a disposable ignored build artifact; its checked results are recorded in the review.
- Relative report links and source line bounds were checked; final counts and `git diff --check` are recorded in the completion milestone below. Only review/execution Markdown files are changed by this task.
- Final document-check scripts ran three times: 0.149 seconds (inline-code false positive), 0.237 seconds (fenced-code false positive), and 0.207 seconds (passed). A 0.142-second targeted inspection identified the literal tag mention. Together with the two golden audits, there were five read-only validation-script invocations and one diagnostic inspection. Final checks confirmed 96 valid relative file/line references, 18 unique finding IDs and 17 retained test scenarios.

No full-project build or unrelated tests were run: focused Global DFG validation covers the reviewed target and directly owned integrations. No formatter, clang-tidy, compiler static-analysis pass, browser renderer, live runtime, profiler or million-node benchmark was run. Runtime is intentionally outside this service's current integration scope; missing scale and renderer evidence is reported rather than inferred.

## Performance and Process Reflection

The five build-wrapper invocations consumed approximately **96.6 seconds** in total (two normal builds and three diagnostic builds). Two exceeded the runner's initial 30-second synchronous wait; each completion was collected once, without recurring polling. The two direct executable checks and Markdown integrity scripts were subsecond. There was no full-suite rebuild loop. Documentation checks used read-only Python through `@'... '@ | python -`, `git diff --check`, `git diff --name-only`, `git status --short`, and an `rg` scan for accidental non-English text.

Investigation/source/report inspection is estimated at 25–35 minutes, documentation editing at 20–25 minutes, and build/test waiting at approximately 1.6 minutes. These categories were not separately timed; the estimates use tool milestones and include some tool round trips. The user interruption cannot be independently separated from the elapsed review interval. Total measured wall-clock duration is recorded in the final milestone below. Output truncation and a wrong guessed report path cost approximately 1–2 minutes of targeted-read retries; no environment/dependency setup failure occurred.

The repeated focused validations were justified: the three diagnostic batches expanded independently discovered scenarios from 10 to 15 to 17, and the final normal run both covered the new commit and removed temporary diagnostics from the built executable. No subagents or additional worktrees were used; there were no agent conflicts or duplicated implementation changes. Independent reads were batched, while source mutation/restoration and builds remained sequential.

For a similar review, begin with a machine-semantics boundary checklist and a reusable diagnostic harness, assert graph invariants before accepting goldens, and use a schema-aware Markdown audit instead of ad hoc row patterns. Keep source reads bounded and separate deterministic report integrity from renderer QA. These changes would reduce investigation retries and expose the major correctness defects sooner.

## Final Outcome

Completed a detailed review at `c449be03e2add936fe90081b0d079e9df68857b7`, including plan compliance, all 50 mandatory cases, 18 prioritized findings, 17 reproduced semantic counterexamples, all seven integration reports, and concrete visualization proposals. The implementation is a useful partial foundation with unresolved correctness and acceptance gaps. Production source, accepted executable tests and golden baselines remain unchanged by the review. Implementation fixes are follow-up work identified by stable finding IDs.
