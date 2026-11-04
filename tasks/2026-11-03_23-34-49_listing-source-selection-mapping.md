# Execution Report - Repair Listing and Source Selection Mapping

## Task Statement

Investigate and repair broken selection mapping between generated C++ source and the Code/Data Listing. Selecting C++ source should highlight the corresponding listing instructions, and selecting listing instructions should highlight the corresponding source range. Determine whether the regression came from the latest Global Search commit or an earlier change, and add focused validation.

The user attached a screenshot showing the generated source for `filler_engine_a` selected in the editor while the corresponding Code/Data Listing instructions have no matching selection highlight. The user also said the real-migration development session was already running; do not restart or replace that session during this task.

## Execution Timeline

- **2026-11-03 23:34:49 UTC** - Started investigation and created this report before implementation.
- Inspected the running migration project through its existing backend source-map RPC. The function identity resolved correctly, but the instruction ranges all pointed at the trailing blank line of the generated file.
- Compared recent history. The latest Global Search commit (`4bfc552c9`) does not touch source mapping. The line aligner was introduced earlier in `1dea47aa5` as part of source-materialization extraction.
- Added a focused regression case, fixed blank-line alignment, and updated the source-materialization README.
- The regression test failed before the fix and passed twice after it. Extension source-mapping and one relevant webview store test also passed.
- Ran the focused backend source-map integration test. It built, but failed later at an assertion expecting a resolved symbol to be a function when the resolver returned a parameter.
- **2026-11-03 23:59:51 UTC** - Captured the final validation result and completed the execution report.

## Implementation Details

The source-map line aligner used bounded lookahead to find matching lines. It allowed blank lines to act as ordinary anchors. Repeated blank lines could therefore match a blank line after a generated function marker, sending the following instruction mappings to the end of the file. This broke both selection directions because both use the same source-map ranges.

Updated [source_map_builder.cppm](../services/source_materialization/src/source_map_builder.cppm) so blank lines cannot skip across generated entity markers: matching blank lines advance together, a source blank against nonblank document text maps locally without consuming the document line, and document-only blanks are skipped. Nonblank lines still use the existing bounded lookahead.

Added [source_map_builder_tests.cppm](../services/source_materialization/tests/source_map_builder_tests.cppm) regression coverage using the observed generated-file shape, and documented the weak-anchor rule in [source_materialization README](../services/source_materialization/README.md).

No frontend code was changed. The live migration session was left running with its already-loaded backend.

## Problems and Resolutions

- The first PowerShell invocation omitted the `.\` prefix before `build.bat` and failed because the command was not found. Re-running as `.\build.bat` worked.
- An initial webview test filter containing raw `C++` was parsed as an invalid regular expression (`Nothing to repeat`). An escaped variant matched no tests. Re-running with the stable substring `resolves multiple native` selected and passed the intended test.
- Computer-use inspection was unavailable because the native computer-use pipe and browser host were not available. The active backend RPC and source inspection provided the required runtime evidence.
- The focused RPC integration test failed at `backend_service_source_map_tests.cppm:619`: the test expected `entityType == "function"`, but `source/resolveSymbol` returned `"parameter"`; the test then threw `invalid map<K, T> key`. The failure is recorded as unresolved and was not masked or changed as part of this selection-mapping fix. Earlier assertions in that test, including instruction-address resolution to the mapped document range, passed.

## Validation

- Expected-failure proof before the fix:
  `.\build.bat source_materialization --test --gtest_filter=SourceMaterializationSourceMap.KeepsFunctionRangesInsideMarkedBlockAfterRepeatedBlankLines` - failed as expected; source lines 4, 7, 8, and 9 collapsed to document line 12 instead of 5, 7, 8, and 9. Approximately 27.7 seconds.
- Focused source-materialization regression after the fix, run twice:
  `.\build.bat source_materialization --test --gtest_filter=SourceMaterializationSourceMap.KeepsFunctionRangesInsideMarkedBlockAfterRepeatedBlankLines` - passed both times; approximately 22.6 and 22.2 seconds.
- Extension mapping:
  `pnpm exec tsx tests/sourceMapping.test.ts` from the extension directory - passed.
- Webview store:
  `pnpm --filter @recode/webview test -- tests/store.test.ts -t 'resolves multiple native'` - passed, 1 selected and 26 skipped.
- Backend integration:
  `.\build.bat rpc_debugger --test --gtest_filter=BackendServiceIntegrationTest.GeneratedSourceMapsResolveFunctionsAndTypes` - failed at the symbol-type assertion described above. The CMake reconfigure caused a 570-step rebuild; the single selected GoogleTest case itself ran for about 8.8 seconds and the CTest command took about 33.8 seconds after build completion.
- `git diff --check` - passed. Git reported only the existing working-copy line-ending conversion warning for the README.
- No full test suite was run; validation was kept focused.

## Performance and Process Reflection

Total wall-clock duration was about 25 minutes 2 seconds, based on the UTC start and final report timestamps. Investigation and runtime diagnosis took approximately 14 minutes; code and README edits took approximately 3 minutes; focused build/test execution and command waits took approximately 7 minutes; final reporting took approximately 1 minute. These phase estimates are approximate.

The source-materialization test command was run three times total: once before the fix to prove the regression and twice after the fix. The extension mapping test and selected webview test each ran once. The RPC integration test ran once and triggered a larger-than-expected 570-step rebuild after CMake reconfiguration. The invalid shell invocation and two unsuccessful webview filter attempts added avoidable setup time. No agents or worktrees were used.

For a similar issue, first inspect source-map RPC ranges on the already-running project, then add the smallest reproducing aligner unit test before changing the matcher. Check the exact test-runner filter syntax before invoking the broader integration target.

## Final Outcome

The blank-line alignment defect that placed instruction ranges at trailing EOF is fixed, and focused regression coverage passes. The latest Global Search commit is not the source of the mapping bug; the faulty aligner originated in an earlier source-materialization change. The focused backend integration test still has an unresolved symbol-resolution assertion failure, distinct from the observed line-collapse symptom. The migration session remains on its existing loaded backend, so the fix is not active in that already-open session until its backend is restarted or reloaded by the user.

