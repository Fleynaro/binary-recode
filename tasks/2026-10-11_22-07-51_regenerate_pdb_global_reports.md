# Regenerate Reports After PDB Global Symbolization

## Task Statement

Verify the report for `FUN_140003C94`, where the Ghidra oracle uses the PDB global `function_pointers` but the checked-in ReCode report does not. Determine whether the committed typed-global symbolization fix covers this function. Regenerate the complete native function report set, compare it with the checked-in reports, and retain the correct generated changes. Record whether any discrepancy remains. Do not run the full backend test suite; use focused runtime RPC validation if needed.

## Execution Timeline

- 2026-10-11 22:07:51 UTC — Confirmed the task worktree and began with the requested `FUN_140003C94` comparison and runtime RPC discovery.
- 2026-10-11 22:08 UTC — Found that only the earlier `FUN_140003C30` report had been refreshed. The ReCode and oracle directories each contain 356 function reports; the stale `FUN_140003C94` body still referenced `DAT_14001a018`.
- 2026-10-11 22:09 UTC — No live RPC instance was available. Selected the existing focused integration test that exercises `function/reports/generate` with no function filter and writes the complete report set.
- 2026-10-11 22:14 UTC — `FunctionReportGenerationWritesAllOracleStyleFiles` passed and generated all 356 reports. The `FUN_140003C94` body now uses `function_pointers[3]`.
- 2026-10-11 22:15–22:16 UTC — Compared all oracle and generated report paths containing `function_pointers`, inspected both PDB declarations, reviewed the report diff, and recorded two remaining dynamic-index cases.
- 2026-10-11 22:17 UTC — Committed the regenerated Markdown changes and execution report as `test(rpc): refresh native function report artifacts`.

## Implementation Details

- Regenerated the full report corpus through the focused RPC integration path in [`backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm). The owning test removes and rewrites the function reports and summary from the result of `function/reports/generate`.
- The PDB [`test_analyzers_integration.pdb`](../services/analyzers/tests/data/test_analyzers_integration.pdb) has two data symbols named `function_pointers`: section 5 offset 0 points to a 256-byte array of 32 `void*` entries (type `0x1716`, base `0x14001A000`), and section 3 offset `0xF48` points to a 40-byte array of five `void*` entries (type `0x2483`, base `0x140017F48`). The first accounts for `FUN_140003C94`'s address at base `+0x18`, or index 3.
- The regeneration rewrote all 356 function reports. Nine report files differ from the committed versions: it corrected the PDB global references in [`FUN_140003C94.md`](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140003C94.md), `FUN_140003CB0`, and `FUN_140003DA4`; `FUN_140003C30` was regenerated but its content was already current; and six additional reports gained typed PDB field/global names. [`SUMMARY.md`](../runtime/rpc/tests/reports/native-function-report-generation/SUMMARY.md) was rewritten with the same deterministic 356-function count and has no content diff.
- The oracle names the global in six reports; the regenerated ReCode output names it in four. `FUN_140003A7C` and `FUN_1400088CC` remain different: both use a runtime index, so current C output keeps pointer arithmetic and a numeric base address rather than producing `function_pointers[index]`. `FUN_140003A7C` references the 32-element array at `0x14001A000`; `FUN_1400088CC` references the distinct five-element array at `0x140017F48`. These are dynamic-index symbolization gaps, not stale reports.

## Problems and Resolutions

- `rpc-agent.bat discover` found no live backend, so a direct call to a running VS Code-hosted RPC service was unavailable. The focused integration case invokes the same registered `function/reports/generate` method against the production backend service and writes the complete checked-in report set; this supplied the needed regeneration without a full test run.
- The Windows command runner returned the long focused build/test command as a session after 30 seconds. CTest buffered output during corpus generation, so the running command had to be resumed until it returned its final status. It completed successfully; the waits are recorded below.
- The all-report scan found two remaining dynamic-index differences (`FUN_140003A7C` and `FUN_1400088CC`). They require extending symbolization for computed array references; no source change was made because this task verifies the fixed reports and refreshes the generated corpus.

## Validation

- Passed `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.FunctionReportGenerationWritesAllOracleStyleFiles`. The selected RPC integration case took 239.59 seconds; all three CTest targets in the `rpc` mode passed. The full backend suite was not run.
- Verified the generated and oracle directories each contain 356 `FUN_*.md` files. The regenerated `SUMMARY.md` records 356 local functions and 356 generated reports.
- Verified the generated [`FUN_140003C94.md`](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140003C94.md) now contains `pvVar1 = (void_t*)(*function_pointers[3])();`, matching the [Ghidra oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003C94.md) array element index (apart from configured typedef and formatting differences).
- Searched every report in both directories for `function_pointers`. Oracle hits: `FUN_140003A7C`, `FUN_140003C30`, `FUN_140003C94`, `FUN_140003CB0`, `FUN_140003DA4`, and `FUN_1400088CC`. ReCode hits after regeneration: `FUN_140003C30`, `FUN_140003C94`, `FUN_140003CB0`, and `FUN_140003DA4`. The two remaining cases are described above.
- Inspected the PDB with `llvm-pdbutil.exe dump --globals --global-name=function_pointers services/analyzers/tests/data/test_analyzers_integration.pdb`, `llvm-pdbutil.exe dump --types --type-index=0x1716 ...`, `llvm-pdbutil.exe dump --types --type-index=0x2483 ...`, and `llvm-pdbutil.exe dump --section-headers ...` to confirm the two array layouts and bases.
- Reviewed the nine report files with content differences and ran `git diff --check`; no whitespace errors were reported. Git printed its existing LF-to-CRLF working-copy notices for report Markdown.

## Performance and Process Reflection

- Total wall-clock duration was about 9 minutes 40 seconds (22:07:51–22:17:31 UTC). Approximately 4.5 minutes were spent building and running the focused full-corpus report test, 2.5 minutes comparing the outputs/PDB records, and 2.5 minutes updating, reviewing, and committing this report; estimates are rounded from tool timestamps.
- The focused build/test command ran once. Its total observed duration was about 4 minutes 32 seconds, including incremental module builds; the selected CTest case took 239.59 seconds. The two SDK wrappers took 0.02 and 0.03 seconds. No other build/test commands ran.
- The runner's 30-second Windows yield limit required eight follow-up waits while the report test was active; CTest emitted no intermediate output during the bulk of its generation phase. A longer synchronous command timeout or direct test-log output would reduce this overhead if supported by the runner.
- No full suite, formatter, static analysis, parallel agents, or worktree switches were used. The report was regenerated through an existing test that writes the RPC result as its fixture artifact, which avoided adding temporary scripts or report writers.

## Final Outcome

- All 356 function reports were regenerated; `SUMMARY.md` confirms the complete report count. `FUN_140003C94` now uses `function_pointers[3]`, and its report matches the oracle for this global reference.
- The previous turn had refreshed only `FUN_140003C30`; this turn corrected that incomplete report refresh and produced nine content diffs from the full regeneration. The regenerated `FUN_140003C30` remained content-identical.
- Two other oracle references remain unsymbolized for dynamic indices in `FUN_140003A7C` and `FUN_1400088CC`. They are recorded as follow-up decompiler work; the full backend suite was intentionally not run.
