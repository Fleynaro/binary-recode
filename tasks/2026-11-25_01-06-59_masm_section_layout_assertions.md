# MASM Section Layout Assertions — Execution Report

## Task Statement

Add MASM assembly-time checks to generated original-layout section copies so each global symbol remains at exactly its original offset within its section and section extent cannot silently drift due to an incorrect emitted field width. Prefer MASM macros, following the user's attached design sketch. Then launch the `dev:extension:migration` profile, inspect generated `Headers.asm`, and assemble that file specifically. Assembly must succeed; linker errors are out of scope for this check.

The attached design note proposes a `CHECK_OFFSET` macro based on MASM's `$` location counter and `.ERRNZ`, with assertions at labels and byte ranges and a final section-size assertion. The implementation applies this uniformly to generated data-like section files.

## Execution Timeline

- 2026-11-24 20:06 UTC — Started task and created this report.
- 2026-11-24 20:11 UTC — Inspected the section renderer, focused unit coverage, attached macro proposal, migration profile command, and available disk space (about 13.5 GiB free).
- 2026-11-24 20:12 UTC — Added per-section MASM `CHECK_OFFSET` macro calls before global labels and each emitted storage fragment, plus a final section-size assertion. Verified `ml64` accepts a correct layout and rejects an intentionally incorrect offset (`A2054`, exit 1).
- 2026-11-24 20:13 UTC — Added focused renderer assertions and documented the macro contract in the MASM module README.
- 2026-11-24 20:15 UTC — First focused unit invocation failed one legacy string assertion because the new offset check now appears between an unresolved-reference comment and its address comment. Updated the assertion to cover the new ordering; the next focused run passed.
- 2026-11-24 20:18 UTC — First migration profile completed its build and migration. The first `Headers.asm` assembly exposed MASM-invalid short hex literals such as `Eh`/`C0h` and over-complex long `DB` operand lists. The new assertions also correctly reported the resulting byte-layout drift.
- 2026-11-24 20:20 UTC — Fixed MASM hex literal formatting and added tests for leading-hex-letter literals and assembler-sized byte statements. A profile retry initially failed because the first isolated Extension Host still held the backend executable and DLL open. Verified process identity and stopped only that task-created process tree.
- 2026-11-24 20:25 UTC — Re-ran the migration profile; the generated header still showed that 64-value raw `DB` statements exceeded MASM's statement-complexity limit. Capped comma-separated raw byte lists at 16 values per statement while keeping repeated runs encoded with `DUP`.
- 2026-11-24 20:28 UTC — Focused source-materialization tests passed; the final migration profile built successfully and regenerated `Headers.asm`. Assembled that exact generated file successfully with `ml64 /c` (no linker invocation).

## Implementation Details

The data-section renderer now emits one local `CHECK_OFFSET` macro per generated section. Its `base_label` parameter is the label at the beginning of the copied segment and `expected_offset` is the original section-relative cursor. Checks precede overlay symbols, raw `DB` statements, and symbolic `DD`/`DQ` relocations; a terminal check validates the full section size. Existing address comments remain directly adjacent to their storage directives. To make these checks useful on real files, MASM hex literals now receive a leading zero when their first digit is A–F (including byte values `0Ah`–`0Fh`), and non-repeated byte lists are split into no more than 16 values per `DB` statement. Long repeated sequences continue to use `DUP`. Added focused GTests for the checks, literal syntax, and statement bounds, and updated the MASM renderer README.

Changed files:

- [`data_section_materialization.cppm`](../services/source_materialization/src/masm/data_section_materialization.cppm)
- [`data_section_materialization_tests.cppm`](../services/source_materialization/tests/masm/data_section_materialization_tests.cppm)
- [`README.md`](../services/source_materialization/src/masm/README.md)

## Problems and Resolutions

