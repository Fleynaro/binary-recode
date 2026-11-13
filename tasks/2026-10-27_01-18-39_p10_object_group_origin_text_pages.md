# P10 Object-Group Origin Text Pages

## Task Statement

Continue P10 by evaluating and, if compatible with the current contract, moving semantic object-group origin/address-space text into the existing bounded fact-page cache under the object-group storage policy. Preserve interned address-space lookup, eviction-safe views, copy-on-write, independent page-policy behavior, and snapshot compatibility. Add focused eviction and opt-out coverage, update module documentation and the design log, and run targeted VERIFY tests. This is one storage increment; it does not complete P10 or the overall Program Semantic Model goal.

## Execution Timeline

- 2026-10-27 01:18:39 UTC: Created this report and began inspecting object-group contracts, spill options, and current tests.
- 2026-10-27 01:20 UTC (approx.): Confirmed `SemanticObjectGroupStorageView::origin` already owns an `Address`, making copied address-space labels safe across page eviction without a snapshot/API schema change.
- 2026-10-27 01:23 UTC (approx.): Added checked paged address-space dictionary/text access and an independent spill option; wired both segments through the bounded page file, attachment, backing-family summary, and structured log.
- 2026-10-27 01:26 UTC (approx.): Added the 16-byte-page/one-page-cache regression for long and duplicate labels, retained views, copy-on-write, and policy opt-out; updated contract/service/test documentation.
- 2026-10-27 01:26–01:30 UTC (approx.): Ran the focused VERIFY build/test workflow. CMake reconfigured, built 97 steps, and CTest passed both registered executables. Direct execution then passed the focused regression and all 16 spill tests.
- 2026-10-27 01:31:02 UTC: Reviewed the diff, checked formatting, confirmed no file renames or dependency changes, updated the design log and this report.
- 2026-10-27 01:32:22 UTC: Committed the completed increment (`Page object-group origin text`); the worktree is clean.

## Implementation Details

- Added `page_back_object_group_origin_text`, independent from object-group rows and numeric memberships. The spill path writes the address-space descriptor and text segments to the existing bounded fact file, creates typed page views, attaches them independently, and reports the new family and exact backed bytes.
- Updated `SemanticObjectGroupTable` to read dictionary rows and address-space byte ranges through checked APIs. A view copies its selected address-space string into its already-owning `SemanticObjectOrigin`; intern matching compares a bounded range and rejects unequal lengths before reading text. Contiguous text keeps the direct string-copy path.
- Added [ObjectGroupOriginTextPagesSurviveEvictionAndCanBeDisabled](../services/class-recovery/tests/class_recovery_tests.cppm), which uses two long labels and a repeated label, a 16-byte page and one-page cache, reads multiple groups to force eviction, checks the retained origin, exercises copy-on-write, validates exact backing bytes, and reruns with the independent mapped-storage opt-out.
- Updated [contract documentation](../core/contracts/README.md), [service documentation](../services/class-recovery/README.md), [implementation notes](../services/class-recovery/src/README.md), [test index](../services/class-recovery/tests/README.md), and the [Program Semantic Model design log](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). Snapshot serialization is unchanged.
- No SQLite or package/build dependency changes were made. The `vcpkg.json` SQLite entry predates this increment; the build output only reported that already configured package.

## Problems and Resolutions

- Two patch attempts initially had stale surrounding context after earlier edits had applied; I re-read the exact source blocks and applied narrower patches. This did not leave partial edits or affect validation.
- The public origin view must remain valid after its source page is evicted. The implementation reads page text into an owning string before constructing `AddressSpaceId`, so no page lease or dangling `string_view` escapes.
- Git emitted its standard LF-to-CRLF working-copy notices for edited files; `git diff --check` found no whitespace errors. The diff contains modifications only (`M`); no rename was detected.

## Validation

- `git diff --check` — passed; no whitespace errors.
- `build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.ObjectGroupOriginTextPagesSurviveEvictionAndCanBeDisabled --snapshot-mode=VERIFY` — exit 0. The filtered build reconfigured in 6.6 seconds, built the changed service/test graph (97 Ninja steps), and CTest passed both registered executables (2/2; CTest reported 1.42 seconds). The end-to-end command took about 4 minutes 2 seconds, estimated by summing the command-runner wait intervals.
- `build/services/class-recovery/tests/class_recovery_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.ObjectGroupOriginTextPagesSurviveEvictionAndCanBeDisabled` — passed 1/1 in 64 ms (direct run 0.27 seconds).
- `build/services/class-recovery/tests/class_recovery_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.*` — passed all 16/16 spill tests in 605 ms (direct run 0.85 seconds).
- `git diff --name-status` and pre-commit `git status --short` — show no rename; the task report was the expected new file. No SQLite dependency-file change appears.
- `git status --short` after commit — clean.

## Performance and Process Reflection

Total wall-clock time was 13 minutes 43 seconds, from report creation at 01:18:39 UTC through the final clean commit at 01:32:22 UTC. Estimated allocation: about 3 minutes investigation, 4 minutes implementation/docs/tests, 4 minutes 2 seconds build and CTest wait, and about 2 minutes 40 seconds for direct checks, final review/report updates, staging, and commit. The build command was run once; focused CTest ran once, the direct focused case once, the spill family once, and `git diff --check` twice. No build/test retry or environment setup failure occurred. A couple of patch-context retries cost under a minute; narrower source reads before editing would avoid those. The full service suite was not run because the change is limited to spill backing/contract reads and the direct spill suite covers all affected regressions.

## Final Outcome

Completed and committed this object-group origin-text paging increment: default bounded paging, independent mapped opt-out, safe owning origin views, exact accounting, structured telemetry, regression coverage, documentation, and focused VERIFY validation. The existing snapshot shape remains unchanged. No rename or SQLite dependency edit occurred. This increment does not complete P10 or the overall Program Semantic Model objective; whole-build residency and other design gates remain open.
