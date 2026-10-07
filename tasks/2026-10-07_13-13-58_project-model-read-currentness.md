# Project-Model Read Currentness

## Task Statement

Continue toward the user's overarching objective: complete all primary work in `todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md`, use `HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md` to find remaining work, implement the original intent in `IDEA.md`, and add and run the required coverage in `HYPOTHESIS_SYSTEM_TEST_PLAN.md`. This report records one focused checkpoint within that larger goal: implement safe, testable currentness for exact project-model rows, building on pinned project queries and hypothesis-partition currentness. Validate reads before scheduler publication, retain the project mutation lock while any provider remains unsupported, add focused regression tests, update the plan/progress/test ledger/module documentation, and document limits and remaining providers. This checkpoint does not complete the overarching integration objective.

## Execution Timeline

- **2026-10-07 13:13:58 UTC** — Started after checkpoint #50; inspected the pinned-query and read-set contracts, coordinator publication path, and software-model event reducers.
- **~13:16 UTC** — Chose exact function-entry and instruction-address partitions. A global revision token was rejected because it would invalidate reads after unrelated commits and would violate the plan's content-identity requirement.
- **~13:19 UTC** — Added canonical project-model scope keys, provider currentness contract, and bounded serialization for exact model rows.
- **~13:21 UTC** — Wired the software-model projection and coordinator to validate output against one fresh pinned project query; added row lifecycle, isolation, and key-codec tests.
- **~13:22 UTC** — First runtime build failed because helper functions inside an exported anonymous namespace were treated as exported declarations by MSVC. Moved them into module-internal scope.
- **~13:23 UTC** — Runtime build and six-case focused filter passed. Updated progress, plan, test ledger, and module documentation.
- **~13:25 UTC** — `clang-tidy` wrappers were run. Core checks could not find two unrelated named modules; runtime checks could not find two auxiliary `.modmap` files. The wrappers skipped the changed module-interface files as documented by their MSVC IFC limitation.
- **~13:26 UTC** — Tightened the malformed-key regression to cover leading-zero component lengths and offsets; formatted and reran the focused runtime tests.
- **~13:27 UTC** — Focused project build and tests passed. Reviewed the changed source/doc diff and ran `git diff --check`.
- **2026-10-07 13:29:54 UTC** — Audited the report against the overarching user objective and finalized this checkpoint report. The measured wall-clock duration from task start was approximately **15 minutes 56 seconds**.

## Implementation Details

