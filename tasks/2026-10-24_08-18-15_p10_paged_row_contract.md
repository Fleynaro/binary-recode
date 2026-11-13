# P10 Increment: Pinned-Page Row Access Contract

## Task Statement

Continue the active Program Semantic Model implementation by starting the API migration required for a truly bounded application-controlled page working set. Add a Core contract for accessing fixed-layout semantic rows through bounded pinned page leases, retaining exact source offsets and stable row identity without exposing raw pointers that can outlive a lease. Add focused contract tests and documentation. Keep existing behavior compatible while the service migrates table families incrementally, and do not claim P10 complete until the authoritative fact/context/proof tables actually use the bounded provider and the required query, snapshot, cancellation, and resource validations pass.

## Execution Timeline

- 2026-10-24 08:18:15 UTC: Created this report before beginning the paged-row API work. Current-state inspection confirmed P10 remains unchecked and the existing `SemanticRowTable` exposes raw contiguous pointers/spans.
- 2026-10-24 08:19 UTC: Added the Core page-store/lease contract and a checked fixed-layout row view that copies rows across page boundaries.
- 2026-10-24 08:20 UTC: Added four Core tests covering hard frame capacity, pinned-frame rejection, safe eviction, cross-page row copies, and invalid row extents; registered the modules and documented that Class Recovery has not migrated yet.
- 2026-10-24 08:21 UTC: The first build invocation used `build.bat` without a PowerShell current-directory prefix and failed before starting the build. Retried with `.\build.bat`; Core built and the filtered CTest target passed.
- 2026-10-24 08:22 UTC: Ran the test executable directly to record the focused case count (4/4 passed), checked the patch for whitespace errors, and added a P10 progress note without checking the P10 gate.

## Implementation Details

Added [`semantic_row_page_store.cppm`](../core/contracts/semantic_row_page_store.cppm), which defines `ISemanticRowPageStore`, immutable `PageLease`, and bounded residency counters. The provider contract requires a hard frame count and a resource error when all frames are pinned. Added [`semantic_paged_row_view.cppm`](../core/contracts/semantic_paged_row_view.cppm), which validates row ranges and copies a fixed-layout row while acquiring only the pages needed for that row; its returned value owns no pointer into evictable storage, including when a row spans pages.

Added [`semantic_page_access_tests.cppm`](../core/tests/semantic_page_access_tests.cppm) with a deterministic bounded LRU fake and four tests. Registered both modules in [`core/CMakeLists.txt`](../core/CMakeLists.txt), added the test to [`core/tests/CMakeLists.txt`](../core/tests/CMakeLists.txt), re-exported the contract through [`contracts.cppm`](../core/contracts/contracts.cppm), documented the APIs in [`core/contracts/README.md`](../core/contracts/README.md), and recorded the API groundwork in [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

This is a prerequisite contract only. The service still writes and binds `SemanticRowTable` through a contiguous mmap and has not adopted `ISemanticRowPageStore`; therefore there is no claim that P10's runtime spill path has an application-controlled resident-page cap.

## Problems and Resolutions

- `SemanticRowTable` continues to expose stable contiguous row pointers and string/span slices, which cannot safely become LRU-evictable. This increment adds a separate copy-out contract without silently changing those existing lifetimes. The remaining service migration must replace those escaping views with page-scoped or value-based reads.
- The initial PowerShell invocation `build.bat core --test --gtest_filter=CoreSemanticPageAccessTest.*` failed in approximately 0.17 seconds because PowerShell does not resolve a batch file in the current directory by bare name. Re-running `.\build.bat core --test --gtest_filter=CoreSemanticPageAccessTest.*` succeeded; this was a shell invocation issue, not a source/build failure.

## Validation

- `.\build.bat core --test --gtest_filter=CoreSemanticPageAccessTest.*` — Core and its test executable built in RelWithDebInfo; registered `core_domain_tests` CTest passed 1/1. Build command duration was about 40.6 seconds on the first build and 35.9 seconds after adding the pinned-cache-exhaustion case.
- `.\build\core\tests\core_domain_tests.exe --gtest_filter=CoreSemanticPageAccessTest.*` — 4/4 focused tests passed.
- `git diff --check -- core/CMakeLists.txt core/contracts/contracts.cppm core/contracts/README.md core/tests/CMakeLists.txt` — no whitespace errors; Git emitted only the existing working-copy line-ending normalization warning for `core/contracts/README.md`.
- Full Class Recovery tests and service-level page-store tests were not run because the Class Recovery implementation is not yet wired to this contract.

## Performance and Process Reflection

Elapsed wall time was about 4 minutes 33 seconds (08:18:15–08:22:48 UTC). Roughly 2 minutes were spent editing and reviewing the contract/tests, about 35 seconds inspecting build/test conventions and the existing P10 boundary, and about 1 minute 16 seconds in two build invocations including the one-time reconfigure and compile. The filtered CTest executions reported 0.14 and 0.06 seconds; the direct four-case GoogleTest run completed in under one second. One failed shell invocation cost under one second; no build retries were needed. The narrow Core target was appropriate because this increment changes Core contracts and unit tests only. The concrete efficiency improvement for the next step is to migrate one authoritative fact family end-to-end, then expand to shared text/proof arenas, instead of attempting to convert every table consumer in one change.

## Final Outcome

The bounded page access contract and four focused tests are implemented and pass the MSVC Core build. The full P10 requirement remains open: service spill files, authoritative fact/context/proof tables, snapshots, and consumers still use contiguous mapped spans, and no 200,000-function residency measurement has been performed. The active Program Semantic Model goal remains open.
