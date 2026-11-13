# PSM STORE/LOAD Bit-Range Composition

## Task Statement

Continue an important P5 milestone in the Program Semantic Model. Re-evaluate the recent big-endian interprocedural memory/type-flow rejection by composing the reaching STORE's source-value-to-physical-memory map with the destination LOAD's value-to-physical-memory map. When the composed mapping is one exact logical interval, propagate range-qualified type use through it without widening the source range. Preserve guards, certainty, transformation semantics, call and memory provenance, and the original physical mapping facts. Keep genuinely non-affine mappings explicit and out of scalar type propagation. Add focused tests, refresh and inspect the paired reports, validate the Markdown diagrams, and keep the larger PSM implementation goal active.

## Execution Timeline

- 2026-11-05 03:54:35 UTC: Started this milestone and created this task report in the current worktree.
- Around 04:02 UTC: Compared the big-endian STORE and LOAD bit maps. Both use physical address-order coordinates; composing the matching permutations yields logical source bits `[0,32)` to LOAD bits `[0,32)`.
- Around 04:08 UTC: Implemented bounded map composition, logical-range transfer, and positive/negative helper tests. Strengthened the interprocedural big-endian fixture.
- 2026-11-05 04:09 UTC (approx.): Started snapshot REWRITE build/test; build and filtered tests passed in 297.6 seconds.
- 2026-11-05 04:14 UTC (approx.): Started snapshot VERIFY build/test; build and filtered tests passed in 197.3 seconds.
- 2026-11-05 04:18 UTC (approx.): Inspected the regenerated semantic-model and raw Global DFG reports; their generated and checked-in copies had matching SHA-256 hashes.
- Around 04:19 UTC: Ran 19 memory-state and mapping tests and parsed all class-recovery report diagrams successfully.
- Around 04:24 UTC: A direct incremental CMake build failed because it lacked the Visual Studio include environment. Re-ran the incremental VERIFY via `build.bat`; the test module compiled and the focused suite passed.
- 2026-11-05 04:26 UTC: Re-ran the 19-test memory-state/mapping filter against the final binary and checked report hashes and volatile markers.
- 2026-11-05 04:29 UTC: Completed the final `git diff --check` and updated this execution report.

## Implementation Details

- [semantic_bit_mapping.cppm](../services/class-recovery/src/semantic_bit_mapping.cppm) now exports a bounded STORE/LOAD map-composition helper. It intersects the exact physical intervals, sorts bounded pointer views, merges only adjacent source and destination ranges, validates complete physical coverage, and retains genuine permutations as multiple ranges. Input and output maps are capped at 4,096 segments.
- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) validates the memory resolver's complete STORE mapping against the STORE/LOAD coordinates, composes it with the destination LOAD endian map, and emits a scalar `exact_bits` relation only when the composition gives one source interval covering the complete LOAD result. Relation transformation remains `memory_load`; callsite guard, weakest certainty, and STORE/CALL/ABI/LOAD support remain attached. Telemetry separates successful multi-segment composition from genuinely rejected scatter.
- [class_recovery_memory_state_route_tests.cppm](../services/class-recovery/tests/class_recovery_memory_state_route_tests.cppm) adds exact-cancellation, non-affine, and incomplete-coverage helper cases. `ProjectsPackedBigEndianFieldFromWiderCalleeStore` now requires source `[0,32)` to LOAD `[0,32)`, MAY 32-bit integer-use evidence scoped to source `[0,32)`, four original physical byte mappings, packed lane `[27,32)`, and successful-composition telemetry.
- [src README](../services/class-recovery/src/README.md) documents composition and the remaining piecewise-transfer boundary.
- [PSM plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) now corrects the previous checkpoint: this fixture does not require persistent composite relations or a snapshot schema change, because STORE and LOAD endian mappings cancel.

## Problems and Resolutions

- The previous milestone treated the four physical STORE mappings as four logical source-to-LOAD ranges and rejected type flow. That was overly conservative. Composing the destination LOAD map proves one exact logical range, so the relation now uses `[0,32)` for both value endpoints while memory-state facts retain the four physical segments.
- An additional `cmake --build build --target class_recovery_tests --config RelWithDebInfo` attempt failed in 0.85 seconds with MSVC C1083 for `cstddef`: the PowerShell process had no Visual Studio developer include environment. This was an environment failure, not a source error. The project `build.bat` loaded the Visual Studio Developer Prompt, compiled the changed module, and passed the focused VERIFY.
- Two early large `apply_patch` contexts did not match and made no changes. Smaller scoped patches succeeded.
- The shared GoogleTest filter caused the unrelated loader-identity CTest executable to run zero tests. The relevant class-recovery executable ran the selected cases; a separate direct filter then ran all 19 memory-state/mapping tests.