- Added [`ProjectModelPartition`](../core/contracts/project_query.cppm) for exact function-entry and instruction-address scopes, plus a versioned, length-framed stable-key codec. The decoder rejects unknown versions, malformed framing, unsupported row families, oversized address-space names, and non-canonical decimal spellings.
- Extended `IProjectQuery` with a fail-closed provider method for recomputing an exact row token. Unsupported project providers cannot claim a partition is current by echoing an opaque token.
- Added [`model_fingerprint.cppm`](../runtime/projections/software_model/model_fingerprint.cppm). It serializes every query-visible function and instruction field, distinguishes absent rows, and bounds one canonical representation to 256 KiB before SHA-256 hashing. Unrelated project rows and the global revision are not part of the token.
- Updated [`SoftwareModelProjection`](../runtime/projections/software_model_projection.cppm) to provide those exact row tokens and [`AnalysisCoordinator`](../runtime/project/analysis/analysis_coordinator.cppm) to capture one fresh pinned project query immediately before publication. That same query validates hypothesis and model reads; the project mutation lock remains held.
- Added three focused tests in [`runtime_tests.cppm`](../runtime/tests/runtime_tests.cppm) for exact function-row staleness and unrelated updates, exact instruction-row staleness and unrelated addresses, and canonical scope-key round-tripping/rejection.
- Updated the [integration plan](../todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md), [progress report](../todo/hyp-system/HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md), [test plan](../todo/hyp-system/HYPOTHESIS_SYSTEM_TEST_PLAN.md), [test ledger](../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and runtime/core module READMEs.

## Problems and Resolutions

- **MSVC module export error:** The first runtime build failed with C2291/C2294 because helper declarations in an anonymous namespace nested inside `export namespace` were interpreted as exported. The helper block was moved to module-internal scope; the same focused build/test filter passed afterward.
- **Core clang-tidy environment/build metadata:** Both `tidy.bat core --check` attempts failed on existing `core/domain/struct_field_validation.cpp` and `core/domain/type_aggregate_validation.cpp` because clang-tidy could not find modules `recode.core.struct_field` and `recode.core.type_aggregate`. The wrapper also skips C++ module sources using MSVC `.ifc` files, including the changed contract module. This is a validation-tool limitation, not a C++ build failure.
- **Runtime clang-tidy environment/build metadata:** `tidy.bat runtime --check` failed for the auxiliary `debugger_attach_debuggee.cpp` and `runtime_patch_debuggee.cpp` because their `.obj.modmap` files were absent. The wrapper skipped module consumers, including the changed runtime modules. The actual runtime and project builds compiled these modules successfully.
- The final build/test and diff checks succeeded. Line-ending warnings from Git reported that several Markdown and CMake files will be converted from LF to CRLF by Git; `git diff --check` found no whitespace errors.

## Validation

- `.\format.bat runtime` — **3 runs**: 12.18 s, 14.17 s, and 14.31 s; all passed. `.\format.bat core` — **1 run**, 8.93 s; passed. The second core/runtime formatting pass ran concurrently on separate source trees.
- `.\build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.ProjectModelFunctionPartitionTracksExactRowAndIgnoresUnrelatedRows:RuntimeInfrastructureTest.ProjectModelInstructionPartitionTracksExactRowContent:RuntimeInfrastructureTest.ProjectModelPartitionKeysAreVersionedAndCanonical:RuntimeInfrastructureTest.AnalyzerSubjectPartitionCurrentnessTracksMembershipAndEligibility:RuntimeInfrastructureTest.FunctionCandidatePartitionCurrentnessTracksCandidateMembership:RuntimeInfrastructureTest.AnalyzerReadSetCurrentnessRejectsUnsupportedPartitionFamily` — **4 runs**: the first failed in 14.59 s on the module-export issue; the next three passed in 20.69 s, 37.17 s, and 20.09 s. The final direct run of `recode_runtime_tests.exe` confirmed **6/6 GoogleTests passed** in 0.104 s (15 ms test time).
- `.\build.bat project --test --gtest_filter=ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField:ProjectRuntimeTest.CompleteCandidateProfilePublishesAndReplacesAtomically` — **1 run**, approximately 60.1 s including build/configure; the selected project CTest entry passed (10.79 s test time).
- `.\tidy.bat core --check` — **2 runs**, 8.10 s and 8.16 s; both failed for missing named module metadata in the two existing `.cpp` consumers described above.
- `.\tidy.bat runtime --check` — **1 run**, 8.56 s; failed for two absent auxiliary `.obj.modmap` files. Module-interface inputs were skipped by the repository wrapper's MSVC IFC rule.
- `git diff --check` — passed. A targeted source scan found no merge markers, TODO/FIXME markers, or malformed quote patterns in the changed source set.
- No full-project `build.bat all` run was attempted: this checkpoint only implemented exact project-model currentness, and the full registered suite is reserved by project instructions for the final integration milestone. No UI, RPC-agent, or Grafana check was relevant to this provider-only checkpoint.

## Performance and Process Reflection

Total wall-clock duration was approximately **15m56s** (13:13:58–13:29:54 UTC). Direct command wall time was approximately **3m48s**: about 1m33s across four runtime build attempts, 1m00s for the focused project build/test, 25s across three tidy attempts, 50s across formatting, and under one second for direct test/diff scans. The first runtime build failure cost 14.59s; two core tidy attempts were used to obtain complete diagnostics after the first output was truncated. No other retry/setup delay was needed. The remaining roughly 12m08s is estimated as 4m30s investigation, 5m50s editing/documentation, and 1m48s final review/reporting; these are estimates from the command timings and observed activity blocks, not profiler measurements. The project build was the longest check because it refreshed and compiled the project dependency graph; it ran once. There were no agents, worktree conflicts, rebase delays, or duplicated implementation. For the next provider-currentness slice, start with a typed scope codec and the provider's existing enumeration fingerprint so less time is spent designing duplicate serialization contracts; keep the current exact-row adapter bounded and add provider-specific tests alongside the next adapter.

## Final Outcome

Checkpoint #51 is complete: exact project-model row currentness for function entries and instruction addresses is implemented, documented, and covered by passing focused runtime and project tests. Broad project-model enumeration, struct-field, SameType, call-target, artifact-memory, and decoder currentness remain unsupported; stale retry, per-analyzer input materialization, numeric budget counters, WorkKey scheduling, and safe project-lock release are still open. The full hypothesis-system integration goal remains open and requires further work.
