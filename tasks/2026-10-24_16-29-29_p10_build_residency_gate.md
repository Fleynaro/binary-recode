# P10 Build-Residency Gate

## Task Statement

Continue the user's complete Program Semantic Model and Class Recovery implementation described by [`todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md), using the supplied Class Recovery stress fixture plan as a required validation target. Advance P10 from the prior cross-family fact-segment paging increment toward a whole-program bounded-residency design. Inspect where authoritative facts, contexts, proofs, graph projections, and solver workspaces are built and retained; establish measured or defensible peak-memory accounting; implement a coherent improvement across build stages rather than another isolated table switch; preserve query, provenance, snapshot, cancellation, and certainty semantics; add focused tests; update documentation and plan evidence; and keep the overall objective active until every plan gate is proven.

## Execution Timeline

- 2026-10-24 16:29:29 UTC: Created this report before starting the current audit.
- Approximately 16:31 UTC: Confirmed the occurrence budget was checked only after all selected graph bodies had already been detached into `FunctionWork`; reviewed existing whole-model telemetry and P10's explicit warning that post-build spill does not cap build staging.
- Approximately 16:34 UTC: Moved occurrence-budget enforcement into graph handoff, before projection creation. Added strict failure and partial-prefix behavior, precise frontier reason, and bounded handoff telemetry; added a focused residency regression and documentation.
- Approximately 16:36 UTC: The first focused build reached the test module but failed because the test used an unqualified `DiagnosticCode`; qualified it as `recode::core::DiagnosticCode`.
- Approximately 16:38 UTC: The focused test passed. Added an omitted-function metric and assertion, then reran the complete residency-focused selection; it passed after recompiling the touched service and test modules.
- 2026-10-24 16:43:44 UTC: Completed the final scoped diff check and report review. Total wall-clock duration was about 14 minutes 15 seconds.

## Implementation Details

- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm): Count each leased graph's operations and values before validating/copying its detached projection. If adding the entire graph would exceed `maximum_occurrences`, strict mode fails at `compact_graph_handoff`; partial mode stops at the previous complete-function boundary. The handoff span and lifecycle log record the accepted count, configured limit, rejected graph count, avoided projection copy, and omitted function count. The published partial model records `occurrence_budget` instead of incorrectly labeling this case as `function_budget`. A post-handoff invariant check ensures the accepted count never exceeds the policy.
- [class_recovery.cppm](../core/contracts/class_recovery.cppm): Clarified that `maximum_occurrences` applies to whole-function graph projections as well as the resulting staging model, and documented its pre-copy/partial-frontier behavior.
- [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm): Added `ClassRecoveryResidencyTest.OccurrenceBudgetStopsBeforeDetachedGraphProjection`. It proves that an over-budget first graph contributes no detached function, the partial model exposes the occurrence frontier, telemetry reports zero accepted rows and the skipped copy, and strict mode returns `resource_unavailable`.
- [README.md](../services/class-recovery/README.md) and [design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md): Documented the improvement and explicitly kept P10 open because this is an occurrence-count staging guard, not a byte-accurate RSS or whole-model residency cap.
- This change prevents avoidable duplication of a whole graph body that cannot be indexed under the configured occurrence limit. It preserves complete-function granularity and does not introduce new environment variables, persistent formats, or cache budgets.

## Problems and Resolutions

- The first filtered build failed while compiling the test module with MSVC errors `C2653` and `C2065`: the new test referred to `DiagnosticCode` without its `recode::core` namespace. Qualified the enum and reran the focused build successfully. This was a test-source compile error; the service module itself compiled in that attempt.
- One exploratory `rg` command used a PowerShell-incompatible `*.cppm` path expression and returned an OS path error. Reissued it with `rg --glob "*.cppm"`; no repository files were affected.
- A final line-reference query failed PowerShell parsing because its double-quoted search pattern contained literal backticks. Reissued the query without the backticks; this tooling-only failure took under a second and changed no files.
- The handoff prefix still reserves `FunctionWork` descriptors for the bounded inventory, and this work does not cap source graph/cache residency, nested projection bytes, solver workspaces, or model mappings. Those are material P10 limitations, not silently treated as solved.

## Validation

- `.\services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryResidencyTest.OccurrenceBudgetStopsBeforeDetachedGraphProjection` — run twice. The first attempt failed after about 103 seconds at test compilation because of the unqualified enum above; the corrected run passed (1/1 CTest executable target, 0.11 seconds reported test time; about 135 seconds including incremental module compilation).
- `.\services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryResidencyTest.*` — run twice. The first run was a no-op incremental build and passed (1/1 target, 0.07 seconds test time; about 2.2 seconds total). After the final telemetry assertion was added, the second run rebuilt the changed service/test modules and passed (1/1 target, 0.09 seconds test time; about 163 seconds including C++ module recompilation).
- `git diff --check -- core/contracts/class_recovery.cppm services/class-recovery/src/class_recovery_service.cppm services/class-recovery/tests/class_recovery_tests.cppm services/class-recovery/README.md todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` - passed with no whitespace errors. Git emitted only its existing LF-to-CRLF conversion notices.
- `rg -n "[ \t]+$" tasks/2026-10-24_16-29-29_p10_build_residency_gate.md` - found no trailing whitespace in the untracked task report.
- No full service or repository test suite was run. The focused residency selection directly covers the modified behavior, and the repository instructions reserve full-project tests for explicit requests.

## Performance and Process Reflection

- Total wall-clock duration: approximately 14 minutes 15 seconds, from 16:29:29 to 16:43:44 UTC.
- Approximate task-time allocation: 4 minutes 30 seconds for investigation and design; 1 minute 10 seconds for editing; 6 minutes 43 seconds waiting for builds/tests; 1 minute 52 seconds for final diff/report checks. Estimates are derived from tool-call wall times and the task start/end clock, so minor rounding is expected.
- The focused single-test build was run twice: the first compile failed and took about 103 seconds; the corrected run passed and took about 135 seconds. The full residency-filter build was run twice: an incremental no-op pass took about 2.2 seconds; the final recompile/pass took about 163 seconds. The CTest executable itself ran in 0.07–0.11 seconds; most time was C++ module dependency rebuilding.
- The command runner returns after at most 30 seconds for a live build, so the longer builds needed 3, 4, and 5 session reads respectively. This was tooling wait overhead rather than repeated test execution. No parallel-agent or worktree conflicts occurred.
- A similar task would be faster if the build graph could avoid recompiling every test module that imports the changed test interface, and if the runner exposed a longer synchronous timeout. The focused test filter kept actual test execution under a second; broad project validation would have added cost without improving coverage of this handoff path.

## Final Outcome

Implemented and validated pre-copy enforcement of the configured occurrence limit, strict and partial semantics, explicit frontier classification, aggregate telemetry/logging, a regression test, and synchronized documentation. The larger P10 gate remains open: no byte-accurate build or active-solver residency cap exists yet, and nested fact/context/proof staging, graph-body eviction/reload equivalence, cancellation under cold reload, disk-limit rollback, and representative 200,000-function resource/throughput measurements remain unproven. The overall Program Semantic Model goal remains active.
