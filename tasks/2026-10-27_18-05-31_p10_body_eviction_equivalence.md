# P10 Graph-Body Eviction Equivalence Audit

## Task Statement

Continue implementing the Program Semantic Model in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. Advance P10 by establishing that semantic queries and exact Global DFG provenance still work after all idle graph bodies are evicted from the Global DFG service cache. Inspect existing tests and service behavior, strengthen or fix gaps, and run focused validation. Keep the full PSM objective active; this audit alone does not complete it.

## Execution Timeline

- 2026-10-27 18:05:31 UTC: Started the P10 graph-body eviction equivalence audit in the current isolated worktree.
- 2026-10-27 18:07 UTC (approx.): Inspected `ReloadedQueriesAndProvenanceSurviveZeroBodyCache`. It proves semantic query/snapshot persistence, but its `find_node_views` call resolves only inside the model and does not reload the exact source DFG node.
- 2026-10-27 18:09 UTC (approx.): Added a public content-checked `resolve_source_node` contract and service implementation, plus a standalone regression that resolves an operation after graph/model snapshots and rejects a changed body.
- 2026-10-27 18:11 UTC (approx.): First focused build exposed telemetry type-conversion/helper-scope compile errors. Replaced the unresolved helper reference with a local saturating telemetry-count conversion and explicitly typed enum attributes.
- 2026-10-27 18:13 UTC (approx.): Focused target compiled and its operation-only CTest passed. `git diff --check` returned success.
- 2026-10-27 18:15 UTC (approx.): Expanded the test to reload both an operation and a value. The first run exposed that sorted node-directory row ordinals differ from dense occurrence ordinals; switched to the row's explicit `occurrence_index`, and the operation/value test passed.
- 2026-10-27 18:17 UTC (approx.): Added post-decode field/type evidence and tag-overlay queries to meet the full P10 semantic-query check; the focused CTest passed again.

## Implementation Details

- Added [`resolve_source_node`](../core/contracts/class_recovery.cppm), which accepts only durable function-local operation/value identities and returns a current graph-version-qualified local node reference.
- Implemented scoped graph leasing, model-index identity lookup, full function-content verification, local-ID validation, span attributes, and success/failure logs in [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm). The graph lease is destroyed inside the call; no body handle escapes.
- Added [`class_recovery_source_node_tests.cppm`](../services/class-recovery/tests/class_recovery_source_node_tests.cppm) as a separate low-pcode integration target. It checks the cold zero-byte graph cache, portable semantic-model round trip, field and type-evidence queries, tag-overlay construction, exact LOAD-operation and local-value resolution, stale-body conflict, previous-generation query stability, and telemetry outcome/attributes.
- Registered the target in [`CMakeLists.txt`](../services/class-recovery/tests/CMakeLists.txt) and [`build.bat`](../build.bat), and documented the public API and focused test in [`core/contracts/README.md`](../core/contracts/README.md) and [`tests/README.md`](../services/class-recovery/tests/README.md).
- Updated the P10 progress log in [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- The first focused build failed while compiling the service module: the new method used `detail::telemetry_count`, which is not in that namespace, and passed an 8-bit enum directly to overloaded span attributes. The method now defines a local saturating `uint64_t`-to-`int64_t` conversion and uses it for counters and enum attributes; the next build passed.
- When the test was extended to cover value nodes, its first run selected a sorted node-directory position as though it were a dense occurrence ordinal. The node index preserves the original ordinal in `occurrence_index`; using that field selected the correct value identity, and the corrected test passed.
- CMake's vcpkg configure output listed the already-installed `sqlite3` package. No SQLite source, dependency declaration, or SQLite-related file was changed in this task; the package listing came from the repository's existing build environment.
- `git diff --name-status --find-renames` reports no rename/copy entries. Existing report files appear as ordinary modifications in this worktree.

## Validation

- `build.bat class_recovery_source_node --test --gtest_filter=ClassRecoverySourceNodeTest.*` — first attempt failed during C++ module compilation after about 64 seconds, for the telemetry errors above.
- `build.bat class_recovery_source_node --test --gtest_filter=ClassRecoverySourceNodeTest.*` — second attempt succeeded for the operation-only version; CTest passed 1/1, with the case taking 0.21 seconds and total CTest time 0.66 seconds.
- The same command's third attempt rebuilt the expanded operation/value case but failed its test assertion after 9.0 seconds because of the ordinal mismatch above.
- The fourth attempt passed the expanded test: CTest 1/1, case 0.08 seconds, total CTest 0.10 seconds.
- The fifth invocation of the same command passed after adding decoded-model field/type/tag queries: CTest 1/1, case 0.08 seconds, total CTest 0.11 seconds.
- `git -c core.safecrlf=false diff --check` — passed with exit code 0.
- Scope limitation: this focused target validates the newly added provenance contract and its real service path. It does not rerun the aggregate PSM suite, all integration reports, the 200,000-function stress suite, or the remaining P10 resource and rollback gates.

## Performance and Process Reflection

- Elapsed wall time from report start to this update: approximately 12 minutes.
- Investigation took roughly 5 minutes; source, test, build registration, and documentation edits took roughly 4 minutes; builds and waits took roughly 3 minutes. These phase splits are estimates from the command sequence; command durations are reported separately where measured.
- The focused build/test command ran five times: about 64 seconds for the telemetry compile failure, 54 seconds for the first pass, 9 seconds for the ordinal assertion failure, 9 seconds for the operation/value pass, and 12 seconds for the query-expanded pass. CTest reported 0.66 seconds on the first pass and 0.11 seconds on the final pass.
- One targeted `rg` query initially expanded across generated report files and returned excessive output; subsequent searches were scoped to source files. No parallel agents, worktree conflicts, or duplicate edits occurred.
- Keeping this contract check in a dedicated CTest executable limited the compile to the affected service module and its test support instead of rebuilding the large aggregate integration translation unit.

## Final Outcome

- The exact-content reload path for both a local operation and a local value now has a public API and a passing focused regression, including rejection after source-body mutation. After decoding, the previous semantic generation also answers field and type-evidence queries and produces a tag overlay without accessing source graph bodies.
- No SQLite implementation or dependency change was made, and no Git rename/copy entry is present.
- Broader P10 proof remains outstanding: equivalence across all source-node kinds/fact families, cancellation and snapshot-store rollback, and representative large-binary memory/throughput evidence. This scoped audit is complete; the full Program Semantic Model objective remains active and incomplete.
