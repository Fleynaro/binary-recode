# Duplicate Inferred Namespace Components

## Task Statement

Investigate and fix excessive nested namespaces in generated GZF headers, especially `recode/types/ghidra/_nested_35ca8aee15f691e3/func.h`. The user reports repeated adjacent namespace components such as `output::output` and `stream::stream`. The attached screenshot shows a generated `func.h` containing deep nested namespaces under `crt::stdio`, repeated `output` and `stream` scopes, and includes into a separate `types/ghidra/crt/stdio/output/output.h`. The user says `dev:extension:migration` is currently running. Do not interrupt or restart that profile; investigate, implement the fix, and validate safely.

## Execution Timeline

- 2026-11-16 12:34:19 UTC - Started investigation and created this report.
- Confirmed the repeated scopes are present in the persisted type namespace and source group, rather than being a breadcrumb/editor rendering defect. Traced them to per-component transformations that did not account for components already emitted earlier on the same qualified path.
- Implemented provenance-aware de-duplication in the shared namespace path builder and changed both PDB path-transform sites to process a complete namespace run before any composite/class scope.
- Added focused core and PDB regression coverage. The first PDB test attempt exposed insufficient test evidence for the desired split; the next exposed dangling `string_view` test data. Kept generated test names alive, reran, and passed.
- Ran focused core, PDB, and GZF extraction validation. Repeated the PDB and GZF tests after the final core-buffer adjustment so both paths used the final implementation.
- Confirmed the user’s migration backend remained active (PID 28132); did not relaunch or modify its project. `git diff --check` passed.

## Implementation Details

- [core/domain/entity_namespace_inference.cppm](../core/domain/entity_namespace_inference.cppm) now builds transformed namespace paths with a shared component builder. Each output component records whether inference introduced it. An equal component is suppressed if either occurrence was inferred; two equal components that both came directly from source spelling remain intact. The common path uses a 64-component stack buffer, with heap spill only for deeper paths.
- The shared builder also handles prefix components appended to an existing namespace, so names such as `output_processor` cannot append another `output` below `crt::stdio::output`.
- [runtime/project/analysis/legacy_analysis_adapter.cppm](../runtime/project/analysis/legacy_analysis_adapter.cppm) previously called the planner separately for each PDB namespace component, which reset duplicate tracking at every separator. Both PDB transforms now normalize the entire namespace prefix in one call. They stop before a known composite/class scope and preserve that scope plus its descendants verbatim.
- Added [core/tests/domain_tests.cppm](../core/tests/domain_tests.cppm) coverage for the repeated `crt::stdio::output`, `stream`, and `output` path shape, explicit repeated source components, and name-prefix appending. Added a PDB type-graph regression in [runtime/project/tests/project_tests.cppm](../runtime/project/tests/project_tests.cppm), including verification that its stable source-derived type ID is retained.
- Updated the original prefix inference design note at [tasks/2026-11-16_02-12-21_entity_prefix_namespace_plan.md](2026-11-16_02-12-21_entity_prefix_namespace_plan.md) with provenance-aware de-duplication and the path-buffer cost model.

## Problems and Resolutions

- The initial PDB regression expected `crt::stdio::output` but its observations only supported a whole-component fallback split. Added valid observations for the `crt_stdio` prefix so the test checks the intended longest-supported-prefix rule.
- The first corrected test still gave misleading output because its `string_view` values referenced temporary concatenated strings. The test now owns and reserves the observation-name strings for the full planning call; the PDB regression then passed.
- The first PDB test build recompiled a large C++ module dependency graph (about 103 seconds). Subsequent checks used the narrower incremental build where possible. The final core implementation change invalidated dependent module artifacts, so the PDB check was intentionally rerun against the rebuilt graph.
- No product or environment failure remains. Existing generated data in the already-open migration project retains the namespace spelling it was imported with; applying this ingestion/analysis fix to that project requires a fresh migration or equivalent re-import after the running profile is closed.

## Validation

- Passed: `.\build.bat core --test --gtest_filter=CoreDomainTest.EntityNamespaceInference*` — one CTest target, focused namespace inference cases; 14.1 seconds including build.
- Passed on final code: `.\build.bat project --test --gtest_filter=ProjectRuntimeTest.ImportedPdbNamespaceInferenceDoesNotRepeatComponentsAcrossQualifiedPath:ProjectRuntimeTest.ImportedPdbTypeNamespaceInferencePreservesClassScopes` — both filtered Google Tests in the project test target. The final run took about 130 seconds including C++ module rebuild and test execution.
- Passed on final code: `.\build.bat migration --test --gtest_filter=GzfArchiveReaderTest.ExtractsNativeProgramEntitiesAndProgress` — one CTest target; 26.4 seconds including incremental build, test execution 2.85 seconds.
- `git diff --check` passed.
- Verified with `Get-Process -Id 28132`: the migration backend remained running throughout. No `dev:extension:migration` command was launched.
- Two earlier PDB test attempts failed and were fixed: the first took about 103 seconds and revealed incomplete inferred-prefix evidence in the regression setup; the second took 19.4 seconds and revealed dangling test string views. Both failures were test-data issues, not failures in migration/analyzer behavior. The corrected focused test passed, then passed again against the final core implementation.
- Full backend suites and a profile launch were not run for this follow-up; validation targeted the shared planner and both migration/PDB integration paths while preserving the user’s live profile.

## Performance and Process Reflection

- Total wall-clock time was 31 minutes 17 seconds, from 2026-11-16 12:34:19 UTC through 13:05:36 UTC.
- Build/test command time, measured from tool wall times, totaled about 6 minutes 54 seconds. This included two failed PDB attempts (about 103 seconds and 19 seconds), two successful PDB attempts (about 62 seconds and 130 seconds), two GZF checks (about 59 seconds and 26 seconds), and the final focused core check (14 seconds). The long final PDB rebuild was needed because the shared core module changed after the earlier pass.
- Investigation, implementation, documentation, and review used the remaining roughly 24 minutes 23 seconds. A separate stopwatch was not used to divide that time more finely; investigation and editing were each approximately 12 minutes based on the command/patch sequence.
- No parallel agents or overlapping worktrees were used. There were no merge conflicts or blocked files. The running migration profile was left alone.
- The first PDB build rebuilt 310 module/build actions despite only a focused filter, reflecting C++ module dependency costs. Later targeted runs reused that build. For a similar issue, retain owning test strings from the start, run the core regression first, then the provider-specific integration tests after the shared helper stabilizes.

## Final Outcome

- Fixed duplicate inferred namespace components in the shared path algorithm and both PDB namespace transforms while preserving explicit duplicate source scopes and PDB class scopes.
- Added and passed focused regression coverage for the deep repeated path in core and PDB, and passed the GZF migration extraction check.
- Updated the prefix inference design plan. No full backend suite, frontend profile launch, or commit was part of this follow-up.
- The already-open project continues to show its existing imported namespace records until it is re-imported with the new planner. The live migration profile was not restarted, per the user’s instruction.
