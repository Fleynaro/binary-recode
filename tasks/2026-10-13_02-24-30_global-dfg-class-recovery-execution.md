# Global DFG Reliability and Class Recovery Execution

## Task Statement

Create a Markdown plan and complete it fully in three ordered phases. First, fix the six currently failing tests among the 98-test Global DFG suite; once the full suite passes, commit those changes before continuing. Second, inspect current integration coverage, add five important missing boundary-case tests, fix any failures, pass the full suite, and commit before continuing. Third, create a separate large `.cppm` integration-test fixture and a separate `.cppm` class-recovery module. Use Low P-code programs with two independent discriminator-tagged class hierarchies, two untagged classes, instance-pointer methods, nested pointer fields, shared pointed-to type evidence, guarded interprocedural callers, transit functions, a fifth stack argument that is a used class pointer, bounded implicit recursion with a stop condition, and indexed-array addressing. Traverse the Global DFG to aggregate read/write field evidence, use discriminator guards to separate variants, and infer common/base structures at final aggregation. Add focused OpenTelemetry spans, attributes, and logs. Generate two deterministic Markdown reports: the standard Global DFG CFG/DFG report and a class-recovery visualization/report. Validate generated diagrams, compare recovered layouts against the source-model oracle at high accuracy, fix the analyzer until reconstruction is complete, and commit the final phase.

## Execution Timeline

- **2026-10-13 02:24:30 UTC:** Started the planning task in `C:\RE\wt\global-isolated-dfg\re`; verified the worktree was clean on branch `re/global-isolated-dfg`.
- **2026-10-13 02:24:30 UTC:** Confirmed there was no existing active goal and created an explicit goal covering all three phases and their commit gates.
- **2026-10-13 02:25 UTC:** Reproduced the six known failures with a focused GoogleTest filter. All six failed in 8 ms of suite time (0.25 s command wall time on the initial run; a second evidence-gathering run took 0.13 s).
- **2026-10-13 02:26 UTC:** Inspected each assertion against call-output, preservation-summary, exit-resolution, and forward-traversal behavior. Classified exact callee writes and known multi-target joins as stale test expectations, the nested residual reason as a precision mismatch in the expectation, the forward-return completeness as a real traversal-status bug, and recursive summary/cache counts as aggregate-metric expectations that were too strict.
- **2026-10-13 02:27 UTC:** Updated call-boundary assertions and changed forward traversal to treat a completed caller-exit query with no matching returned source as a normal stopping point. The first focused build caught an invalid test predicate; corrected it to assert function-qualified SSA provenance.
- **2026-10-13 02:29–02:31 UTC:** Rebuilt and ran focused tests through several iterations. The six targeted tests converged to 6/6 passing. Full-suite runs exposed four expected golden-report changes and two stale integration assertions; inspected the text diffs, updated the assertions and four affected baselines, then corrected one stale narrative sentence.
- **2026-10-13 02:32 UTC:** Renamed the multi-target test to reflect its exact-write semantics, rebuilt, reran each of the six repaired tests individually, and reran the complete 98-case Global DFG suite successfully.

## Implementation Details

- Created [global-dfg-class-recovery-plan.md](2026-10-13_02-24-30_global-dfg-class-recovery-plan.md), which lists the six observed starting failures, requires rechecking their current causes, gates each commit on a passing full Global DFG suite, and defines the five-test coverage audit and class-recovery fixture/report acceptance criteria.
- The plan specifies two tagged hierarchies, two untagged classes, shared nested pointed-to type evidence, discriminator-aware interprocedural calls, transit parameter/return paths, the used fifth stack argument, recursion bounds, array stride recovery, telemetry, oracle comparison, and two golden reports.
- Corrected the first set of stale call-boundary test assumptions: when callee writes are exactly modeled, output resolution must return those concrete values rather than an invented unknown remainder; complete indirect-target sets must preserve both guarded concrete outcomes.
- Preserved the resolver's more specific `residual_unknown_call_target` cause for a nested unknown call. Updated recursive-cache assertions to validate semantic invalidation plus reuse, without assuming that aggregate cache-hit counters exclude nested SCC summaries.
- Fixed forward slicing so a fully resolved caller exit that does not contain the traversed source is recognized as proof that the source is not returned, rather than reported as an incomplete traversal.
- Updated [global_dfg_service.cppm](../services/global_dfg/src/global_dfg_service.cppm:5046) so a completed exit query that excludes the source is a proven traversal stop rather than a missing dependency. Truly unresolved exit states still propagate incompleteness.
- Strengthened [global_dfg_tests.cppm](../services/global_dfg/tests/global_dfg_tests.cppm:1106) to distinguish exact callee writes, preserved caller definitions, target guards, precise nested-target reasons, and recursive summary cache reuse. The tests compare function-qualified SSA value identities instead of assuming call resolution eagerly folds constants.
- Updated [global_dfg_integration_tests.cppm](../services/global_dfg/tests/global_dfg_integration_tests.cppm:512) to assert complete transit traversal when the caller exit proves the value is not returned onward. Four checked-in reports were regenerated after reviewing the exact traversal and narrative diffs.

## Problems and Resolutions

