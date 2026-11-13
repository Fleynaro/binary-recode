# Execution Report: P10 Authoritative Fact Storage

## Task Statement

Continue implementing the complete Program Semantic Model / class-recovery service in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. Audit P10's unfinished authoritative-fact storage work and implement a concrete slice: store the dense source-node occurrence directory as fixed-layout rows that can participate in the existing bounded spill mapping. Preserve dense occurrence IDs, query behavior, and the portable snapshot schema. Cover file-backed reads, copy-on-write, snapshot reload, and telemetry in tests; update the plan and module documentation; run the focused Class Recovery validation. Do not claim P10 or the overall PSM objective complete while its remaining storage and scale gates are open.

## Execution Timeline

- **2026-10-23 17:02:14 UTC:** Started this continuation and created this report before inspecting the current implementation state.
- Audited the P10 checklist and current row-table/spill implementation. The occurrence directory was still a whole-model `std::vector<SemanticOccurrence>`, despite serving as the dense foreign-key directory for nearly every semantic fact.
- Converted the occurrence directory to `SemanticRowTable`, included it in the shared temporary mapping, preserved snapshot JSON batching with `append_from`, and added storage-equivalence and copy-on-write assertions.
- First compile attempt failed after 22.94 seconds because the snapshot batch appender was specialized for `std::vector`; changed the occurrence case to `SemanticRowTable::append_from`.
- Second compile attempt took about 114.9 seconds and found test code requiring `cbegin` and `resize`; added those documented vector-like APIs to `SemanticRowTable`.
- The next full Class Recovery run took about 212.2 seconds and found six telemetry assertions failing: the new build-span metrics exceeded its captured attribute budget and displaced older lifetime/vbtable metrics. Moved detailed occurrence accounting to the spill span, where the fixed table is actually mapped.
- Final focused build/test command took about 202.2 seconds and passed all registered Class Recovery checks.
- **2026-10-23 17:22:14 UTC:** Scoped `git diff --check` completed with exit code 0. Git emitted only its existing LF-to-CRLF working-copy notices.
- **2026-10-23 17:24:26 UTC:** Finalized this execution report after reviewing the passing CTest log and the remaining scale limitation.

## Implementation Details

