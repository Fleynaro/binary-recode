# P8 Recursive Return Baseline Failures

## Task Statement

Continue the active Program Semantic Model implementation after checkpoint `3db787a4`, with the user's instruction to create another commit as a recovery point and then continue work. First diagnose and fix the four known Global DFG failures: `ClosingTargetOverlayBuildsGroundedRecursiveReturnComponent`, `ImplicitRecursionAcrossThreeFunctionsWithParameterAndReturn`, `IndirectSelfRecursionKeepsGroundedReturnAndUpdatedParameter`, and `PreservesGuardedBranchReturnsThroughTransitRelay`. Preserve conservative results for ungrounded, incomplete, or ambiguous cycles; add regression assertions and update affected reports. Validate the repaired cases and directly dependent suites before making the checkpoint. P4/G07 memory work and the other unchecked design gates remain part of the overall active goal.

## Execution Timeline

- 2026-10-21 05:54:30 UTC - Started this continuation and created this report before inspecting the incomplete P4/G07 and P8/G06 plan gates.
- 05:55-06:00 UTC - Reproduced the four failing tests. The two recursion fixtures showed contradictory guards from distinct recursive activations; the raw-reference oracle also counted repeated visits to one static producer as distinct alternatives.
- 06:00-06:06 UTC - Implemented activation-aware guard separation and corrected the recursive oracle to compare unique producer identities. The first relay attempt also removed post-call route guards; two neighboring tests exposed that regression, so exact post-call route disjunctions were restored while redundant pre-call call-site predicates remain only in typed invocation context.
- 06:06-06:13 UTC - Repeated the focused and full Global DFG suites, refreshed only affected report snapshots, and added a CFG proof-work bound with conservative fallback for large or incomplete graphs.
- 06:14-06:19 UTC - Final Global DFG VERIFY passed 209/209; the directly dependent Class Recovery test and Mermaid validation CTest entries both passed. Reviewed code, tests, reports, and the final diff before the checkpoint commit.

## Implementation Details

- Updated [global_dfg_service.cppm](../services/global_dfg/src/global_dfg_service.cppm) so a complete, bounded local CFG is checked in both directions around a recursive call. A same-function producer keeps the call-site guard whenever either direction can connect it to that call in the current activation. Only mutually disconnected return arms may keep their callee-local condition separate. The scan is capped at 4,096 blocks and edges and disabled for incomplete or unmodeled CFGs; uncertain cases retain the conservative guard behavior.
- A proven relay that executes its child call on every entry-to-return route now stores an irrelevant pre-call reconvergence predicate in `call_context_guards` without conjoining it into the returned value's local guard. Exact post-call route guard disjunctions remain part of the value guard because they distinguish modeled RETURN routes.
- Updated [global_dfg_integration_tests.cppm](../services/global_dfg/tests/global_dfg_integration_tests.cppm) to preserve and verify outer recursive predicates in typed call context, avoid conflating activation-local guards, compare recursive alternatives by unique producer identity, and check that relay pre-call context remains available after value-guard simplification.
- Refreshed the affected categorized reports: [IndirectSelfRecursionKeepsGroundedReturnAndUpdatedParameter.md](../services/global_dfg/tests/reports/interprocedural/IndirectSelfRecursionKeepsGroundedReturnAndUpdatedParameter.md), [GroundedBranchingMutualRecursiveReturnComponentMergesAtSharedReturn.md](../services/global_dfg/tests/reports/interprocedural/GroundedBranchingMutualRecursiveReturnComponentMergesAtSharedReturn.md), and [CallsiteStackAddressTranslationKeepsCallsiteOffsetsSeparate.md](../services/global_dfg/tests/reports/interprocedural/CallsiteStackAddressTranslationKeepsCallsiteOffsetsSeparate.md). The recursive traversal no longer displays a false same-register contradiction. No contract or persistence schema changed.

## Problems and Resolutions

