# Program Semantic Model Next Gate

## Task Statement

Continue the active Program Semantic Model implementation after checkpoint `1f0e0a82`; the checkpoint is a progress marker, not completion of the user's larger implementation goal. Review the unchecked design gates, advance the next high-impact bounded gap, add machine-backed regression coverage and required reports, preserve conservative uncertainty, and validate the changed Global DFG and Class Recovery paths. Keep P4/G07 and the full Program Semantic Model objective open until all required gates are completed.

## Execution Timeline

- 2026-10-21 06:32:04 UTC - Started this continuation report before investigating unchecked gates.
- Around 06:36 UTC - Selected an interprocedural volatile/atomic memory-effect slice after reviewing the existing local volatile/atomic test and Global DFG call-memory resolver.
- Around 06:39 UTC - First focused integration run exposed that a known callee's `volatile_memory_access` reason was overwritten by `unknown_call_or_memory_history`; it also showed that an all-Unknown read is represented by a frontier without a fabricated memory-state fact.
- Around 06:42 UTC - Added a caller-seeded direct-call fixture for volatile and atomic writers, initially preserved callee reasons, and changed the semantic assertion to require the explicit frontier while allowing no exact-source fact.
- Around 06:45 UTC - Reviewed generated reports, aligned explanatory sketches and Low P-code constants, and gave each fixture a stable matching function identity.
- Around 06:48 UTC - The focused Global DFG memory suite caught an over-broad reason change (`residual_unknown_call_target` leaked to callers); narrowed preservation to the two memory-model barrier reasons.
- Around 06:50 UTC - Global DFG memory suite passed; the full `ClassRecoveryMemoryStateIntegration.*` group passed.
- Around 06:54 UTC - Added an exact caller-CALL provenance assertion. `VERIFY` then detected only the expected new provenance text in the raw report; inspected the generated diff and updated that snapshot.
- Around 06:58 UTC - Rewrote the reviewed raw report, then verified both report snapshots and Mermaid diagrams. Corrected the semantic report wording to describe a frontier rather than a nonexistent memory-state fact and ran the focused test again in `VERIFY` mode.
- 2026-10-21 07:03 UTC - Focused Class Recovery test and Mermaid validation passed after the final wording and comment review.

## Implementation Details

- [global_dfg_service.cppm](../services/global_dfg/src/global_dfg_service.cppm) now preserves `volatile_memory_access` and `atomic_memory_access` when the caller receives those specific reasons from a known callee. Residual or otherwise unexplained call effects still report `unknown_call_or_memory_history`.
- [class_recovery_memory_state_route_tests.cppm](../services/class-recovery/tests/class_recovery_memory_state_route_tests.cppm) now includes `KeepsInterproceduralVolatileAndAtomicWritesOpen`. Each caller establishes a known `Record::payload` value, calls a complete direct target whose STORE is volatile or atomic, and reads the same four-byte field. The test checks exact access annotations and field offsets, an unresolved post-call value, the specific reason, absence of a must-current seed or writer constant, exact caller-CALL provenance, semantic frontiers, captured spans/logs, and paired reports.
- The fixture helper accepts optional caller/writer names so graph identity, display labels, and report manifests agree.
- Paired reports are [semantic model](../services/class-recovery/tests/reports/semantic_model/InterproceduralVolatileAndAtomicMemoryBarriers.md) and [raw Global DFG](../services/class-recovery/tests/reports/global_dfg/memory/InterproceduralVolatileAndAtomicMemoryBarriers.md). They show the same constants in the Low P-code and fixture sketches, both call routes, annotated STOREs, the two exact uncertainty reasons, and no invented current-memory alternatives.
- [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) records this bounded closure and explicitly leaves volatile environment changes, atomic ordering, general call clobbers, alias updates, epochs, and P4/G07 open.

## Problems and Resolutions

- **Lost callee-specific reason.** The memory walk marked a call unresolved, then unconditionally replaced the deeper `volatile_memory_access`/`atomic_memory_access` reason with a generic history reason. The fix preserves only those two specific barriers. The first broad attempt also leaked `residual_unknown_call_target`; the existing unknown-call regression caught it, so the final change is deliberately restricted to the two barrier codes.
- **No semantic memory-state row for an all-Unknown result.** Class Recovery correctly emits the field-specific frontier without inventing a source alternative. The test now requires that frontier and checks any future state-fact row conservatively if one exists.
- **Snapshot mismatch after provenance coverage was added.** The generated raw report differed only by two reviewed caller-CALL provenance notes. The snapshot was rewritten from that output; a subsequent `VERIFY` run passed.
- **Build churn from snapshot modes.** Switching between `VERIFY` and `REWRITE` caused CMake to rebuild dependent C++ modules. The prescribed rewrite/verify cycle was retained because report output needed to be reviewed and checked.

