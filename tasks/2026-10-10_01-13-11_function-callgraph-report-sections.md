# Function Call Relationship Report Sections

## Task Statement

Update both the PyGhidra oracle report generator and the native RPC report generator to add a polished, collapsible section for function call relationships. The section must have separate subsections for functions called by the current function and functions that call it, with Markdown links to each related function's report. Regenerate ten reports with each generator for the user to review.

## Execution Timeline

- 2026-10-10 01:13:11 UTC — Task started; inspect both generators, their call-graph data sources, current report layout, and test invocation.
- 2026-10-10 — Added the call-reference rendering section to PyGhidra and direct-call relationship construction/rendering to the native RPC service. Updated the integration assertions and the two owning READMEs/API reference.
- 2026-10-10 — Ran the Ghidra report generator and RPC integration workflow, compared the ten report link sets, and regenerated both summaries.
- 2026-10-10 01:23:13 UTC — Finished report review and final validation. Elapsed wall time: approximately 10 minutes 2 seconds.

## Implementation Details

- Added an English, collapsible `Call relationships` section to the Ghidra report. Its `Functions called` and `Calling functions` subsections use `Function.getCalledFunctions` and `Function.getCallingFunctions`, sort local functions by entry address, and link to address-based `FUN_<address>.md` report filenames. External functions are excluded because the oracle exports local functions only. Links to related local functions outside the limited sample keep their expected filename and are visibly marked as not exported in this sample. See [the PyGhidra generator](../tests/ghidra_analysis_oracle/data/run_ghidra.py), [its README](../tests/ghidra_analysis_oracle/README.md), and [the generated oracle reports](../tests/ghidra_analysis_oracle/data/report/analyzers_integration).
- Added native relationship generation to `function/reports/generate`. It maps owned instruction starts to local functions, resolves direct `call` and `conditional_call` targets against function entries, derives reverse caller rows, deduplicates and address-sorts both lists, and emits the same collapsible section and link filename convention. Indirect calls and targets outside the local function index remain unresolved and are omitted. Targets outside the returned report selection are marked as not included in the current sample. See [the RPC renderer](../runtime/rpc/service/functions.cppm), [the API reference](../runtime/rpc/API.md), [the RPC README](../runtime/rpc/README.md), and [the integration test](../runtime/rpc/tests/backend_service_integration_tests.cppm).
- Strengthened the RPC integration test to check the section/subsection layout and a known fixture caller link. Updated the report generation summary to explain link coverage for functions outside the sample. Generated artifacts now include ten reports and a refreshed summary in both the [Ghidra directory](../tests/ghidra_analysis_oracle/data/report/analyzers_integration) and the [native RPC directory](../runtime/rpc/tests/reports/native-function-report-generation).

## Problems and Resolutions

- The Ghidra oracle's call APIs use stored `ReferenceManager` call references; the native projection currently exposes direct call flow targets, not the full Ghidra reference manager. The generated ten-report sample's address-based relationship sets matched for all ten functions, but unresolved indirect calls and non-local targets are intentionally omitted by the native renderer.
- Related functions outside the ten generated files have address-based Markdown links with an explicit “report not included in this sample” marker. The link target will resolve when a full function-report export contains that function; it is not present in this intentionally limited sample.
- The native backend does not recover some caller symbols in this fixture, so those rows use `FUN_<address>` as the display name while Ghidra shows its recovered name. The stable link target and address still match.
- Ghidra's PyGhidra wrapper emitted Java reflective-final-field and `sun.misc.Unsafe` deprecation warnings on both runs. The script completed successfully and wrote the expected reports.
- Ninja/CMake printed the existing dyndep location disagreement diagnostics for `analyzer_pdb_universal` and `analyzer_demangler_microsoft` during both RPC builds; Ninja completed compilation, linking, and tests successfully.
- The inspection command `rg -n "Call relationships|Functions called|Calling functions|FUN_140001C30.md" tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_*.md runtime/rpc/tests/reports/native-function-report-generation/FUN_*.md` failed in about 0.3 s because PowerShell did not expand path wildcards for `rg`; rerunning with `--glob 'FUN_*.md'` succeeded. An initial manual whitespace scan used `\s+$`, which counted each file's final newline as trailing whitespace; it was corrected to test horizontal whitespace only and found no trailing-space lines.

## Validation

- `scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --max-functions 10` — run twice through the required PyGhidra wrapper. Both runs exited 0 and analyzed 356 local functions; the final run wrote exactly ten address-named function reports and `SUMMARY.md`. Measured durations were approximately 23.61 s and 21.46 s.
- Command: `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.FunctionReportGenerationWritesTenOracleStyleFiles` — run twice from the repository root; both exited 0 and reported 3/3 CTest targets passing. Measured durations were approximately 92.9 s and 100.1 s; the RPC test executions took 17.53 s and 18.04 s respectively. The focused GTest regenerated exactly ten RPC reports and the summary.
- A report-set comparison found ten files in each output directory and identical call-link target sets for all ten functions: seven reports each have one local caller link, and three have no local callers or callees.
- `git diff --check` passed for the working tree; Git printed only LF-to-CRLF conversion notices for generated Markdown. A corrected content scan found all ten reports in each directory have both relationship subsections and no trailing horizontal whitespace.
- No frontend files changed, so the frontend typecheck was not rerun. No formatting or static-analysis tool was requested or run.

## Performance and Process Reflection

Total wall-clock duration was approximately 10 min 2 s (01:13:11–01:23:13 UTC). The two PyGhidra executions took about 45 s combined; the two RPC build/test runs took about 3 min 13 s, including about 36 s of RPC test runtime. The remaining investigation, editing, output review, and report writing took about 6 min 4 s. That interval was not independently timed; investigation and API/source review took an estimated 2.5 min, implementation and documentation about 2.5 min, and final output/report review around 1 min. The two C++ builds were intentionally repeated after adding a fixture-specific link assertion; neither build or GTest run failed.

The main time cost was the two full focused RPC rebuilds. Reusing the existing build kept this bounded, and PyGhidra export itself took under 24 seconds per run. No agents or worktrees were used. A direct-output report comparison caught that the native fallback name is not yet recovered for the caller at `0x140001C30`; recording the limitation preserves useful progress without making a native naming change outside this task.

## Final Outcome

Both generators now produce the call-relationship section with called/calling subsections and stable `FUN_<address>.md` links. The Ghidra and RPC generators each wrote ten reports plus a refreshed summary. Their relationship link targets matched across the ten-function sample, and the strengthened RPC integration test passed in both focused runs.

Known limits: native reports contain only resolved local direct calls; indirect targets are not represented. Links to related functions outside the ten-file sample are marked and will resolve in a full export. Some native display names remain `FUN_<address>` while Ghidra has recovered names.
