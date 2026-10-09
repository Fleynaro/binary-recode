# Advanced Low P-Code Boundary Tests

## Task Statement

Implement the 15 difficult boundary scenarios from the reviewed plan in the decompiler integration suite at services/decompiler/tests/decompiler_integration_tests.cppm. Every scenario must submit provider-supplied Low P-Code rather than x86 machine-code bytes, pair the input with its approximate expected C behavior, and include the planned metadata and boundary considerations where applicable. Preserve the three earlier Low P-Code tests and work in the task's isolated backend worktree.

## Execution Timeline

- 2026-10-09 10:37:18 UTC: Started implementation in the existing task worktree and created this report before investigation.
- Inspected the reviewed plan and the existing direct-P-Code provider, metadata, memory, control-flow and Markdown-golden contracts.
- Added a documented generic 64-bit architecture and reusable fixture helpers, then implemented all 15 advanced scenarios. The endian case emits separate little- and big-endian reports.
- Focused compiler iterations found and resolved fixture type-name, opcode-name, parameter-storage and table-layout issues.
- Reviewed all emitted C. The signed sparse-switch case exposed incorrect formatting of narrow signed switch labels. Fixed the C printer to mask signed values to their declared width, then reviewed and updated the one affected golden report.
- Final focused advanced tests and the full decompiler test mode both passed.

## Implementation Details

- Added the direct-provider architecture, symbolic label builder, metadata helpers and 15 integration tests in [decompiler integration tests](../services/decompiler/tests/decompiler_integration_tests.cppm).
- Added 16 complete Markdown reports under [decompiler example reports](../services/decompiler/tests/reports/decompiler_examples/): 15 scenarios, with two endian variants for the single endian scenario.
- Fixed narrow signed constant formatting in [native C printer](../services/decompiler/src/interface_runtime.cppm). The sign calculation now uses only bits inside the declared integer width, which prints signed one-byte switch labels as -3, -2 and -1.
- Updated [the approved test plan](advanced-low-pcode-decompiler-test-plan.md) with implementation status and the runtime-oracle limitation.
- Preserved the three earlier direct Low P-Code tests.
- These tests exercise provider input, native analysis, emitted-C contracts and full golden reports. The harness does not execute arbitrary Low P-Code or generated C, so this change does not claim differential semantic execution for the plan's boundary vectors.

## Problems and Resolutions

- Initial compilation failed because the fixture used unqualified core P-Code types. Added explicit recode::core aliases.
- Copying helper functions into local variables discarded default arguments. Replaced the functions with documented callable builders.
- A later compile found a duplicated Triple declaration and a misspelled opcode enumerator. Removed the duplicate and corrected the enum name.
- LP14 initially supplied an array element width as its total width. Corrected the declared element size to eight bytes.
- LP15 collided with the shared Record test type and reused a parameter register after it had been overwritten. Renamed the fixture type and saved/reloaded the signed tag in frame padding.
- LP14 then showed a real printer defect: signed one-byte labels recovered through a 32-bit normalization were rendered as -0xffffff03, -0xffffff02 and -0xffffff01. Masking the value to its signed type width fixed the C output; the test now checks the intended labels and the reviewed golden captures the corrected report.
- New golden files were intentionally absent during early runs. Reviewed their full C output before adding them; after the printer change, reviewed the complete generated-versus-fixed diff and updated only the signed-switch report.

## Validation

- Focused wrapper: build.bat decompiler --test --gtest_filter=DecompilerLowPcode.Advanced* - final run passed. Six CTest entries passed; the decompiler test executable completed all 15 new GoogleTest cases in 0.49 seconds. The wrapper command took 8.6 seconds.
- Full module wrapper: build.bat decompiler --test - passed all seven CTest entries. The decompiler test executable passed 204 cases in 11.90 seconds; the complete CTest run took 11.96 seconds. The wrapper command took 19.4 seconds.
- Golden validation: all 16 generated reports matched their checked-in baselines during the final focused and full-suite runs.
- Reviewed the signed-switch report diff: only the C output-size row and the three signed case-label spellings changed, from malformed widened expressions to -3, -2 and -1.
- Ran git diff --check after source and report changes; no whitespace errors were reported.
- Did not run formatting, clang-format, tidy or clang-tidy; the user did not request them.
- Earlier failed validation attempts and measured wrapper durations:
  - 37.6 seconds: compile failure from missing core type aliases; fixed.
  - 10.0 seconds: compile failure caused by default arguments lost through function-pointer aliases; fixed.
  - 11.8 seconds: compile failure from the duplicate Triple declaration and misspelled opcode; fixed.
  - 22.6 seconds: compile succeeded, but all 15 tests failed at first because baselines were absent; LP14 also had an invalid array layout. Both were resolved after inspecting the generated reports.
  - 13.2 seconds: analysis generated reports, but baselines had not yet been added and the signed-label assertion exposed the printer defect.
  - 8.1 seconds: the 14-case subset excluding LP14 passed while the defect was being isolated.
  - 23.7 seconds: the complete advanced filter failed only on LP14's signed labels.
  - 19.4 seconds: the full decompiler suite had 203 of 204 main-binary cases pass, with LP14 as the sole failure.
  - 36.3 seconds: after the printer fix, all behavior checks passed but LP14's golden was stale; the complete diff was reviewed and the baseline updated.
- Build command times include the wrapper's vcpkg and CMake setup; the final module suite used the required focused feature mode, not the full-project build.

## Performance and Process Reflection

- Total wall-clock duration through the final report update: approximately 26 minutes, from 10:37:18 to 11:03 UTC.
- Estimated time allocation: about 7 minutes investigating provider and printer behavior, 12.5 minutes implementing fixtures/tests and the narrow printer fix, 3.5 minutes in build/test commands, and 3 minutes reviewing reports and documenting results. Estimates are based on the command timestamps and work intervals; the command timings above are measured.
- Eleven feature build/test wrapper runs were used. Four early compiler/test failures provided distinct corrections, and two expected red runs isolated the signed-case defect before it was fixed. The stale-golden run was an expected validation step after changing generated output.
- The wrapper reconfigured with vcpkg/CMake on each invocation; that repeated setup consumed a material part of the command time. Reusing the existing build avoided clean rebuild overhead.
- No parallel agents, concurrent worktrees, merge conflicts, rebases, blocked files or duplicated implementation work occurred.
- For similar tasks, add compileable helpers in the first small increment, run one representative provider case before authoring every fixture, and capture generated golden artifacts early. This would reduce compile iterations while preserving review of complete reports.
- The remaining validation limit is structural: the test harness still lacks an independent interpreter/runner for the actual transformed output.

## Final Outcome

- Implemented all 15 planned exotic Low P-Code scenarios with 16 reviewed golden reports.
- Added a narrow C-printer fix required for correct signed labels; all focused and full decompiler checks now pass.
- The three prior Low P-Code tests remain present.
- No differential execution engine was added. Runtime checks against every listed numeric/memory/device boundary vector remain follow-up work; current assertions cover input Low P-Code, native artifacts, key emitted-C properties and deterministic report goldens.