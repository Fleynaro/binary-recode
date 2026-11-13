# Packed-Structure Recovery Through Transparent Bit-Range Flow

## Task Statement

Strengthen the `simple_class_recovery` fixture with an actual packed structure. Extend the example class-recovery analysis to reconstruct its logical bit fields by using Global DFG Transparent bit-range value flow. Show the packed layout and the value-flow routes in the generated Markdown reports.

## Execution Timeline

- 2026-10-16 01:36 UTC — Confirmed the task worktree is `C:\RE\wt\global-isolated-dfg\re` and clean; created this report before implementation.
- 2026-10-16 01:39 UTC — Added a 16-bit fixture with adjacent 3-bit and unaligned 7-bit fields, the independent layout oracle, analyzer contracts, the first transparent-flow query, and initial recovery/report assertions. The first build attempt found that the preserved CMake cache had tests disabled.
- 2026-10-16 01:40–01:46 UTC — Enabled the feature test path through `build.bat`; corrected packed-range selection so recomposition-preserved high bits are not invented as a field. Kept packed-flow partial status separate from byte-layout completeness because the global traversal reports a real unknown dependency frontier at the recomposed STORE.
- 2026-10-16 01:47–01:53 UTC — Added the class-specific route report and ordinary Global DFG report. Regenerated and verified the class-recovery and boundary report snapshots. Inspection confirmed the exact extraction path for `[3,10)` includes `INT_RIGHT` followed by `INT_AND`, and the later `INT_ADD` is represented only as conservative computed support.
- 2026-10-16 01:54 UTC — Added backward value-flow queries from each full-width STORE to show read-modify-write provenance and track full-container write coverage separately from logical field modification.
- 2026-10-16 01:55 UTC — A test caught adjacent `[0,3)` and `[3,10)` intervals being merged into `[0,10)` during STORE query setup. Changed the code to deduplicate exact ranges while preserving touching field boundaries.
- 2026-10-16 01:56 UTC — Updated report assertions to include explicit read/write counts, rewrote the generated snapshots, and ran VERIFY-mode tests plus the underlying packed bit-range integration test successfully.
- 2026-10-16 01:57 UTC — Reviewed generated routes and report diff; `git diff --check` completed without whitespace errors.
- 2026-10-16 01:58 UTC — Clarified contract comments so they distinguish exact read evidence from full-container STORE coverage; updated this execution report and reran the diff whitespace check.
- 2026-10-16 02:00 UTC — Extended the upper six bits into a real `generation` field and updated Low P-code to extract and increment it, making all 16 container bits observable.
- 2026-10-16 02:01 UTC — A focused test showed the low `enabled` field was not selected after it became an input to exact recomposition. Made that value the method's return value while preserving the low bits separately for the STORE.
- 2026-10-16 02:02 UTC — Report inspection revealed the route collector conflated value and operation nodes with equal numeric IDs. Changed traversal keys to include node kind; regenerated reports now show the enabled read as only LOAD → mask → COPY-to-return.
- 2026-10-16 02:04 UTC — Added a byte-level check that the compiled bitfield oracle uses the same bit allocation order as the little-endian P-code fixture. Focused VERIFY passed for class recovery, boundary tests, and packed Global DFG value flow.
- 2026-10-16 02:05 UTC — Completed final diff review and added an explicit regression assertion for the low field's two-edge read route.
- 2026-10-16 02:06 UTC — Rebuilt and re-ran the focused suite after the route assertion; all selected tests and snapshot checks passed.
- 2026-10-16 02:07 UTC — Updated class-report Mermaid rendering so computed or unresolved transitions are dashed while exact mappings remain solid; added a test assertion and rewrote the packed report snapshots.
- 2026-10-16 02:09 UTC — Final focused VERIFY passed after the Mermaid style change; completed report inspection and execution-log update.

## Implementation Details

