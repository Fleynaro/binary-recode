# PSM Continuation: Audit the Next Build-Staging Lifetime

## Task Statement

Continue the Class Recovery Program Semantic Model memory-residency audit after checkpoint `e0a7db94`. Inspect the next build-local staging structures, identify their exact producer and last-consumer boundaries, implement the next safe memory reduction without changing facts or ordering, add focused semantic and OpenTelemetry coverage, update relevant documentation and the PSM ledger, run focused and full Class Recovery VERIFY checks, commit the checkpoint, and keep progressing toward the broader PSM objective.

## Execution Timeline

- 2026-10-22 06:02:21 UTC - Began the next staging-lifetime audit from a clean worktree after checkpoint `e0a7db94`.
- 2026-10-22 06:02-06:04 UTC - Traced runtime-address support collection and lifetime/recursion frontier indexes. Search confirmed all five containers are read only during normalized memory-access to object-view projection; their facts and frontiers are already copied into the durable model by that loop's end.
- 2026-10-22 06:04-06:06 UTC - Added the post-projection release span/log and extended the CFG-joined lifetime-history regression. The first focused VERIFY passed and confirmed nonzero ambiguity/frontier metrics with zero residual staging rows.
- 2026-10-22 06:07-06:09 UTC - Added a second assertion path to the canonical two-vbtable-route fixture so nonempty runtime-address supports, both durable table-LOAD proofs, and the MUST SameObject relation are tested at this release boundary. Updated module and PSM documentation.
- 2026-10-22 06:09-06:10 UTC - Re-ran both focused tests together; Class Recovery executable and Mermaid validation passed.
- 2026-10-22 06:10-06:11 UTC - Full Class Recovery VERIFY passed incrementally.
- 2026-10-22 06:13 UTC - Reviewed the final service/test/documentation diff and reran `git diff --check`; both remained clean apart from Git's expected LF-to-CRLF working-copy notices.
- 2026-10-22 06:13 UTC - Committed this staging-lifetime slice as a checkpoint with message `perf(class-recovery): release object view staging`.

## Implementation Details

The candidate was `resolved_runtime_address_supports_by_root`, `lifetime_history_ambiguous_operations`, `emitted_lifetime_frontiers`, `emitted_ambiguous_lifetime_frontiers`, and `emitted_recursive_activation_frontiers` in [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm). Their last reads occur while normalized memory accesses are mapped to object views: runtime support rows feed durable SameObject relation provenance, while the other sets gate durable lifetime/activation frontiers. The scan also materializes field rows and object-group incompleteness, so the staging group is swapped out just after that scan and before compact field-index sorting.

The CFG-joined lifetime-history test now checks nonzero ambiguous-operation and emitted-frontier counts, a retained durable ambiguity frontier, zero residual staging rows, log parity, and release order. The canonical two-vbtable-route test additionally requires a release span with nonzero support occurrences while retaining the MUST SameObject relation and both independent vbtable LOAD supports. The implementation is described in the [service README](../services/class-recovery/README.md), [source README](../services/class-recovery/src/README.md), [test README](../services/class-recovery/tests/README.md), and [PSM design ledger](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

No code or test failure occurred. One source-README patch missed because the actual line wrapping differed from its context; the paragraph was reread and the documentation update was applied at the right location. After the first focused pass covered the lifetime/frontier path, the audit showed that fixture did not establish nonempty runtime-address support vectors. A canonical virtual-diamond fixture already proves the corresponding MUST SameObject relation and its two vbtable supports, so it was added to focused coverage instead of weakening the test to accept zero support rows. Git also emitted its expected LF-to-CRLF working-copy notices; `git diff --check` passed.

## Validation

- `git diff --check` - passed after source, tests, documentation, and PSM ledger changes.
- `.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryDispatchIntegration.JoinsLifetimeHistoryByControlFlowRatherThanAddressOrder` - passed once (CTest 2/2; GoogleTest executable 0.07 s, Mermaid validation 20.55 s, CTest 20.75 s). CMake reconfigured and rebuilt 54 Ninja targets; total command wall time was about 142 s.
- `.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryDispatchIntegration.JoinsLifetimeHistoryByControlFlowRatherThanAddressOrder:ClassRecoveryDispatchIntegration.ResolvesCanonicalPositiveVbtableRoutesInReverseOrder` - passed once after adding the support-map-specific assertion (CTest 2/2; GoogleTest executable 0.08 s, Mermaid validation 21.12 s, CTest 21.23 s). It rebuilt the changed test module and relinked the executable; total command wall time was about 54 s.
- `.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY` - passed once incrementally (CTest 2/2; full Class Recovery executable 13.34 s, Mermaid validation 21.34 s, CTest 34.71 s; command wall time about 35 s).
- Full-project build/tests, formatting, and static analysis were intentionally skipped: only Class Recovery behavior changed, and the full module VERIFY covers its executable and generated Mermaid reports.

## Performance and Process Reflection

Task start time was 2026-10-22 06:02:21 UTC; elapsed wall time through the checkpoint commit was about 11 minutes 7 seconds. Investigation took about 2 minutes, code/test/document edits about 3 minutes, and validation commands consumed about 231 seconds. The focused VERIFY ran twice: first to establish the frontier path and again after adding the nonempty support-map case; this was added coverage, not a failure retry. The full VERIFY ran once. The first configure/build took about 142 seconds across five 30-second output yields plus a final 22-second yield; the later focused compile/relink took about 54 seconds; the full incremental VERIFY took about 35 seconds. No time was lost to code failures. Future memory audits should choose a fixture that exercises every released container before writing assertions, avoiding an extra focused run while still ensuring nonempty-state coverage.

## Final Outcome

The object-view support and certainty staging release is implemented, covered by focused lifecycle and semantic assertions, and committed. Focused and full Class Recovery VERIFY checks pass. Broader PSM residency and the overall PSM completion objective remain open; continue with the next build-staging audit after this checkpoint.
