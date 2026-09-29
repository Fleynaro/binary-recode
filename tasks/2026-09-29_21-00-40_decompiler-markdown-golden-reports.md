# Execution Report: Markdown Golden Reports for Decompiler Integration Tests

## Task Statement

In a separate worktree, rename `services\decompiler\tests\decompiler\_tests.cppm`, which contains integration tests over real functions from real binaries. Replace its many per-function `EXPECT_*` assertions with one complete-text golden Markdown comparison. The English report must contain: (1) input hex bytes and assembly listing; (2) SLEIGH low P-Code decoded from those bytes; (3) an embedded CFG graph and useful tables; (4) a High P-Code graph and useful tables; and (5) decompiled C, including an INPUT subsection describing injected parameter, variable, and other type information. Include useful additional analysis details and follow the generated-versus-fixed Markdown pattern under `tests/integration`.

## Execution Timeline

- 2026-09-29 21:00:40 UTC — Started in paired backend/frontend worktree `C:\RE\wt\markdown-decompiler-reports`, created with `scripts/create_agent_worktree.bat markdown-decompiler-reports`.
- 2026-09-29 21:30 UTC — The supplied path `services/decompiler/tests/decompiler/_tests.cppm` was not present in this checkout. Located its closest matching current suite at `services/decompiler/tests/decompiler_tests.cppm`, with eleven full machine-code examples and separate frontend/ABI/XML tests.
- 2026-09-29 21:30 UTC — Renamed the suite to `decompiler_integration_tests.cppm`, renamed its module, added result capture for all eleven binary-function examples, and removed their inline C snapshots and per-example assertions.
- 2026-09-29 21:52 UTC — First generated reports exposed allocator-dependent native addresses and unstable ordering in the native High P-Code dump. Added stable process-object labels, normalized native debug pointers, sorted structured inventories, and made native text dumps deterministic.
- 2026-09-29 22:15 UTC — Generated and reviewed the baseline, then verified focused and full decompiler test modes. The first full-project build encountered transient `vcpkg z-applocal` file contention; a retry built successfully and passed all 56 CTest cases.
- 2026-09-29 22:25 UTC — Expanded the report with native data-flow, signature facts, debugger instruction-to-C anchors, and complete Clang-node relations. Two generated documents matched byte-for-byte at 1,316,438 bytes; refreshed the golden and passed focused/full decompiler checks.
- 2026-09-29 22:37 UTC — Final `build.bat all` completed after the report expansion. All 56 CTest tests passed; the full run took 363.40 seconds.
- 2026-09-29 22:38 UTC — Rechecked the final generated/golden SHA-256 equality, module-local review addendum, report structure, worktree status, and `git diff --check`.

## Implementation Details

The requested source path did not exist in this checkout. Its corresponding current suite, [`decompiler_integration_tests.cppm`](../services/decompiler/tests/decompiler_integration_tests.cppm), was renamed from `decompiler_tests.cppm`. The eleven full-function examples now capture native provenance and provider metadata. They retain their original exact bytes and fixture metadata; their rendered C, listing, flow, p-code, and type facts are compared as one complete report.

Added [`decompiler_report_generator.cppm`](../services/decompiler/tests/decompiler_report_generator.cppm), which writes the 11-case English report to `build/test-reports/decompiler_examples.md` and performs one `EXPECT_EQ(generated, expected)` at Google Test environment teardown. The checked-in baseline is [`RealBinaryDecompilerExamples.md`](../services/decompiler/tests/reports/RealBinaryDecompilerExamples.md) (1,316,438 bytes). It contains input hex dumps, SLEIGH assembly, low P-Code, CFG Mermaid graphs/tables, injected prototype/parameter/local/reachable-type metadata, a structured High P-Code SSA graph and inventories, native High P-Code/data-flow/control-flow views, full decompiled C, AST and Clang markup, per-instruction P-Code/C provenance, debugger source anchors, and native signature/hash facts.

The output orders examples by their numeric Example prefix, sorts provenance inventories, and canonicalizes process-owned object addresses used by native SSA metadata. The exact input bytes, binary instruction addresses, and SLEIGH low-P-Code values remain unchanged. The native engine's pointer-rich raw text fields are marked/canonicalized, and its unordered text dump rows are sorted; structured operation and Varnode identities remain explicit. CMake provides generated-report and golden paths. Updated the test README, coverage/refactor references, CLI README, and `GHIDRA_PORT.md` for the rename and report workflow. Added a self-review addendum to the module-local [`REVIEW_REPORT.md`](../services/decompiler/tests/REVIEW_REPORT.md).

## Problems and Resolutions

