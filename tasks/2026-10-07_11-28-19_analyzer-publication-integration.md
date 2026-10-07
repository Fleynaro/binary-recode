# Analyzer Publication Integration

## Task Statement

Continue the active goal of completing the full hypothesis-system integration plan in `todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md`, using the current progress report to select remaining work, preserving the original requirements in `IDEA.md`, and implementing and running the required tests from `HYPOTHESIS_SYSTEM_TEST_PLAN.md`. This checkpoint integrates a completed legacy analysis profile with its durable producer-owned hypothesis publication set. The expected behavior is that incomplete or selected runs cannot replace the last completed output, while complete outputs and ordinary analysis result events publish atomically.

## Execution Timeline

- **2026-10-07 11:28:19 UTC** — Started the checkpoint, checked the current worktree and hypothesis integration progress, then created this report before implementation.
- **11:28–11:36 UTC (approx.)** — Traced `ProjectSession::analyze`, `AnalysisCoordinator`, `LegacyAnalysisAdapter`, producer-set reducer semantics, and the existing support-loss lifecycle. Confirmed the legacy default profile created candidate activations without publishing a completed producer replacement set.
- **11:36–11:42 UTC (approx.)** — Added the complete-profile adapter path, pinned query input, mixed result publication callback, and project-session mixed-batch commit seam. The first focused replacement test exposed a fixture error; corrected the invalid batch to omit the newly introduced output's recipe.
- **11:42–11:47 UTC (approx.)** — Ran the real native profile integration. The first run exposed recursive session-mutex acquisition in the callback; split the public lock-taking wrapper from the internal already-locked publication method and reran successfully.
- **11:47–11:51 UTC (approx.)** — Added the selected-profile preservation assertion and updated the integration plan, test plan, test ledger, and project documentation.
- **11:51–11:55 UTC** — Ran a final four-case focused project filter, runtime tidy, and `git diff --check`; completed this checkpoint's implementation and reporting.

## Implementation Details

The legacy adapter now receives a revision-pinned `IHypothesisQuery`. After the successful complete default profile passes its existing analyzer-count gate, it converts function-body/name candidates into typed records and derivations plus one `HypothesisProducerPublicationSet`, scoped to `legacy.function-candidate-profile` and the artifact resource. Its read-set fingerprint incorporates stable artifact identity, decoder identity, profile version, and sorted unique executed analyzer IDs. Activation tags for derivations that remain in the output set are retained; new outputs receive tags derived from the operation correlation and pinned revision. Selected/partial profiles retain their compatibility path and cannot replace the last completed set.

`AnalysisCoordinator` now sends ordinary result drafts and typed hypotheses to one publication callback. `ProjectSession` stages the typed transition before append, writes ordinary and typed result events in one serialized event-store batch, and keeps a lock-aware internal method for `analyze`, which already owns the session lifecycle lock. Start/end analysis markers remain separate lifecycle commits. The facade exposes the mixed publication seam, and bounded telemetry attributes report hypothesis event, producer-set, activation, and omitted-output counts.

Added `ProjectRuntimeTest.CompleteCandidateProfilePublishesAndReplacesAtomically` for `{alpha,beta} → {alpha,gamma}`, stable activation retention, independent support for an omitted output, invalid typed output rejecting the ordinary prefix, correlation, and replay. Extended `ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField` to cover the real full profile and prove a subsequent selected partial profile preserves the prior set. Updated the [integration plan](../todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md), [progress report](../todo/hyp-system/HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md), [test plan](../todo/hyp-system/HYPOTHESIS_SYSTEM_TEST_PLAN.md), [runtime test ledger](../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), [project test README](../runtime/project/tests/README.md), and [project README](../runtime/project/README.md).

## Problems and Resolutions

