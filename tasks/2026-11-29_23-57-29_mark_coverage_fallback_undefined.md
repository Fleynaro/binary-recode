# Mark Coverage Fallbacks as Undefined Functions

## Task Statement

Run `dev:extension:test_analyzers_integration_no_pdb` against a fresh project, then run Undefined Function Coverage again with the `requireEntryReference` option disabled. Reproduce and inspect the three fallback functions around NOP instructions that were created without the `undefined` flag. Fix the creation path so every function inferred by this analyzer, including coverage fallback functions created when the entry-reference requirement is disabled, is persisted as undefined. Keep existing entity identities stable on repeated analysis, add/update focused tests, and verify the behavior in the integration project. Use Grafana traces for additional diagnosis.

## Execution Timeline

- 2026-11-29 23:57 UTC: Started implementation after reproducing three fallback-created functions with `undefined=false` in task 75.
- 2026-11-30 00:00–00:02 UTC (approx.): Updated both project-query and local-context coverage fallback creation paths to pass `undefined=true`; updated the exact-address provenance span and three fallback expectations. Clarified the classification contract in analyzer documentation and shared API documentation.
- 2026-11-30 00:02 UTC: The first direct `cmake --build` attempt failed because it ran outside the configured MSVC developer environment. Switched to the repository `build.bat` wrapper.
- 2026-11-30 00:02–00:05 UTC (approx.): Built the backend with `build.bat rpc`, then launched a fresh migration integration project using that backend.
- 2026-11-30 00:05–00:08 UTC (approx.): Queued a repeated analysis with only `undefined-function-coverage` enabled and `requireEntryReference=false`; checked the task result and SQLite projection, and inspected its Grafana trace.
- 2026-11-30 00:08 UTC: Ran final whitespace/diff validation and completed this report.

## Implementation Details

The analyzer's coverage pass has two paths that materialize residual executable instruction ranges as functions: a project-query path and a local-context fallback path. Both previously passed `false` to `create_project_coverage_function`, which persisted these lower-confidence coverage records as ordinary functions. Both now pass `true`, so all functions created by this analyzer are consistently classified and indexed as undefined. The analyzer's inferred block-model path was already passing `true`.

The exact-address diagnostic span for `0x14000B6DF` now also reports `recode.analysis.function_undefined=true`. Three fallback expectations were corrected in [undefined_function_coverage_tests.cppm](../services/analyzers/undefined_function/tests/undefined_function_coverage_tests.cppm). The public flag contract is described in [analyzer_context.cppm](../services/analyzers/shared/src/analyzer_context.cppm), [README.md](../services/analyzers/undefined_function/README.md), and [GHIDRA_PORT.md](../services/analyzers/undefined_function/GHIDRA_PORT.md).

No UI changes were needed: the existing function snapshot field and index drive undefined-function categorization and presentation.

## Problems and Resolutions

The root cause was a mismatched boolean argument at the two residual coverage creation sites. The flag was already correct on the block-model inferred path, so the bug appeared specifically when `requireEntryReference=false` allowed otherwise-unclaimed instructions to be materialized by the fallback coverage pass. Passing `true` at those creation points fixes the persisted classification without introducing instruction-specific rules.

The initial direct CMake build failed with MSVC `C1083` (`array`: no such file or directory) because the shell did not initialize the MSVC include environment. The repository build wrapper initializes the expected toolchain; the backend then built successfully. No source change was needed for this environment-only failure.

## Validation

Validation performed:

