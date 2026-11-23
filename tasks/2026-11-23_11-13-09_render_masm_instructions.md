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

## Implementation Details

Function bodies now come from Listing assembly text in [services/source_materialization/src/masm/masm_materialization.cppm](../services/source_materialization/src/masm/masm_materialization.cppm), not instruction bytes. MASM hexadecimal literal conversion, LOCK/REP prefix normalization, in-body labels, call/global substitution, missing-text diagnostics, and private placeholder rendering are covered by focused tests in [services/source_materialization/tests/masm/masm_materialization_tests.cppm](../services/source_materialization/tests/masm/masm_materialization_tests.cppm).

The indexed capture and per-file symbol resolver live in [runtime/rpc/backend_source_rpc_masm.cppm](../runtime/rpc/backend_source_rpc_masm.cppm). It reads bounded Listing/reference batches, resolves target identities and address-only globals, uses MSVC x64 decorated names, and emits local placeholders when a database target has no linkable identity. Opaque recovered signatures use a valid fallback identity solely for compileability; this does not claim ABI equivalence. Module scope and current limitations are documented in [services/source_materialization/src/masm/README.md](../services/source_materialization/src/masm/README.md).

The manually configured migration project's recode/build/materialized_sources.json selects mode all, includes all headers, excludes .cpp files under functions, and includes .asm files there. The configuration selected 1,307 or 1,309 files depending on whether sidecar regeneration had completed at configure time; the final settled count is expected to be 1,309.

## Problems and Resolutions

- The initial end-to-end pass generated only 184 of 356 function sidecars. Loki recorded rejection because local placeholder names copied the ghidra-key address-space hyphen into an MSVC-style linker identifier. Sanitizing the address-space fragment restored sidecar generation; the settled count reached 356 .asm files for 356 function .cpp files.
- PROC PRIVATE placeholders are needed because private reference stubs repeated across independent translation units otherwise appeared as duplicate linker definitions. Focused unit coverage asserts the directive; the manual MASM compilation accepts the syntax.
- The first successful MASM/C++ compile still failed final linking with 151 unresolved symbols. Opaque pointer return types and imported function targets accounted for part of the set; fallback name mapping and private stubs reduced it to 86. Exact database linker identities are now preferred for matching definitions and references, but unresolved symbols remain.
- A CMake configure began before the queued file regeneration had produced every .asm; it failed to find one sidecar. Re-ran after confirming all 356 companions existed.
- build.bat rpc once failed because active backend processes had loaded DLLs from the build directory. Stopped those task-owned backend processes and the subsequent build succeeded.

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

## Performance and Process Reflection

This investigation-heavy Windows task took about 2 hours from report creation through final validation. Backend/module builds took approximately 20–100 seconds depending on whether CMake had to rescan modules. Four full migration build attempts selected about 1,309 files and spent roughly 4–6 minutes compiling before linking; the last completed C++ and MASM compilation but failed at link. The focused test command took 13.1 seconds including configure, with 0.48 seconds in the test runner. The real migration launch rebuilt the webview and extension in roughly 30–40 seconds. One compiler C1060 occurred during an earlier full build and did not recur on retry. One configure retry was caused by racing source refresh; subsequent runs waited for all 356 companions. An extra validation command was mistyped once and exited immediately without running. No parallel agents or worktree conflicts occurred. The main avoidable delay was refreshing all 1,310 source layouts after backend changes; a future harness should expose a bounded refresh-and-build operation that waits for publication before CMake configuration.

## Final Outcome

Real instruction rendering and complete function-sidecar publication are implemented, and focused MASM tests pass. The final manual migration run compiled selected C++ and MASM files but did not produce the executable because link.exe reported 86 unresolved external symbols. Their identities still need classification and correction; compile/link acceptance and the overall goal remain incomplete. Runtime behavior equivalence remains outside scope. Function bodies no longer use DB; DB remains only for global initializer data and linker directive strings.
