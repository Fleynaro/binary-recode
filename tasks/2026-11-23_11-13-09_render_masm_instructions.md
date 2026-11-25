# Render Real MASM Instructions

## Task Statement

Replace MASM function-body output that currently emits instruction bytes as DB plus disassembly comments with real MASM mnemonics and operands. Resolve calls, global references, and in-function branch targets to MSVC-decorated symbols and labels using the existing listing/reference data. Preserve compilability and validate with focused unit/integration coverage and the manual dev:extension:migration compile/link workflow. Runtime equivalence beyond instruction/symbol rendering is not required.

## Execution Timeline

- 2026-11-23 11:13:09 UTC — Created this report before implementation in the existing paired worktree.
- 2026-11-23 — Replaced instruction-byte emission with decoded listing text, numeric-operand normalization, branch labels, and DB-reference-based symbol substitution.
- 2026-11-23 — Added focused MASM materialization coverage and ran "cmd.exe /d /c build.bat source_materialization --test --gtest_filter=MasmMaterialization.*"; all focused tests passed.
- 2026-11-23 — Ran the requested real dev:extension:migration profile against a migration project whose materialized_sources.json includes all headers, non-function C++ sources, and function .asm files while excluding function .cpp files.
- 2026-11-23 — The first full migration build exposed missing sidecars caused by invalid synthetic reference identifiers. Normalized address-space text and emitted valid private MSVC-shaped fallback names; regenerated the 356 function companions.
- 2026-11-23 — The next build compiled the selected C++ and MASM objects but failed at link with 151 unresolved symbols. Added private local stubs and pointer-return identity recovery; a subsequent run reduced unresolved symbols to 86.
- 2026-11-23 — Added preference for exact database-provided linker identities on referenced function/global definitions. The final manual migration build compiled selected C++ and MASM sources, then stopped at link with 86 unresolved external symbols.
- 2026-11-23 — Re-ran the focused MASM suite after resolver changes and verified the working diff with `git diff --check`.
- 2026-11-23 — Audited actual linker symbols with `dumpbin`. Fixed an enum global that selected the type-name occurrence as its declarator and added the MSVC name back-reference for `app_type`; compared generated MASM against `default.obj`.
- 2026-11-23 — Kept C++ declarations authoritative for intrinsic global spellings such as `wchar_t`, while using catalog types for named aggregates. Added regression coverage for a mis-recovered 16-bit type whose declaration is `wchar_t`.
- 2026-11-23 — Found transient `ulong*` types were encoded as `struct ulong*`; mapped Ghidra `ulong` to MSVC `unsigned long` and added a `__doserrno` function-signature test.
- 2026-11-23 — Repeated the manual full migration build after each mangling milestone. The unresolved-link count progressed 78 → 77 → 73 → 72; selected C++ and MASM files compile, but no executable has linked yet.

## Implementation Details

Function bodies now come from Listing assembly text in [services/source_materialization/src/masm/masm_materialization.cppm](../services/source_materialization/src/masm/masm_materialization.cppm), not instruction bytes. MASM hexadecimal literal conversion, LOCK/REP prefix normalization, in-body labels, call/global substitution, missing-text diagnostics, and private placeholder rendering are covered by focused tests in [services/source_materialization/tests/masm/masm_materialization_tests.cppm](../services/source_materialization/tests/masm/masm_materialization_tests.cppm).

The indexed capture and per-file symbol resolver live in [runtime/rpc/backend_source_rpc_masm.cppm](../runtime/rpc/backend_source_rpc_masm.cppm). It reads bounded Listing/reference batches, resolves target identities and address-only globals, uses MSVC x64 decorated names, and emits local placeholders when a database target has no linkable identity. Opaque recovered signatures use a valid fallback identity solely for compileability; this does not claim ABI equivalence. Module scope and current limitations are documented in [services/source_materialization/src/masm/README.md](../services/source_materialization/src/masm/README.md).

The manually configured migration project's recode/build/materialized_sources.json selects mode all, includes all headers, excludes .cpp files under functions, and includes .asm files there. The configuration selected 1,307 or 1,309 files depending on whether sidecar regeneration had completed at configure time; the final settled count is expected to be 1,309.

The MSVC global mangler now seeds type-name back-references from the qualified global name and consults managed C++ declarations for intrinsic spellings before falling back to canonical type descriptors. This matches `?app_type@acrt@@3W40crt@@A` and `?wide_c_locale_string@acrt@@3PA_WA` in the migration's compiled `default.obj`. Transient `ulong` pointers use MSVC's unsigned-long code, matching the caller and the generated `__doserrno` definition.

