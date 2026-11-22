# Full Materialized Artifact Compilation and Backend Tests

## Task Statement

In the paired worktree `C:\RE\wt\materialized-global-init-plan`, run the `dev:extension:migration` profile, decompile every eligible function through `rpc-agent.bat`, and compile every artifact selected by `materialized_sources.json.in`. Fix global-definition-related compilation errors until the complete artifact set builds without compiler errors. Then run the full backend test suite and fix any failures.

## Execution Timeline

- **2026-11-22 02:08:23 UTC** — Started the task, created the goal, and opened this report.
- **02:10–02:14 UTC** — Ran `pnpm run dev:extension:migration` in the paired frontend. The extension and backend builds completed, and the profile opened the migration workspace. RPC discovery initially ran before that backend published its manifest; a retry selected the instance for this worktree. One `rpc-agent.bat call` attempt could not pass an empty JSON argument; subsequent calls used `call-base64`.
- **02:14–02:15 UTC** — The profile reported 356 eligible functions and 355 missing current artifacts. Started `taskQueue/startDecompileAll` through `rpc-agent.bat`; task 603 completed **355/355** selected functions with **0 failures**. The generated project manifest selected `mode: all`, all headers, and no exclusions.
- **02:16 UTC onward** — Started iterative full-manifest builds. The first failures exposed invalid `sizeof({ ... })` bounds for string globals, then incomplete `extern` string declarations, invalid casts to string-backed storage, omitted synthetic structure-padding elements, and an ambiguous overloaded project `memcpy` function address. Focused renderer/planner tests and full artifact builds were used between fixes.
- **02:19–03:28 UTC** — Rebuilt the backend and refreshed the migration project’s existing `globals/default.h` and `globals/default.cpp` layouts after relevant source-generation changes. Layout member sets were preserved. The final backend rebuild for pointer-signature resolution completed in 235.5 seconds.
- **~03:35 UTC** — The complete materialized source build exited successfully after 301.8 seconds. It selected the full manifest and emitted both generated executable targets. The build log contained **0 compiler errors/fatal errors/failed steps**; remaining linker warnings are documented below.
- **~03:35–03:49 UTC** — The first `build.bat all --test` attempt stopped immediately because the still-open migration backend held `abseil_dll.dll`. After terminating only that worktree’s backend process, the full command ran for 844 seconds. It completed 70/71 CTest cases; `StructureMethodGroupingMovesTypeAndMethodsIntoSharedFiles` had an outdated expectation for opening an unregistered `.cpp` layout.
- **After the first full suite** — Reproduced the structure test failure in isolation. Updated the test to verify grouping does not create a physical empty implementation file, while explicit `source/file/get` is allowed to create an ordinary empty `.cpp` layout. The focused RPC run passed all 7 selected CTest entries.
- **~03:51–04:00 UTC** — The second full backend run completed in 535.6 seconds and reported 70/71. `FunctionReportGenerationPreservesPdbMethodNamespaces` observed a queued source artifact. The first attempted wait failed because no source refresh had been requested; the test now explicitly calls `source/refreshEntity` and waits for its generated files. Both changed RPC cases then passed together in the focused run.
- **~04:04–04:15 UTC** — The third full backend run completed in 698.9 seconds and reported 70/71. `GlobalHeaderSourceMapUsesOnePassMarkerAndTypeIndexes` caught a transient SQLite checkpoint/software-model revision mismatch while `refresh_model()` loaded its bounded function working set. The case passed in isolation, but the mismatch represents a real handoff race.
- **After the third full suite** — Added a bounded retry in `BackendService::refresh_model()` that recaptures the pinned query and retries only the documented revision-mismatch error for up to one second. The focused global-header source-map RPC test passed with that backend change.
- **~04:20–04:28 UTC** — Final `build.bat all --test` completed successfully: **71/71 CTest cases passed**, CTest runtime 446.45 seconds, command elapsed 455.1 seconds.

## Implementation Details

- Updated [text_builder.cppm](../services/source_materialization/src/text_builder.cppm) to emit usable bounds for initialized character arrays. Literal initializers use their literal size; brace-list initializers use top-level clause counts; recovered extents and symbol sizes remain fallbacks. This keeps declarations compatible with generated code that applies `sizeof` to those arrays.
- Extended [source_materialization_input.cppm](../core/domain/source_materialization_input.cppm) and [backend_source_rpc_globals.cppm](../runtime/rpc/backend_source_rpc_globals.cppm) with resolved target facts for string-backed storage and exact project-function signatures. The planner can preserve addresses into const string storage and disambiguate overloaded project function names before casting them to recovered pointer types.
- Updated [global_initializer_planner.cppm](../services/source_materialization/src/global_initializer_planner.cppm) to preserve const string addresses through a byte view, emit initializer slots for synthetic structure-padding fields in the same offset order as the type renderer, and select overloaded project functions through their recovered signature.
- Added focused coverage in [global_initializer_planner_tests.cppm](../services/source_materialization/tests/global_initializer_planner_tests.cppm) and [type_rendering_tests.cppm](../services/source_materialization/tests/type_rendering_tests.cppm). Updated the module’s [README.md](../services/source_materialization/README.md) with the generated-source behavior.
- Fixed the stale source-layout assertion in [backend_service_source_mutation_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm). Explicitly opening an unregistered `.cpp` creates a normal layout record under the current `source/file/get` contract, but grouping a header-only structure still must not materialize an empty `.cpp` file.
- Updated [backend_service_report_tests.cppm](../runtime/rpc/tests/integration/backend_service_report_tests.cppm) to request source refresh and await published source files before verifying report contents. Decompiler completion alone does not guarantee that the separate generated-source task has finished.
- Added a one-second, 5 ms-step retry for revision mismatches in [backend_service_refresh.cppm](../runtime/rpc/backend_service_refresh.cppm). The retry refreshes the pinned query and remains limited to the bounded function working-set page; other query failures still propagate immediately. The retry count is attached to the existing refresh span.

