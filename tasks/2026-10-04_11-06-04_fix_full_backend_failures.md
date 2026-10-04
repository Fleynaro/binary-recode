# Fix Full Backend Check Failures

## Task Statement

Resolve the two analyzer test failures from the preceding full backend check (56/58): distinguish Microsoft Demangler wrapper-default output from explicitly tagged low-level MDMang vectors, and restore resource references/bookmarks in the complete builtin pipeline for the fixture's computed resource IDs. Strengthen regression tests for both cases, update relevant port documentation, and validate the changes with focused and full backend checks.

## Execution Timeline

- 2026-10-04 11:06:04 UTC — Started in the existing isolated backend worktree and created this execution report.
- Baseline — The preceding [`full backend check report`](2026-10-04_10-41-58_full-backend-check.md) records `cmd /c build.bat all --test` at 56/58, with failures in `analyzer_demangler_microsoft_tests` and `analyzer_global_integration_tests`.
- 2026-10-04 11:07–11:12 UTC — Compared Ghidra source defaults and failing test vectors. Confirmed the wrapper defaults to suppressing UDT tags while the low-level renderer defaults to preserving them. Inspected the aggregate PE fixture and found resource IDs formed by `lea edx, [r9 + displacement]`.
- 2026-10-04 11:12–11:18 UTC — Added bounded LEA recovery with register-width-aware arithmetic, paired demangler assertions for both output modes, and focused/integration coverage. Updated both feature port documents and the resource analyzer README.
- 2026-10-04 11:18–11:25 UTC — Formatted analyzer sources, ran the analyzer tidy check, and passed the demangler, Windows resource reference, and global integration focused build/test modes.
- 2026-10-04 11:25–11:37 UTC — The first `cmd /c build.bat all --test` run passed all 58 tests in 473.66 s of CTest time. During final review, identified one additional width edge case in register-to-register copies: reads through a 32-bit alias must truncate a preceding 64-bit definition.
- 2026-10-04 11:37–11:39 UTC — Added source/destination 32-bit alias truncation and a regression for `mov rax, 0x100000065; mov edx, eax`; formatted and passed the resource-reference and global analyzer integration tests. Re-ran analyzer tidy check (exit 0, but all module consumers skipped).
- 2026-10-04 11:39–11:47 UTC — Final `cmd /c build.bat all --test` passed against the last source changes: 58/58 tests, with the RPC integration test taking 405.30 s and total CTest time 410.23 s.
- 2026-10-04 11:49 UTC — Reviewed the final diff and completed this report with the full validation results.

## Implementation Details

- Corrected the regression tests to distinguish `MicrosoftDemanglerOptions` wrapper defaults from the low-level MDMang rendering defaults documented in Ghidra's `MicrosoftDemanglerOptions.java` and `MDOutputOptions.java`. Raw low-level vectors now explicitly request tagged output, and paired checks preserve the wrapper-default untagged output contract. See [demangler port notes](../services/analyzers/demangler_microsoft/GHIDRA_PORT.md) and [demangler tests](../services/analyzers/demangler_microsoft/tests/demangler_microsoft_tests.cppm).
- Extended the bounded x64 value resolver to evaluate a simple LEA with one 64-bit base and a signed literal displacement. Register alias metadata now distinguishes complete values from 32-bit zero-extension so 64-bit `add`/`sub` results are not accidentally masked. Unsupported indexed/scaled and malformed LEA expressions remain unknown. See [resource analyzer](../services/analyzers/windows_resource_reference/src/windows_resource_reference.cppm).
- Register copies now also respect the width of both source and destination aliases: reading or writing a 32-bit alias retains only the low dword before zero-extension. This prevents a 64-bit value from being mistaken for the value observed by `EAX`/`EDX`.
- Added a focused regression covering the fixture's 32-bit LEA resource ID and a separate high 64-bit arithmetic chain that must not alias a small ID. Added a global pipeline assertion that `resource_lookup` contributes two data references to parsed resource payloads. See [resource tests](../services/analyzers/windows_resource_reference/tests/windows_resource_reference_tests.cppm) and [global integration tests](../services/analyzers/tests/analyzer_global_integration_tests.cppm).
- The focused resource regression also checks that a 32-bit copy after a high 64-bit write resolves to its low-dword resource ID.
- Updated the resource analyzer [README](../services/analyzers/windows_resource_reference/README.md) and [port notes](../services/analyzers/windows_resource_reference/GHIDRA_PORT.md) to record supported LEA forms and limitations.

