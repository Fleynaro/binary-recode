# Pinned Analyzer Project View

## Task Statement

Continue the hypothesis-system integration plan and test plan. Add a genuinely immutable, revision-pinned project query view for analyzer inputs so analyzers cannot observe a mixture of projection revisions during one run. Preserve current query contracts for non-analyzer callers, add focused tests proving a captured analyzer view remains stable while later project state changes, and update implementation-plan, progress, test-ledger, module documentation, and this report. Keep the single-writer commit lane intact; do not release the project mutation lock until all mutable analyzer dependencies have safe snapshot semantics.

## Execution Timeline

- **2026-10-07 12:28:22 UTC** — Started this checkpoint and created the report before source investigation.
- Inspected the query interface, projection state and lock ownership, scheduler snapshot construction, coordinator flow, and existing runtime/project test patterns. Confirmed the session lock currently spans analysis and must remain held while memory and decoder providers lack pinned semantics.
- Added `IProjectQuery::pinned_snapshot()`, implemented a same-revision projection and hypothesis-registry clone, and made the coordinator use it for both native scheduler and legacy adapter reads. Added a fail-closed revision equality check.
- Added INC-15 coverage that commits a second instruction and hypothesis after capture, then asserts the snapshot retains the earlier instruction set, hypothesis set, and revision.
- Updated module documentation, plan, progress report, test ledger, and this report.
- Formatted the changed core/runtime modules, ran the focused runtime test twice (the second run includes the hypothesis-registry assertion), ran two real project analysis tests, ran runtime/core clang-tidy checks, and checked the final diff.
- **2026-10-07 12:36:33 UTC** — Finalized this checkpoint after 8 minutes 11 seconds elapsed.

## Implementation Details

- Added `IProjectQuery::pinned_snapshot()` to the portable query contract. This makes multi-query snapshot semantics explicit for every project query provider.
- Implemented the method in [`runtime/projections/software_model_projection.cppm`](../runtime/projections/software_model_projection.cppm): it holds the projection shared lock while copying all query-visible state, including a cloned hypothesis registry, and returns a const query interface. The captured project's normal query rows and hypothesis query consequently report one revision.
- Updated [`runtime/project/analysis/analysis_coordinator.cppm`](../runtime/project/analysis/analysis_coordinator.cppm) to pass the pinned query to scheduler and legacy analysis, derive semantic authority and hypotheses from that view, and reject any lifecycle/query revision mismatch before analyzer execution.
- Added [`RuntimeInfrastructureTest.ProjectQuerySnapshotPinsAllModelReadsToOneRevision`](../runtime/tests/runtime_tests.cppm), which captures a one-instruction view, commits a second instruction, and checks that the captured view stays fixed while the live projection advances.
- Updated core/runtime module docs, the integration plan, test plan (INC-15), progress report, and test ledger.
- Scope remains intentionally bounded: PE memory and Sleigh decoder are shared service objects without snapshot APIs, so the session mutation lock remains held.

## Problems and Resolutions

- Investigation first targeted `runtime/projections/software_model.cppm`, which does not exist because the package's reducer is `runtime/projections/software_model_projection.cppm`. Corrected the path after checking the repository's module map.
- `IProjectQuery` had no way to require that two reads share a revision. Added an explicit snapshot method rather than relying on a separately sampled revision and a live query pointer.
- The coordinator's snapshot also contains PE memory and decoder providers. Those are mutable services, so releasing the project mutation lock would still be unsafe; this checkpoint pins only the software-model query and leaves the lock behavior unchanged.

## Validation

- `.\format.bat core` — passed; 197 files formatted; 6.65 seconds.
- `.\format.bat runtime` — passed twice; 206 files formatted; 10.20 seconds and 9.58 seconds. The second pass followed the test strengthening.
- `.\build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.ProjectQuerySnapshotPinsAllModelReadsToOneRevision` — passed twice. First run: 26.91 seconds, CTest 0.30 seconds. Final run with the added hypothesis assertion: 14.89 seconds, CTest 0.27 seconds.
- `.\build.bat project --test --gtest_filter=ProjectRuntimeTest.CompleteCandidateProfilePublishesAndReplacesAtomically:ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField` — passed both selected GoogleTests; command took about 49.55 seconds, CTest 9.40 seconds. The command runner capped its initial wait at 30 seconds, so one completion read was required.
- `.\tidy.bat runtime --check` — passed in 7.71 seconds; clang-tidy analyzed 2 compatible translation units and skipped 204 MSVC module consumers.
- `.\tidy.bat core --check` — failed in 7.45 seconds because clang-tidy could not parse MSVC `.ifc` module consumers; it reported `failed for 2 of 2 files` and no actionable source diagnostic. This is the same toolchain limitation observed in earlier checkpoints.
- `git diff --check` — passed; only the repository's LF-to-CRLF normalization warnings were emitted.
- A full project suite was not run. The focused runtime regression and two coordinator/project integration cases cover this checkpoint; broader plan coverage remains pending.

## Performance and Process Reflection

Total wall-clock time was 8 minutes 11 seconds (report start to final update). Source investigation, implementation, documentation, and review took an estimated 6 minutes; that combined figure is derived from total wall time minus measured command execution and overlaps rather than separately instrumented phases. Formatting took about 26.4 seconds across three invocations. Runtime build/test commands took about 41.8 seconds total across two focused invocations. The project integration command took about 49.6 seconds. Runtime and core tidy took about 15.2 seconds total. The project command exceeded the command runner's 30-second wait cap and required one completion read, adding about 19.6 seconds of elapsed wait; no repeated polling was needed. The core tidy failure was tooling-related, not a compile/test failure. No worktree conflicts, blocked files, or duplicated implementation work occurred. The full suite was intentionally skipped because the change is localized to query snapshot capture and the selected integration tests exercise the coordinator. A future focused coordinator fixture could test the revision-mismatch rejection branch directly; building a narrow injectable query provider would make that failure case cheaper to isolate.

## Final Outcome

The software-model project query supplied to analysis now has a fixed revision, and the hypothesis registry is cloned at the same revision. Native and legacy analysis both read from that view, and the coordinator rejects a revision mismatch before scheduling. The regression test verifies old model rows and hypothesis records remain unchanged after later commits.

This checkpoint does not complete analyzer input isolation: PE memory and Sleigh decoder providers are still shared mutable services, partition read-set currentness and stale retries are not implemented, and the project session mutation lock remains held. All remaining requirements in the integration and test plans continue to be active work.