- The first candidate replacement test rejected its intended failure case because the fixture removed an existing derivation instead of the newly introduced output's derivation. Updated the staged invalid batch to omit `gamma`'s recipe, which exercises all-or-nothing validation for a genuinely new output.
- The first real full-profile test failed with `resource deadlock would occur`. `ProjectSession::analyze` already owns the session mutex, and the callback called the public mixed publication method, which attempted to acquire the same non-recursive mutex. Kept the public wrapper lock-taking for other callers and changed the coordinator callback to call a documented private lock-aware method.
- Three initial documentation patch attempts had stale or mis-targeted context and were rejected before modifying files. Split the documentation updates by file and used exact section contexts; subsequent updates applied cleanly.
- The final tidy check skipped 204 MSVC module consumers because clang-tidy cannot parse their `.ifc` imports in this workflow. It processed two compatible translation units successfully; the repository wrapper reported success.

## Validation

- `.\format.bat runtime` — passed four times while source edits were in progress; runs took 11.8 s, 10.4 s, 12.2 s, and 10.7 s (about 45.1 s total). Later changes were Markdown only.
- `.\build.bat project --test --gtest_filter=ProjectRuntimeTest.CompleteCandidateProfilePublishesAndReplacesAtomically` — first run failed because the negative fixture omitted the wrong recipe; corrected rerun passed (about 20.8 s command duration, 0.40 s CTest duration). The test was also rerun in the final combined check.
- `.\build.bat project --test --gtest_filter=ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField` — first integration run failed with the recursive-lock deadlock above; after the callback fix it passed (10.58 s test, 10.71 s CTest; command about 43.4 s including CMake/build). The final combined check reran it with the partial-profile preservation assertion.
- Final focused run: `.\build.bat project --test --gtest_filter=ProjectRuntimeTest.CompleteCandidateProfilePublishesAndReplacesAtomically:ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField:ProjectRuntimeTest.ProducerPublicationSetReplacementIsScopedAndReplayable:ProjectRuntimeTest.CompleteAggregateWithdrawsAfterTransitiveOwnerLoss` — passed all 4 selected GoogleTests in 1/1 CTest entry; test time 10.02 s, CTest time 10.18 s, full command 18.0 s. The command reconfigured CMake and regenerated module dependency files; package setup was already satisfied.
- `.\tidy.bat runtime --check` — passed in 7.76 s; 2 files processed and 204 module consumers skipped due to MSVC `.ifc` parsing limitations.
- `git diff --check` — passed in 0.12 s. Git reported only LF-to-CRLF normalization warnings for modified text files.
- No full `build.bat all` or full hypothesis test-plan sweep was run: this checkpoint is a focused adapter/project integration milestone, while many other plan contracts remain unimplemented. The broader suite remains required before the overall goal can be completed.

## Performance and Process Reflection

Total wall-clock duration was approximately **27 minutes 24 seconds**, from the recorded 11:28:19 UTC start to the 11:55:43 UTC report update. Time allocation is estimated from the command timeline: about 8 minutes investigating publication and lock ownership, 10 minutes implementing adapter/session/test changes, 4 minutes updating documentation and reviewing diffs, and about 5 minutes in format/build/test/tidy commands and setup. The four format runs consumed about 45 seconds. Five focused project build/test commands were run: three completed successfully and two exposed defects before fixes; the final command selected four cases. The two failed test commands found a faulty negative fixture and a real recursive-lock bug. The final focused command took 18.0 seconds; runtime tidy took 7.76 seconds; diff check took 0.12 seconds. Three documentation patch attempts were rejected due to context mismatch and took seconds to resolve. CMake regenerated module dependency files during the final build, but vcpkg packages were already installed. No agents, worktrees, rebases, parallel conflicts, or duplicated edits were involved. For the next checkpoint, inspect callback lock ownership before designing the commit seam, and make malformed-output fixtures fail on a genuinely new proposition so preflight behavior is tested on the first run.

## Final Outcome

This checkpoint completes the legacy candidate-profile publication bridge and regression coverage. A complete default legacy result now replaces its producer-owned candidate set atomically with ordinary result events; the selected-profile guard, invalid-batch behavior, independent support, stable output activation, and replay have focused coverage. Runtime formatting, the focused project suite, runtime tidy, and diff checks passed.

This does not complete the overall integration plan. The adapter does not yet expose scheduler-owned per-analyzer producer partitions; relevant-index read-set validation, stale retries, scheduler cancellation/failure injection, WorkKey coalescing/backpressure, concurrent completion ordering, persistent producer indexing, and safe retirement of historical generic legacy supports remain open. Keep the full goal active.