## Validation

- `cmd /c build.bat class_recovery --test --snapshot-mode=REWRITE --gtest_filter=ClassRecoveryMemoryBitMapping.*:ClassRecoveryMemoryStateIntegration.ProjectsPackedBigEndianFieldFromWiderCalleeStore` - passed. The class-recovery executable ran 3 selected tests. The second registered loader-identity executable ran 0 tests under the filter. Elapsed time: 297.6 seconds.
- `cmd /c build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryMemoryBitMapping.*:ClassRecoveryMemoryStateIntegration.ProjectsPackedBigEndianFieldFromWiderCalleeStore` - passed with the same 3 selected tests; the unrelated loader-identity target again ran 0 tests. Elapsed time: 197.3 seconds.
- `& .\build\services\class-recovery\tests\class_recovery_tests.exe '--gtest_filter=ClassRecoveryMemoryStateIntegration.*:ClassRecoveryMemoryBitMapping.*' --gtest_brief=1` - run twice; both passed 19 tests across 2 suites (2.322 seconds, then 1.252 seconds). The second run emitted one non-failing OpenTelemetry OTLP HTTP exporter error warning; all test assertions passed.
- `node services/class-recovery/tests/mermaid_validation/validate_mermaid_reports.mjs services/class-recovery/tests/reports` - passed; parsed 2,857 Mermaid diagrams across 408 Markdown reports.
- After correcting a test failure-message string, `cmd /c build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryMemoryBitMapping.*:ClassRecoveryMemoryStateIntegration.ProjectsPackedBigEndianFieldFromWiderCalleeStore` - passed; it rebuilt the changed test module, ran 3 selected tests, and completed in approximately 47.7 seconds. The unrelated loader-identity CTest target ran 0 tests because the same filter does not match its suite.
- `git diff --check` on the touched implementation, documentation, plan, task report, and generated reports - run twice; both passed (about 2.5 seconds, then 1.2 seconds). Git emitted only LF-to-CRLF working-copy notices.
- Generated and checked-in report files are byte-identical. Raw Global DFG report SHA-256: `240CE985061072BEE9A6169A20455DA81820F8F3BF2A38300ED1E64C665E27F4`. Semantic-model report SHA-256: `13ABE7DC6E31C9820438300E8CDC5141B7451680F1EF9D70B7075819B63A546B`.

## Performance and Process Reflection

- Total wall-clock time was approximately 35 minutes, from 03:54:35 to 04:29:39 UTC. Investigation and editing took roughly 24 minutes. The three successful `build.bat` build/test runs took 297.6 seconds for REWRITE, 197.3 seconds for the first VERIFY, and about 47.7 seconds for the final incremental VERIFY. The two direct 19-test runs took 2.322 seconds and 1.252 seconds. Mermaid validation took about 33 seconds; the failed direct CMake attempt took 0.85 seconds; the three scoped diff checks took about 4.6 seconds total.
- Four build commands were issued: three successful `build.bat` runs and one failed direct `cmake --build`. Two direct filtered test invocations, one Mermaid validation, two diff checks, and one report hash/stability check were also run. REWRITE and VERIFY were both used because report snapshots changed; the final incremental VERIFY compiled the last test-only message correction. There were no compiler, test-assertion, or Mermaid failures. The one CMake failure was environment-related and resolved with the project build wrapper. A single non-failing OTLP exporter warning appeared in the final direct test run and did not affect test results.
- The composition helper uses O(k log k) bounded ordering and O(k) intersection work for at most 4,096 input segments. It allocates bounded temporary range/pointer vectors, creates no per-bit rows, and changes no persistent storage or snapshot format.
- For future tasks, use `build.bat` from the start for MSVC C++ module work; direct CMake invocation in a plain shell can lack compiler include setup. A targeted build is materially faster after the project wrapper has established the configured environment.

## Final Outcome

- The big-endian interprocedural type-flow false rejection is fixed. The logical relation is exact `[0,32)` to `[0,32)` and MAY; the caller's 32-bit integer use reaches only source bits `[0,32)`. The four physical byte mappings, packed `[27,32)` selection, `memory_load` semantics, callsite context, and source/store/load provenance remain visible.
- Helper and integration tests pass, the class-recovery report corpus parses, and generated paired reports match the checked-in snapshots byte-for-byte.
- Still open: scalar type propagation across genuinely non-affine/composite source mappings; the broader P5 requirements and overall PSM plan remain incomplete. No commit was created.
