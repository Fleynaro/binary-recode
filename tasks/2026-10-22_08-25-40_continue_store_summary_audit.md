# Task Execution Report: Continue Store-Summary Residency Audit

## Task Statement

Continue the Class Recovery PSM temporary-residency optimization from clean checkpoint `9a92b92c`. Audit the
per-function store-address summaries used to decide whether local STOREs can reach field LOADs. Prove the last
consumer before releasing any summaries; preserve every memory-source alternative and unresolved frontier. Add bounded
release telemetry, regression coverage, and synchronized service/source/test documentation. Run focused and full Class
Recovery validation, record commands and timings, commit the checkpoint, and continue with the next safe optimization.

## Execution Timeline

- 2026-10-22 08:25:40 UTC - Started from clean checkpoint `9a92b92c` after releasing the memory-writer propagation adjacency.
- 2026-10-22 08:26-08:28 UTC (approx.) - Traced every read of the four nested store-address indexes and their per-function flags. The last read is inside the field LOAD candidate scan; later model finalization uses only the captured interprocedural-writer count.
- 2026-10-22 08:28-08:32 UTC (approx.) - Added post-scan release telemetry, the two-hop nested STORE fixture assertions, and synchronized service/source/test documentation. Scoped the estimate to measurable vector/bucket capacity, string keys, and map-value payloads.
- 2026-10-22 08:28-08:30 UTC (approx.) - First focused run built the changed service and dependent modules but failed one test assertion: the expected interprocedural-writer count was 3, while the fixture correctly reports 2 caller functions. Mermaid validation passed.
- 2026-10-22 08:30 UTC (approx.) - Corrected the test expectation and confirmed the focused route test passed, preserving both memory fragments and the two invocation hops.
- 2026-10-22 08:31 UTC (approx.) - Ran the full Class Recovery suite successfully; then added assertions for lifecycle-log strategy and estimate scope and repeated validation against the final source.
- 2026-10-22 08:32-08:35 UTC - Final filtered build/test and final full Class Recovery suite passed. Final CTest result was 2/2 entries passed.
- 2026-10-22 08:36 UTC - Committed the verified store-summary release checkpoint; the worktree is clean.

## Implementation Details

The local STORE filter builds per-function space sets, exact normalized base/range maps, maximum write-width maps,
unknown-address-space sets, and three function flags. The audit showed these containers are read only by
`may_have_local_store_source` and the field memory-source candidate loop. Immediately after that loop, the service now
captures the interprocedural-writer count required by the final stage telemetry and swaps out the nested address maps
and all three flags before the later projections create their indexes.

The new `class_recovery.release_consumed_store_address_summaries` span and `Released consumed local STORE address
summaries` log report function/space/base/range counts, unknown and unscoped-store counts, writer counts, the final
consumer, a deliberately scoped byte estimate, and zero remaining staging slots. The estimate includes vector
capacity, hash bucket capacity, owned key character buffers, string/map value payloads, and range-row payloads; it
excludes tree links, hash-node overhead, allocator metadata, and deque-style indirect storage. The prior direct-route
and nested memory-source facts remain unchanged. Updated [service documentation](../services/class-recovery/README.md),
[source notes](../services/class-recovery/src/README.md), and [test index](../services/class-recovery/tests/README.md).

## Problems and Resolutions

The first focused execution exposed an incorrect test oracle: `interprocedural_writer_function_count` counts callers
whose callee may write, so it is two for the caller and relay; the leaf's direct STORE does not increment that separate
count. Updated the expected value from three to two and retained independent assertions for populated local STORE
summaries, both call edges, zero release remainder, and the composed memory result. No implementation defect was found.

## Validation

- `git diff --check` - passed before validation; the final implementation also compiled and passed the focused and full tests. Repository line-ending normalization notices were emitted, with no whitespace errors.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryMemoryStateIntegration.ComposesNestedCalleeStoreFragmentsAcrossRoute` - run three times. First run built 54 Ninja actions and failed only the test's incorrect count expectation; CTest reported Mermaid validation passed and the filtered executable failed in 0.08 seconds. Second run passed 2/2 CTest entries in about 34.9 seconds. Final run, after the last telemetry assertions, passed 2/2 in about 133.2 seconds while rescanning/rebuilding affected C++ modules.
- `.\build.bat class_recovery --test` - run twice; both runs passed 2/2 CTest entries. The final run used the final source: test executable 13.95 seconds, Mermaid validation 21.67 seconds, total test time 35.64 seconds and command wall time about 35.6 seconds. No rebuild actions were needed.
- No formatter or static-analysis tool was run, per repository instructions.

## Performance and Process Reflection

Elapsed wall time through final validation was about 10 minutes 18 seconds. Investigation and editing took roughly 4
minutes; build/test commands consumed about 6 minutes 10 seconds, including about 133 seconds for the final module
rescan/rebuild, two additional focused/full test cycles, and the one failed-oracle rerun. The filtered command ran three
times and the full command twice. The first failure was a test expectation issue, resolved on the next run; compilation
and Mermaid validation succeeded each time. No parallel-agent, worktree, or merge conflicts occurred. The narrowed
last-reference search correctly identified all post-scan reads before release; future runs can save time by avoiding a
full suite before final telemetry edits, then running it only once after the last source/test change.

## Final Outcome

Committed as a separate checkpoint. The local STORE candidate summaries now release immediately after their last
LOAD-filtering consumer; the final memory-state result and its downstream scalar telemetry remain intact. Focused and
full Class Recovery validation both pass on the final source. The next staging candidate should be selected by a fresh
last-consumer audit after this checkpoint.
