# PSM Memory-State Fact Paging

## Task Statement

Continue the active Program Semantic Model and Class Recovery goal. Audit the current memory-state fact table and its service/snapshot consumers, then add bounded page backing for the canonical memory-state rows and their encoded payload when this preserves checked owning reads, copy-on-write behavior, query semantics, and portable snapshot bytes. Instrument the storage path, update module documentation and the P10 design log, add focused tests, and leave broader P10/PSM requirements active.

## Execution Timeline

- 2026-10-24 11:56:58 UTC: Created this report before the memory-state storage audit.
- 2026-10-24 12:00 UTC (approx.): Confirmed `SemanticMemoryStateFactTable` had compact fixed rows but its nested encoded payload remained in the primary resident/mapped segment; checked row APIs already copied individual rows from paged storage.
- 2026-10-24 12:02 UTC: Added checked dense-range copy reads to `SemanticPagedRowView` and `SemanticRowTable`, then used them to decode page-backed memory-state payloads without retaining page leases.
- 2026-10-24 12:04 UTC: Extended the query-index spill policy to copy, page, bind, and instrument both memory-state segments in the shared fact-page file; updated the service/Core docs and P10 design log.
- 2026-10-24 12:04–12:10 UTC: Ran focused Class Recovery spill and Core page-access build/test commands, reviewed diff checks and test logs, and completed this report.

## Implementation Details

- Added checked dense-range copy-out reads to [semantic_paged_row_view.cppm](../core/contracts/semantic_paged_row_view.cppm) and [semantic_table.cppm](../core/contracts/semantic_table.cppm). The range API validates bounds and copies through one page lease at a time, so a payload spanning many pages does not require the page cache to grow.
- Updated [class_recovery.cppm](../core/contracts/class_recovery.cppm) so `SemanticMemoryStateFactTable::get()` reads a fixed row by value and copies only that row's nested payload when its arena is page-backed. It then uses the existing decoder and returns the same owning fact as before; resident and primary-mapping reads retain the direct-span path.
- Added `page_back_memory_state_facts` (default on) to [semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm). It stores both the fixed headers and encoded byte arena in the shared bounded fact-page file, stages them in cancellable chunks, supports re-homing an already page-backed segment, attaches checked views atomically with the other spill families, and emits state/byte telemetry and lifecycle-log fields. Disabling the option keeps both segments in the primary mapping.
- Extended [semantic_page_access_tests.cppm](../core/tests/semantic_page_access_tests.cppm) with cross-page range reads, escaping-range rejection, and `SemanticRowTable::read_range` coverage. Extended [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm) to assert both memory-state segments use page backing, the decoded nested fact is identical, existing copy-on-write keeps the source generation unchanged, and telemetry records the new family.
- Synchronized [Core contracts documentation](../core/contracts/README.md), [Class Recovery storage documentation](../services/class-recovery/src/README.md), and the P10 continuation notes in [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).
- The user asked what “facts” means in this context. Clarified that facts are compact observations derived from Global DFG, such as a field access at an object-relative offset, a value transfer, a guarded alternative, or call-route provenance; the index stores those observations and source-node identities rather than duplicating whole graphs.

## Problems and Resolutions

- The task report was initially created at the worktree root under a literal placeholder filename because the shell quoting prevented path interpolation. Located the exact file and moved it into the required `tasks/` path before substantive edits; no source or user data was affected.
- During the storage audit, `SemanticRowTable::data()`'s contract showed that a partially page-backed table could not be safely re-homed through the existing direct-copy path. Added bounded `read_range()` chunks for paged sources and kept direct copying only for resident/contiguous sources.
- `ctest --test-dir build -N` listed configured targets whose executables were not built yet. This was inventory output, not a test failure; the two focused `build.bat` modes built and ran their target executables.

## Validation

- `.\build.bat class_recovery --test --gtest_filter=CoreSemanticPageAccessTest.*:ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping` — passed. The mode's CTest entry ran one selected GoogleTest case, `ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping` (57 ms GoogleTest, 0.13 s CTest; command/build elapsed approximately 4 min 47 s). It verified page-backed fixed and payload segments, fact equality, COW, and spill telemetry. The `CoreSemanticPageAccessTest.*` portion is not in this test executable.
- `.\build.bat core --test --gtest_filter=CoreSemanticPageAccessTest.*` — passed (command elapsed 41.9 s, CTest 0.09 s). The wrapper selected the Core test executable; the build output confirms the test module compiled and linked. The mode's CTest entry passed.
- `git diff --check -- <touched files>` — passed with no whitespace errors. Git emitted only its existing LF-to-CRLF working-copy notices.
- No complete Class Recovery or repository-wide suite was run; only the spill regression and Core page-access test executable were needed for this storage increment.

## Performance and Process Reflection

Total elapsed time was approximately 12 min 38 s (report creation at 11:56:58 UTC through final update at 12:09:36 UTC). Investigation and implementation took approximately 7 min 9 s combined; the focused Class Recovery compile/test consumed about 4 min 47 s because the changed Core contract modules invalidated several dependent C++ modules, while the Core focused build/test took 41.9 s. Each focused command ran once; CTest itself reported 0.13 s and 0.09 s respectively, with selected GoogleTest work taking 57 ms for the Class Recovery spill case and 0.05 s for the five Core page tests. The inventory command `ctest --test-dir build -N` ran once and produced missing-executable notices for targets not built in that mode; no test execution was attempted through that inventory command. The only extra setup friction was the report-path quoting error, corrected before implementation. There were no agent/worktree conflicts or repeated test retries. For a similar increment, checking the exact module test registration before the first build and using the Core mode separately from the feature mode keeps test evidence clear; C++ module dependency rebuilding remains the dominant cost.

## Final Outcome

Completed this memory-state paging increment: both canonical memory-state segments can use the bounded fact-page cache; checked owning reads, cancellation during spill copy, page-range bounds, telemetry, COW behavior, and focused tests are covered. The encoded memory-state payload remains a process-local spill representation, and a requested public fact is still materialized in owning form, so per-query allocation overhead is not eliminated. Context/proof arenas, broad source-body-eviction equivalence, end-to-end peak RSS, and representative 200,000-function throughput/resource measurements remain open. The overall Program Semantic Model goal remains active and incomplete.

