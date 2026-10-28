# Execution Report: Subroutine References and Early Thunk Parity Audit

## Task Statement

Perform a read-only, source-level parity audit of the C++23 ports of Ghidra 12.3 Subroutine References (`FunctionAnalyzer`, priority 399) and Create Thunks Early (`CreateThunkAnalyzer`, priority 202), including the Java and native function-creation, thunk-target, and placeholder-repair helpers they depend on. Work only in `C:\RE\wt\analyzer-oracle-min\re`; do not modify any existing source, tests, configuration, build, documentation, or scripts. Create only the requested audit review report and this task’s English execution report in that worktree. Use the coordinator-provided Ghidra scheduler contract and ignore Java tracing instrumentation. Compare conditions, event subscriptions, options, side effects, creation ordering, thunk resolution, and helper behavior method by method. Classify real behavioral discrepancies separately from acceptable adaptations and infrastructure gaps. For each finding, provide concrete evidence, impact/reproduction, implementable local/shared fix, risks, and a regression-test plan. Do not run builds, tests, build scripts, CMake, Ninja, or analyzer CLI. Preserve other agents’ worktree changes. Report to the coordinator concisely.

## Execution Timeline

- 2026-10-27 18:55:40 UTC: Began audit investigation in the caller session; read the target worktree `AGENTS.md`, verified the requested revision/branch, and inspected the target module sources, Ghidra Java implementations, shared context/scheduler, default options, and existing tests/reviews.
- 2026-10-27 19:32:43 UTC: Resumed at the user’s request to finish the report without repeating completed investigation. Rechecked target worktree status and current scheduler edits; confirmed the coordinator had changed FIFO ordering and removed dispatch-time priority-floor gating while the module still subscribed to `reference_added`.
- 2026-10-27 19:32:43 UTC onward: Consolidated the source evidence into five scoped, medium-severity findings and documented strengths, shared dependencies, suggested tests, and read-only validation limitations.

## Implementation Details

- This was an investigation-only task. No production implementation, existing report, or test file was edited.
- Created the requested audit at [`services/analyzers/subroutine_references/review/2026-10-27_18-41-41_ghidra-12.3-parity-audit.md`](../services/analyzers/subroutine_references/review/2026-10-27_18-41-41_ghidra-12.3-parity-audit.md).
- The report finds: (1) invalid `reference_added` subscription, (2) early-thunk pass missing the inherited effective-call source guard, (3) IAT slot retained instead of the external thunk target identity, (4) missing symbolic computed-flow/first-block thunk recovery, and (5) shared function creation ignoring the primary symbol’s name/source.
- It records accepted adaptations for bounded reference indexing, range/body ownership, synchronous creation where no distinct result discrepancy was established, correct priorities/defaults, flow/fall-through handling, and FIFO scheduler changes made by the coordinator.

## Problems and Resolutions

- The first attempt to submit the audit patch was aborted before writing files. No partial report was created by that attempt. On resume, the review directory was still absent, and the report was written as a new file.
- The worktree was dirty with other agents’ source, test, and review changes, including modifications to `services/analyzers/shared/src/analyzer_manager.cppm` and `analyzer_types.cppm`. These were inspected only where needed to validate the coordinator’s scheduler update and were left untouched.
- There was no evidence to justify treating synchronous `create_function()` as an independent result bug: it consumes a sorted target set and emits manager events for later dispatch. The report records it as an architectural adaptation while noting the Java command priority boundary and its future ordering risk.
- Runtime confirmation was prohibited by the task, so reproduction scenarios are source-derived and explicitly unmeasured.

## Validation

- Read `AGENTS.md`, including its Review Report Files policy, from the target worktree.
- Verified target revision `f9c6dbf4f53c229cc3ec1c58c82ae178137df502` and branch `re/analyzer-oracle-min`.
- Read the complete scoped analyzer Java sources and the relevant `CreateFunctionCmd` and `CreateThunkFunctionCmd` implementations, including call sites and helpers affecting function bodies, placeholder repair, thunk target discovery, external resolution, and scheduling priorities.
- Read the scoped C++ analyzers and targeted sections of `AnalysisContext`, `AnalyzerManager`, `AnalyzerTypes`, builtin registration, default profile, native regression tests, prior reviews, and Java function-command tests.
- Searched current manager code and verified the equal-priority task comparator uses FIFO sequence ordering. The previous priority-floor filter was absent from the event-dispatch path; only the legacy metadata field/update remained.
- No build/test/CLI command was run. This was intentional because it was prohibited and the shared build directory was in use by other agents.
- No source/test mutation, formatter, or static analysis was performed. The only intended new files are this task report and the requested audit report.

## Performance and Process Reflection

- Wall-clock span from initial investigation to final report crosses the session suspension from 18:55:40 to the 19:32:43 resume; total elapsed span is approximately 40 minutes. The suspended interval is not active work and cannot be measured from the available tool transcript. Active source investigation and report consolidation were estimated at approximately 20-30 minutes across the two turns.
- Editing time was limited to authoring two Markdown reports and is estimated under 10 minutes. No code was edited.
- Build/test time: 0 seconds; no build or test commands were run, intentionally.
- Validation command counts: one target-worktree state/revision check on initial inspection and one on resume; targeted source reads/searches were run as needed. No failed build/test validation occurred. The initial patch submission aborted before any file was written and was not a code or environment failure.
- The focused source inspection was appropriate because the task strictly prohibited behavioral execution and scoped the audit to two analyzers and their direct helpers. Broader scheduler claims were accepted from the coordinator as instructed; the current changed manager lines were checked to avoid reporting already-fixed queue-order behavior.
- Parallel-worktree conflicts: other agents had concurrent changes in shared scheduler and multiple review/source files. No conflicting modifications were made, reverted, or overwritten. No rebase or build-directory use occurred.
- A similar audit could be faster if the coordinator supplies a stable timestamped scheduler/API snapshot and each module’s exact Java helper line ranges in one compact navigation index. Resuming with the first-turn source inspection preserved avoided repeating the full source reads.

## Final Outcome

- Completed the read-only parity audit and created the requested review report in the specified module review directory.
- The report has five medium-severity findings, no critical/high/low findings, concrete fixes and regression plans, verified strengths, shared coordinator issues, and explicit execution/validation limitations.
- No source implementation or test changes were authorized or made. Counterexample execution and impact counts remain unverified follow-up work for a future implementation/validation phase.
