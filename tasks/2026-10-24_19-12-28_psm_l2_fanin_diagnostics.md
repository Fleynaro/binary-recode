# L2 Callsite Fan-In Diagnostics

## Task Statement

Diagnose why the Program Semantic Model stress case with 100,000 direct caller callsites feeding one shared callee did not finish within the observed budget. Preserve the 100,000-callsite requirement, identify whether Global DFG publication, semantic model construction, query indexing, telemetry, or report generation dominates, make a justified improvement, and validate the related regression and paired reports. Keep the overall Program Semantic Model goal open until its full acceptance evidence exists.

## Execution Timeline

- 2026-10-24 19:12:28 UTC: Started this continuation, confirmed the L2 test is opt-in, and checked the repeated-call regression.
- 2026-10-24 19:17-19:41 UTC: Measured fast Global DFG publication but very high exporter activity from per-call query spans. Added an opt-in aggregate call-boundary telemetry policy and extended it across call snapshots, call inputs/outputs, and call-target queries.
- 2026-10-24 19:41-20:44 UTC: Added a per-caller call-effect index to avoid rescanning caller values for each call, then applied aggregate query telemetry in memory-state target projection.
- 2026-10-24 20:58-21:16 UTC: Added bounded 10,000-callsite progress spans for memory-target projection and callsite occurrence indexing. Initial observations suggested the occurrence index might be the bottleneck; later runs showed its batches complete in under 1 ms, so that hypothesis was not confirmed.
- 2026-10-24 21:39 UTC (approx.): The semantic model completed, but automatic report traversal started at shared RCX and attempted to expand the 100,000-way caller fan-in. The process spent more than seven minutes in report generation without producing files and was stopped.
- 2026-10-24 21:55 UTC: Tried a constant-return traversal root. The model completed in about 148 s, but the report verifier correctly rejected the root because it had no dependency edge.
- 2026-10-24 21:58 UTC: Added an independent two-operation INT_ADD chain as a local report traversal root. Semantic assertions passed, but report comparisons found stale snapshots.
- 2026-10-24 22:02:52 UTC: Started the final direct L2 run after rebuilding and refreshing both report snapshots. Global DFG publication took 4,438 ms; semantic model construction took 148,021 ms; the test passed in 153,991 ms.
- 2026-10-24 22:06:30 UTC: Finalized this report after checking the generated report contents, snapshots, and diff whitespace.

## Implementation Details

- Added `GlobalDfgQueryPolicy::aggregate_call_boundary_query_telemetry`, defaulting to `false`, in [global_dfg.cppm](../core/contracts/global_dfg.cppm). Global DFG suppresses individual call-boundary query spans only when the policy is enabled; query behavior and results are unchanged. The boundary integration test compares ordinary and aggregate query results.
- Class Recovery enables aggregate query telemetry for large call-boundary sets, indexes call effects once per caller, and emits progress spans for bounded batches. The deterministic callsite index uses `(call_site, occurrence)` order so duplicate selection retains the first staged occurrence. See [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) and [global_dfg_boundary_integration_tests.cppm](../services/global_dfg/tests/global_dfg_boundary_integration_tests.cppm).
- The L2 fixture retains 1,000 caller functions and 100,000 static calls into one shared handler. It asserts 100,000 separate call-argument relations, distinct call-boundary occurrences and contexts, and a bounded tail query returning the final 16 rows. The fixture has no field reads so this scale gate isolates call-context fan-in.
- Span capture is capped at 4,096 records. The stress test checks retained early aggregate spans and late-stage structured logs instead of requiring every late completion span to survive the cap. It also verifies that ordinary per-call Global DFG query spans are suppressed.
- The paired raw DFG report uses a fixture-local arithmetic value with 3 backward and 2 forward edges. This keeps the graph visualization bounded; the semantic report retains full fan-in counts and sampled rows. Reports are [raw Global DFG](../services/class-recovery/tests/reports/global_dfg/interprocedural/HundredThousandCallerSitesFeedSharedHandler.md) and [semantic model](../services/class-recovery/tests/reports/semantic_model/HundredThousandCallerSitesFeedSharedHandler.md).

## Problems and Resolutions

