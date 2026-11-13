# P4 Interprocedural Guard Projection

## Task Statement

Continue the Program Semantic Model and Class Recovery implementation after checkpoint commit 0d7aa87e. Implement one bounded P4/G07 increment that exposes caller-guard ancestry across multi-function argument relays, so a guarded A -> B -> C path can be inspected at a field view in C. Keep each caller route separate, preserve the route's weakest certainty without upgrading MAY evidence, and report partial mappings, computed receiver changes, cycles, and route-search limits as incomplete provenance rather than projecting an outer guard. Add machine-only integration coverage for a guarded caller, an unchanged intermediate relay, sibling callers, and a computed or otherwise unmappable boundary. Assert query results, generated reports, and OpenTelemetry coverage; refresh the reviewed Markdown snapshots; document the contract and remaining limits; update the P4 progress log; and run focused build/test validation. This increment does not complete general memory epochs, alias-driven updates, stack activation matching, or concurrency semantics.

## Execution Timeline

- 2026-10-19 18:24:38 UTC - Created this report before investigating caller-guard projection.
- 2026-10-19 18:26 UTC - Confirmed direct guarded caller views and typed context-to-call-binding postings already existed. The missing case was ancestry through an unchanged formal/actual relay into a shared reader.
- 2026-10-19 UTC / 2026-10-20 local - Added an ordered route result to node views and a bounded backwards traversal over call-argument relations. The first test run exposed sibling-context pollution in copied base views; route construction was corrected to remove inherited caller alternatives before applying one route.
- 2026-10-19 UTC / 2026-10-20 local - Reviewed generated report content, rewrote the two owning snapshots, and reran the focused case in VERIFY. Both the semantic test and Mermaid validation passed.

## Implementation Details

- [The public contract](../core/contracts/class_recovery.cppm) now defines SemanticInvocationContextRoute and adds optional route provenance plus bounded-search completeness to SemanticNodeViews. exact_complete means all route hops preserve the same complete bit range; strength separately retains MUST, MAY, or weaker evidence.
- [The query implementation](../services/class-recovery/src/class_recovery_service.cppm) follows incoming call-argument bindings with 64-hop and 256-alternative limits. Complete full-range MUST or MAY routes retain their weakest certainty. Partial/computed routes, cycles, and budget cuts remain explicitly incomplete. Before constructing a route view, it removes sibling call contexts inherited by the static field view; only that route's own contexts are attached when the mapping is complete.
- [The mega integration fixture](../services/class-recovery/tests/class_recovery_mega_integration_tests.cppm) adds a guarded Vehicle caller through an unchanged relay into the shared reader, plus a Ped case whose receiver is adjusted by +0x10. Assertions cover ordered callsite relations, the context chain, MAY certainty, sibling separation, refusal to carry the adjusted receiver's outer guard, generated route-table output, and query telemetry.
- Reviewed report baselines are [the semantic report](../services/class-recovery/tests/reports/semantic_model/ProgramSemanticModelMegaInterproceduralRecovery.md) and [the raw Global DFG report](../services/class-recovery/tests/reports/global_dfg/control_flow/ProgramSemanticModelMegaInterproceduralRecovery.md). The semantic route table shows caller -> relay -> reader, the guard chain, and the adjusted-value stop. The raw report includes both added relay functions and their traversals.
- [The service README](../services/class-recovery/README.md) documents route limits, certainty, and incomplete-boundary behavior. [The PSM design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) records this increment while keeping the broader P4/G07 gate open.

## Problems and Resolutions

