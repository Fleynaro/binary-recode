# Global DFG Integration Reports Review

## Scope and method

Reviewed the 44 current Markdown report artifacts under [`tests/reports/`](../tests/reports/), plus its category index. Git records 36 earlier reports as moves into category folders: 32 have 100% content similarity, and four have only Mermaid-label escaping changes. The eight new reports cover bit fields, SIMD memory lanes, and a bit-range call/return route.

The audit compared the moved-file diffs, checked generated report snapshots in `VERIFY` mode, reviewed the bit-range assertions in [`global_dfg_bit_range_integration_tests.cppm`](../tests/global_dfg_bit_range_integration_tests.cppm), scanned Markdown fences and edge-label delimiters, and parsed every Mermaid block with Mermaid.js/JSDOM from the installed Markdown Preview Enhanced dependency.

## Executive summary

No critical or high-severity DFG, CFG, or traversal error was found. The moved reports remain intact apart from four small escaping changes that encode square brackets in Mermaid edge labels. All 40 focused report and integration tests passed, and all 426 Mermaid diagrams parsed successfully across 45 Markdown files (44 report artifacts plus the category README).

The eight Transparent Bit-Range Value Flow reports match the assertions in their source tests. Their diagrams retain canonical source-to-destination bit coordinates, distinguish exact mappings from computed dependencies, and show unresolved memory or entry boundaries as partial where the test expects them.

## Findings by severity

### 2/10 — SIMD test/report title says “fourth memory lane” for a `+4` byte load

[SimdWideStoreProjectsFourthMemoryLaneBigEndian.md](../tests/reports/simd/SimdWideStoreProjectsFourthMemoryLaneBigEndian.md) and the matching test name describe a “fourth” lane. The Low P-code fixture loads four bytes at `destination + 4`, which is the second 4-byte slot in address order. The report and test correctly map that big-endian access to source bits `[64,96)` and explicitly reject the little-endian `[32,64)` mapping; the DFG result itself is correct. The “fourth” wording is misleading for readers following the memory layout.

Suggested cleanup: rename the case and source sketch to “second memory lane” while keeping the current `+4` input and `[64,96)` expectation, or change the fixture to a `+12` load and update the expected big-endian source range to `[0,32)` if the fourth address-ordered lane is the intended case.

## Moved report integrity

- Git detects 36 old report paths as moves into category folders.
- 32 moved reports are byte-for-byte identical to their prior versions (`R100`).
- The remaining four changes are limited to Mermaid-safe escaping of square brackets in guard expressions: `GuardedVehicleAndPedCallersRemainSeparate.md`, `InterproceduralClassRecoveryGlobalDfg.md`, `NestedTagContextsSelectDistinctFieldGroups.md`, and `IrreducibleThreeEntryStateMachine.md`.
- Those edits do not change graph nodes, edges, guards, fixture values, or traversal results. The focused snapshot tests regenerated and verified their complete Markdown successfully.

## Transparent Bit-Range Value Flow review

- [`SimdWideStoreProjectsSecondLaneIntoNarrowLoad.md`](../tests/reports/simd/SimdWideStoreProjectsSecondLaneIntoNarrowLoad.md): the little-endian memory read at `+4` maps source bits `[32,64)` to the narrow load’s `[0,32)`. `FLOAT_MULT` remains a conservative computed dependency, and the later store remains a distinct consumer. The initial memory load is shown as an unresolved backward frontier rather than a fabricated source.
- [`SimdWideStoreProjectsFourthMemoryLaneBigEndian.md`](../tests/reports/simd/SimdWideStoreProjectsFourthMemoryLaneBigEndian.md): the big-endian mapping `[64,96)` for memory `+4` is asserted in both query directions. Only the case name and explanatory function sketch are ambiguous (finding above).
- [`SimdWideStoreProjectsLaneWithoutKnownByteOrder.md`](../tests/reports/simd/SimdWideStoreProjectsLaneWithoutKnownByteOrder.md): absent byte-order metadata produces unresolved transitions and an incomplete route; it does not claim either endian projection as exact.
- [`UnalignedThreeAndSevenBitFieldUpdate.md`](../tests/reports/bitfields/UnalignedThreeAndSevenBitFieldUpdate.md): the `[0,7)` field is placed into `[3,10)`, known masks prune the unrelated field-A path, increment is shown as computed carry support, and reinsertion remains visible in both traversals.
- [`SubpiecePieceAndZeroExtensionPreserveBitCoordinates.md`](../tests/reports/bitfields/SubpiecePieceAndZeroExtensionPreserveBitCoordinates.md): low/high `SUBPIECE`, `PIECE` composition, and `INT_ZEXT` zero fill use the expected half-open ranges; fill bits are not represented as input dependencies.
- [`SevenBitFieldRangeTraversesCallReturn.md`](../tests/reports/interprocedural/SevenBitFieldRangeTraversesCallReturn.md): the selected `[0,7)` input reaches the callee, is placed at `[3,10)`, crosses the RAX return boundary unchanged, and reaches the caller use. Test assertions cover forward and backward call-site provenance.
- [`XorMaskBitRangeSemantics.md`](../tests/reports/bitfields/XorMaskBitRangeSemantics.md): the constant XOR mask preserves `[0,2)` and `[6,8)` as identity and marks only `[2,6)` as inversion.
- [`BitwiseNegateHasExactInversionFlow.md`](../tests/reports/bitfields/BitwiseNegateHasExactInversionFlow.md): `INT_NEGATE` is an exact inversion, while `INT_2COMP` remains conservative computed support that includes lower input bits needed for carry/borrow. The report does not conflate the operations.

The traversal arrows follow the requested forward/backward query direction. Edge labels retain canonical source-to-destination coordinates. Partial markers correspond to callerless entry, unresolved memory, or missing byte-order boundaries instead of claiming complete source recovery.

## Validation evidence

- Snapshot mode: `RECODE_TEST_SNAPSHOT_MODE=VERIFY` in `build/CMakeCache.txt`.
- Command: `build/services/global_dfg/tests/global_dfg_tests.exe --gtest_filter=GlobalDfgBoundaryIntegration.*:GlobalDfgLowPcodeReports.*:GlobalDfgBitRangeIntegration.*:GlobalDfgClassRecovery.*:GlobalDfgClassRecoveryBoundary.*` — **40/40 passed** across five suites; GoogleTest duration 639 ms, wall time about 0.86 s.
- Mermaid parser: `node parse-reports.mjs <temporary-flat-copy-of-reports>` — **426 diagrams parsed; zero failures**. The temporary copy avoided changing the categorized baselines.
- Static report scan: 44 report artifacts, 426 Mermaid blocks, no unclosed Markdown fences, no raw square brackets or parentheses inside Mermaid edge labels, and no embedded Mermaid parse-error text.
- Git comparison: 36 moves detected; 32 exact moves and four label-escaping-only edits.
- `ctest -N` was used only to inspect the registered suite. It printed missing-executable warnings for unrelated, unbuilt test targets; no CTest run was attempted. The existing Global DFG test executable was available and used directly.

## Conclusion

Report categorization did not damage prior report content. All generated snapshots covered by the focused Global DFG integration suites still verify, and every Mermaid diagram parses. No traversal logic correction is indicated by this audit. The sole finding is the low-severity big-endian lane naming ambiguity; it does not affect the asserted mapping.
