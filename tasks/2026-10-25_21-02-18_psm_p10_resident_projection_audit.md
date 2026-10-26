# PSM P10 Resident Projection Audit

## Task Statement

Continue implementing the Program Semantic Model resource requirements. Inspect the 200,000-function baseline and current build pipeline to identify the largest remaining retained-memory contributors after the existing compact-index and paging work. Quantify the contributor and its expected impact, implement one safe bounded-storage or compaction improvement where the evidence supports it, preserve model identities and query semantics, update relevant documentation and performance reporting, and run focused validation. Do not claim P10 complete unless the measured resident working set satisfies the documented resource gate.

## Execution Timeline

- 2026-10-25 21:02 UTC: started the next P10 audit after the full Class Recovery suite passed; baseline process sampling showed approximately 5.9 GB working set during the 200k-oriented full run.
- 2026-10-25 21:08–21:13 UTC: traced ABI/effect-profile consumers through the build. All graph-backed consumers finish before `release_consumed_graph_projections`; manifests need the profiles later for stable identity, snapshot encoding, and queries.
- 2026-10-25 21:13 UTC: moved admitted profiles into their matching manifests at graph-projection release, added vector-capacity transfer telemetry, and extended the 200k fixture to compare retained profiles.
- 2026-10-25 21:14–21:20 UTC: the first 200k VERIFY attempt completed semantic construction but failed because the test filtered for span outcome `ok`; the `released` result is classified as `other`. Relaxed the lookup to select the unique span by name.
- 2026-10-25 21:20–21:27 UTC: the corrected 200k VERIFY passed. A focused profile persistence/snapshot round-trip test also passed.

## Implementation Details

`SemanticFunctionManifest` previously deep-copied both optional machine profiles from each detached graph as soon as the manifest row was constructed. The graph copy remains necessary until all interprocedural and machine-effect stages finish, so this left two copies of each profile resident through the remainder of model construction. The builder now leaves those manifest fields empty while graph-backed stages run, then moves the profile optionals into the matching dense manifest row immediately before the detached graph is destroyed. A dense-index and `FunctionKey` check fails closed if the graph/manifest order is inconsistent. Unadmitted suffix graphs in a partial model are still counted as released rather than transferred.

The release span separately records the number of manifests receiving profiles, nested profile-vector capacity transferred, and the equal amount of duplicate nested vector capacity avoided. The 200k test verifies that the first, middle, and last sampled manifests still contain the exact ABI profile and asserts that all 200,000 profile-bearing functions were transferred. [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) and [`class_recovery_stress_tests.cppm`](../services/class-recovery/tests/class_recovery_stress_tests.cppm) contain the change and regression coverage.

In the current Microsoft x64 200k fixture, this removed a second copy of 305,600,000 bytes (about 291.6 MiB) of nested profile vector capacity from the build overlap. The semantic-model phase still peaked at 6,090,608,640 private bytes and 5,842,751,488 working-set bytes in this run. Those process counters are a single-run high-water sample, not a controlled before/after RSS attribution; this optimization reduces a precisely counted overlapping copy but does not establish the whole-process P10 budget. The final model still retains its per-function profile payloads.

## Problems and Resolutions

- The first filtered 200k run failed after model construction because the test expected span outcome `ok`, while the release span's explicit result `released` maps to outcome `other`. The span itself and the model build were successful. The assertion now locates the span by its stable name; the subsequent 200k VERIFY passed.
- The test emitted one OpenTelemetry OTLP client error warning during setup, but telemetry capture remained active, all required spans were present, and the test completed. No code change was required for that environment warning.

## Validation

- `services\\class-recovery\\build.bat --test --gtest_filter=ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsPerCallContexts` — first CTest attempt failed after 281.57 seconds on the span-outcome assertion described above; compilation and semantic model construction completed.
- `services\\class-recovery\\build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsPerCallContexts` — passed, CTest 1/1 in 412.62 seconds. Verified the 200k function/context counts, ABI manifest preservation, traversal/report generation, and profile-transfer telemetry. Generated performance artifact: `build/test-reports/class_recovery/performance/TwoHundredThousandFunctionInventory.performance.md`.
- `services\\class-recovery\\build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoverySnapshotTest.PersistsInspectableFunctionMachineProfiles` — passed, CTest 1/1 in 0.16 seconds; verified ABI and effect profile equality, snapshot encoding/decoding, and migration behavior after delayed ownership transfer.
- `git diff --check -- services/class-recovery/src/class_recovery_service.cppm services/class-recovery/tests/class_recovery_stress_tests.cppm` — passed; Git only reported its configured LF-to-CRLF conversion notice.
- The full Class Recovery suite was not repeated for this narrow change. It had passed before this change; the 200k regression and focused profile snapshot test were run after it.

## Performance and Process Reflection

The audit ran from 21:02:18 to 21:28:06 UTC (25 minutes 48 seconds). Approximately 8–10 minutes were spent inspecting consumers, editing, and reviewing accounting; approximately 12 minutes were spent in the two long 200k test attempts, with the remainder in tool startup/build and report updates. These phase estimates are reconstructed from command timestamps; exact editor time was not measured. The C++ module rebuild was incremental and completed through the repository wrapper. The 200k fixture was intentionally the narrow scale check because the change affects whole-program profile ownership; one 281.57-second attempt was repeated after correcting a test-only span selector. The separate profile/snapshot check took 0.16 seconds. No broad suite was rerun to avoid repeating an eight-minute suite without additional coverage value. The process can be faster next time by selecting telemetry spans by stable name/result contract before the first multi-minute run and by capturing a pre-change process baseline before replacing the generated performance artifact.

## Final Outcome

The targeted overlap copy is removed without changing manifest values, model identity, or snapshot representation. The 200k measurement counted 305.6 MB of nested profile-vector capacity transferred and avoids an equal duplicate vector payload while graph projections and manifests overlap. The current run still reached approximately 5.84 GB working set, and the durable model continues to store profile payload per function. P10 and the overall PSM goal remain incomplete: whole-build residency, remaining duplicated/unpaged manifest and proof payloads, disk/cancellation rollback, body-eviction equivalence, and the documented representative RAM/disk/throughput gates still need evidence and implementation.
