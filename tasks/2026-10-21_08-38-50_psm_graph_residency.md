# Program Semantic Model Graph Residency

## Task Statement

Continue implementing the active Program Semantic Model objective described in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. Address the open P2 graph-residency requirement: avoid retaining every full Global DFG function body and raw graph pointers throughout a whole-program build. Inspect the source service and PSM stage dependencies, design and implement a bounded-lifetime handoff that does not omit functions when bodies are unavailable, preserve stable function identity and query correctness, and add focused tests, telemetry, and documentation. Keep the complete PSM goal active until every planned requirement and required test is finished.

## Execution Timeline

- 2026-10-21 08:38:50 UTC - Started this milestone after committing the use-scan cancellation slice as `b198d116`.
- 2026-10-21 08:39-08:42 UTC - Confirmed PSM already pages metadata but then retains one shared local-graph handle per function. The Global DFG lease API bounds explicit holders only; its repository still owns every installed body. Identified two cross-stage PSM descriptors that also retained raw pointers into graph vectors.
- 2026-10-21 08:42-08:45 UTC - Replaced callback and indirect-call cross-stage graph-record pointers with function indexes and stable call-site, operation, and value IDs. Added fail-closed re-resolution checks and documented this as a prerequisite, not a claim of bounded body residency.
- 2026-10-21 08:45-08:47 UTC - The compile-only wrapper failed because tests were disabled while its selected target expected the test target. Re-ran the focused Class Recovery wrapper with `--test`; both the callback relation and initial indirect-target overlay cases passed.
- 2026-10-21 08:47-08:49 UTC - Tightened owner references from `FunctionWork*` to frozen dense indexes, rebuilt, re-ran both focused integration cases plus Mermaid validation, and reviewed the source and documentation diff.
- 2026-10-21 08:52-08:54 UTC - After the checkpoint commit, ran the full Class Recovery VERIFY suite once; both the GoogleTest executable and complete Mermaid report validation passed.

## Implementation Details

The metadata side already uses revision-pinned `get_function_inventory_page` calls, avoiding the legacy all-graph snapshot. PSM then calls `get_local_graph` for every metadata row and stores each returned `shared_ptr<const GlobalDfgLocalGraph>` in `FunctionWork`. The Global DFG `lease_local_graph` API limits only explicit lease tokens; `functions_` and `source_inputs_` still retain repository-owned graphs and inputs, while compatibility `get_local_graph` handles bypass the limit. Removing PSM's references alone would therefore not evict bodies, and simply storing one explicit lease per function would hit the configured holder limit.

This slice removed two additional cross-stage references into those body vectors. `ExternalCallbackRelationWork` now stores dense function indexes, operation IDs, call-site IDs, and callback entry-value IDs; the consuming stage re-resolves and validates the local rows before emitting semantic relations. The initial indirect-call-site lookup is now a set of call-site IDs instead of a map of raw `GlobalDfgCallBoundary*`. Dense indexes are assigned immediately after canonical function sorting. This makes those descriptors independent of vector addresses, but it does not release `FunctionWork.graph` and does not close the P2 residency gate.

The changes are in [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm), documented in [the source README](../services/class-recovery/src/README.md), and recorded in [the PSM design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). Existing integration tests cover the semantics of both affected paths: explicit opaque callback bindings and initial analysis-local CALLIND target facts.

## Problems and Resolutions

1. The initial `.\build.bat class_recovery` compile-only invocation failed after 5.5 seconds with `ninja: error: unknown target 'class_recovery_tests'`. The wrapper had configured tests off but selected its test target. Re-running with the documented `--test` mode configured the target and completed successfully.
2. Investigation confirmed the main residency limitation is architectural: the Global DFG service's graph map owns all bodies, while the lease token only bounds explicit leases and cannot evict bodies. Therefore this change deliberately removes only pointer-bearing cross-stage descriptors; it does not replace `FunctionWork.graph` with leases or claim a memory bound.
3. An intermediate patch application used the wrong hyphenated module path (`services/class_recovery` instead of `services/class-recovery`); the patch was rejected without modifying files and was immediately reapplied to the correct path.

## Validation

Validation used the affected feature wrapper and the two integration cases that exercise the changed descriptors:

- `.\build.bat class_recovery` - failed after about 5.5 seconds because the tests-disabled configuration did not define the wrapper-selected `class_recovery_tests` target. This was a wrapper-mode mismatch, not a C++ compile failure.
- `.\build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryOpaqueCallbackIntegration.KeepsRegistryUnknownUntilOneScopedRelationIsInstalled:ClassRecoveryTargetOverlayIntegration.TargetMutationEpochsRetractStaleSupportOnFixedGraphs` - passed CTest 2/2 on the first descriptor version; total wrapper time was about 126 seconds, including module/test recompilation; CTest took 22.85 seconds.
- The same focused command was run again after replacing owner pointers with frozen dense indexes - passed CTest 2/2; total wrapper time was about 115 seconds, including dependent C++ module recompilation; CTest took 17.20 seconds. The selected GoogleTests and Mermaid validation passed.
- `git diff --check` - passed after the final edits; Git emitted only its LF-to-CRLF working-copy notices.

The full Class Recovery GoogleTest suite was subsequently run after the checkpoint commit. `class_recovery_tests` passed in 11.17 seconds and `class_recovery_mermaid_validation` passed in 17.10 seconds; CTest passed 2/2 in 28.42 seconds. The full wrapper took about 134 seconds because CMake regenerated and rebuilt the feature's C++ modules. The full PSM/Global DFG project suite was intentionally not run.

## Performance and Process Reflection

Elapsed wall time through the post-commit full verification was about 15 minutes 50 seconds (08:38:50-08:54:40 UTC). Estimated effort: 4 minutes ownership/API investigation, 2 minutes implementation and documentation, 7 minutes build/test waits, and about 2 minutes 50 seconds final review/reporting. The compile-only wrapper ran once and failed in 5.5 seconds due to test-target selection. The focused wrapper ran twice and passed; incremental C++ module rebuild and report validation took about 126 seconds and 115 seconds respectively. The full Class Recovery wrapper then ran once and passed in about 134 seconds including the CMake regeneration and rebuild; CTest itself took 28.42 seconds. `git diff --check` ran at least twice, with the final run passing. The main process cost was repeated module recompilation after refining the descriptor representation; making the dense function index available before callback validation avoided that second representation change. No agents, worktree conflicts, rebases, or duplicated edits were involved.

## Final Outcome

The callback and indirect-call descriptors no longer retain graph-vector pointers, and their focused semantic regressions plus report validation pass. The larger P2 requirement remains open: `FunctionWork` still retains one graph handle per function, and Global DFG still owns all installed graph bodies and source inputs. The next required step is a true body repository/reacquisition design plus PSM stage-local leases and a compact cross-stage handoff; all remaining PSM gates also remain open, so the active overall goal is not complete.