## Problems and Resolutions

- The first `cmd /c build.bat analyzer --test` attempt failed during concurrent `vcpkg z-applocal` post-link DLL staging: multiple test binaries reported that a file was in use. This was an environment/build parallelism issue after compilation, before CTest started. The three narrower feature wrappers then built and tested successfully; the full backend build is being used as final confirmation.
- `cmd /c tidy.bat analyzer --check` exited successfully but clang-tidy could not parse the MSVC C++ module consumers and skipped all 171 candidates (0 files analyzed). Recorded as a validation limitation; focused and full builds/tests provide compiler and runtime coverage.

## Validation

- `cmd /c format.bat analyzer` — passed in 6.25 s; formatted the analyzer module set.
- `cmd /c tidy.bat analyzer --check` — exit 0 in 5.55 s; clang-tidy skipped 171 module consumers and analyzed 0 files because the configured MSVC module interface state could not be parsed.
- First `cmd /c build.bat analyzer --test` — failed in 17.78 s during parallel `z-applocal` file staging; no CTest tests ran.
- `cmd /c build.bat demangler_microsoft --test` — passed; 1/1 CTest test, wrapper command about 8.11 s.
- `cmd /c build.bat windows_resource_reference --test` — passed; 1/1 CTest test, about 7.98 s.
- `cmd /c build.bat analyzer_global_integration --test` — passed; 1/1 CTest test, CTest runtime 25.95 s.
- `git diff --check` — passed; only expected line-ending conversion warnings appeared.
- First `cmd /c build.bat all --test` — passed; all 58/58 tests, CTest total 473.66 s (the RPC integration test took 468.15 s). This run preceded the final source-alias-width correction.
- After the final source correction, `cmd /c format.bat analyzer` — passed in 6.93 s.
- After the final source correction, `cmd /c build.bat windows_resource_reference --test` — passed; 1/1 CTest test, CTest runtime 0.90 s and command wall time 13.81 s.
- After the final source correction, `cmd /c build.bat analyzer_global_integration --test` — passed; 1/1 CTest test, CTest runtime 28.53 s (command wall time about 34.6 s including the initial wait).
- After the final source correction, `cmd /c tidy.bat analyzer --check` — exit 0 in 4.86 s; clang-tidy again skipped 171 module consumers and analyzed 0 files.
- Final `cmd /c build.bat all --test` — passed; all 58/58 tests, CTest total 410.23 s (RPC integration test 405.30 s).
- Final `git diff --check` — passed; the diff contains only the intended source, test, feature documentation, and task reports. Git printed expected CRLF conversion warnings for edited LF files.

## Performance and Process Reflection

- Total wall-clock duration: about 43 minutes 31 seconds (from the report's 11:06:04 UTC start through final validation/report review at 11:49:35 UTC).
- Investigation and initial implementation took about 19 minutes before the first full suite. The follow-up alias-width correction and focused checks took about 2–3 minutes. The two full CTest runs took 473.66 s and 410.23 s respectively; the focused validation commands after the final correction took about 56 seconds, excluding build setup.
- Validation command counts: formatter 2; tidy check 2; focused feature builds/tests 5 (demangler once, resource twice, global integration twice); analyzer mode build/test attempt 1 (environmental post-link failure); full backend build/test 2 (both passed, 58/58); diff check 2.
- No parallel-agent or worktree conflicts occurred. One initial retry was needed after concurrent `z-applocal` staging failed. Full validation was repeated because final review found a distinct register-alias-width case after the first complete pass; focused checks were run before the repeat.

## Final Outcome

- Fixed both full-check failures and added regression coverage for Ghidra wrapper tag defaults, compiler-produced LEA resource IDs, full-width arithmetic, and 32-bit alias truncation. The final backend build and all 58 tests pass. No implementation work remains for this task.
