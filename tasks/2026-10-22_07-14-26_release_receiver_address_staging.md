# Task Execution Report: Release Receiver Address Staging

## Task Statement

Continue the PSM memory-residency optimization from the saved checkpoint. Inspect the projection receiver-address staging map and establish its final consumer. If the map is build-only, release it immediately after that consumer without changing durable analysis output. Add lifecycle telemetry and a regression that proves an affine receiver route remains in the semantic model and snapshot after release. Update service documentation, test documentation, and the PSM progress ledger. Run focused and full Class Recovery verification, record failures and timings, commit the completed checkpoint, and continue with the next safe optimization.

## Execution Timeline

- 2026-10-22 07:14:26 UTC - Started at clean commit `788abbff` and traced the receiver-address staging map.
- 2026-10-22 07:16-07:18 UTC - Confirmed the map is written during call binding and read only inside the drained interprocedural field-projection worklist. Located the existing affine receiver integration that exercises one receiver route and one symbolic index term.
- 2026-10-22 07:18-07:21 UTC - Added release telemetry, output-preservation assertions, and documentation. Two focused build attempts exposed type-selection and test-helper scope errors; corrected both.
- 2026-10-22 07:21-07:23 UTC - Focused and full Class Recovery VERIFY completed successfully; reviewed the final map references and diff.

## Implementation Details

- In [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm), swapped out `receiver_addresses_by_binding` after its last lookup in the transitive projection worklist. Before release, the service counts route entries and nested `SemanticAddressIndexTerm` rows and estimates map value plus nested vector capacity. The estimate explicitly excludes tree-node and allocator overhead.
- Added the `class_recovery.release_consumed_projection_receiver_addresses` span and matching structured log. They report entry and term counts, scoped capacity estimate, last consumer, and zero residual rows and terms.
- Extended [class_recovery_regular_type_graph_tests.cppm](../services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm). The affine fixture requires one staged route and one index term, checks the release metrics and log parity, and continues to verify the projected `+0x08` field with `0x20` stride in both the published model and a snapshot round-trip.
- Updated the [service README](../services/class-recovery/README.md), [test README](../services/class-recovery/tests/README.md), and [PSM design/progress ledger](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- The first focused build failed in 45 seconds because `Span::attribute(..., 0)` was ambiguous among Boolean, integer, and floating-point overloads. Used an explicit `std::int64_t{0}`.
- The second focused build failed in 83 seconds because the new test referenced `integer_field_value`, a lambda local to a different test. Added a documented, test-local integer-field reader.
- An early source search used the wrong directory spelling (`services/class_recovery` instead of `services/class-recovery`); a separate PowerShell search passed an unsupported `*.cppm` path to `rg`. Both were read-only probes and were corrected by querying the repository file list and using valid paths. A progress-ledger patch also missed its exact tail context; appending against the confirmed final line resolved it without partial edits.
- Span-capture vector order was not used as evidence for temporal ordering. The regression instead verifies the service-reported last consumer and zero residual storage, while existing field and snapshot assertions prove the projected coordinates survive.

## Validation

- `git diff --check` - passed after implementation.
- `rg -n "receiver_addresses_by_binding" services/class-recovery/src/class_recovery_service.cppm` - confirmed all reads are in the projection worklist; remaining references are the release accounting and swap.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryRegularTypeGraph.ProjectsFieldThroughAffineCallReceiverWithIndexProvenance` - first attempt failed compilation as described above (45 seconds); second attempt failed test-module compilation as described above (83 seconds); corrected attempt passed. CTest ran `class_recovery_tests` and `class_recovery_mermaid_validation`: 2/2 passed, CTest total 21.83 seconds, wrapper wall time about 34 seconds.
- `.\build.bat class_recovery --test` - full Class Recovery VERIFY passed, including the C++ test executable and Mermaid report validation: 2/2 CTest entries passed, CTest total 34.14 seconds, wrapper wall time about 34 seconds.

## Performance and Process Reflection

- Total wall-clock duration was about 9 minutes, from 07:14:26 to 07:23:26 UTC.
- Investigation took about 2 minutes; code, regression, and documentation edits took about 3 minutes; validation and command waiting took about 3.3 minutes; final diff review and report update took about 1 minute. These are estimates based on the UTC start/end time and command durations.
- The focused command ran three times: two failed compilation and one passed. The full feature VERIFY ran once. The wrapper reached its 30-second yield limit on the longer runs, so the active command session was resumed only to collect completion; no polling loop was used.
- The first two compile failures added about 2.1 minutes. Their causes were local and fixed directly. No worktree conflicts, agent coordination, or duplicated implementation occurred.
- A future slice can avoid this delay by checking telemetry overload types and test-module helper scope before starting the focused build. The focused-then-full validation sequence was appropriate because the change adds an affine projection lifecycle boundary and the user requested continuing after a verified checkpoint.

## Final Outcome

The affine receiver staging map is released after its last consumer, with durable projected field facts and snapshot coordinates preserved. Lifecycle telemetry, focused regression coverage, and documentation are complete. Focused and full Class Recovery verification pass. The completed checkpoint is ready to commit; the next build-staging lifetime will be audited afterward.