## Problems and Resolutions

- The initial end-to-end pass generated only 184 of 356 function sidecars. Loki recorded rejection because local placeholder names copied the ghidra-key address-space hyphen into an MSVC-style linker identifier. Sanitizing the address-space fragment restored sidecar generation; the settled count reached 356 .asm files for 356 function .cpp files.
- PROC PRIVATE placeholders are needed because private reference stubs repeated across independent translation units otherwise appeared as duplicate linker definitions. Focused unit coverage asserts the directive; the manual MASM compilation accepts the syntax.
- The first successful MASM/C++ compile still failed final linking with 151 unresolved symbols. Opaque pointer return types and imported function targets accounted for part of the set; fallback name mapping and private stubs reduced it to 86. Exact database linker identities are now preferred for matching definitions and references, but unresolved symbols remain.
- A CMake configure began before the queued file regeneration had produced every .asm; it failed to find one sidecar. Re-ran after confirming all 356 companions existed.
- build.bat rpc once failed because active backend processes had loaded DLLs from the build directory. Stopped those task-owned backend processes and the subsequent build succeeded.
- A same-name type/global declaration (`::crt::app_type app_type`) initially selected the type occurrence, then encoded the enum without MSVC's name back-reference. `dumpbin /symbols default.obj` exposed the exact mismatch; declaration parsing and type-scope back-reference construction now produce the object's linker name.
- Preferring canonical descriptors alone regressed Ghidra's emitted `wchar_t` spelling. The resolver now uses a parsed intrinsic declaration when available and the type descriptor for named aggregates; both cases have focused coverage.
- The `ulong*` return in `__doserrno` was treated as an aggregate when supplied as a transient spelling. Added the alias mapping and a function-mangler unit test.
- A fresh link-symbol audit shows the remaining failures are mixed: decorated-name mismatches remain (including several engine constructor calls), some address references resolve to `_data` / `_bss` identities with no generated definition, and CRT/type/runtime or synthetic lambda symbols still lack linkable definitions in the selected source set. Therefore valid-looking MSVC decoration alone is not evidence that a reference matches its definition.
- Temporary `/alternatename` approaches were rejected by the user and fully removed, including both cross-signature reconciliation and the previous long-name directive emission. Long decorated identifiers continue to use deterministic short hashes; no linker aliases are emitted.

## Validation

