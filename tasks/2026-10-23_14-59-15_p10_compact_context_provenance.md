# Execution Report: Compact Context and Proof Payloads

## Task Statement

Continue implementing the complete Program Semantic Model and class-recovery service specified in [`todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md), including the required Global DFG extensions, public contracts, automatic whole-program analysis, compact indexed facts, observability, and planned tests using the supplied stress fixture. For this incremental P10 milestone, inspect remaining context, guard, and proof storage gaps; select the smallest justified compact-storage target; preserve public and snapshot compatibility; add focused tests and documentation; and run focused Class Recovery validation. The overall PSM goal remains active.

## Execution Timeline

- **2026-10-23 14:59:15 UTC:** Began the next P10 increment after saving the compact memory-state fact milestone as a checkpoint commit.
- **14:59–15:02 UTC:** Reviewed P10 continuation notes, current owning `SemanticContextFact` payloads, service mutation sites, and the shared spill mapping. Chose contexts as the next canonical fact family because caller alternatives, typed predicates, and route-local DNF guards were still nested vectors.
- **15:02–15:05 UTC:** Replaced model storage with fixed context rows plus flat text, caller-ID, typed-predicate, guard-route, and route-predicate segments; updated mutation paths and batch snapshot assembly.
- **15:05–15:08 UTC:** Added context segments to the shared spill mapping and wrote round-trip, batch-rebase, copy-on-write, quota/cancellation, and spill-telemetry checks.
- **15:08–15:10 UTC:** Added non-owning context views and moved repeated snapshot validation, caller guard binding, and regular type-graph context comparisons to flat spans.
- **15:10–15:13 UTC:** First `build.bat class_recovery --test` exposed test API assumptions (`span`-only helper and taking an address from a returned owner); adapted those tests to the table/view API.
- **15:13–15:16 UTC:** Second build completed, then Class Recovery tests found one access violation in the typed-guard snapshot test. Isolating it identified a nested-route reference retained from a temporary owning context; changed the test to mutate a local owner and publish it with `replace`.
- **15:16–15:19 UTC:** Third `build.bat class_recovery --test` passed CTest 2/2. The Class Recovery executable passed 207 tests and skipped its process-quota worker; Mermaid validation passed.
- **15:19 UTC:** Final `git diff --check` passed. The increment is ready for checkpoint commit.

## Implementation Details

- [core/contracts/class_recovery.cppm](../core/contracts/class_recovery.cppm) now stores model contexts in `SemanticContextFactTable`: fixed identity/scope rows point into flat predicate-text, caller-context, typed-atom, DNF-route, and route-atom segments. `SemanticContextFactView` exposes a string view and spans for internal scans; the existing owning `SemanticContextFact` remains available at compatibility boundaries.
- [services/class-recovery/src/class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) uses row-local replacement operations for PHI caller alternatives and normalized display predicates. Replacements preserve typed atoms/routes and use copy-on-write when model generations share mapped storage.
- [services/class-recovery/src/semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm) includes the six context/guard segments in the common aligned mapping and reports bounded aggregate counts in the spill span.
- [services/class-recovery/src/semantic_snapshot_codec.cppm](../services/class-recovery/src/semantic_snapshot_codec.cppm) rebases decoded context arenas when appending batches, while the existing JSON schema and field names stay unchanged.
- [services/class-recovery/src/semantic_regular_type_graph.cppm](../services/class-recovery/src/semantic_regular_type_graph.cppm) compares caller disjunctions and guard DNF via views, avoiding temporary nested vectors during type-graph context matching.
- Added direct table/view behavior coverage in [class_recovery_memory_state_route_tests.cppm](../services/class-recovery/tests/class_recovery_memory_state_route_tests.cppm) and spill quota, cancellation, backing, telemetry, and copy-on-write checks in [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm).
- Updated [core/contracts/README.md](../core/contracts/README.md) and [services/class-recovery/README.md](../services/class-recovery/README.md); the design progress entry is pending final validation.

## Problems and Resolutions

- Existing internal reads used `operator[]`, which reconstructs the owning public fact. That would negate allocation savings in high-volume scans. Added `SemanticContextFactView` and switched guard binding, codec validation, and type-graph comparisons to spans; reads that concatenate facts still materialize owners intentionally.
- First compile attempt failed after about 68.8 seconds: the table no longer converts to a contiguous span, and a test took the address of a by-value indexed read. Updated the helper to traverse table views and returned the needed view by value.
- Second validation attempt failed after about 135.4 seconds. Build succeeded; 206 tests passed, one was skipped, and `KeepsTypedDiscriminatorAtomsFunctionScopedAndDurable` raised an access violation. Root cause was a test binding a mutable nested-route reference to a temporary owner. The test now copies the context, mutates the local copy, and calls `replace`, which also exercises the intended mutation contract.
- A direct filtered run reproduced the same access violation once before the fix (about 0.13 seconds wall time; 22 ms reported by GoogleTest). The final full focused service run passed.

## Validation

- `build.bat class_recovery --test` — run 3 times. Attempt 1: failed during test compilation after 68.8 seconds (C2664/C2102 API-use errors). Attempt 2: build succeeded but CTest failed after 135.4 seconds; GoogleTest reported one access violation and Mermaid validation passed. Attempt 3: passed after 159.9 seconds; CTest 2/2, Class Recovery GoogleTest 207 passed and one process-quota worker skipped (57.17 seconds), Mermaid validation passed (25.38 seconds). See [LastTest.log](../build/Testing/Temporary/LastTest.log) for the final test details.
- Filtered reproduction `build/services/class-recovery/tests/class_recovery_tests.exe --gtest_filter=ClassRecoveryGuardContextIntegration.KeepsTypedDiscriminatorAtomsFunctionScopedAndDurable` — run once before the fix; reproduced the access violation.
- `git diff --check` — run twice; both passed (about 1.9 and 5.3 seconds), with only Git's LF-to-CRLF worktree warnings.
- No full-repository suite, formatting, or static-analysis command was run; validation stayed focused on the changed Class Recovery module.

## Performance and Process Reflection

- Total wall-clock duration was about 19 minutes 54 seconds (14:59:15–15:19:09 UTC). Estimated active time: 5–6 minutes investigating existing storage/use sites, about 7 minutes editing source/tests/docs, 6 minutes 4 seconds in three build/test commands, and the remainder in report/status inspection and tool orchestration. Build/test waits are included in the 6:04 command time and are not double-counted.
- The three C++ validations took approximately 68.8, 135.4, and 159.9 seconds; the final CTest subchecks took 57.17 and 25.38 seconds. A direct filtered reproduction ran once. Two `git diff --check` calls passed.
- CMake reconfigured once because contract/module dependencies changed; vcpkg packages were already installed. The large test module rebuilt on retry because the exported Core contract changed. The final test-only correction required another large test-module rebuild. No agents/worktree conflicts, merge work, or duplicated implementation occurred. One PowerShell inspection command had a quoting typo and was rerun immediately.
- For similar work, split mutation-heavy compatibility tests from the main test translation unit and preserve a small dedicated table-contract test target; this can shorten rebuild iteration after Core contract edits. No repeated broad suite was run beyond the explicitly required focused final checkpoint.

## Final Outcome

- Completed compact context/guard storage, zero-copy internal context views, shared spill mapping, unchanged snapshot JSON shape, focused storage/spill/telemetry coverage, and documentation updates. The final focused Class Recovery build and tests pass.
- This increment does not finish P10 or the active full PSM objective; shared proof recipes, durable compact-generation publication, strict mapped working-set bounds, source-body-eviction equivalence, and large-baseline measurements remain open.
