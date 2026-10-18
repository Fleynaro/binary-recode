# P2 Coherent Sessions, Typed Guards, and Overlay Completeness

## Task Statement

Continue implementing the Program Semantic Model from `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, starting with P2 after the P1 progress savepoint. Implement the remaining coherent Global DFG session and program-access contracts (G02/G03/G05/G08), typed guard output (G04) without breaking the existing text-report compatibility, and clear separation between shared default query behavior, analysis overlay epoch, and residual completeness. Add focused tests and applicable report/documentation coverage, preserve target-registry immutability, add required telemetry and English code documentation, update the roadmap and service documentation, validate the affected Class Recovery and Global DFG targets, and create progress commits while continuing the larger goal.

## Execution Timeline

- 2026-10-18 15:48:01 UTC: Started P2 after saving P1 progress as commit `46dbb6cb`. Reviewed the current inventory, overlay, guard, machine-data, and cursor APIs against the P2 checklist.
- 2026-10-18 15:49-15:52 UTC (approx.): Found that paged function-inventory cursors pinned graph and image revisions but not their originating service, unlike slice and value-flow cursors. Added a service-instance discriminator, typed foreign-cursor conflict, bounded telemetry attribute/log, regression test, and README/API documentation.
- 2026-10-18 15:52-15:56 UTC (approx.): The first focused build compiled but its new telemetry assertion expected a custom span outcome; `Span::fail` correctly normalizes failures to `error`. Corrected the expectation. Focused inventory tests and the full Global DFG suite passed. Dependent Class Recovery rebuilt and passed its full suite plus Mermaid validation.
- 2026-10-18 15:57-15:58 UTC (approx.): Added malformed-cursor coverage for a nonzero service token on an uninitialized cursor. The focused `GlobalDfgInventory.*` suite passed again against the final test source.
- 2026-10-18 15:59 UTC: Committed the foreign-cursor fix as a dedicated P2 progress savepoint. The target-environment and bounded whole-build lease work continue.

## Implementation Details

- Added a process-local `service_instance` field to `GlobalDfgFunctionInventoryCursor`. An initialized cursor with a different service nonce returns a typed `conflict` before target/image revision comparison. This prevents coincident service-local revision counters and identical continuation keys from making a cursor appear transferable.
- The service emits a bounded boolean attribute and structured diagnostic for a rejected foreign cursor; the opaque nonce itself is never logged. The existing inventory cursor remains stateless and continues to validate target and machine-data revisions.
- Added `GlobalDfgInventory.RejectsForeignCursorWhenSourceRevisionsMatch`, which builds the same two functions in two services, confirms their revision counters match, and proves the foreign continuation is rejected. Existing typed guard, overlay isolation, revision-pinned machine-data, and cursor tests were rechecked by the dependent full suites.
- Updated the Global DFG service and test READMEs and split the P2 roadmap entry to reflect implemented inventory/overlay/data/cursor behavior and the remaining target-environment, bounded whole-build graph residency, and cancellation/short-lock work.

## Problems and Resolutions

- The first focused test run compiled successfully but failed one new telemetry assertion because it expected `foreign_inventory_cursor` as the span outcome. The shared `Span::fail` contract sets the outcome to `error` and records the stable diagnostic stage separately. Updated the assertion; the follow-up focused test passed.
- Changing a Core contract caused Ninja to rebuild Global DFG and Class Recovery C++ module dependencies. This added about three minutes to validation but was required to verify direct consumers. No infrastructure or compilation failures occurred.

## Validation

- `build.bat global_dfg --test --gtest_filter=GlobalDfgInventory.*` - first run compiled/linked successfully; one test passed and the new telemetry expectation failed. Total elapsed about 91 seconds, mostly dependency rebuild.
- `build.bat global_dfg --test --gtest_filter=GlobalDfgInventory.*` - passed both inventory tests after correcting the shared span outcome expectation; 21.7 seconds.
- `build.bat global_dfg --test` - full Global DFG CTest suite passed (1/1 CTest, 6.94 seconds of tests; 8.7 seconds total).
- `build.bat class_recovery --test --snapshot-mode=verify` - dependent full Class Recovery test executable and Mermaid validation passed (2/2 CTest, 22.84 seconds of tests; about 98 seconds including module rebuild).
- `build.bat global_dfg --test --gtest_filter=GlobalDfgInventory.*` - final focused rerun passed both inventory tests, including malformed uninitialized cursor rejection (0.09 seconds of tests; about 61 seconds including a small module rebuild).
- Roadmap changes identify an explicit target-environment contract, bounded graph-body lease accounting, and broader PSM build cancellation/short-lock coverage as remaining P2 work; these are not claimed complete.

## Performance and Process Reflection

The P2 cursor slice took about 11 minutes wall-clock from task start through the final focused rerun. Investigation took about 2 minutes, editing/documentation and plan review about 3 minutes, and builds/tests about 6 minutes. The first focused build after the Core contract change took about 91 seconds including the module rebuild; the dependent Class Recovery build took about 98 seconds. A final focused rebuild after the malformed-cursor assertion took about 61 seconds. Runner sessions were collected with two or three 30-second continuation reads. The full Global DFG run used an incremental build and took 8.7 seconds. One test retry was caused by an assertion mismatch with established telemetry normalization, not a code defect. No agent or worktree conflicts occurred. Next P2 work should separate API/schema edits from docs and build the narrowest affected feature first; cross-module contract changes necessarily trigger broader C++ module rebuilds.

## Final Outcome

The foreign-inventory-cursor protection and its tests are implemented, documented, and committed as a dedicated P2 progress savepoint. P2 remains in progress: an explicit query target-environment contract, bounded graph-body lease accounting, and broader short-lock/cancellation coverage are still open. The larger implementation continues; the full P2 gate must not be marked complete until its remaining obligations are implemented and tested.
