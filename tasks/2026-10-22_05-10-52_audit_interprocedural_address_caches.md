# PSM Continuation: Audit Interprocedural Address Caches

## Task Statement

Continue the Program Semantic Model / Class Recovery work after checkpoint `8656a098`. Audit the large build-local interprocedural address and call-input caches, identify every consumer and last-use boundary, and implement the next safe storage reduction without changing modeled facts, query order, determinism, cancellation, or budget behavior. Add focused semantic and lifecycle telemetry coverage, update module documentation and the PSM design ledger, run focused and complete Class Recovery VERIFY checks, commit the checkpoint, and continue toward the full PSM objective.

## Execution Timeline

- 2026-10-22 05:10:52 UTC - Started the next build-local cache residency audit after compacting address-expression membership.
- 2026-10-22 05:12 UTC - Traced the pointer-call cache's complete read path. It is populated in the pointer-formal prepass and read only when the later ABI call-binding pass requests that exact caller/callsite/formal slot; its last lookup is before callback binding and later pointer/memory work.
- 2026-10-22 05:13 UTC - A source-range inspection initially used the stale filename `src/class_recovery.cppm`; the module is `src/class_recovery_service.cppm`. The read-only command failed without changing files, and inspection was rerun against the correct path.
- 2026-10-22 05:14 UTC - Changed call-binding cache hits to borrow the prepass result rather than copy it, then added a release span/log and regression assertions for positive cache use, preserved adjustor facts, zero remaining rows, and release-before-memory ordering.
- 2026-10-22 05:16 UTC - The focused VERIFY run rebuilt the Class Recovery test executable after CMake reconfiguration and passed the selected adjustor regression plus Mermaid report validation.
- 2026-10-22 05:19 UTC - Full Class Recovery VERIFY passed both registered checks; final diff and source comments were reviewed before checkpointing.

## Implementation Details

[`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) stores one full `GlobalDfgResolutionResult` per pre-resolved call/formal key in `pointer_call_input_cache`. Its last reader is the complete ABI call-argument binding pass. Cached results are borrowed in that loop; only cache misses use the local optional result owner, avoiding an extra copy of guarded alternatives and provenance. Immediately after the loop, the map is swapped out. Release telemetry counts map value objects, key-string capacities, alternatives-vector capacity, and incomplete-reason capacity, while explicitly excluding map-node links/allocator metadata and nested alternative payloads. [`class_recovery_tests.cppm`](../services/class-recovery/tests/class_recovery_tests.cppm) extends the direct receiver/adjustor fixture to assert the call binding and projected field route survive, prove cache entries/hits/alternatives existed, check the map is empty before memory-state projection, and check span/log parity. The service and test module navigation docs and [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) are updated.

The remaining two prepass structures (`pointer_register_formals` and `interprocedural_address_roots`) also have bounded consumers; continue auditing them after this cache checkpoint rather than leaving the wider task idle.

## Problems and Resolutions

The cache is not referenced outside its construction and ABI-binding lookup sites, and the last lookup is structurally inside the caller/formal binding loop. A read-only inspection command initially targeted a stale source filename and failed; correcting the path resolved it. The direct-call receiver fixture is the positive-cache control.

## Validation

Validation results:

- `git diff --check` - passed in 0.15 s.
- `.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryAddressExpressionIntegration.ComposesAdjustorDeltaAcrossCallAndRebuildsFieldRoute` - passed. Wrapper wall time was about 149.5 s, mostly due to CMake reconfiguration and rebuilding 54 targets in the existing worktree. The selected GoogleTest took 0.07 s and Mermaid validation took 21.04 s (CTest total 21.25 s).
- `.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY` - passed without compilation work in 34.9 s. The complete Class Recovery GoogleTest executable took 13.87 s; Mermaid report validation took 20.97 s; both registered CTest entries passed.
- Final `git diff --check` - passed. No behavioral failure, report mismatch, or model-identity change was observed.

## Performance and Process Reflection

Total wall-clock time was about 9 minutes (05:10:52-05:19:48 UTC, before the final commit). Investigation took about 2 minutes, edits and documentation about 2 minutes 30 seconds, and build/test execution plus waiting about 3 minutes 5 seconds; final review/report updates used the remaining time. The focused wrapper ran once and the full wrapper once; the focused wrapper's one-time rebuild dominated elapsed time, while the full run was incremental. A wrong source filename, an invalid PowerShell glob in a read-only search, and three patch-context mismatches took under roughly 2 seconds each and caused no repository changes before corrected commands/patches succeeded. Reusing the existing adjustor regression avoided fixture duplication. For a similar slice, locating the exact module path and using small context-specific patches before the first broad source read would remove these retries.

## Final Outcome

The pointer-call cache is borrowed without a result copy and released immediately after its last consumer. The adjustor regression preserves the call binding and rebased field relation while asserting cache hits, alternative rows, zero remainder, telemetry parity, and ordering before memory-state projection. Module docs and the PSM design ledger are updated. Focused and complete Class Recovery VERIFY checks pass; this implementation and its report are included in the resulting checkpoint. The neighboring prepass directories and overall P2/P10 memory bounds remain open for subsequent work.
