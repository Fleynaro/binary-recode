# Task Execution Report: Release Field Projection Bookkeeping

## Task Statement

Continue the PSM memory-residency work from clean checkpoint `524acea4`. Audit the per-field transitive-projection hop counters and original-field mapping for their final consumers. If they are used only while processing the field-projection worklist, release their storage after that loop while keeping projected field provenance and recursive-route semantics intact. Add focused telemetry and regression coverage, update service/test documentation and the PSM progress ledger, run focused and full Class Recovery verification, record exact outcomes and timings, commit, and continue with the next safe optimization.

## Execution Timeline

- 2026-10-22 07:30:46 UTC - Started at clean commit `524acea4`; searched every declaration, read, and write of the candidate vectors.
- 2026-10-22 07:31-07:33 UTC - Confirmed all reads and writes are within initialization and the field-projection loop. Added release telemetry, affine fixture assertions, and documentation.
- 2026-10-22 07:33-07:35 UTC - Focused Class Recovery VERIFY rebuilt affected C++ modules and passed the affine integration plus Mermaid validation.
- 2026-10-22 07:35-07:36 UTC - Full Class Recovery VERIFY passed; reviewed the final diff and recorded the result.
- 2026-10-22 07:36 UTC - Committed the completed checkpoint.

## Implementation Details

- In [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm), released `projection_hops_by_field`, `projection_scc_hops_by_field`, and `original_field_by_projection` immediately after the bounded projection loop. All reads/writes are confined to that loop. The durable field rows already hold the source-field, callsite, and projection provenance required by later stages.
- Added `class_recovery.release_consumed_field_projection_bookkeeping` and a matching lifecycle log. They report each parallel row count, compare those counts with the durable model field count, expose their combined three-vector capacity estimate, and verify zero residual rows. The estimate covers vector capacities only.
- Extended [class_recovery_regular_type_graph_tests.cppm](../services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm). The affine receiver fixture verifies equal nonempty bookkeeping lengths, agreement with every durable field row, zero remaining storage, and span/log parity. Its existing field and snapshot checks ensure the projected affine route remains intact.
- Updated the [service README](../services/class-recovery/README.md), [test README](../services/class-recovery/tests/README.md), and [PSM progress ledger](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

No implementation, compile, or test failures occurred. The only validation noise was Git's existing CRLF normalization and missing commit-graph warnings; neither affected the source diff or test results.

## Validation

- `rg -n "projection_hops_by_field|projection_scc_hops_by_field|original_field_by_projection" services/class-recovery/src/class_recovery_service.cppm` - confirmed the vector reads and writes are confined to the projection setup/loop and their release accounting.
- `git diff --check` - passed.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryRegularTypeGraph.ProjectsFieldThroughAffineCallReceiverWithIndexProvenance` - passed once. CMake regenerated and 54 build actions completed; wrapper wall time was about 146 seconds. CTest passed `class_recovery_tests` and `class_recovery_mermaid_validation`: 2/2, 21.00 seconds total.
- `.\build.bat class_recovery --test` - passed once without rebuilding. Full Class Recovery VERIFY passed both CTest entries: 2/2, 34.32 seconds total.

## Performance and Process Reflection

- Total wall-clock duration was about 5 minutes 55 seconds, from 07:30:46 to 07:36:41 UTC.
- Investigation took about 1 minute; code/test/docs edits about 2 minutes; validation and command waiting about 3 minutes; final review, report update, and commit about 55 seconds. These subdivisions are approximate; measured build and CTest durations are recorded above.
- The focused verification ran once and took about 146 seconds because CMake regenerated and rebuilt dependent C++ modules. The full Class Recovery VERIFY ran once and took 34.32 seconds. No validation was skipped and there were no retries or failed tests.
- The scope stayed focused on one parallel bookkeeping lifetime. A similar iteration can reduce wait time when the build graph is already stable; there were no worktree conflicts, parallel-agent coordination costs, or duplicated work.

## Final Outcome

The three field-projection bookkeeping vectors are released after their final loop consumer; all entries matched the durable field count before release, and their remaining row counts are zero afterward. Affine projected fields and snapshot coordinates remain intact. Focused and full Class Recovery verification pass. The completed checkpoint was committed; the next safe staging lifetime remains to be audited.