- Added bit-field evidence and recovered-field contracts, including explicit distinction between read evidence and physical coverage by a full-width STORE in [`class_recovery_contracts.cppm`](../services/global_dfg/tests/simple_class_recovery/class_recovery_contracts.cppm).
- Extended the test-only analyzer in [`class_recovery.cppm`](../services/global_dfg/tests/simple_class_recovery/class_recovery.cppm) to query forward transparent value flow from container LOADs, retain only exact mappings as field-boundary evidence, and query backward flow for the exact observed ranges covered by a full-width STORE. Adjacent intervals are deliberately kept separate; only identical ranges are deduplicated. Computed or unresolved paths remain visible but cannot establish exact bit-field boundaries. Packed-flow uncertainty is reported separately from byte-layout completeness.
- Added `PackedFlags` with three logical bit ranges (3, 7, and 6 bits) that partition the full 16-bit container at object offset `0x20`. The fixture reads `enabled`, increments both unaligned `mode` and high `generation`, recomposes all fields, stores one two-byte word, and returns `enabled`. The test verifies the compiled oracle's bit allocation byte-for-byte, all three recovered ranges, their read and store coverage counts, exact extraction mappings, and conservative arithmetic semantics. The physical Low P-code still has one 2-byte LOAD and one 2-byte STORE. The fixture, integration assertions, spans, and report generation are in [`class_recovery_integration_tests.cppm`](../services/global_dfg/tests/simple_class_recovery/class_recovery_integration_tests.cppm).
- Corrected packed-route reconstruction to key graph nodes by both numeric ID and node kind. This prevents an operation ID from colliding with an SSA value ID and adding unrelated branches to a field's route.
- Added a class-recovery report with the independent layout oracle, physical access width, recovered offsets and bit ranges, read/write coverage counts, and individual Mermaid diagrams for exact read extraction and STORE update paths: [`PackedStructBitFieldClassRecovery.md`](../services/global_dfg/tests/simple_class_recovery/reports/class_recovery/PackedStructBitFieldClassRecovery.md).
- Added the ordinary service graph report, including canonical DFG/CFG and Transparent bit-range traversal origins and routes: [`PackedStructBitFieldClassRecoveryGlobalDfg.md`](../services/global_dfg/tests/simple_class_recovery/reports/class_recovery/PackedStructBitFieldClassRecoveryGlobalDfg.md).
- Updated the in-place usage and design documentation in [`CLASS_RECOVERY.md`](../services/global_dfg/tests/simple_class_recovery/CLASS_RECOVERY.md) and [`README.md`](../services/global_dfg/tests/simple_class_recovery/README.md).
- Updated existing class-recovery snapshots where the new bit-field metrics are included in common report summaries.

## Problems and Resolutions

- The initial compile-only `global_dfg` mode could not find `global_dfg_tests` because the cached build had testing disabled. Switched to `build.bat global_dfg --test`, which configures and builds the test target.
- Initially the unused high six bits were only preserved during recomposition, so recovery correctly did not invent them as a member. Changed the fixture to access and update a real `generation` field in `[10,16)`; the final analyzer recovers that range from exact shifts/masks while still not interpreting an unselected full-width STORE value as a field.
- Making the low field participate in recomposition caused it to stop being a terminal under the current evidence-selection rule. Returned that observed field through the fixture's machine return register and kept a separate exact low-bit path for the container STORE; no operation-specific `INT_OR` recognition was added to the analyzer.
- The first complete-field report included unrelated flow branches because the route collector keyed nodes only by their numeric ID. Global DFG value and operation identities occupy separate node kinds, so the collector now includes `is_operation` in incoming-edge, consumer, and visited-state keys. The enabled diagram now contains only its two actual transitions.
- A later STORE-coverage test exposed that a range merge helper joined touching `[0,3)` and `[3,10)` ranges. STORE query setup now deduplicates exact ranges only, preserving both logical fields.
- The same test then failed because report assertions still expected the earlier table shape. Updated them to assert the new `Reads` and `Writes` columns; no runtime behavior change was needed.
- STORE backward traversal remains partial with `unmodeled_dependency_relation` and `unresolved_memory_content_range` at portions of the recomposed update. Reports explicitly identify those frontiers. Exact read extraction remains usable, and the `INT_ADD` edge is conservative computed support rather than an exact copy.

## Validation