## Validation

All commands used the repository module wrappers and the existing `RelWithDebInfo` build.

- `.\services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryMemoryStateIntegration.KeepsInterproceduralVolatileAndAtomicWritesOpen` — first run failed in about 2m03s (GoogleTest 0.08s; Mermaid 16.71s). It exposed the overwritten reason and absence of an all-Unknown state-fact row.
- Same focused Class Recovery command — passed in about 2m09s after the reason fix (GoogleTest 0.08s; Mermaid 17.95s).
- `.\services\class-recovery\build.bat --test --snapshot-mode=REWRITE --gtest_filter=ClassRecoveryMemoryStateIntegration.KeepsInterproceduralVolatileAndAtomicWritesOpen` — passed in about 1m48s after reviewing and correcting fixture labels/values (GoogleTest 0.09s; Mermaid 18.44s).
- `.\services\global_dfg\build.bat --test --gtest_filter=GlobalDfgMemory.*` — first run exposed the over-broad reason change; 22 of 23 tests passed (GoogleTest 51ms; CTest 0.27s).
- Same focused Global DFG memory command — passed all 23 tests after narrowing the change (GoogleTest 51ms; CTest 0.13s).
- `.\services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryMemoryStateIntegration.*` — passed the full memory-route integration group (GoogleTest 0.25s; Mermaid 17.19s; CTest 17.47s).
- Focused Class Recovery `VERIFY` command after adding the caller-CALL report note — failed only on the expected raw report snapshot difference at line 67; Mermaid passed in 17.23s. The generated and stored reports were diffed; only the two new provenance notes differed.
- Focused Class Recovery `--snapshot-mode=REWRITE` command after reviewing that diff — passed (GoogleTest 0.08s; Mermaid 17.14s; CTest 17.40s).
- Focused Class Recovery command in default `VERIFY` mode — passed after the snapshot update (GoogleTest 0.08s; Mermaid 22.98s; CTest 23.20s).
- Final focused Class Recovery `VERIFY` command after clarifying frontier wording and reviewing comments — passed (GoogleTest 0.08s; Mermaid 21.94s; CTest 22.05s).
- `git diff --check` — passed after the final source, plan, and report edits.
- No full-project build or complete CTest suite was run: validation stayed on the changed Global DFG memory family and dependent Class Recovery memory-route family, as required by the repository guidance.

## Performance and Process Reflection

- Total elapsed wall-clock time: about 31 minutes, from 06:32:04 to 07:03 UTC.
- The ten module-wrapper build/test commands consumed an estimated 16m50s combined. Their CTest portions totaled about 2m31s; most remaining time was configuration/module compilation and waiting for MSVC module builds.
- Investigation, code/report edits, and review consumed about 14 minutes combined. Split estimates: investigation 7m30s, editing 4m, report/diff review and documentation 2m30s.
- Wrapper counts: eight Class Recovery runs (six pass outcomes, one functional failure, one report-snapshot mismatch) and two Global DFG runs (one pass, one failed regression). The full Class Recovery memory-route group ran once.
- No agents, worktree conflicts, rebases, or duplicated changes occurred. The main process cost was CMake rebuilding dependent module targets when snapshot mode changed; those mode switches accounted for several minutes of repeat compilation. A future improvement to make snapshot mode runtime-only would reduce this overhead, but is outside this bounded fix.

## Final Outcome

The interprocedural volatile/atomic barrier reason is preserved through the caller query; the prior stable value and the callee constant are not promoted to a must-current result. The test verifies the exact caller CALL provenance and matching semantic frontiers. Both paired reports pass snapshot verification and Mermaid parsing, and all 23 Global DFG memory tests plus the Class Recovery memory-route integration group pass.

This closes only specific interprocedural volatile/atomic reason propagation and its regression coverage. It does not model volatile environment changes, atomic ordering, general opaque-call effects, alias-driven strong/weak updates, stack/TLS activation identity, or full memory epochs. The larger Program Semantic Model implementation remains active and P4/G07 remains incomplete.