- The first implementation removed all post-call route predicates from relay summaries. `SummarizesPostCallDiamondGuards` and `SummarizesGuardedMultipleReturnSitesThroughTransitRelay` failed because those predicates select distinct RETURN routes. Restored the disjunction and limited guard separation to the proven pre-call relay operation guard; both tests then passed.
- The recursive reference resolver can report the same static terminal producer at multiple activation depths. The previous raw alternative-count assertion treated those rows as distinct values. Updated it to compare stable producer identity while retaining the separate activation-specific alternatives and Unknown frontier.
- The first complete VERIFY after the relay edit had four failures: two expected report changes, the post-call guard assertions above, and one report differing only at end-of-file whitespace. Updated the two semantically changed guard snapshots. The stack-address report rewrite matches generated output; it contains one renderer-produced blank line at end of file, which `git diff --check` identifies as whitespace. This does not affect report content or test verification.
- Build wrapper runs repeatedly refreshed CMake and scanned module dependencies even when the test binary changed little. The wrapper completed normally; no dependency, infrastructure, or compiler failures occurred.

## Validation

- Focused initial command, four regressions, `--snapshot-mode=VERIFY`: 2/4 passed before the fixes; two guard/oracle failures were reproduced. Wall time was approximately 65 seconds; CTest execution was 0.12 seconds.
- Focused two-test REWRITE for the self-recursion report and relay regression: passed, CTest 0.19 seconds; command wall time approximately 68 seconds including the module rebuild.
- Focused four-test VERIFY: passed 4/4, CTest 0.22 seconds; command wall time approximately 51 seconds.
- Intermediate full Global DFG VERIFY: 205/209 passed before the post-call guard correction. The four reported failures were used to narrow the correction; this was not the final result.
- Focused eight-test REWRITE covering the four original cases, two newly exposed relay assertions, and the two changed report snapshots: passed, CTest 0.24 seconds; command wall time approximately 67 seconds.
- Final Global DFG command: `build.bat global_dfg --test --snapshot-mode=VERIFY` from the repository root - passed all 209 GoogleTest cases across 25 suites; CTest 5.65 seconds, command wall time approximately 71 seconds after incremental module rebuilding.
- Directly dependent Class Recovery command: `services/class-recovery/build.bat --test --snapshot-mode=VERIFY` from the repository root - passed both registered CTest entries. The Class Recovery suite passed (11.08 seconds), and Mermaid validation passed across generated and checked-in reports, including Global DFG reports (17.01 seconds); total CTest time 28.11 seconds, command wall time approximately 103 seconds.
- `git diff --check` found no source or test whitespace errors; it reported only the generated blank line at the end of the stack-address Markdown snapshot described above. No formatting or static-analysis tools were run.

## Performance and Process Reflection

- Wall-clock duration from report start to final validation was 24 minutes 41 seconds (05:54:30 to 06:19:11 UTC); final review and checkpoint preparation added about two more minutes.
- Estimated active time: about 7 minutes investigating CFG/guard composition and plan status, 3 minutes editing code/tests/reports, about 8 minutes building and running tests, and about 6 minutes handling build-wrapper waits, report comparisons, and final review. Estimates are derived from tool-call wall times and the UTC start/end timestamps.
- Ran eight build-wrapper test commands: three focused VERIFY/REWRITE runs before the first full suite, one intermediate full Global DFG VERIFY, one focused eight-case REWRITE, one final full Global DFG VERIFY, and one Class Recovery VERIFY. Focused tests were used during iteration; full directly dependent suites were reserved for the final milestone.
- The Windows command runner returned session IDs after its 30-second synchronous wait limit for five long wrapper invocations; each was resumed only until completion. CMake repeatedly refreshed module dependency files and rebuilt related module test objects, adding several minutes of mostly build waiting. vcpkg packages were already installed and resolved without network or setup failure.
- No agents, parallel worktrees, rebase conflicts, or duplicated edits were used. Faster iteration would come from a wrapper option that skips redundant configure/vcpkg status work while preserving Ninja dependency scanning; no project infrastructure was changed for that in this task.

## Final Outcome

The four original recursive-return failures are fixed, the relay regression preserves post-call route semantics, and the raw-reference comparison now measures distinct terminal producers correctly. Final Global DFG and directly dependent Class Recovery plus Mermaid validation checks pass. This report and the verified source, tests, and snapshots are included in the checkpoint commit for this task. The overall Program Semantic Model goal remains active: P4/G07 general aliasing, byte/bit epochs, call clobbers, stack activation/lifetime semantics, plus broader G06 recursive equation solving and the remaining unchecked plan gates are still open.
