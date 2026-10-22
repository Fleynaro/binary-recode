# Task Execution Report: Audit Query Environment Residency

## Task Statement

Continue the Program Semantic Model implementation after checkpoint `80172100`. Audit the lifetime of the pinned
Global DFG query environment and its target/memory overlays, as well as nearby build-local query staging. Release only
state with no later query or publication consumer, preserving overlay coherence and caller ownership. Add bounded
lifecycle telemetry and focused regression coverage for any safe change, synchronize module and test documentation,
run affected Class Recovery validation, commit a checkpoint, and continue the broader PSM goal.

## Execution Timeline

- 2026-10-22 17:48:27 UTC - Started from checkpoint `80172100`; began the query-environment lifetime audit.
- 2026-10-22 17:50 UTC - Enumerated all query-environment references. The final service query is in the memory-state pass; later abstract-memory derivation reads only the environment's session identity string, while the target and memory overlay maps remain held by local shared pointers.
- 2026-10-22 17:50 UTC - Selected the safe boundary immediately after the last memory-state query: preserve the small session identity, then release build-owned environment/overlay references and report bounded row counts. Caller-owned overlays will remain unchanged.
- 2026-10-22 17:52 UTC - Implemented the release boundary and added a relocation regression that supplies caller-owned target/memory overlays to both source services and verifies pointer/identity stability after build. Added lifecycle span/log and documentation; validation is pending.
- 2026-10-22 17:58 UTC (approx.) - The original build execution handle was no longer available. A process check found only unrelated builds rooted in other worktrees, so no result was inferred from them; the focused feature command was restarted in this worktree.
- 2026-10-22 18:00 UTC - Focused regression and Mermaid validation passed (2/2 CTest entries); the full Class Recovery suite and Mermaid validation also passed (2/2).
- 2026-10-22 18:02 UTC (approx.) - Diff review found that caller overlay ownership assertions covered only the first of two relocation builds. Expanded the regression to verify both builds preserve pointers, identities, epochs, and empty overlay rows, then reran validation on the final source.
- 2026-10-22 18:07 UTC - Final focused build/test and full Class Recovery build/test passed; `git diff --check` passed. The focused rebuild recompiled the shared test module units after the test module changed.

## Implementation Details

The final Global DFG memory-state query is the last resolver consumer of the pinned query environment. Later
`derive_abstract_memory_facts` requires only the environment's session identity string, so the build now copies that
small token after the last query and releases its local environment, target-overlay, and memory-overlay handles before
the remaining local-only PSM derivations. The release span/log expose bounded target fact/index and memory-region
counts, identify caller-supplied overlays without exporting their identities, and assert zero remaining build-owned
handles. No query overlay is mutated. To cover ownership, the module-relative relocation regression now supplies
separate caller-owned empty target and memory overlays to each source service and checks their shared pointers,
session identities, epochs, and empty row collections remain intact after both builds.

Implementation references: [Class Recovery service](../services/class-recovery/src/class_recovery_service.cppm),
[identity regression](../services/class-recovery/tests/class_recovery_tests.cppm),
[source module guide](../services/class-recovery/src/README.md), [test guide](../services/class-recovery/tests/README.md),
and [service guide](../services/class-recovery/README.md).

## Problems and Resolutions

One `rg` invocation passed a PowerShell wildcard path that the search tool could not interpret, and the first patch
invocation omitted the service's `src` subdirectory; both failed before reading/editing the intended files and were
corrected immediately. A wait request for the original test execution later reported that its execution cell was
unknown. Since process inspection showed builds from unrelated worktrees and could not establish this task's result,
the focused build/test was rerun in this worktree. No code failure occurred. The initial clean test run was followed by
a test-only assertion expansion, which triggered a broad test-module rebuild because the test target uses C++ modules.

## Validation

Validation completed in `C:\RE\wt\global-isolated-dfg\re`:

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryIdentityTest.ModuleRelativeFunctionAnchorSurvivesLoadBaseRelocation` - final source passed; both `class_recovery_tests` and `class_recovery_mermaid_validation` passed (2/2 CTest entries). CTest took 56.46 seconds; the whole wrapper command took about 4 minutes 42 seconds because changing the test module caused the 22-unit test target to rebuild.
- `.\build.bat class_recovery --test` - final source passed; both registered Class Recovery entries passed (2/2), with CTest reporting 45.80 seconds. The incremental build had no work to do.
- The focused command was also run once before the final assertion expansion (2/2 entries; 45.91 seconds), and the full feature command was run once before that expansion (2/2 entries; 40.20 seconds). These successful runs were superseded by the final-source reruns above.
- `git diff --check` - passed after final edits. Git printed only LF-to-CRLF normalization notices for touched text files; no whitespace errors were reported.
- No full-project build/test was run; the Class Recovery wrapper covers the changed service and tests.

One initial `functions.wait` call failed because the earlier execution cell had expired; it did not represent a failed build. The focused command was rerun successfully in this worktree, so no validation result depends on that unavailable handle.

## Performance and Process Reflection

Elapsed wall time was about 19 minutes from report start at 17:48:27 UTC through final validation and review at 18:07
UTC. The two pre-expansion validation commands plus the two final validation commands consumed about 6 minutes 58
seconds of build/test time; the final focused rebuild alone took about 4 minutes 42 seconds, including 56 seconds of
CTest execution. Initial implementation and instrumentation took about 2 minutes based on the recorded 17:50-17:52
milestones; final test refinement, documentation, and report edits took about 2 minutes. The remaining roughly 8
minutes were spent tracing local lifetimes, reviewing ownership and telemetry behavior, inspecting diffs, and recovering
from the expired execution handle. Durations outside the command runner's reported wall times are estimates from the
task timeline.

Each final validation command ran once and passed; each had also run once before the final test-only assertion
expansion. The second focused/full pair was justified because the final assertions changed the C++ module test source.
No parallel agents, worktree conflicts, or duplicated source edits occurred. The main process cost was the C++ module
dependency rebuild; a similar follow-up should batch related assertions before the first focused build, then run the
focused test and one full feature suite after the final edit.

## Final Outcome

The query environment and its build-local overlay references are released immediately after the final Global DFG
resolver query, while preserving the session identity needed by later local derivation and leaving caller-owned overlays
untouched. Bounded lifecycle telemetry, regression assertions, and synchronized documentation are included. The focused
and full Class Recovery checks pass on the final source. This checkpoint does not complete the larger PSM implementation
goal; broader audit and planned implementation work continue after the requested commit checkpoint.
