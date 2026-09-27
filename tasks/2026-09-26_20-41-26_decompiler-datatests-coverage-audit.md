# Decompiler Data-Test Coverage Audit

## Task Statement

Carefully analyze meaningful test gaps in the decompiler under `services/decompiler`, with the goal of reducing the risk that future complex algorithms or architectural changes regress behavior without detection. Inspect the original Ghidra XML data tests under `C:\Users\Fleynaro\Desktop\GTA-5-Android\ghidra\Ghidra\Features\Decompiler\src\decompile\datatests\*.xml` and compare them semantically against the repository's adapted data tests. Identify grounded omissions rather than speculative cases, and add useful tests where original inputs and expected behavior show that confidence can be improved. Improve confidence and practical code coverage of the decompiler.

The user referred to `services\decompiler\tests\decompiler\_datatests.cppm`; the checked-in adapted test file is `services/decompiler/tests/decompiler_datatests.cppm`. Work in a separate worktree.

## Execution Timeline

- 2026-09-26 20:41:26 UTC — Started the task, created the required paired backend/frontend `worker-1` worktree through `scripts/create_agent_worktree.bat`, and created this report in that worktree.
- 2026-09-26 — Inventoried the 89 upstream XML files and compared them with the existing 89-row manifest and executable-test map. This showed that a file-level “portable” flag could overstate coverage when a small synthetic case represented only one of many original assertions.
- 2026-09-26 — Examined high-yield original fixtures: `bitfields.xml` (8 functions, 31 `<stringmatch>` assertions), `divopt.xml` (4 functions, 68 assertions), and `modulo.xml` (1 function, 40 assertions). Extracted exact byte ranges and verified each embedded range against its upstream XML bytes.
- 2026-09-26 — Added original-byte tests for the bitfield functions and the signed/unsigned division and modulo functions. The bitfield run exposed a strict-ordering defect in the native transform; fixed it and reran the focused suite.
- 2026-09-26 — Added the original four-type constant-modulo fixture, corrected its SysV fourth-argument register metadata, and changed the executable coverage map to allow multiple tests per XML file.
- 2026-09-26 21:48 UTC — Revalidated the manifest wording, reran formatting and the focused build, rechecked clang-tidy, verified the required module-local review reports, and ran the final whitespace check.

## Implementation Details