The MASM expression and macro syntax was uncertain until tested. A temporary valid probe assembled successfully; a second probe with an expected offset one byte too large failed at the `.ERRNZ` line with `A2054`, proving that the check actively rejects drift. Both tiny probe files and objects were removed. The first real `Headers.asm` compile failed on MASM statement complexity (`A2042`) for long byte lists, and those invalid `DB` lines caused subsequent offset assertions to fail. The same output also contained MASM-invalid unsuffixed-leading hex forms such as `Eh`. Prefixing MASM numeric literals as required and capping raw byte-list statements at 16 values fixed both root causes. A separate profile retry hit Windows file locks because the prior isolated profile host remained alive; after verifying its user-data directory and workspace in the process command line, only that task-created process tree was stopped, and the retry succeeded. An attempt to remove the two obsolete temporary migration workspaces created by this task was rejected by the command safety policy; they remain under the system temporary directory. The latest migration project and its Extension Development Host remain open from the final successful profile.

## Validation

Validation results:

- `.\build.bat source_materialization --test` — run 4 times. The first run took 14.1 s and had 1 assertion failure from the changed comment/check ordering (459 of 460 tests passed); after updating the expectation, the next run passed in 5.7 s. After adding literal/statement-bound tests, the third run passed in 21.2 s; after the 16-byte statement fix, the fourth run passed in 15.0 s. The focused target reported `1/1` CTest target passed (all `source_materialization_tests`).
- Temporary `ml64 /nologo /c` macro probe — correct offsets assembled successfully. An intentionally incorrect offset failed with MASM `A2054`, as expected. Each probe took under one second.
- `pnpm run dev:extension:migration` — run 4 times. Run 1 built and launched migration but its generated `Headers.asm` exposed the MASM literal/statement defects. Run 2 exited 1 after 17.5 s because the still-running isolated Extension Host locked `recode-backend.exe` and `abseil_dll.dll`; its exact process tree was closed. Run 3 built and migrated but `Headers.asm` still failed on long raw `DB` statements. Run 4 built and launched the final migration profile successfully. Backend build time was approximately 2–3 minutes on first build and about 2 minutes for later profile retries; no backend compilation errors occurred.
- Final generated `Headers.asm` at `recode/asm/Headers.asm` in the fourth profile's temporary migration project — `ml64 /nologo /c /Fo<temp-object> <Headers.asm>` exited 0 in under one second. The temporary object was removed. No link step was run, so unresolved external symbols were not evaluated.
- The generated file contains the `CHECK_OFFSET` macro and checks through the final `400h` section extent. A prior generated header produced many correct drift diagnostics because malformed `DB` statements were not assembled; after the syntax fix, all assertions passed.

## Performance and Process Reflection

Total wall-clock duration was approximately 22 minutes (20:06–20:29 UTC). Roughly 5 minutes were spent inspecting and editing, about 2 minutes on focused test builds across four runs, under 1 minute on standalone MASM probes and artifact assembly, and about 7 minutes waiting for four migration profile attempts/builds; the remaining time was spent examining generated listing diagnostics and fixing two previously latent MASM syntax constraints. The full backend profile build was appropriate because the requested acceptance check required running the real migration profile against the changed backend. One rerun was lost to the profile process retaining a Windows file lock; a later profile/assembly iteration was needed because the first successful macro checks exposed actual assembler parse failures. No parallel agents or worktree conflicts occurred. A similar task would be faster if the integration fixture's `Headers.asm` were assembled automatically as a separate post-migration validation step, catching MASM syntax regressions before manual profile cycles.

## Final Outcome

The renderer now adds macro-based assembly-time layout checks at symbols and storage boundaries and at the original section end. MASM-invalid short hex forms and overly long byte-list statements were fixed because the required `Headers.asm` acceptance check exposed them. Focused tests pass, the migration profile builds and runs, and the generated `Headers.asm` assembles successfully. Linking was intentionally not attempted; linker resolution is outside this task's validation scope. The latest migration Extension Development Host remains open, while earlier task-created temporary migration workspaces remain disposable temp data.