- Per-call spans previously created exporter pressure at 100,000 boundaries. Aggregate telemetry removes those query spans while preserving query counters and result semantics.
- The report's automatically chosen RCX root expanded through all 100,000 interprocedural alternatives. An explicit local arithmetic root now produces complete, bounded traversal diagrams while the semantic report records the full fan-in.
- A constant-only root produced no DFG edge and was rejected; the local INT_ADD chain provides both incoming and outgoing data-flow edges.
- The first arithmetic-root run failed only because the paired Markdown snapshots were stale. Updated snapshots match the final generated files.
- An initial stable-sort bottleneck theory was not supported by later measurements: all ten callsite-index batches took under 1 ms. The sort change remains for deterministic first-occurrence behavior, but no major speedup is attributed to it.
- A single sanitized OpenTelemetry SDK internal error was reported in the final stress run. The test still passed; the SDK message is intentionally not retained, so its exact underlying cause remains unknown.
- The 100,000-site test completed with roughly 1.5 GB private bytes observed while the model was resident. The full-run cost remains a scale risk; no exclusive CPU profile or controlled peak-memory measurement was performed.

## Validation

- `services/global_dfg/build.bat --test --gtest_filter=GlobalDfgBoundaryIntegration.RepeatedCallsitesKeepArgumentsAndReturnsSeparate` — passed in about 122 s.
- `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryInterproceduralIntegration.KeepsRepeatedScalarCallsiteInputsAndComputedReturnsSeparate` — passed in a prior focused run in about 48 s including incremental build and filtered test.
- `services/class-recovery/build.bat` — compile-only build passed in about 97 s.
- `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryScale.DISABLED_HundredThousandCallerSitesFeedSharedHandler` — test target compiled and linked; filtered CTest returned in 0.08 s but did not execute the disabled GoogleTest case.
- Final direct stress command: `build/services/class-recovery/tests/class_recovery_tests.exe --gtest_also_run_disabled_tests --gtest_filter=ClassRecoveryScale.DISABLED_HundredThousandCallerSitesFeedSharedHandler` — 1 test passed in 153.991 s. Global DFG publication took 4,438 ms and semantic build took 148,021 ms. Both report comparisons passed.
- Failed diagnostic runs were preserved rather than hidden: the constant-root run failed the traversal-edge assertion in 154.530 s; the first arithmetic-root run failed only snapshot comparisons in 123.266 s; the earlier auto-RCX report attempt was stopped after more than seven minutes.
- Report sizes are 13,186 bytes (raw DFG) and 565,144 bytes (semantic model). The raw report contains complete local traversal routes; fan-in is represented by the semantic relation/context totals and sampled rows.
- `git diff --check -- ...` — passed after final edits. Git reported only line-ending normalization warnings for module files.
- The final test log is [l2_fanin_run.log](2026-10-24_l2_fanin_run.log).

## Performance and Process Reflection

The report timestamp to final passing run spans 2 h 52 min 58 s. Exact command durations above come from the command runner and GoogleTest output. The final stress execution took 153.991 s; the test-target refresh took about 283 s across 51 Ninja steps, the earlier compile-only build about 97 s, and incremental fixture builds about 30 s each. The L2 run with an unbounded report traversal was stopped after more than seven minutes; two subsequent failed runs took 154.530 s and 123.266 s before the final 153.991 s pass. Investigation and editing time were not instrumented separately; checkpoint spacing suggests roughly 70-90 minutes of source, telemetry, and report investigation/editing, with the remaining elapsed time mostly in builds, fan-in runs, and gaps between checkpoints. No agents or worktree conflicts were involved. A faster loop would have selected a bounded report traversal root before the first paired-report run and avoided assertions on late spans after the capture cap is reached.

## Final Outcome

The L2 100,000-callsite test now passes and produces both paired reports. Aggregate query telemetry and per-caller call-effect indexing are in place, and the report traversal is bounded without hiding the full fan-in counts. The observed 154-second runtime and roughly 1.5 GB resident model cost still require exclusive-time and peak-memory profiling before extrapolating to 200,000 functions and 10 million instructions. This L2 diagnostic task is complete; the overall Program Semantic Model implementation goal remains active.