- **MAY call bindings were initially excluded.** The machine fixture's complete full-range call-argument mappings are MAY. Requiring MUST prevented the exact mapping path from being represented. The route now distinguishes mapping completeness from evidence strength and accepts MUST or MAY mappings while preserving the weakest strength; the test confirms it remains MAY.
- **Sibling guards leaked from the shared-field base view.** The first route assertion showed direct caller contexts on a transitive route, and the adjusted-pointer negative showed its parent's Ped guard on the child view. The query now removes inherited callsite contexts before attaching route-specific contexts. The transitive route contains only its Vehicle route contexts; the adjusted-pointer view does not contain the parent's Ped guard.
- **Snapshot VERIFY correctly failed after fixture expansion.** The generated reports showed the new relay functions, route table, and traversals. Those changes were inspected; only the two owning mega-report baselines were rewritten, then the same focused case passed VERIFY.
- **PowerShell did not resolve build.bat without a path prefix.** The first invocation failed immediately because the current directory is not searched for commands; using the current-directory build script entry point resolved it.
- **Test authoring needed machine-fixture corrections.** Intermediate compile/assertion failures found that FunctionKey does not expose a display name, the added explicit COPY shifts the relay CALL ordinal, and the relay must materialize its ABI receiver in Low P-code. The test now resolves names from report functions and anchors the actual operation ordinals/register reads. These intermediate command durations were not retained in the compacted tool history.

## Validation

- `build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ProgramSemanticModelMegaIntegration.RecoversComposedObjectEvidenceAcrossWholeProgramRoutes` - failed immediately because PowerShell does not resolve the current-directory script without a path prefix; approximately 0.9 s.
- `.\build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ProgramSemanticModelMegaIntegration.RecoversComposedObjectEvidenceAcrossWholeProgramRoutes` - failed on the first logic iteration: the route view contained unrelated direct-call contexts and the adjusted-pointer view retained its parent's guard; snapshots also differed. Mermaid validation passed. Approximate duration: 1 min 35 s.
- The same VERIFY command after stripping inherited sibling contexts - route assertions passed, but both report snapshots differed because the fixture and report had intentionally grown. Mermaid validation passed. Approximate duration: 1 min 44 s.
- `.\build.bat class_recovery --test --snapshot-mode=REWRITE --gtest_filter=ProgramSemanticModelMegaIntegration.RecoversComposedObjectEvidenceAcrossWholeProgramRoutes` - passed, rewriting the semantic and raw Global DFG mega reports. Approximate duration: 2 min 10 s.
- `.\build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ProgramSemanticModelMegaIntegration.RecoversComposedObjectEvidenceAcrossWholeProgramRoutes` - passed; class_recovery_tests and class_recovery_mermaid_validation both passed. Approximate duration: 1 min 49 s.
- `git diff --check` - passed with no whitespace errors. Final diff review found only the intended service contract, implementation, fixture, two snapshots, service README, P4 plan note, and this task report.

The focused GoogleTest filter was used because this change affects node-view routing and one owning mega fixture. The wrapper also runs the registered Mermaid validator. Snapshot-mode changes reconfigured CMake and rebuilt the aggregated C++ module test executable; REWRITE followed by VERIFY was required by the checked-in snapshot workflow. No formatter or static-analysis command was run.

## Performance and Process Reflection

- Wall-clock span from report creation to the last recorded successful test: approximately 36 min 23 s; active implementation and review continued intermittently during that interval.
- Active investigation, implementation, and review time is estimated at 25-35 min; exact per-edit timing was not collected. The four measured-at-tool-output build/test cycles took approximately 7 min 18 s combined; each also ran Mermaid validation in about 16 s.
- A current-directory command-resolution failure cost under 1 s. Snapshot-mode switching caused two broad rebuilds of the Class Recovery test executable despite a focused GoogleTest filter. Those rebuilds were necessary for the REWRITE/VERIFY protocol; the module target aggregates the feature's test sources.
- No parallel-agent, worktree, rebase, or blocked-file conflicts occurred. The main process improvement would be to keep test snapshot mode stable during implementation and perform one intentional REWRITE/VERIFY pair at the reporting milestone; C++ module dependencies still require rebuilding the aggregate test target after interface changes.

## Final Outcome

The bounded route-projection increment is implemented and its focused VERIFY run, report snapshots, and Mermaid validation pass. Exact full-range MAY routes are exposed without certainty promotion, sibling caller guards remain separate, and computed pointer adjustment stops outer-guard projection. The updated documentation explicitly leaves general interprocedural memory-state propagation and the rest of P4/G07 open. The implementation checkpoint was committed as f0eb4c6d; continue with the next plan item afterward.