| Command | Result | Duration |
|---|---|---:|
| `.\build.bat global_dfg` | Failed before compile: no test target in the tests-disabled cache. | 10.5 s |
| `.\build.bat global_dfg --test --gtest_filter=GlobalDfgClassRecovery.RecoversUnalignedPackedBitFieldsThroughTransparentValueFlow` | Compiled; initial assertions exposed incorrect handling of packed preservation bits and partial-flow status. | ~77 s |
| Iterative focused packed test runs | Exposed and resolved extra preserved-bit terminal, separation of bit-flow versus byte-layout completeness, and snapshot mismatch. | ~19.5 s, ~26.1 s, ~40 s, then ~49.2 s for passing REWRITE run |
| `.\build.bat global_dfg --test --gtest_filter=GlobalDfgClassRecovery.*:GlobalDfgClassRecoveryBoundary.* --snapshot-mode=rewrite` | First iteration failed on coupled incomplete status; after separation, all 4 class-recovery/boundary tests passed and reports were generated. | ~26.4 s |
| `.\build.bat global_dfg --test --gtest_filter=GlobalDfgClassRecovery.*:GlobalDfgClassRecoveryBoundary.* --snapshot-mode=verify` | All 4 class-recovery/boundary tests passed against checked-in reports. | ~40.8 s |
| `.\build.bat global_dfg --test --gtest_filter=GlobalDfgClassRecovery.*:GlobalDfgClassRecoveryBoundary.* --snapshot-mode=rewrite` | After adding STORE traversal, failed first because touching ranges collapsed, then because two report assertions used stale columns. Both issues were fixed. | 44.1 s and 24.3 s |
| `.\build.bat global_dfg --test --gtest_filter=GlobalDfgClassRecovery.*:GlobalDfgClassRecoveryBoundary.* --snapshot-mode=rewrite` | All 4 tests passed; golden reports rewritten with per-field STORE routes and read/write counts. | 18.1 s |
| `.\build.bat global_dfg --test --gtest_filter=GlobalDfgClassRecovery.*:GlobalDfgClassRecoveryBoundary.*:GlobalDfgBitRangeIntegration.PackedThreeAndSevenBitFieldsTraverseMasksAndArithmetic --snapshot-mode=verify` | Build and snapshot verification passed, covering the 4 class-recovery/boundary cases and the existing packed Transparent bit-range integration case. | 42.2 s |
| `build.bat global_dfg --test --gtest_filter=GlobalDfgClassRecovery.RecoversUnalignedPackedBitFieldsThroughTransparentValueFlow --snapshot-mode=rewrite` | Failed after upper-field expansion: `enabled` was consumed by recomposition and therefore was not selected; the test reported `[3,10)` and `[10,16)` only. The fixture was changed to return `enabled`. | 52.5 s |
| Same focused REWRITE command | Passed after returning the low field and preserving its STORE bits independently. Report review then exposed route contamination from value/operation ID collisions, which was fixed before final verification. | 19.8 s |
| Same focused REWRITE command | Passed after route reconstruction began distinguishing node kinds; regenerated read and STORE Mermaid diagrams were reviewed. | 26.8 s |
| `build.bat global_dfg --test --gtest_filter=GlobalDfgClassRecovery.*:GlobalDfgClassRecoveryBoundary.*:GlobalDfgBitRangeIntegration.PackedThreeAndSevenBitFieldsTraverseMasksAndArithmetic --snapshot-mode=verify` | Final build and VERIFY passed after adding the compiled-oracle byte-order assertion; covers packed recovery, boundary tests, and service bit-range flow. | 46.8 s |
| Same focused VERIFY command | Passed after adding explicit assertions that the enabled-field route has only its INT_AND and return COPY edges. All five selected GoogleTest cases and their report snapshots verified. | 19.4 s |
| `build.bat global_dfg --test --gtest_filter=GlobalDfgClassRecovery.RecoversUnalignedPackedBitFieldsThroughTransparentValueFlow --snapshot-mode=rewrite` | Passed and refreshed the packed reports after exact/conservative edge styling was added. | 43.7 s |
| Same focused VERIFY command | Passed after the styled Mermaid snapshots were regenerated; all five selected GoogleTest cases verified. | 43.5 s |
| `git diff --check` | Passed; no whitespace errors. Git printed only its configured LF-to-CRLF working-copy notices. | <1 s |

The feature target and directly relevant tests were selected; the full Global DFG or project suite was not run. Report generation was verified in both REWRITE and VERIFY modes, and the generated class report was inspected for physical widths, bit offsets, Mermaid route labels, and the computed `INT_ADD` semantics.

## Performance and Process Reflection

Total wall-clock duration was approximately 33 minutes, from 01:36 UTC to 02:09 UTC. Investigation and report inspection took an estimated 7 minutes, implementation and corrective edits about 14 minutes, and builds/tests about 10 minutes; report maintenance and final diff review used the remaining time. These work-category durations are estimates from the execution timeline; individual command durations above are measured by the command runner. Test/build commands were run iteratively because their failures revealed distinct correctness issues. The first repeated CMake configuration was slower than later incremental runs. No parallel agents, extra worktrees, rebases, or blocked-file conflicts occurred. For similar work, configuring tests-enabled feature targets before the first compile-only build would avoid the initial setup failure; validating node-kind identity, edge certainty styling, and range-boundary preservation before report generation would also reduce iterations.

## Final Outcome

The fixture now demonstrates a packed 16-bit container with full recovery of its observed 3-bit, unaligned 7-bit, and upper 6-bit fields. The compiled oracle byte check confirms the fixture's little-endian bit placement. Reports show each field's extraction route, both computed update routes as dotted edges, the physical two-byte LOAD/STORE, and per-field read/write coverage. Unresolved Transparent value-flow frontiers remain visible and separate from byte-layout completeness. Focused class-recovery, boundary, report-snapshot, and packed bit-range tests pass in VERIFY mode. Runtime integration and broader feature-suite testing were outside this task's scope.