- The repository root supplied for this thread is a worktree rather than the main checkout. Used the existing isolated worktree and confirmed it had no uncommitted changes before creating the plan and task report.
- No pre-existing active goal was found. Created a new active goal rather than replacing another task.
- Four failing tests encoded stale assertions, not service defects: exact RCX writes were represented as function-qualified SSA outputs, and complete indirect targets yielded known guarded definitions. The tests now assert those exact definitions and absence of an unresolved remainder.
- The nested-call test expected a generic effect reason even though the service correctly propagated the more precise residual-target reason. The test now checks that precise reason while retaining the unresolved/unknown assertions.
- Forward traversal marked a non-returned value incomplete after a complete exit query proved there was no matching relay. The relay path now stops cleanly in that proven case; unresolved exit states still mark the slice incomplete before this branch.
- Recursive cache-hit totals include nested summary lookups, so a target-set revision can cause a root-summary miss while still producing child cache hits. Assertions now separate semantic invalidation from aggregate nested-cache statistics.

## Validation

- `Get-Location; git rev-parse --show-toplevel; git status --short; git branch --show-current` — confirmed the worktree path, branch `re/global-isolated-dfg`, and clean initial state.
- `get_goal` returned no existing goal; `create_goal` created an active goal covering all three phases and commit gates.
- Baseline reproduction (two focused runs): the six-test GoogleTest filter reported 0/6 passing, 8 ms suite time; command wall times were approximately 0.25 s and 0.13 s.
- Narrow `rg` queries and PowerShell source excerpts traced failures to `resolve_call_output_locked`, `target_preserves_storage_locked`, `resolve_function_exit_locked`, and forward-slice return relay handling.
- Initial service-local wrapper attempt, `\.\services\global_dfg\build.bat --test --gtest_filter=...`, failed in 0.05 s because its relative path resolves to a `build.bat` outside the repository. The repository-root build command was used instead.
- First root focused build/test attempt ran for 37.6 s before compilation failed: a new test predicate incorrectly passed `FunctionKey` to `std::string::find`. The predicate was replaced with structural function-qualified value assertions.
- Root focused build/test attempt #2 took 15.7 s and compiled, but 3/6 tests failed because tests incorrectly expected constants instead of the resolver's exact SSA definitions. Attempt #3 took 14.1 s and passed 5/6; the remaining test compared operation IDs to value IDs. The assertions now compare each operation's output value ID.
- Root focused build/test attempt #4 took 13.1 s and passed all six. After renaming the multi-target test, a final filtered rebuild/test took 19.3 s and passed all six; the six cases were then each run alone against the test executable, all passing (individual command wall times 0.14–0.25 s).
- Full-suite run #1: `\.\build.bat global_dfg --test`, 6.49 s, 94/98 passed. Four golden mismatches were inspected: three reflected complete forward traversal in place of false `transit_return_source_not_reached`; the fourth retained a partial result but now reported the precise `candidate_may_modify_storage` cause. The four baselines were updated after review.
- Full-suite run #2 took 6.26 s and passed 96/98. Two integration assertions still expected the old false-incomplete reason; they were corrected to assert completion and an empty reason.
- Full-suite run #3 took 14.27 s and passed 97/98. The remaining golden diff was a stale Transit report explanation; it was updated to describe the proven non-return path.
- Full-suite run #4 took 6.73 s and passed 98/98. A compile-only root invocation without `--test` then failed in 5.29 s because it reconfigured CMake without the `global_dfg_tests` target. Reconfiguring through the documented `--test` mode restored that target.
- Final full-suite validation after the test rename: `\.\build.bat global_dfg --test`, 6.67 s command wall time, CTest 4.73 s, all 98/98 GoogleTest cases passed. `git diff --check` passed. Formatting and static analysis were not run because repository instructions require explicit user request for those tools.
- Focused and complete runs also exercised report generation and the existing span-capture assertions; no telemetry regression appeared in the passing suite.

## Performance and Process Reflection

- Total Phase 1 wall-clock duration through the final green suite is about 8 minutes 55 seconds (02:24:30–02:33:25 UTC). Estimated active investigation took about 3 minutes, editing and report review about 2 minutes, and build/test commands about 2 minutes 30 seconds; remaining elapsed time was command setup and result inspection. These splits are estimates from command timestamps, not profiler measurements.
- Each of the six final standalone tests took 0.14–0.25 s. The final complete build/test command took 6.67 s wall time (4.73 s test duration); the four earlier full runs took 6.49, 6.26, 14.27, and 6.73 s, including three expected failures while refining the test and golden contracts.
- A first build waited the full 30 s tool limit and needed one 7.6 s continuation to return a compile diagnostic. This is the only prolonged wait; subsequent commands used finite synchronous limits. The wrapper-path and tests-disabled failures cost about 5.3 s combined. Overall build/test command wall time was about 2 minutes 25 seconds, including the compile and golden iterations listed above.
- No parallel agents, worktree conflicts, rebases, blocked files, or duplicated edits occurred. The requested isolated worktree is the only checkout used.
- For similar tasks, first inspect build-wrapper paths and model result types before writing assertions, then run focused cases, run each required test independently, and only then regenerate goldens. This would have avoided the path and SSA-value-shape retries.

## Final Outcome

- **Completed:** Created the plan and active goal. Reproduced and classified all six initial failures, corrected stale assertions and cache-metric expectations, fixed the forward-traversal completeness bug, updated affected standard integration reports, and passed all six standalone cases plus the complete 98/98 Global DFG suite.
- **Pending immediately:** Create the required Phase 1 commit and record its hash before starting Phase 2.
- **Still required by the active goal:** Audit and add five boundary tests, pass and commit Phase 2; implement class recovery, the large source-model fixture, both golden reports, telemetry, and finish high-accuracy oracle validation before the final commit.
- **Goal status:** Active.
