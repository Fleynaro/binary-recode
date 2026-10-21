# Program Semantic Model External Memory Contracts

## Task Statement

Continue the Program Semantic Model implementation after checkpoint `e97bc892`. Inspect the approved design and current PSM/Global DFG contracts, then implement the next focused P4/G07 slice that lets Program Semantic Model analysis own and supply proven no-write facts for exact direct callees to Global DFG memory queries. Preserve conservative behavior for absent, stale, ambiguous, or unproven effects. Add focused tests and reports for any new contract behavior, update the design progress note and module documentation, and validate the affected build and tests. Do not treat this slice as completion of the larger PSM goal.

## Execution Timeline

- 2026-10-21 07:35:46 UTC - Created this report immediately after checkpoint commit `e97bc892`, before investigating the next contract boundary.
- 2026-10-21 08:08 UTC (approximate) - Completed the typed-contract implementation and ran the complete Class Recovery suite in both snapshot rewrite and verify modes. A final review identified that a raw query overlay could inject a no-write target without durable PSM ownership; added a guard and a regression assertion before committing.
- 2026-10-21 08:13 UTC - The filtered regression passed, the complete Class Recovery suite passed again in snapshot verify mode after the ownership guard, and `git diff --check` passed. Prepared this change set for checkpoint commit.
- 2026-10-21 08:18 UTC - Fixed the generated raw report's extra terminal blank line, regenerated the focused report, reran the full suite in VERIFY mode, and confirmed the staged diff is whitespace-clean.

## Implementation Details

Added typed external no-write contracts to the PSM policy and persisted model, including canonical target validation, deterministic generation identity, schema v45 encoding/decoding with migration from schema v44, query-environment composition, overlay export, OTel attributes, structured lifecycle logs, documentation, and generated raw/semantic reports. The focused regression test verifies that a known memory value remains unresolved across an uncontracted unavailable direct call, becomes a complete MUST value only under an exact typed contract, survives snapshot round-trip, and is re-exported to later Global DFG queries.

Final review also found that a low-level `GlobalDfgQueryAnalysisMemoryOverlay` could otherwise supply an effect target not represented by a typed PSM contract. PSM build now rejects that unowned input, and the regression test checks the rejection explicitly.

## Problems and Resolutions

- The first focused compile failed because the new integration test used a missing graph-value helper and called an existing operation helper with the wrong arity. Added documented test helpers and corrected the call.
- The first fixture run did not produce a memory-state fact because a global absolute address was not recognized as a receiver field. Reworked the fixture to derive the field address from RCX plus `0x10`.
- The next run could not prove the field-to-value mapping because the input endianness was unspecified. Marked the fixture explicitly little-endian.
- The first full snapshot-rewrite suite exposed three stale expectations: two assertions still expected schema v44, and an existing branch value-flow test incorrectly expected complete traversal even though the path reaches symbolic caller RSP. Updated schema assertions and made the branch assertion/report accurately record the preserved input-lookup frontier while retaining the exact alternative routes.
- Review after the full suite found the unowned raw-overlay effect case described above; added a fail-closed validation path and targeted test. Revalidation of this final guard is pending.

## Validation

- `git diff --check` - passed before and after the final raw-overlay guard (Git emitted only normal CRLF conversion warnings).
- `build.bat class_recovery --test --snapshot-mode=REWRITE --gtest_filter=ClassRecoveryMemoryStateIntegration.*` - passed all 14 selected cases after correcting the stale schema and frontier expectations; Mermaid report validation passed.
- `build.bat class_recovery --test --snapshot-mode=REWRITE` - complete Class Recovery CTest suite passed. The test executable took 14.80 s, Mermaid validation 22.31 s, and CTest total 37.14 s (excluding wrapper configure/compile overhead).
- `build.bat class_recovery --test --snapshot-mode=VERIFY` - complete Class Recovery CTest suite passed. The test executable took 11.33 s, Mermaid validation 16.95 s, and CTest total 28.40 s (excluding wrapper configure/compile overhead).
- `build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryMemoryStateIntegration.ExternalMemoryNoWriteContractPreservesAndExportsCurrentState` - passed the new focused case; Mermaid report validation passed. The incremental compile took approximately 79 s and CTest took 16.94 s.
- `build.bat class_recovery --test --snapshot-mode=VERIFY` - complete Class Recovery suite passed again after the ownership guard. CTest took 36.50 s (13.98 s for the test executable and 22.50 s for Mermaid validation).
- `build.bat class_recovery --test --snapshot-mode=REWRITE --gtest_filter=ClassRecoveryMemoryStateIntegration.ExternalMemoryNoWriteContractPreservesAndExportsCurrentState` - passed after enabling the renderer's terminal-blank-line trim; the raw report was rewritten and Mermaid validation passed. CTest took 22.90 s. The wrapper reconfigured CMake and rebuilt the Class Recovery test executable, taking approximately 2 minutes overall.
- `build.bat class_recovery --test --snapshot-mode=VERIFY` - complete Class Recovery suite passed after the report regeneration. CTest took 35.88 s (14.64 s for the test executable and 21.08 s for Mermaid validation). The wrapper again reconfigured CMake and rebuilt the test executable, taking approximately 2 minutes overall.
- Final `git diff --check` - passed; only Git's standard LF-to-CRLF working-copy notices remain.

## Performance and Process Reflection

Total wall-clock duration was approximately 43 minutes 3 seconds, from 07:35:46 UTC to 08:18:49 UTC. Estimated effort: about 14 minutes investigating contracts, snapshots, and query plumbing; 14 minutes editing code, tests, reports, and documentation; 12 minutes building and running tests; and roughly 3 minutes reviewing output and waiting on tool results. Seven build/test invocations were run: the memory-state group in REWRITE once (37.14 s CTest), the complete suite in REWRITE once (37.14 s CTest), the complete suite in VERIFY three times (28.40 s, 36.50 s, and 35.88 s CTest), and the focused new test in VERIFY once (16.94 s CTest) and REWRITE once after adjusting report output (22.90 s CTest). The last two wrapper invocations each reconfigured CMake and rebuilt broad test targets, taking about 2 minutes apiece despite a narrow test selection/report-only validation. The first validation required three fixture/debug iterations and one full-suite correction run. One `functions.exec` call had a JavaScript syntax error before launching a command and was immediately retried correctly. A PowerShell `Get-Date -AsUTC` attempt failed because this PowerShell version does not support that parameter; the UTC clock tool supplied timestamps instead. No parallel agents or worktree conflicts occurred. Future work should keep report-generating integration checks out of repeated edit loops and reserve rewrite/verify suite runs for schema or report-generation milestones.

## Final Outcome

The external memory no-write contract slice, schema migration, test/report coverage, and unowned-overlay guard are implemented. The complete Class Recovery suite passed in both rewrite and verify modes, and passed again in verify mode after the final guard. This slice is ready for a checkpoint commit. It does not complete the broader PSM roadmap: remaining design-plan gates continue after this checkpoint.
