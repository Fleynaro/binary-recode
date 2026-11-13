# P10 Increment: File-Backed Bounded Page Store

## Task Statement

Continue the active Program Semantic Model implementation by connecting the new Core page-access contract to real Class Recovery spill storage and migrating one authoritative fact family end-to-end. The provider must read from the spill file through a bounded application-owned page-frame cache, expose useful resource counters and lifecycle telemetry, and preserve exact query and snapshot behavior for the migrated family. Add focused service tests for eviction, pinned-capacity rejection, cancellation/failure behavior where applicable, reload, and copy-on-write. Update module documentation and the P10 plan only to the extent proven by implementation. Do not mark P10 complete until all required authoritative fact, context, and proof tables use the bounded policy and the whole-model gates pass.

## Execution Timeline

- 2026-10-24 08:23:37 UTC: Created this report before inspecting the current spill/build/reload paths.
- 2026-10-24 08:24 UTC: Confirmed that the fixed-row spill path binds every row family through `SemanticRowTable::attach_backing` and that the shared file remains mmap-backed. Type evidence also has post-build indexed reads and full-table scans, so a production migration needs safe copy-out access plus consumer adaptation.
- 2026-10-24 08:26 UTC: Added a paged-backed state to `SemanticRowTable`, including safe value reads, explicit rejection of legacy pointer/reference access, and copy-on-write materialization. Added a Core test for dense row identity and detachment.
- 2026-10-24 08:27 UTC: The first Core build failed on an unqualified templated type name; qualifying it fixed the module error. The second attempt found a test using the wrong namespace for the pre-existing global `SemanticRowTable`; correcting the import/use resolved it.
- 2026-10-24 08:29 UTC: Core build and CTest passed; the focused executable confirmed 5/5 page-access tests. Updated Core documentation and the P10 plan. The file-backed Class Recovery provider and table-family migration remain open.
- 2026-10-24 08:31 UTC: Built the Class Recovery and Global DFG libraries to verify the additive Core table API did not break service compilation; both libraries linked successfully.
- 2026-10-24 08:33 UTC: Rebuilt Core after adding append-overflow validation, reran the focused CTest and direct five-case executable, and confirmed the report/source diff has no whitespace errors.

## Implementation Details

Added paged-backed storage support to [`semantic_table.cppm`](../core/contracts/semantic_table.cppm). `SemanticRowTable::read` returns a copy from resident, contiguous, or paged storage; paged rows can be appended or materialized for copy-on-write mutation. Legacy `data`, iterator, index-reference, `front`, and `back` accessors reject paged backing rather than expose a pointer into an evictable frame. Copy construction and assignment preserve the shared paged view, and a mutation detaches only the modified table.

Added a contract regression in [`semantic_page_access_tests.cppm`](../core/tests/semantic_page_access_tests.cppm) verifying dense row reads, zero resident vector capacity while backed, exact row-byte accounting, rejection of unsafe legacy access, and COW isolation after append. Updated [`core/contracts/README.md`](../core/contracts/README.md) and the P10 progress note in [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

The production spill path in [`semantic_query_index_spill.cppm`](../services/class-recovery/src/semantic_query_index_spill.cppm) still uses the contiguous mapping and has not been changed in this increment. The bridge is now available for that migration, but no Class Recovery fact table has yet been attached to it.

## Problems and Resolutions

- The new `SemanticPagedRowView<Row>` is in the `recode::core::contracts` namespace while the existing `SemanticRowTable` template is a global module declaration. MSVC caught the missing qualification; the table now uses the fully qualified view type.
- The first test import assumed `SemanticRowTable` lived in the contracts namespace. MSVC caught the mismatch; the test now uses the existing global module declaration directly.
- The currently mapped `semantic_table.cppm` could not initially be edited in place (`ERROR_USER_MAPPED_FILE`). Inspection showed the source was readable and not marked read-only. A same-directory atomic replacement with a verified worktree path preserved the original content and allowed the edit; subsequent patches succeeded. No mapped file was force-deleted or recursively moved.
- The service integration remains incomplete. Existing post-build code uses contiguous references, iterators, and flat slices across many fact families; migrating only the table owner would make those consumers fail at runtime. The remaining implementation must adapt the service API and remove the mmap before it can claim a bounded process working set.

## Validation

- `.\build.bat core --test --gtest_filter=CoreSemanticPageAccessTest.*` (first attempt) - failed in about 2.3 seconds at C++ compilation because `SemanticPagedRowView<Row>` was not namespace-qualified in `SemanticRowTable`.
- `.\build.bat core --test --gtest_filter=CoreSemanticPageAccessTest.*` (second attempt) - failed in about 10.9 seconds at test compilation because the test imported `SemanticRowTable` from the wrong namespace.
- `.\build.bat core --test --gtest_filter=CoreSemanticPageAccessTest.*` (third attempt) - Core built successfully in RelWithDebInfo and CTest passed 1/1 in 0.06 seconds; command duration was about 32.7 seconds.
- `.\build\core\tests\core_domain_tests.exe --gtest_filter=CoreSemanticPageAccessTest.*` - 5/5 focused tests passed.
- `.\build.bat class_recovery` - RelWithDebInfo Class Recovery and Global DFG libraries linked successfully; the compile-only command took about 87.3 seconds. The test executable was not built or run in this mode.
- Final `.\build.bat core --test --gtest_filter=CoreSemanticPageAccessTest.*` after overflow validation - build completed in about 42.8 seconds and the filtered CTest passed 1/1 in 0.03 seconds; direct GoogleTest confirmed 5/5 cases.
- `git diff --check -- core/contracts/semantic_table.cppm core/contracts/README.md core/tests/semantic_page_access_tests.cppm` - no whitespace errors; Git reported only LF-to-CRLF normalization warnings for existing Windows-worktree files.
- Class Recovery tests were not run because the service still uses contiguous backing and its production behavior was not changed.

## Performance and Process Reflection

Elapsed wall time was about 9 minutes 42 seconds (08:23:37-08:33:19 UTC). Approximately 2 minutes were spent inspecting current storage/query call paths, around 4 minutes editing and reviewing the row-table contract/tests/docs, and about 2 minutes 57 seconds in Core and Class Recovery builds (two compile failures were included in that total). The two successful Core build/test passes took about 32.7 and 42.8 seconds; the Class Recovery/Global DFG compile-only build took about 87.3 seconds. The focused GoogleTest cases completed in under one second; CTest reported 0.06 and 0.03 seconds. One in-place source update initially encountered a live mapped section; a verified same-directory atomic replacement resolved it without changing unrelated files. The extra Class Recovery compile was useful evidence that the shared contract change still builds its service consumers, but it does not validate paged runtime behavior because the service has not adopted paged backing.

## Final Outcome

The Core row-table bridge for bounded page backing is implemented and validated, and the existing Class Recovery/Global DFG libraries still compile against it. The requested file-backed service provider, page-cache resource policy, migration of an authoritative fact family, snapshot/query equivalence, and service-level tests were not completed in this increment. P10 and the overall Program Semantic Model goal remain open.