- **Requested path absent:** `services/decompiler/tests/decompiler/_tests.cppm` was not in this checkout. Located and renamed the current corresponding full-function suite at `services/decompiler/tests/decompiler_tests.cppm`.
- **First compile error:** Initial focused compilation caught an incorrect decoded-instruction type name and stream insertion typo in the new generator. Replaced the type with the project's `Instruction` alias and used stream insertion, then the suite compiled.
- **Report nondeterminism:** Initial repeated reports differed in `fspec`/`iop`/process-pointer offsets, `internal=` debug pointers, and iteration order. Added deterministic labels and ordering; repeated 1,316,438-byte reports then matched exactly.
- **Baseline bootstrap:** Before the checked-in golden existed, focused runs correctly failed the final report comparison after all eleven example tests passed. Reviewed the full generated report and its structural diff, added the baseline, and reran the comparison successfully.
- **Full-build contention:** The first `build.bat all` attempt failed three concurrent link/app-local copy steps with “The process cannot access the file because it is being used by another process.” An incremental retry passed all targets and all 56 CTest cases.
- **Static-analysis limitation:** `tidy.bat decompiler --check` returned success, but the wrapper skipped all 130 C++ module consumers because clang-tidy could not parse the MSVC `.ifc` files. Formatting and MSVC builds/tests provide the available validation; clang-tidy did not inspect source files.
- **Documentation encoding:** Text edits introduced UTF-8 BOMs/mixed line endings in tracked Markdown/CMake files. Removed the BOMs, restored consistent CRLF working-copy line endings, and confirmed `git diff --check` is clean.

## Validation

- `cmd /c format.bat decompiler` — passed on 7 invocations; each formatted 130 files. The repeated runs were needed as the report generator changed.
- `cmd /c build.bat decompiler --clean --no-test` — passed once; `cmd /c build.bat decompiler --no-test` — passed once incrementally.
- `cmd /c "build.bat decompiler --gtest_filter=DecompilerExamples.*EndToEnd"` — 12 invocations across implementation/baseline iteration: one initial compile failure, nine expected report-mismatch runs while generating/reviewing the missing or outdated golden, and two passing complete-report comparisons. The final focused pass generated the same bytes as the checked-in baseline.
- `cmd /c "build.bat decompiler"` — passed twice after report implementation changes; the latest run passed all 6 registered decompiler CTest targets (16.39 seconds total wrapper time; CTest suite time is recorded in its log).
- `cmd /c "tidy.bat decompiler --check"` — returned exit code 0 twice, but processed 0 and skipped 130 module consumers because the current MSVC `.ifc` format is unsupported by the wrapper's clang-tidy invocation.
- `cmd /c "build.bat all"` — run 3 times: first attempt failed during parallel `vcpkg z-applocal` file copies; the first retry passed the full build and all 56/56 CTest tests in 419.35 seconds (RPC integration test: 405.87 seconds); the final run after the last report additions passed all 56/56 tests in 363.40 seconds (RPC integration test: 358.49 seconds).
- Full report inspection confirmed 11 cases, 11 each of INPUT/bytes/assembly/low-P-Code/CFG/High-P-Code/C sections, and 22 embedded Mermaid graphs. The repeated report hash was SHA-256 `c3b77edacd5a7d9e5b9140c32b97973b6a41b0ada7ba565a7c5d73e9dfb16861`.
- Final `git diff --check` — passed. The checked-in golden and the last generated artifact have identical SHA-256 hashes.

## Performance and Process Reflection

Total wall-clock duration was 1 hour 37 minutes 51 seconds, from 2026-09-29 21:00:40 UTC through final verification at 22:38:31 UTC. Approximate phase assignments were 30 minutes investigating/reviewing generated output, 29 minutes editing source and docs, 17 minutes running formatting/build/tidy/focused commands, 13 minutes waiting on the two successful full CTest runs, and 9 minutes for final report/review/log work; each value is rounded to the nearest minute.

The main delay came from stabilizing the native dump and the full suite's RPC integration tests (405.87 and 358.49 seconds on the two successful all-mode runs). `format.bat decompiler` ran 7 times as the module changed; it formatted 130 files each time. The focused `DecompilerExamples.*EndToEnd` command ran 12 times: one initial compile error, nine expected report mismatches while bootstrapping/reviewing the golden, and two passing report comparisons. `build.bat decompiler` ran twice (latest CTest phase: 10.35 seconds), `tidy.bat decompiler --check` twice (4.50 and 4.48 seconds, with all 130 files skipped), the clean no-test build once (about 30.2 seconds), and its incremental no-test counterpart once (6.33 seconds). `build.bat all` ran three times: the first 41.5-second attempt lost about 42 seconds to concurrent app-local file locks; the 419.35-second CTest retry and the final 363.40-second CTest run passed. There were no parallel-agent or worktree conflicts. A future improvement would be a build-wrapper option to cap link/app-local parallelism on Windows and clang-tidy support for MSVC module IFC consumers.

## Final Outcome

Implementation, documentation, report baseline, module-local review addendum, and validation are complete. The requested path was absent in this checkout, so its current counterpart was renamed. The local clang-tidy limitation remains: the wrapper skipped all MSVC module consumers. No implementation follow-up is pending.