- Focused analyzer test: `$env:CMAKE_BUILD_PARALLEL_LEVEL='2'; .\build.bat undefined_function_coverage --test` — passed (`analyzer_undefined_function_tests`, 1/1). The build/test command took about 90 seconds; CTest reported 0.67 seconds.
- Initial environment-failed build: `cmake --build build-diagnostic2 --target recode-backend --parallel 2` — failed after 14.9 seconds with missing MSVC standard library include `array`; this was an invocation/environment issue.
- Backend build: `$env:RECODE_BUILD_DIR='C:\RE\re\build-diagnostic2'; $env:CMAKE_BUILD_PARALLEL_LEVEL='2'; .\build.bat rpc` — passed, building `recode-backend` in about 3 minutes.
- Fresh integration launch from `C:\RE\re-vscode`: `$env:BINARY_RECODE_BACKEND_PATH='C:\RE\re\build-diagnostic2\recode-backend.exe'; node tools/launch-real-extension.mjs --migration --source 'C:\Users\Fleynaro\test_analyzers_integration_no_pdb.exe.gzf' --project-dir 'C:\RE\projects\test_analyzers_integration_no_pdb_undefinedflagfix_20261129'` — migration/project launch completed. This exercised the fresh migration launch stage used by the profile; the full `pnpm dev:extension:test_analyzers_integration_no_pdb` script was not run because it hardcodes its project location and rebuild flow.
- Repeated analyzer run through `runtime/rpc/rpc-agent.ps1`, using `analysis/start` with only `undefined-function-coverage` enabled and `{"settings":{"undefined-function-coverage":{"requireEntryReference":false}}}` — task #76 completed on attempt 1, advancing project revision 6230 to 6239.
- Queried the fresh project's `.recode/runtime/projection.sqlite` `functions` rows for `source_service='undefined_function_coverage'`: all seven created records had `undefined=1`. This includes the three fallback functions at `0x14000B6DF`, `0x140008683`, and `0x1400046AB`, plus four block-model inferred functions.
- Grafana Tempo trace `4e43e6b4305851ac4de30e7d0b4164af` for task #76 confirmed `require_entry_reference=false`; counters showed 11,110 executable instructions, 3 coverage fallbacks, 4 inferred functions, 0 rejected references, 0 uncovered instructions, and 0 creation failures. Task duration was approximately 5.04 seconds.
- `git diff --check` — passed; Git printed only existing LF-to-CRLF working-copy warnings for the edited Markdown/C++ module files.

The earlier diagnostic project `test_analyzers_integration_no_pdb_flag_off_20261129` still contains its pre-fix `undefined=0` snapshots for those three already-created functions. Re-analysis intentionally does not recreate or rewrite existing function snapshots. The fresh project confirms newly created records are correct; updating old persisted snapshots would require a separate targeted repair or project recreation.

## Performance and Process Reflection

Elapsed wall-clock time was approximately 11 minutes from the task start at 23:57:29 UTC to final validation around 00:08 UTC. Approximate active time: 2 minutes investigating the relevant creation sites and existing reproduction, 2 minutes editing/tests, 3 minutes building, and 3 minutes launching/inspecting the integration run; roughly 1 minute was spent on the failed build invocation and its correction. The focused analyzer test was run once. The backend build was attempted twice: one environment failure (14.9 seconds) and one successful wrapper build (about 3 minutes). The integration project was created once, and the repeated analyzer task was run once. Focused validation was appropriate because the change is a boolean classification at two well-defined creation sites; the fresh integration pass exercised the reported option-off case. The full profile script was not run, as noted above. No parallel agents or worktree conflicts were involved. For a similar run, use `build.bat` from the start and provide a profile option for a fresh project path to avoid recreating the launch command manually.

## Final Outcome

The fallback creation paths now persist `undefined=true`, with regression expectations and documentation updated. Focused tests passed, the backend built, and a fresh migrated no-PDB project completed a repeated option-off analyzer pass; SQLite confirms the three NOP-associated fallbacks are undefined, and Grafana confirms the fallback path and zero creation failures.

Pre-existing snapshots created before this fix remain unchanged by design; the existing diagnostic project therefore still has the old flag values. Recreate that project or apply a separately scoped snapshot repair if correction of already persisted records is needed. The full VS Code profile command was not executed verbatim; its fresh migration launch stage and subsequent RPC re-analysis were run directly with the profile fixture and a unique output project directory.