- [`services/decompiler/tests/decompiler_datatests.cppm`](../services/decompiler/tests/decompiler_datatests.cppm#L649) now embeds the original x86-64 bytes and checks all 68 division/modulo outcomes from `divopt.xml`, plus all 40 constant-modulo and power-of-two-mask outcomes from `modulo.xml`. The original eight-function bitfield image is also replayed and checked against the upstream cases. The earlier compact bitfield and `idiv` operator fixtures remain as separate provider/operator boundary tests.
- [`services/decompiler/tests/decompiler_datatests.cppm`](../services/decompiler/tests/decompiler_datatests.cppm#L3179) corrects the XML manifest descriptions and maps multiple concrete tests to multi-function XML files. It now distinguishes the original-byte cases from the small synthetic fixtures and explicitly marks the remaining union and switch mappings as partial.
- [`services/decompiler/src/interface_actions.cppm`](../services/decompiler/src/interface_actions.cppm#L25788) fixes `BitFieldPullTransform::PullRecord::operator<`: equal operation pointers, including two null pointers, compare equivalent; operationless records precede operation-backed records; remaining records order by sequence number. This satisfies the strict weak ordering required by `std::list::sort` and prevents a debug-runtime comparator assertion encountered when exercising the original bitfield functions.
- Added focused review addenda to [`services/decompiler/REVIEW_REPORT.md`](../services/decompiler/REVIEW_REPORT.md) and [`services/decompiler/tests/REVIEW_REPORT.md`](../services/decompiler/tests/REVIEW_REPORT.md), as required for code self-review.

## Problems and Resolutions

- The user-referenced `_datatests.cppm` path was not present. The actual source is `decompiler_datatests.cppm`; the work proceeded against that file.
- The first original bitfield run aborted in `std::list::sort` because two operationless pull records compared as “less than” each other. CDB identified the path through `BitFieldPullTransform::doTrace`; the comparator now returns false for equivalent operation pointers. Subsequent bitfield runs passed.
- Initial semantic assertions expected Ghidra's helper-inlined output, but the native decompiler retained a helper call. Assertions were adjusted to verify the actual recovered call and associated behavior without requiring the original printer's exact layout.
- Function ranges initially included padding or ended before a final instruction in the optimized-division bytes. Ranges were set to the actual executable extent (`0x275` for `divoptu`, `0x277` for `divopti`, `0x374` for `modoptu`, and `0x376` for `modopti`).
- The native printer emits some constants in hexadecimal where the XML text uses decimal. Assertions retain equivalent divisor values in the native output format.
- The first coverage-map extension rejected a second test for the same XML file. The manifest test now checks duplicate `(file, test)` pairs while independently requiring every portable file to have coverage.
- The first `modulo.xml` run showed the fourth parameter named `in_RCX`, because its test metadata used register offset `0x18` instead of the x86-64 Sleigh RCX offset `0x08`. Correcting that storage mapping restored the expected `ptrui` expressions.
- Several read-only PowerShell helpers initially used a syntax form unavailable in this Windows PowerShell/.NET environment (`Convert.FromHexString`); explicit hexadecimal-byte parsing worked. An early path/filename search also used the stale user-referenced source filename. These investigation-command failures were tooling/path issues, not code failures.
- A direct test invocation immediately after `build.bat decompiler --no-test` used the prior test executable because that mode does not rebuild test sources. A normal focused build rebuilt the test binary before retesting.
- A final PowerShell report check used an invalid regular expression ending in an escape character (under one second); it was rerun with literal `Select-String -SimpleMatch` and completed without source changes.
- `tidy.bat` exits successfully but clang-tidy skips all 128 MSVC module consumers because it cannot parse the `.ifc` inputs. This is recorded as a validation limitation, not as substantive static-analysis coverage.

## Validation

- `scripts\create_agent_worktree.bat` — created paired backend/frontend `worker-1` worktrees in the expected task worktree location.
- `.\format.bat decompiler` — run 12 times during iteration; final run completed in 13.20 seconds and formatted 128 files successfully.
- `.\build.bat decompiler` — run 13 times while iterating. Six runs exposed issues subsequently corrected; seven runs passed. The final run completed in 20.71 seconds; CTest passed 7/7 targets in 9.09 seconds, including 168 `decompiler_tests` cases in 8.91 seconds.
- `.\build.bat decompiler --no-test` — passed in 5.20 seconds for an iteration compile; it did not rebuild the test executable, so the final validation used the normal build mode.
- `decompiler_tests.exe --gtest_filter=DecompilerDatatests.OriginalBitfieldsCoverAllXmlFunctions:DecompilerDatatests.OriginalDivoptUnsignedDivisionMatchesXmlCases:DecompilerDatatests.OriginalDivoptSignedDivisionMatchesXmlCases:DecompilerDatatests.OriginalDivoptUnsignedModuloMatchesXmlCases:DecompilerDatatests.OriginalDivoptSignedModuloMatchesXmlCases:DecompilerDatatests.OriginalModuloConstantCasesMatchXml` — 6/6 passed in 6.786 seconds of GoogleTest time (7.00 seconds wall-clock).
- Exact byte comparisons against upstream XML passed for the embedded bitfield chunks and the signed/unsigned `divopt.xml` and `modulo.xml` function ranges. The ranges were also bounded to exclude neighboring padding where necessary.
- `.\tidy.bat decompiler --check` — run three times; final run completed in 4.14 seconds, exited successfully, but processed 0 files and skipped 128 module consumers due to the MSVC `.ifc` limitation.
- `git diff --check` — passed; Git printed only a line-ending conversion notice for the modified test source.
- `NEW\build.bat all` was not run: the change affects the decompiler and its registered tests only, so focused decompiler validation was used.

### Failed Commands and Test Runs

- Initial search for the user-referenced `_datatests.cppm` name failed because the checked-in file is named `decompiler_datatests.cppm` (under one second; corrected immediately).
- Early inventory/fixture extraction PowerShell commands had a missing parenthesis, used a literal-brace path, or called unavailable `Convert.FromHexString`/`ToHexString` APIs (each under two seconds; corrected by simpler PowerShell syntax and explicit byte parsing).
- An early `format.bat decompiler` invocation omitted the PowerShell `.` prefix and failed to resolve the script (under one second; corrected to `.\format.bat`).
- The first focused bitfield run failed with the comparator assertion; the next failed test assertions because they assumed inline output and an oversized function boundary. Both were corrected, and the next run passed.
- The first `divoptu` run included zero padding in its function range and failed instruction decoding; the next run had matching recovery but failed text assertions due to output-base formatting. Exact function extent and native output strings corrected both. The following focused build passed.
- The initial `divopti` run used an extent that ended before its final instruction and the then-current coverage test rejected multiple mappings. The source range and coverage-pair invariant were corrected. One direct run after `--no-test` was stale-binary output and was superseded by a normal rebuild.
- The first `modulo.xml` run failed only for the fourth parameter name because its provider metadata used the wrong RCX offset; after correcting it, all tests passed.
- The final full focused build and selected test filter both passed.

## Performance and Process Reflection

- Total wall-clock duration: 66 minutes 39 seconds from the recorded task start at 20:41:26 UTC to the final 21:48:05 UTC checkpoint.
- Estimated active time: about 30 minutes inspecting the XML corpus, manifest, and decompiler behavior; about 18 minutes editing tests and the comparator; about 8 minutes in build, test, format, and tidy command waits; and about 10 minutes writing and checking reports. These categories are estimates from the observed command waits and work sequence.
- `build.bat decompiler`: 13 invocations. The first six run times were not retained exactly; the first CMake/vcpkg bootstrap took about 67 seconds and the later early iterations took roughly 14–18 seconds each. The next seven measured 15.77 seconds (failed range/map iteration), 16.44 seconds (pass), 16.80 seconds (pass), 17.39 seconds (pass), 20.64 seconds (failed modulo metadata assertion), 19.45 seconds (pass), and 20.71 seconds (final pass). Final CTest total was 9.09 seconds.
- `build.bat decompiler --no-test`: one successful invocation, 5.20 seconds.
- `format.bat decompiler`: 12 invocations, generally 12–14 seconds each; final run was 13.20 seconds. Repeated module-wide formatting rebuilt many generated module consumers in later builds, adding avoidable iteration overhead.
- `tidy.bat decompiler --check`: three invocations; final duration 4.14 seconds, with no source files analyzed because all 128 MSVC module consumers were skipped.
- Six full focused build runs failed during iteration and were followed by passing runs. The failures were test expectation/boundary or fixture metadata issues, except the first run's diagnosed comparator defect. No dependency installation failure occurred; the initial build did bootstrap/configure the preserved build.
- No parallel-agent or worktree conflicts occurred. There was no duplicated implementation work; the only avoidable repeat was a direct test against a stale executable after `--no-test`.
- A similar task would be faster by exporting an XML inventory with function and string-match counts before editing, adding one exact fixture at a time, and using a dedicated test-only compile target that updates test executables without invoking the broader module build.

## Final Outcome

- Completed the requested focused audit in the separate paired worktree. Added exact upstream-byte coverage for `bitfields.xml`'s eight functions, all 68 `divopt.xml` division/modulo cases, and all 40 `modulo.xml` cases. Corrected the multi-test XML map and fixed the comparator defect discovered by original data. The manifest currently lists 52 of 89 XML files with at least one portable test mapping (55 registered test mappings); the count is file-level, not a claim that every assertion in those files is covered.
- The 89-file corpus inventory still includes many XML tests that depend on other processor specifications, database setup, or XML command state. This pass prioritizes high-yield portable x86 cases and does not claim a one-to-one port of all 89 XML files. High-count remaining candidates include complex union and switch fixtures; a later pass should compare their per-function `<stringmatch>` cases to the current semantic tests.
- No full-project build was run. clang-tidy's MSVC module-consumer limitation remains the validation caveat. The final focused CTest suite and six selected original-XML regressions passed. Review finding `DATATEST-MEDIUM-001` records the remaining high-count union and switch fixture gaps.