- [`core/contracts/class_recovery.cppm`](../core/contracts/class_recovery.cppm) now declares `ProgramSemanticModel::occurrences` as `SemanticRowTable<SemanticOccurrence>` and asserts that `SemanticOccurrence` is trivially copyable. Its row handles and JSON representation remain unchanged.
- [`core/contracts/semantic_table.cppm`](../core/contracts/semantic_table.cppm) adds documented `modify`, `cbegin`, `cend`, and `resize` operations. `modify` materializes a copied backed table before writing, preserving generation isolation.
- [`services/class-recovery/src/semantic_query_index_spill.cppm`](../services/class-recovery/src/semantic_query_index_spill.cppm) adds occurrence rows as mapping slot 47. They are included in aggregate resident/mapped-byte calculations, cancellation-aware copying, binding, cleanup, and row-count/row-width/backed-byte telemetry. The existing per-model and process spill quotas are unchanged.
- [`services/class-recovery/src/semantic_snapshot_codec.cppm`](../services/class-recovery/src/semantic_snapshot_codec.cppm) appends bounded decoded occurrence batches through `SemanticRowTable::append_from`; the external JSON shape is unchanged.
- [`services/class-recovery/src/class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) passes occurrences through build, resume, projection, and re-index spill paths. Group/domain back-reference writes use `modify` before the immutable model is published.
- [`services/class-recovery/tests/class_recovery_tests.cppm`](../services/class-recovery/tests/class_recovery_tests.cppm) extends storage equivalence to require backed occurrence rows, exact mapped row-byte accounting, copy-on-write isolation, and backed occurrences after snapshot reload.
- Updated [`core/contracts/README.md`](../core/contracts/README.md), the Class Recovery service/source/test READMEs, and the P10 checkpoint in [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).
- The row's current natural layout is 24 bytes on the configured ABI: at the plan's illustrative 100 million occurrences, this is about 2.4 GB before other tables. That exceeds the current 2 GiB per-model spill ceiling by itself, so this slice reduces ordinary heap residency when it fits but does not pass the large-corpus storage gate. A denser occurrence encoding and measured sizing remain necessary.

## Problems and Resolutions

- Snapshot batch assembly accepted only `std::vector<Row>`, so changing the durable occurrence table initially failed to compile. The occurrence batch now uses the table's native append operation, retaining its bounded-batch lifetime.
- Existing fixture code called `cbegin()` and `resize()` on the public occurrence container. Added documented vector-like methods rather than rewriting unrelated fixtures; resize also detaches backed data before mutation.
- Three new occurrence attributes on the aggregate build span caused its telemetry attribute limit to omit older end-of-span lifetime and virtual-base counts. Removed those attributes from the build span and kept occurrence row count, width, and backed-byte data on the dedicated spill span. The six associated tests pass afterward.
- The mapping remains OS-paged rather than an application-enforced hard resident-page working set. The temporary mapping is not a durable compact-generation format, and no 200,000-function resource benchmark was run.

## Validation

- `git diff --check -- <touched source, test, README, plan, and task-report paths>` — exit code 0; Git printed line-ending conversion notices only.
- `.\build.bat class_recovery --test` — run four times:
  - 22.94 s: compile failure from vector-only snapshot batch append; fixed with `append_from`.
  - About 114.9 s: compile failure from missing `cbegin`/`resize` compatibility; fixed by adding documented table methods.
  - About 212.2 s: build succeeded; Class Recovery GoogleTests had 6 telemetry-only failures while Mermaid validation passed; fixed the build-span attribute overflow.
  - About 202.2 s: passed. CTest 2/2; GoogleTest 210 passed and one process-quota worker was intentionally skipped; Mermaid validation passed (22.78 s). GoogleTest execution took 48.47 s.
- Final test log: [`LastTest.log`](../build/Testing/Temporary/LastTest.log).

## Performance and Process Reflection

- Total wall-clock duration was approximately 20 minutes, from 17:02:14 to 17:22:14 UTC. Exact investigation/editing subtimers were not recorded; by subtracting the measured build-command time (about 9 minutes 12 seconds total) from elapsed time, roughly 10 minutes 48 seconds went to inspection, design, editing, test-failure diagnosis, and documentation.
- The build/test wrapper was run four times. The first two stops were compile errors; the third was a genuine test-command failure caused by telemetry attribute truncation; the fourth passed. Retrying the full suite was justified because the occurrence container is used throughout the service and tests, and the final telemetry correction affected existing aggregate instrumentation.
- The successful run used the focused `class_recovery` mode, not the full repository suite. CTest ran `class_recovery_tests` and Mermaid validation. The focused suite is the narrowest registered validation that exercises the shared Core table contract, semantic snapshot codec, service, and reports.
- Investigation/editing were interleaved and are estimates rather than instrumented durations. No parallel agents, worktree conflicts, rebases, or duplicated implementation work occurred. Git's line-ending notices added noise but did not cause retries.
- A faster workflow would compile the Core contract and Class Recovery library before enabling all test translation units, then run the single storage-equivalence test before the full focused suite. The current wrapper rebuilds many imported C++ module test units after the public table contract changes, so each full attempt costs several minutes.
- The useful immediate memory effect is bounded by the existing 64 MiB resident threshold and 2 GiB per-model/4 GiB per-process mapping caps. The 24-byte row estimate indicates that this one fact family could exceed the per-model cap at 100 million occurrences; do not treat the implementation as a verified 200,000-function solution.

## Final Outcome

- Completed this storage slice: occurrence rows now spill with the other fixed-layout semantic tables, preserve query and snapshot behavior, detach safely on copy-on-write edits, and have focused coverage and telemetry.
- Intentionally left P10 open: hard application-controlled page residency, durable compact generation publication, compacting nested proof/context payloads, equivalence after broad source-body eviction, and representative 200,000-function RAM/disk/throughput measurement.
- The complete Program Semantic Model objective remains active. The current occurrence row width also needs a more compact encoding before the illustrative 100-million-row case can fit the existing per-model spill limit.
