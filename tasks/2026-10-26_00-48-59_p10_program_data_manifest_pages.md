# P10 Program Data Manifest Page Backing

## Task Statement

Continue implementing the complete Program Semantic Model and class-recovery service described in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. For this implementation increment, move the authoritative machine-image data manifest (region digests, relocation facts, and per-module coverage identities) from ordinary owning-vector payloads into compact, bounded page-backed storage. Preserve the canonical snapshot representation, semantic model identity, validation behavior, provenance, cancellation and failure safety, and existing query/report behavior. Add focused tests for exact readback across eviction, bounded residency, snapshot round-trip, identity stability, opt-out behavior, and failed/cancelled spill. Keep the full PSM objective active and do not mark it complete while any plan gate remains open.

## Execution Timeline

- 2026-10-26 00:48:59 UTC - Created this report before implementation and audited the current manifest API, spill entry points, snapshot codec, service call sites, and tests.
- Audited the current machine-data manifest payload and confirmed that region digests, relocation equations, and per-module coverage identities were still three ordinary vectors. Identified fixed row/text segment representations that can reuse the existing bounded spill store.
- Added three compact record tables' codecs through `SemanticProgramDataRecordTable`, changed `SemanticProgramDataManifest` to store rows plus flat text arenas, and converted validation to aggregate module counts/coverage in linear passes while keeping overlap validation ordered by compact numeric extents.
- Integrated all six row/text segments into byte accounting, primary mapping or fact-page copy, cancellation checks, page-view creation, backing attachment, and aggregate family telemetry. Added the data manifest to all five production build/resume/projection spill entry points.
- Added direct spill assertions for exact readback after eviction and unchanged facts after budget failure/cancellation. Extended the relocation-normalized identity test to compare page-backed and primary-mapped builds and encode/decode the page-backed snapshot.
- Ran the first focused filter. It exposed stale report snapshots containing the former Global DFG inventory digest version and a missing context-row span field due to the bounded attribute capture limit. Updated only the two stale digest rows and removed the per-family byte span key; structured spill logs retain the byte count.
- Reviewed conversion high-water behavior and changed table assignment to release each consumed staging fact's variable-sized strings immediately after copying them into the canonical text arena.
- Rebuilt and reran the same focused filter after each corrective change. Final focused CTest invocation passed both registered CTest entries, including the selected identity and authoritative-spill checks.
- Final diff check completed without whitespace errors. Total elapsed wall time was approximately 33 minutes from report creation to final review around 01:22 UTC.

## Implementation Details

