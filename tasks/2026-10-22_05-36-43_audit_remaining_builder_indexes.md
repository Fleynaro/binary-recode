# PSM Continuation: Audit Remaining Builder Indexes

## Task Statement

Continue the Class Recovery Program Semantic Model implementation after checkpoint `2d46adc5`. Inspect remaining build-local directories and indexes to find another safe reduction in peak staging memory. Preserve semantic facts, deterministic row/group ordering, resolver results, cancellation, and work-budget behavior. Add focused semantic and OpenTelemetry lifecycle coverage, keep module/service/test documentation and the PSM design ledger current, run focused and full Class Recovery VERIFY checks, commit the checkpoint, and continue toward the larger PSM objective.

## Execution Timeline

- 2026-10-22 05:36:43 UTC - Started the next staging-memory audit from a clean worktree after committing the value-group partition release.
- 2026-10-22 05:37–05:38 UTC - Traced remaining semantic-build containers by declaration and every lookup. Selected `read_fact_indexes`: its final use interns static-dispatch callee image reads, while the resulting `SemanticMachineDataReadFact` rows are already durable and are later consumed directly from the model. The index currently survives beyond its final lookup into virtual-table metadata probing.
- 2026-10-22 05:39 UTC - Added the release span/log directly after static-dispatch feedback and before virtual-table metadata probing. Extended the feedback-discovery integration test to compare index cardinality with durable read facts, assert the release ordering/zero remainder, and verify structured logging.
- 2026-10-22 05:40–05:43 UTC - The first focused VERIFY and full Class Recovery VERIFY passed. Final review tightened structured-log parity to compare the released row count as well as the zero remainder.
- 2026-10-22 05:43–05:45 UTC - Reran the focused and full Class Recovery VERIFY suites against the final row-count assertion; both passed. Reviewed the diff, committed the checkpoint, and finalized this execution report.

## Implementation Details

[`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) declares and populates `read_fact_indexes` before local guard/context extraction, uses it to deduplicate static-dispatch image reads into `model->machine_data_reads`, and makes its final lookup while attaching read IDs to an indirect-call target fact. The target facts and durable read rows retain everything later metadata probing needs, so the temporary tuple map can be swapped out directly after static dispatch. The planned regression is `ClassRecoveryDispatchIntegration.VtableDiscoveryUnlocksMoreDiscovery`, which must still show the image relocation and feedback-discovered callee while asserting that the release span/log count equals the durable read-fact count and leaves zero indexed rows.

The implementation replaces the anonymous tuple declaration with a named internal key alias to keep the release type exact. The release estimate includes map value-object storage and owned address-space string capacity, while explicitly excluding tree-node and allocator overhead. The regression also verifies the release span precedes `class_recovery.probe_virtual_table_metadata`; no durable model row or target fact is removed.

## Problems and Resolutions

No build or test failure occurred. Static review caught that the first version of the structured-log assertion checked only the zero remainder; the test was strengthened to also require its released row count to match the model facts, and both focused and full verification were rerun after that change.

## Validation

Validation completed:

- `git diff --check` - passed before and after implementation review; each command completed in under 0.5 seconds.
- `services/class-recovery/build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryDispatchIntegration.VtableDiscoveryUnlocksMoreDiscovery` - run twice and passed both times. The first run rebuilt 54 Ninja targets after the service and test modules changed, taking about 106 seconds through the 30-second Windows runner yield limit; the selected GoogleTest case passed in 0.08 seconds and the Mermaid validator in 21.15 seconds, with CTest reporting 2/2 in 21.37 seconds. The second run rebuilt the edited test module and linked the executable (5 targets), taking about 54 seconds; the GoogleTest case passed in 0.07 seconds and Mermaid validation in 20.78 seconds, with CTest reporting 2/2 in 20.88 seconds.
- `services/class-recovery/build.bat --test --snapshot-mode=VERIFY` - run twice and passed both times. On the final run, Ninja had no build work; the complete Class Recovery test executable passed in 13.31 seconds, Mermaid validation in 20.90 seconds, and CTest reported 2/2 in 34.24 seconds (about 34 seconds wrapper wall time).
- No full-project build, formatting, or static-analysis command was run; the affected feature wrapper covers the changed module and all registered feature tests.

## Performance and Process Reflection

Task start time was 2026-10-22 05:36:43 UTC. At the 05:45:46 UTC final report update, elapsed wall time was 9 minutes 3 seconds. Investigation took roughly 1 minute; implementation, test assertions, and documentation took roughly 2 minutes; the first focused rebuild and test took about 106 seconds; its first full VERIFY took about 36 seconds; the tighter final assertion required about 54 seconds for the focused module rebuild, followed by a 34-second full VERIFY. The focused and full commands were each run twice to ensure the stronger final assertion was covered. The runner yielded at 30 seconds on the first focused and both full runs; only the required final completion waits were used. No command failure, worktree conflict, rebase, agent coordination, or duplicated implementation occurred. A warmer C++ module cache and a longer synchronous Windows command timeout would save most elapsed time; the second focused rebuild benefited from the warm cache.

## Final Outcome

The static-dispatch read-fact interning map now releases immediately after its final consumer. Durable read rows, target IDs, model output, report snapshots, and CALLIND feedback remain intact under focused and complete Class Recovery VERIFY. Span and structured log record the same released row count and zero remainder, and the span ordering places release before virtual-table metadata probing. The source-module/service/test documentation and PSM ledger were updated. This slice is committed as a preservation checkpoint; broader residency/P10 work remains in progress.