## Problems and Resolutions

1. **Malformed string-array bounds** — Generated declarations could contain `sizeof({ ... })`, which MSVC rejects. Bounds are now derived from the initializer or recovered array metadata.
2. **Incomplete external string arrays** — Unbounded `extern const char[]` declarations failed where generated expressions took `sizeof` the symbol. The renderer now preserves a usable declaration bound while retaining the inferred definition bound.
3. **Pointer references to string storage** — The resolver previously treated string globals only as ordinary typed objects, producing invalid pointer-to-array casts. It now carries string-storage evidence and preserves the exact base/interior address through const byte storage.
4. **Structure padding in aggregate initialization** — Type rendering inserted synthetic gap members, but initialization skipped those slots and shifted later field values. The planner now emits `{}` for each explicit gap and sorts fields consistently with the type renderer.
5. **Overloaded project function references** — A recovered function address such as `memcpy` could resolve to a project function while rendering an ambiguous `&::memcpy`. The resolver supplies the exact function signature, and the planner selects that overload before applying the recovered pointer conversion.
6. **Stale integration-test contracts and asynchronous work** — One test rejected opening a `.cpp` layout despite the current API creating layouts on explicit open; another generated a report before queued source publication. The tests now assert the intended file/layout distinction and wait for the requested refresh.
7. **Projection/model handoff race** — `refresh_model()` could fail a bounded working-set query during the short window when SQLite’s committed checkpoint was ahead of the in-memory model. It now retries only revision mismatches within a bounded one-second deadline. The focused regression and final full suite passed.
8. **Backend binary lock** — The initial full test command could not refresh a DLL held by the migration profile. The exact worktree backend process was stopped, then the full suite command was rerun.

## Validation

- `pnpm run dev:extension:migration` — passed; extension and backend compiled and the migration workspace opened.
- `rpc-agent.bat` `taskQueue/startDecompileAll` / `taskQueue/status` — **355/355** selected functions decompiled; **0 failures** out of 356 eligible functions.
- Focused source-materialization tests — passed for string bounds, const string pointers, structure padding, and overloaded function references. The relevant `build.bat source_materialization --test --gtest_filter=...` commands were run during iteration; the final planner suite passed after the last pointer-resolution change.
- Full materialized manifest build — `build_materialized_sources.bat`, **exit 0**, **301.8 seconds**, **0** diagnostics matching C++ `error C...`, `fatal error`, or `FAILED:`. Both `ReCodeMaterializedSources.exe` and `ReCodeImportedApiFixture.exe` were emitted.
- Focused RPC tests — structure-layout and report-generation fixes passed together (7/7 selected CTest entries); the global-header source-map case passed after the bounded retry change (7/7 selected CTest entries).
- Final full backend suite — `build.bat all --test`, **exit 0**, **71/71 CTest cases passed**, CTest-reported runtime **446.45 seconds**, wrapper command elapsed **455.1 seconds**. The full output was captured in a temporary task-scoped log named `materialized-global-init-full-backend-tests-final3.log`.
- `git diff --check` — passed; only Git line-ending notices were printed for two edited files.

The materialized build still reports existing alignment and DLL-linkage warnings, duplicate CRT symbol warnings, and `LNK4088` because its link step uses `/FORCE`; MSVC says that generated image may not run. These are warnings rather than C++ compilation errors, and the two targets were emitted, but runtime execution of the generated materialized executable was not validated by this task.

## Performance and Process Reflection

- Total elapsed task wall time was about **2 hours 20 minutes**, from 02:08:23 to 04:28 UTC.
- Four measured full materialized builds took **362.4, 309.0, 318.7, and 301.8 seconds** (about 21.5 minutes total). Three earlier full-build attempts exposed the initial defects, but their elapsed times were not captured.
- Four complete `all --test` runs took **844, 535.6, 698.9, and 455.1 seconds** (about 42.2 minutes total); the first additionally required one immediate retry after releasing the migration-profile DLL lock. The final CTest run itself took 446.45 seconds.
- Backend rebuilds after source changes took **87, 223.8, 85.4, and 235.5 seconds**. Focused planner/rendering/RPC checks were used between long full runs; combined focused RPC commands took 19–46.7 seconds each. The final full suite was reserved for the backend and test changes together.
- At least about **74 minutes** were spent in measured full builds, backend rebuilds, and full test-suite waits; earlier full-build wait time was not recorded. The remaining time was used for migration setup, RPC/status inspection, code investigation, implementation, generated-file refresh, and failure diagnosis.
- No parallel agents or worktree conflicts occurred. Time lost to tooling/environment included one malformed empty-JSON batch argument, an RPC discovery retry while the profile manifest appeared, the profile-held DLL, and repeated focused investigations of asynchronous source-generation and revision races.
- A faster repeat would capture elapsed time for every early full build, record per-stage timestamps automatically, and gate long artifact recompiles on a generated-source fingerprint so unchanged materialization steps can be skipped. The project’s all-artifact compile remains expensive, so the focused tests were kept between full validation runs.

## Final Outcome

- All 355 missing eligible function artifacts were generated in the migration profile.
- The complete manifest-selected materialized artifact set now builds with no C++ compiler errors, including the global definitions and pointer initializers described by the task.
- The full backend test suite passes **71/71** after fixing the stale layout assertion, waiting for asynchronous report source publication, and handling the bounded projection/model revision handoff.
- Remaining limitation: the all-artifact link emits `LNK4088` under `/FORCE` and warns that the materialized executable may not run. This task validated compilation and backend tests, not execution of that generated image.