- Added [`semantic_program_data_record_table.cppm`](../core/contracts/semantic_program_data_record_table.cppm), which stores trivially copyable fixed rows in `SemanticRowTable` beside a flat `char` arena. Public `get`, iteration, and equality materialize owning values, so page eviction cannot expose dangling text.
- Added [`semantic_program_data_manifest.cppm`](../core/contracts/semantic_program_data_manifest.cppm) with fixed row codecs for region digests, relocation equations, and module coverage. `SemanticProgramDataManifest` now retains these record tables while leaving its scalar identity fields unchanged.
- Updated [`class_recovery.cppm`](../core/contracts/class_recovery.cppm) validation to aggregate rows by module in a single pass and sort compact numeric extents for overlap checks. It no longer rescans all machine-data rows for every module.
- Updated [`semantic_query_index_spill.cppm`](../services/class-recovery/src/semantic_query_index_spill.cppm) to include region/relocation/module row and text segments in spill limits, copy them in the existing bounded chunk loop, attach either paged views or the primary mapping, and report aggregate status. The page policy is default-on through `page_back_program_data_manifest`.
- Updated [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) to pass the data manifest at all five production spill sites. The builder's `assign()` path releases already-encoded source strings row by row, reducing temporary duplicate string residency; the full sorted staging vectors and growing text arenas can still overlap.
- Updated [`semantic_snapshot_codec.cppm`](../services/class-recovery/src/semantic_snapshot_codec.cppm) to batch-append the new record-table values through owning reads, without changing the portable snapshot row shape or model identity rules.
- Extended [`class_recovery_tests.cppm`](../services/class-recovery/tests/class_recovery_tests.cppm) for exact data readback after page eviction, spill-failure/cancellation preservation, page-backed and primary-mapped identity parity, and snapshot round-trip. Updated two generated report snapshots only for the current Global DFG inventory digest version.
- Synchronized [`core/contracts/README.md`](../core/contracts/README.md), [`services/class-recovery/src/README.md`](../services/class-recovery/src/README.md), and the P10 progress log in [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- The first focused run found two report snapshot mismatches at the Global DFG machine-data inventory identity line. The generated report used the current `gdf-machine-data-inventory-sha256-v3` identity while the snapshots still contained the old v2 digest. Comparison showed every other report line matched; updated only those digest fields.
- The same run reported a missing `authoritative_context_fact_row_count` span attribute in the spill test. Adding a dedicated program-manifest byte-count attribute had consumed one slot in the bounded span capture buffer. Removed that span field while retaining the family backing flag, family summary, global file-byte count, and exact family byte count in the structured spill log.
- The first two test-enabled builds recompiled many C++ module dependents after CMake/test graph refreshes. No source compilation errors or worktree/agent conflicts occurred.
- The manifest builder still constructs sorted staging vectors before table assignment. Row-by-row release of consumed strings reduces overlap but does not establish a hard whole-build peak-memory bound; that remains an explicit P10 limitation.

## Validation

- `build.bat class_recovery --clean` - passed. One clean configure/build; approximately 124 seconds based on the command tool's cumulative waits. The wrapper refreshed vcpkg/CMake and built the production target graph.
- `build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryIdentityTest.DerivesRelocationNormalizedModuleDataIdentity` - run three times. First run failed after approximately 233 seconds: the two stale report digests and the bounded-span attribute displacement described above. The corrected run passed in approximately 177 seconds; after the row-by-row staging release change, the final run passed in approximately 222 seconds. The final CTest result was 2/2 registered entries passed, total test time 3.13 seconds. The `class_recovery_tests` entry ran the selected cases; the loader-identity executable also completed under the wrapper's filter.
- The selected tests check page-backed region/relocation/module row and text segments, equality after reads that evict pages under a one-page cache, unchanged manifest values after size-budget rejection and cancellation, primary-mapping opt-out, identity parity, and snapshot encoding/decoding.
- `git diff --check` - run five times; passed with no whitespace errors. Git printed only repository LF/CRLF normalization notices on the first checks.
- The complete Class Recovery test suite and the full project suite were not run for this focused storage increment. Earlier broad PSM test evidence remains recorded in the design plan; the overall P10 resource and persistence gates remain open.

## Performance and Process Reflection

- Total wall-clock time: approximately 33 minutes, measured from the report start timestamp to the final check around 01:22 UTC.
- Investigation, editing, documentation, and review took approximately 20 minutes 24 seconds, estimated by subtracting the measured command wait time from total wall time. Clean build and three test-enabled build/test invocations consumed approximately 12 minutes 36 seconds in total.
- Validation command counts: one clean production build; three executions of the same focused `--test` command; five diff whitespace checks. The first focused test invocation failed and two later invocations passed. Test-target build time dominated runtime; final CTest execution itself took 3.13 seconds.
- The wrapper's initial `--test` configuration had to refresh the test target graph and compile many modules; later imported-module changes again triggered broad dependent recompilation. No parallel agents, worktree conflicts, rebases, or blocked files occurred.
- A similar increment would be faster if all exported-module interface and spill-policy changes were grouped before the first test-enabled build. The focused test filter was useful because it still built the real test target while limiting execution to the two changed behaviors.

## Final Outcome

This increment is complete: the machine-data region, relocation, and module-coverage facts use compact row/text tables with default bounded page backing, primary-mapping opt-out, snapshot/identity parity, and focused passing tests. The complete Program Semantic Model objective remains active. P10 still needs bounded whole-build staging/RSS evidence, remaining source-manifest and proof/text payload coverage, source-body eviction equivalence, disk-failure generation rollback, the snapshot matrix, and the representative 200,000-function resource gate; this report does not mark the overall goal complete.
