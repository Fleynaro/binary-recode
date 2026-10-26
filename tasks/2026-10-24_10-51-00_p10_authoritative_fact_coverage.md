# P10 Authoritative Fact Coverage

## Task Statement

Continue implementing the complete Program Semantic Model and Class Recovery service in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. Starting from the current worktree, inspect the remaining P10 requirements and implementation, choose a concrete next increment toward compact, bounded storage of authoritative semantic facts, and implement it with checked access, focused tests, observability, and English documentation. Preserve model identity, provenance, snapshot compatibility, query behavior, and the 200,000-function planning baseline. Keep the overall goal active unless every specified requirement and validation gate is proven complete.

## Execution Timeline

- 2026-10-24 10:51:00 UTC: Created this report before inspecting the current worktree and P10 checklist.
- 2026-10-24 10:53 UTC: Confirmed P10's remaining unchecked gate is application-bounded storage for authoritative fact/context/proof tables. Selected fixed field-observation rows as the next high-value family; their bit-map, affine-term, and text arenas are separate and will remain explicitly outside this increment.
- 2026-10-24 10:54 UTC: Updated `SemanticFieldObservationTable` to read its fixed row through the checked page API and added default page backing for that row segment, sharing the existing cross-provider cache and fact-page file.
- 2026-10-24 11:00–11:06 UTC (approx.): Ran focused builds. The first build exposed a telemetry-capture test failure; removing per-family span attributes preserved the bounded capture contract while retaining family metrics in the lifecycle log. A follow-up compile found a missing const row-segment accessor; added the accessor and reran the three focused cases successfully.
- 2026-10-24 11:13 UTC: Audited the resulting contract and docs, recorded the remaining payload-arena limitation in the P10 plan, and finalized this increment's report. Total elapsed wall time from report creation: approximately 22 minutes 20 seconds.

## Implementation Details

The semantic index's authoritative facts are normalized records derived from Global DFG, rather than duplicated P-code bodies. For this increment the record family is `SemanticFieldObservationRow`: it captures an object-group owner, byte displacement, access width, logical bit range, affine array stride, source operation/value occurrence handles, evidence strength, context, and projection provenance. Flat bit-mapping, affine-term, guard-text, and hypothesis-text arenas remain separate payload segments. The row keeps compact coordinates and provenance handles so consumers can inspect a field fact and trace it back to source evidence.

- [`core/contracts/class_recovery.cppm`](../core/contracts/class_recovery.cppm): field-table access now reads the fixed row via checked copied-row reads; const segment accessors expose whether the row and payload segments are resident, contiguous-backed, or paged-backed.
- [`services/class-recovery/src/semantic_query_index_spill.cppm`](../services/class-recovery/src/semantic_query_index_spill.cppm): added the default-on `page_back_field_observations` policy and included field rows in the aligned immutable fact-page file and shared per-model/process page-cache policy. The variable-sized side arenas continue using the primary spill mapping.
- [`services/class-recovery/tests/class_recovery_tests.cppm`](../services/class-recovery/tests/class_recovery_tests.cppm): the spill contract test verifies exact field-row reads, 16-byte pages, a one-page cache, and the payload-arena backing boundary while retaining COW coverage.
- [`services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm`](../services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm): two guarded cross-function field integrations assert that field rows are actually page-backed after forced spill.
- [`core/contracts/README.md`](../core/contracts/README.md) and [`services/class-recovery/src/README.md`](../services/class-recovery/src/README.md): document the six supported fixed-row families and explicitly delimit the field payload-arena and whole-model RSS limitations.
- [`todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md): records this incremental P10 coverage without checking the phase gate.

## Problems and Resolutions

- The first focused test run failed because newly added per-family span attributes displaced an existing context-route attribute from the bounded telemetry capture used by the test. Removed the new per-family span attributes; page-cache totals remain in aggregate span telemetry, and per-family enabled/byte values remain in the lifecycle log. The rerun passed.
- The first compile after adding service-level backing assertions failed because `SemanticFieldObservationTable` did not expose a const `row_segment()` accessor. Added const accessors for the row and side-arena segments, then rebuilt and reran the selected tests successfully.
- A PowerShell inspection attempt used `awk`, which is unavailable in that shell. It made no repository changes; subsequent inspection used PowerShell's native `Get-Content` and `Select-Object`.
- The existing COW contract necessarily materializes a mutable copy into resident rows. This is intentional: the immutable source backing remains unchanged and page-backed references do not escape leases.

## Validation

Focused validation command:

```powershell
.\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryRegularTypeGraph.ProjectsGuardedSharedHelperFieldsWithSeparateContexts:ClassRecoveryRegularTypeGraph.ImportsDistinctCallerGuardsIntoOneSharedCalleeView
```

- Final run passed: 1/1 selected CTest target; all three selected GoogleTests passed. GoogleTest runtime was 0.74 seconds; CTest reported 1.63 seconds total. The full command, including the incremental C++ module build, took approximately 5.5 minutes (estimated from the tool's 30-second initial wait plus completion wait).
- One earlier focused run passed only the low-level spill test after the telemetry fix; the final run additionally covered both field projection integrations. One intermediate attempt failed at compile time due to the missing const accessor and was resolved before the final run.
- The full Class Recovery suite, full repository suite, large-baseline RSS/throughput benchmark, and source-body-eviction equivalence were not run in this increment. The narrow selection was chosen to cover page policy, field row contents, checked query paths, and cross-function guarded field projections without paying for unrelated suites.

## Performance and Process Reflection

Elapsed wall time was approximately 22 minutes 20 seconds (10:51–11:13 UTC). Investigation and implementation were interleaved; estimated active inspection/editing/documentation time was about 7 minutes, and the three focused build attempts plus the compile retry consumed about 15 minutes of wall time. The completed test process itself took under two seconds; C++ module dependency rebuilding dominated each command. Counts: the low-level spill test ran twice and passed on the second run; the two service integrations ran once each and passed in the final run; one extra build attempt failed to compile before the const accessors were added. Durations for individual attempts are estimates from tool wait intervals: about 5 minutes 15 seconds for the first failure, 5 minutes for the low-level pass, and 5 minutes 30 seconds for the final three-test pass; the missing-accessor compile retry was short relative to those and is included in the approximate total build time. No agent/worktree conflicts or duplicated implementation occurred. A similar task would be faster if common module dependency rebuild time were measured/cached separately and the focused test filter were selected before the first build; continuing to avoid full-suite reruns kept validation focused. The unavailable `awk` attempt was a small shell mismatch and was replaced immediately with native PowerShell inspection.

## Final Outcome

This increment is complete: fixed field-observation rows now use default-on bounded page backing, checked reads, shared cache/file ownership, focused regression coverage, and updated English documentation. The bit-map, affine-term, and text arenas remain in the primary spill mapping; this increment does not establish a whole-model RSS bound. P10 and the larger Program Semantic Model objective remain active because other fact/context/proof tables, build-time overlap, source-body-eviction equivalence, durable compact generation details, and the representative 200,000-function resource/throughput gate remain outstanding.