- Passed: `cmd.exe /d /c build.bat source_materialization --test --gtest_filter=MasmMaterialization.*` after final resolver changes (13 focused tests; 0.48 seconds test runtime, 13.1 seconds command wall time including configure).
- Passed: "cmd.exe /d /c build.bat rpc" after resolver changes.
- Passed: "pnpm run dev:extension:migration -- --project-dir C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-aRYqii" in re-vscode; it built the extension/backend and launched the real migration profile.
- Passed: manual refresh configured all 356 function .asm companions; confirmed 356 .asm / 356 .cpp function files.
- Failed earlier: build_materialized_sources.bat configured 1,137 sources and linked with 68 unresolved externals.
- Failed: full migration build with 1,309 selected sources linked with 151 unresolved externals.
- Failed: the next full migration build linked with 86 unresolved externals after fallback and private-stub changes.
- Failed: final `build_materialized_sources.bat` run after exact external-identity preference compiled selected sources but link.exe reported 86 unresolved externals (LNK1120). They include CRT/runtime names, recovered project symbols, and ten shortened `recode_masm_*` aliases. No C1060 occurred on this retry. Full output: `%TEMP%\masm-materialized-build-retry.log`.
- Failed briefly: configure during sidecar refresh omitted a not-yet-written .asm; corrected by waiting for the 356-file count before retrying.
- Passed: `git diff --check` (no whitespace errors).
- Passed: `cmd.exe /d /c build.bat source_materialization --test --gtest_filter=MsvcNameMangler.*` after adding enum back-reference, intrinsic declaration precedence, and transient `ulong` coverage. The final run executed 7 tests successfully (0.06 seconds test runtime; 12.9 seconds command wall time).
- Passed: `cmd.exe /d /c build.bat rpc` after the final mangler edits.
- Passed: `pnpm run dev:extension:migration -- --project-dir "C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-aRYqii"`; republication accepted all 356 functions and completed without failed queue tasks.
- Passed: `dumpbin /symbols default.obj` comparisons confirmed generated references for `app_type` and `wide_c_locale_string`; generated `FUN_140002AD8.asm` now defines `?__doserrno@@YAPEAKXZ`, matching the caller.
- Passed: refreshed all 356 function sidecars after preserving canonical parameter type IDs when the transient recovered signature only supplied parameter spellings; `FUN_140002200.asm` now defines the same `qsort` callback signature requested by its caller (`?qsort@@YAXPEAX_K1P6AH00@Z@Z`). Focused `MsvcNameMangler.*` suite now has 8 passing tests (0.04 seconds test runtime; 14.2 seconds command wall time), and `build.bat rpc` completed successfully.
- Failed: the latest manual `build_materialized_sources.bat` pass compiled every selected C++ and MASM source and failed only at link with 59 unique unresolved symbols (113 linker records), down from 72. It took 291.3 seconds and produced no executable. The latest log is `%TEMP%\masm-materialized-build-after-canonical-params.log`.
- Investigation: unresolved symbols include decorated engine constructors, runtime/CRT functions and data, missing `_data` / `_bss` targets, switch-data symbols, and 11 `recode_masm_*` linker aliases for lambda-like symbols. This confirms remaining failures are not exclusively mangling defects; exact name agreement still needs verification against the linked definitions, while absent data/type/runtime definitions need separate treatment.
- Passed: experimental focused test for cross-signature aliases and `build.bat rpc`; the implementation/test was then removed at the user's request. The corresponding experimental full migration link reduced unresolved symbols from 59 to 43, took 290.8 seconds, and produced no executable. The alias experiment is not part of the final source state.
- Passed: after removing cross-signature aliases, `cmd.exe /d /c build.bat source_materialization --test --gtest_filter=MasmMaterialization.*` passed (0.06 seconds test runtime; about 15.5 seconds command wall time).
- Passed: final `pnpm run dev:extension:migration -- --project-dir "C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-aRYqii"` built the extension/backend and started the real VS Code extension development host using the migration profile. It rebuilt the backend (204 build steps). The backend accepted refresh for all 356 function IDs; the task queue reached zero active/pending/running work and zero failures. All refreshed sidecars were checked to contain no `.drectve` or `alternatename` directives.
- Failed as the requested expected result: final manual `build_materialized_sources.bat` compiled the selected C++ and MASM sources, then link.exe reported exactly 59 unresolved external symbols (LNK1120) and produced no executable. Wall time was 314.1 seconds. Full output is `%TEMP%\masm-materialized-build-no-alternatename.log`.
- Passed: `git diff --check`; source search confirmed no `alternatename` implementation remains in the backend or MASM renderer. A regression test verifies long names are hash-shortened and no linker alias directive is emitted.
- Failed during tool setup: an initial backend build returned Access Denied because the previously launched migration backend (PID 61064) held DLLs open. After stopping that task-owned process, the backend build succeeded. One intermediate PowerShell `rg` invocation misquoted the regex and selected no function IDs; it was corrected by deriving the 356 IDs from their function directories.
- Failed: four successive full `build_materialized_sources.bat` runs compiled selected sources and stopped at link with 78, 77, 73, and 72 unresolved externals respectively. The latest log is `%TEMP%\masm-materialized-build-after-ulong-alias.log`; runs took 287.2, 282.6, 285.7, and 285.1 seconds. No C++ or MASM compiler errors occurred. The latest LNK1120: 72 run did not produce the executable.

## Performance and Process Reflection

This investigation-heavy Windows task took about 5 hours 24 minutes from report creation through final validation (estimate from UTC start and final local time). The last migration profile rebuilt the backend in about 90 seconds (204 steps), and the final materialized target compile/link took 314.1 seconds. Twelve full manual materialized-source builds were run during the task; the final three recorded runs took 290.8 seconds (rejected alias experiment), 553.2 seconds (reconfiguration after rollback), and 314.1 seconds (final no-alias code). Focused MASM tests took about 15.5 seconds command wall time, with 0.22 seconds in the final test runner. The project had 356 function sidecars and about 1,309 selected files. One backend build retry was needed after a task-owned backend held DLLs open; one RPC ID collection attempt failed due command quoting and was immediately corrected. No agent or worktree conflicts occurred. Future iterations should use focused symbol probes before paying for another full migration build.

## Final Outcome

The user's requested cleanup is complete: all `alternatename`/`.drectve` emission was removed, the migration profile was launched, all 356 function sidecars were refreshed, and the final manual build reached the linker with exactly 59 unresolved symbols as expected. The build produced no executable. Remaining unresolved names and runtime behavior are outside this requested stop point. The earlier exact-name fixes for global enum back-references, Windows `wchar_t`, transient `ulong`, and `qsort` remain. Function bodies no longer use DB; DB remains only for global initializer data.
