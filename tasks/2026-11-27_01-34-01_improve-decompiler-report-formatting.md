# Task: Improve Decompiled C and P-Code Report Formatting

## Task Statement

Improve the decompiler integration reports in `services/decompiler/tests/reports/decompiler_examples` while preserving their existing content:

- Leave **Overview** and **Exact function bytes** at the beginning.
- Show **Decompiled C** expanded by default and do not make that section collapsible.
- Present readable Low P-Code beside its ASM, following the style of `tests/integration/reports/native-function-report-generation/FUN_14000A1BC.md`: use familiar opcode and register names, compact scratch names, and symbol/function names where available.
- Format every exact input byte with exactly two hexadecimal digits.
- Keep the High P-Code SSA representation as a Mermaid graph, without a node table, and use register and function names in graph labels where available.
- Keep Raw clang markup in its own section.
- Regenerate the decompiler example reports and check the resulting output.

## Execution Timeline

- 2026-11-26 20:34 UTC: Inspected the existing report generator, generated reports, and the requested native-function report style.
- 20:38 UTC (approx.): Added structured Low P-Code formatting, register aliases, symbol-aware SSA labels, expanded C output, and two-digit byte formatting; generated report baselines through the decompiler test suite.
- 20:42 UTC (approx.): Report inspection showed helper calls still rendered as addresses even though their names existed in clang markup. Traced this to opcode case differences when matching native P-Code provenance; made the comparison case-insensitive.
- 20:46 UTC (approx.): Added readable `loc_...` labels for branch destinations. Inspection caught a constant operand being mislabeled as a location, so restricted that formatting to `ram` and `program` spaces.
- 20:48–20:55 UTC: Rebuilt and ran the decompiler test suite after each implementation adjustment. All three focused runs passed and regenerated the reports.
- 20:55 UTC: Validated all 38 generated reports and completed this report.

## Implementation Details

- [`services/decompiler/tests/decompiler_report_generator.cppm`](../services/decompiler/tests/decompiler_report_generator.cppm) now renders structured canonical P-Code instead of opaque raw diagnostic text. It uses readable x86-64 aliases and stable `unique_N` names, compact constants, symbol names, named calls from clang markup, and code-location labels for branch destinations. Direct P-Code fixtures retain generic register names because they do not supply a machine architecture from which aliases can be safely inferred.
- The generator writes the Decompiled C code fence directly after its heading, without a `<details>` wrapper. Exact byte output explicitly casts each byte before `{:02x}` formatting to guarantee two digits.
- The SSA graph renderer reuses symbol/register naming context and annotates calls with recovered function names. Raw clang markup remains a separate report section.
- Regenerated all 38 reports in [`services/decompiler/tests/reports/decompiler_examples`](../services/decompiler/tests/reports/decompiler_examples). The helper-call names are visible in [`Example3TypedChildCallEndToEnd.md`](../services/decompiler/tests/reports/decompiler_examples/Example3TypedChildCallEndToEnd.md), and full bytes plus the readable listing appear in [`ExampleMemsetFullFunctionEndToEnd.md`](../services/decompiler/tests/reports/decompiler_examples/ExampleMemsetFullFunctionEndToEnd.md).
- Updated [`services/decompiler/tests/README.md`](../services/decompiler/tests/README.md) to describe the default-expanded C section.

## Problems and Resolutions

- **Call names were still rendered as addresses.** Native provenance stores lowercase opcode names while the canonical opcode formatter returns uppercase names. The exact-match lookup failed silently. Matching opcodes case-insensitively restored the native sequence association, allowing clang markup names such as `first_helper` and `second_helper` to appear in Low P-Code and Mermaid.
- **Branch-target formatting initially treated any first branch operand as a code address.** A vector operation had a constant operand that was consequently displayed as `loc_0x3`. The formatter now applies code-location labels only to `ram` and `program` address spaces; the incorrect `loc_0x3` output is absent after regeneration.
- **Validation script assumptions required adjustment.** Hand-authored direct P-Code fixtures have no machine-byte image, as documented in their Exact function bytes section. The byte check was narrowed to machine-code reports. A separate first shell invocation failed immediately because of Windows command quoting; it was corrected without changing source or generated files.
- **Remaining limitation:** Direct P-Code fixtures intentionally use generic register-space offsets because those fixtures do not identify an architecture. Inferring x86-64 names for them could mislabel valid provider inputs.

## Validation

- Build and focused test command, run three times after successive source adjustments:
  `cmd.exe /d /s /c 'call "C:\Program Files\Microsoft Visual Studio\18\Insiders\VC\Auxiliary\Build\vcvars64.bat" >nul && cmake --build build --target decompiler_tests && ctest --test-dir build -R "^decompiler_tests$" --output-on-failure'`
  All three runs passed. The final CTest result was `1/1 Test #15: decompiler_tests ... Passed` in 23.46 seconds. That test regenerates the 38 report baselines in the configured rewrite mode.
- Ran a PowerShell structural check over all 38 reports: required section headings exist, Decompiled C is immediately fenced as an open code block after its heading, `<details>` tags are balanced, and every byte token in machine-backed reports matches exactly two hex digits. Passed.
- Checked generated output for `CALL(first_helper)`, `CALL(second_helper)`, matching Mermaid call names, and readable `CBRANCH(loc_...)` targets. Passed; confirmed no `loc_0x3` remains in the memset report.
- `git -c core.safecrlf=false diff --check` passed. Git also emitted expected working-copy LF-to-CRLF notices for generated Markdown baselines.
- The first shell command failed from quoting before invoking the build (under 1 second). One early byte-validation attempt reported direct P-Code fixtures as missing byte rows; this was a validation false positive, resolved by distinguishing machine-code input reports from direct P-Code reports. No code test failed.

## Performance and Process Reflection

- Total wall-clock duration: approximately 21 minutes 52 seconds, from 20:34:01 to 20:55:53 UTC.
- Estimated active investigation and editing: approximately 8 minutes; build/test execution and waiting: approximately 2 minutes 15 seconds across three runs; report inspection and structural validation: approximately 2 minutes; remaining time was spent across tool/context turnaround.
- The focused `decompiler_tests` suite was run three times because the report generator changed after the first call-name fix and again after correcting branch-target labeling. Each test phase took 23.46–23.77 seconds; each combined build-and-test command took about 44 seconds end to end. Repeating the narrow suite was appropriate because it both checked the generator and regenerated the full report set. No broader project suite was run because this change is confined to decompiler test-report rendering.
- One command quoting retry took less than a second. A couple of validation-script iterations corrected the checker’s assumptions and did not require rerunning tests. There were no worktree conflicts, parallel edits, or rebases.
- A similar task would be faster with a small committed report-structure validator that distinguishes machine-byte fixtures from direct P-Code fixtures, and a focused test that asserts clang-markup call names are joined to native P-Code provenance.

## Final Outcome

All requested report-format changes are implemented and the 38 decompiler example reports have been regenerated. Decompiled C is visible by default; byte tokens are two-digit hex; Low P-Code and Mermaid use register, symbol, and function names where the input provides enough information; the graph and Raw clang markup remain in their own sections. The decompiler test suite and report-structure checks pass. No behavior or analysis result was changed; only test report rendering and baselines were updated.
