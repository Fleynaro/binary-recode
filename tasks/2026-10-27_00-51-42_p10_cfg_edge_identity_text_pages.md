# P10 CFG-Edge Identity Text Pages

## Task Statement

Continue the Program Semantic Model implementation by moving durable CFG-edge stable-anchor and canonical-identity text into the existing bounded semantic fact-page cache. Preserve stable lookup, collision preimages, returned-view lifetime after eviction, page-policy opt-out behavior, owning queries, copy-on-write, and snapshot compatibility. Add focused regression coverage, update module documentation and the P10 design log, and run focused VERIFY tests. This is one P10 storage increment; it does not complete P10 or the overall Program Semantic Model goal.

## Execution Timeline

- 2026-10-27 00:51:42 UTC: Created this report and inspected the CFG-edge identity contract, shared spill implementation, spill tests, and paging documentation.
- 2026-10-27 00:53 UTC (approx.): Added owned selected-text storage to page-backed `SemanticCfgEdgeIdentityView` and extended spill staging, attachment, and telemetry for the CFG-edge text arena.
- 2026-10-27 00:55 UTC (approx.): Added eviction, copy-on-write, and mapped-opt-out regression coverage; updated contract/service/test documentation and the design progress log.
- 2026-10-27 00:56–00:59 UTC (approx.): Built the changed Core contract and Class Recovery test target, ran the focused CTest selection, then ran all 14 spill-family GoogleTests.
- 2026-10-27 00:59 UTC: Reviewed the diff, clarified that the view can own copied text, confirmed there are no renamed paths, and ran `git diff --check`.
- 2026-10-27 01:00 UTC: Committed the validated increment as a checkpoint before continuing the larger Program Semantic Model plan.

## Implementation Details

- Updated [class_recovery.cppm](../core/contracts/class_recovery.cppm): page-backed CFG-edge identity views now copy only the selected stable anchor and canonical collision-verification string into a shared owner. The `string_view` members stay valid after later reads evict the cache frame. Mapped and contiguous text remains zero-copy.
- Updated [semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm): the CFG-edge family now stages and attaches the text arena as a second paged segment under the existing `page_back_cfg_edge_identities` option; spill accounting and structured telemetry include its bytes.
- Updated [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm): the existing compact-row case now expects both row and text paging. The new `CfgEdgeIdentityTextPagesSurviveEvictionAndCanBeDisabled` test forces 16-byte pages through a one-page cache, retains a view across eviction, verifies exact strings, checks copy-on-write, and verifies the independent mapped-storage opt-out.
- Updated [Core contracts README](../core/contracts/README.md), [Class Recovery source README](../services/class-recovery/src/README.md), [test README](../services/class-recovery/tests/README.md), and the [Program Semantic Model design log](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- The build's CMake/vcpkg configuration printed `sqlite3`, which prompted a question about whether this increment introduced SQLite. Inspection confirmed it is already listed in the repository's `vcpkg.json` and linked by `services/class-recovery/CMakeLists.txt`; this increment changes neither dependency declaration nor CMake configuration.
- No paths were renamed. `git status --short` and `git diff --summary` showed modified files plus the new execution report, with no rename entries.
- An initial multi-file documentation patch did not match the long existing design-log line. No source changes were lost; the README edits were applied separately and the progress entry was appended successfully.
- No code or test failures occurred. `git diff --check` passed; Git only emitted its existing LF-to-CRLF working-copy notices.

## Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.CfgEdgeIdentityTextPagesSurviveEvictionAndCanBeDisabled:ClassRecoveryQueryIndexSpillTest.CfgEdgesTagsAndObservedLayoutsUseCompactRowsAndSharedSpill --snapshot-mode=VERIFY` — build completed successfully; CTest passed 2/2 registered entries. The selected test executable completed in 0.09 seconds and the loader-identity executable in 0.06 seconds; CTest total was 0.32 seconds. The build reconfigured the existing vcpkg environment and rebuilt Core dependents because the public contract changed.
- `.\build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.*` — 14/14 GoogleTests passed in 0.491 seconds, including the new CFG-edge eviction/opt-out regression and the storage-independent snapshot reload case.
- `git diff --check` — passed.
- The full Class Recovery suite was not run; validation was focused on the modified public storage contract and its complete spill-test family. P10 and the overall implementation remain incomplete.

## Performance and Process Reflection

- Wall-clock duration from report creation through checkpointing: approximately 8 minutes 56 seconds (00:51:42–01:00:38 UTC).
- Time allocation estimate: about 4 minutes for inspection, implementation, and documentation; about 4 minutes waiting for the dependency rebuild and test command; under 1 minute for the focused GoogleTest and diff checks. The build command's total elapsed time was approximately 4 minutes, including CMake reconfiguration and recompiling Core dependents; the exact build-only wall time was not separately captured.
- Validation command counts: one focused `build.bat` VERIFY run; one direct spill-family run (14 tests); one `git diff --check`. The focused CTest took 0.32 seconds; the direct spill test group took 0.491 seconds.
- One documentation patch attempt failed on a long-line context and was replaced with smaller edits; the retry cost was under a minute. There were no dependency downloads, agent/worktree conflicts, rebases, or duplicated coding work.
- For the next storage family, inspect the exact documentation insertion points before applying multi-file patches and keep the build target scoped as done here.

## Final Outcome

CFG-edge identity stable/canonical text now uses the bounded page cache under the existing family policy, and page-backed views remain valid across eviction by owning only their selected strings. The independent opt-out, copy-on-write path, telemetry, and snapshot compatibility are covered by passing focused tests. No SQLite dependency or filesystem rename was introduced. This increment is committed as a checkpoint; remaining text families, whole-build residency, complete P10/P12 gates, and the overall Program Semantic Model objective remain open.
