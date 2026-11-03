# Task Execution Report: Migration Duplicate Globals Investigation

## Task Statement

Investigate the repeated global variables shown during `dev:extension:real:migration`, including same-name entries and single-element arrays. Determine what the displayed global represents and where its name and type come from, especially the mismatch between `PEx64_UnwindInfo` in the listing and `uint1[1]` in the generated source editor. Assess the likely cause of duplicate names and the proposed `_1`, `_2`, ... disambiguation behavior. This is investigation only: do not modify product code or fix the issue.

The user attached a screenshot showing Global Search for `xda` with 13 results, multiple `$xdatasym` symbols at different addresses, the listing row at `0x140015030` typed `PEx64_UnwindInfo`, and generated `default_0001.h` declarations repeating `extern uint1 xdatasym[1];` for different `Symbols:<id>` entries.

## Execution Timeline

- 2026-11-03 19:34:33 UTC — Started the read-only investigation and created this report. Captured the initial repository status and relevant project paths; unrelated source-materialization changes were already present.
- About 19:35–19:37 UTC — Traced global materialization and listing type display. Read the earlier same-day duplicate-symbol task report, which addressed aliases at the same address.
- About 19:37 UTC — Discovered the live backend and confirmed its startup record reported TRACE logging configuration from `dotenv`. Read-only RPC confirmed the migrated `test_analyzers_integration.exe` project was open and ready.
- About 19:38–19:41 UTC — Queried Global Search, Listing, event history, and datatype details for `Symbols:855`; inspected the matching PDB records and original Ghidra PE datatype implementation; correlated the RPCs with Loki logs and Tempo spans.
- 2026-11-03 19:42:11 UTC — Completed the diagnosis, checked repository whitespace, and finalized this report.

## Implementation Details

- No product code, tests, generated project files, or migration state were modified. This report is the only file created by this task.
- The live `search/global` response contains 13 results: 12 distinct `$xdatasym` symbols at different addresses and one `.xdata` symbol. Each `$xdatasym` has its own `Symbols:<id>` identity and address. The exact listing row at `0x140015030` resolves to `Symbols:855`.
- The source PDB [`test_analyzers_integration.pdb`](../services/analyzers/tests/data/test_analyzers_integration.pdb) contains 12 `S_LDATA32` records named `$xdatasym`. Each record's CodeView type is `0x0020 (unsigned char)`. PDB section header 2 is `.rdata` at RVA `0xC000`; the record at section offset `0x9030` maps to `0x140000000 + 0xC000 + 0x9030 = 0x140015030`. Its 12 records map to the same 12 addresses shown in Global Search. This confirms that the repeated names are separate saved PDB data symbols, not duplicated search results or one symbol repeated by the editor.
- GZF symbol extraction associates a named symbol with the saved `Data` datatype at the same address: [`gzf_entity_extractor.cppm`](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm#L3470) and [`build_record_payload`](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm#L8390). The resulting project event for `Symbols:855` preserves name `$xdatasym`, kind `data`, source `import`, address `0x140015030`, and `data_type=ghidra.type.111`. The ordinary migration promotion preserves that datatype ID: [`project_session.cppm`](../runtime/project/project_session.cppm#L347).
- `type/get` for `ghidra.type.111` reports name `PEx64_UnwindInfo`, kind `unknown`, size `0`, computed size `0`, and an empty declaration. It is in the read-only `types/ghidra/_root/built-in_datatypes.h` binding. The generated type file contains the one-byte fallback alias `using PEx64_UnwindInfo = std::uint8_t;`.
- The original Ghidra type [`PEx64UnwindInfoDataType.java`](`${GHIDRA_SOURCE_DIR}/Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/PEx64UnwindInfoDataType.java`) extends `DynamicDataType` and describes a dynamic structure for PE x86-64 exception `UNWIND_INFO`. [`ImageRuntimeFunctionEntries_X86.java`](`${GHIDRA_SOURCE_DIR}/Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ImageRuntimeFunctionEntries_X86.java`) applies that datatype at each unwind-info address. The first byte at `0x140015030` is `0x01`; the listing result has `byteLength: 0`, so the displayed type name does not mean ReCode has recovered the full variable-length record layout.
- The GZF type normalizer starts built-in types as `unknown` and promotes only recognized class/name families. It does not classify this dynamic PE datatype; the imported descriptor therefore remains size zero: [`gzf_entity_extractor.cppm`](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm#L6712). That is the type mismatch's direct cause.
- Global materialization preserves the datatype ID but derives the declaration size from the descriptor. Since the descriptor is unknown and size zero, the renderer skips it and emits a one-byte fallback array using `max(1, size)`: [`backend_source_rpc.cppm`](../runtime/rpc/service/backend_source_rpc.cppm#L7121), [`text_builder.cppm`](../services/source_materialization/src/text_builder.cppm#L969), and [`type_rendering.cppm`](../services/source_materialization/src/type_rendering.cppm#L1154). Thus `[1]` is a fallback, not a recovered one-element array declaration.
- The name collision is a separate issue. The existing alias merge key is `(address space, address, namespace, name)`, so it only combines aliases for the same storage. These 12 symbols occupy different addresses and correctly remain separate project identities. The earlier same-day task [`duplicate-global-symbol-materialization.md`](2026-11-03_11-32-45_duplicate-global-symbol-materialization.md) addressed same-address aliases; it does not cover distinct addresses that sanitize to the same emitted C++ name. The renderer emits the repeated `xdatasym` spelling without a per-scope uniqueness pass. A future `_1`, `_2`, ... rule should be deterministic and operate on the final emitted identifier (after sanitization), while keeping source-map IDs and generated references aligned.
- The listing entry reports `globalId: Symbols:855`, `symbolName: $xdatasym`, `dataTypeId: ghidra.type.111`, and `dataTypeName: PEx64_UnwindInfo`; the generated header marker also uses `Symbols:855`. This links the listing row and editor declaration to the same imported symbol.

## Problems and Resolutions

- The first `project/status` CLI attempt passed `{}` unquoted. PowerShell treated it as an empty script block, so `rpc-agent.bat` printed usage and exited 1 in under one second. Retrying with `'{}'` succeeded.
- Two broad source searches included nonexistent directory paths and returned exit code 1. The search was narrowed to the actual `services`, `runtime/project`, and `runtime/rpc` paths; this did not affect the diagnosis.
- `llvm-pdbutil dump --section-headers --summary` printed the needed section headers, including `.rdata` RVA `0xC000`, then exited 1 because the PDB has no requested original-image section-header record. The regular PDB section table was sufficient for the address calculation.
- The repository had staged and unstaged changes in source-materialization files at task start, and more unrelated edits plus a separate task report appeared before the final status check. They were left untouched; no patch or generated artifact was written outside this report.
- Loki's storage-stat query for the narrow RPC time range reported zero indexed bytes, while the subsequent exact operation-ID query returned the two expected RPC log records. Tempo traces and the returned log metadata independently confirmed the correlation.

## Validation

- `runtime\\rpc\\rpc-agent.bat discover` — found one live backend. Startup logs reported `RECODE_LOG_LEVEL=TRACE` and component-level TRACE settings from `dotenv`; telemetry was enabled.
- Read-only `project/status` — project state `open`, analysis state `ready`, project name `test_analyzers_integration.exe`.
- Read-only `search/global` for `xda` — 13 total results, including the 12 distinct `$xdatasym` addresses.
- Read-only `listing/resolvePosition` and `listing/range` at `0x140015030` — position `51857`; row `data.Symbols:855`, bytes `01`, `PEx64_UnwindInfo`, symbol `$xdatasym`, `globalId=Symbols:855`, `byteLength=0`.
- Read-only `events/list` and `events/get` for `Symbols:855` — confirmed the stored source name, data-symbol kind, address, imported source, and `ghidra.type.111` association.
- Read-only `type/get` for `ghidra.type.111` — confirmed `unknown` kind and zero size.
- `llvm-pdbutil dump --globals --global-name='$xdatasym' services/analyzers/tests/data/test_analyzers_integration.pdb` — returned 12 `S_LDATA32` entries with CodeView type `unsigned char`; offsets match the 12 Global Search addresses. `llvm-pdbutil dump --section-headers --summary ...` provided the `.rdata` section RVA used above, with the nonzero exit limitation recorded under Problems.
- Tempo traces: Global Search `0d3f19c418fee8530a6be3362cdacafd` completed in about 3.03 ms server-side; Listing `77ed4dea2010733314b3a770e9e81802` completed in about 6.18 ms at the outer RPC and 1.47 ms in `rpc.listing.range`; datatype lookup `04f75df9e27c8c70c7f71e82bef67a64` completed in about 9.26 ms. Loki returned the exact `listing/range` and `type/get` records for their operation IDs.
- `git diff --check` and `git diff --cached --check` — passed; Git emitted only existing LF-to-CRLF working-copy notices.
- No build or tests were run. This was an investigation-only request with no product changes; running project tests would not add evidence to the read-only diagnosis.

## Performance and Process Reflection

- Total wall-clock duration was 7 minutes 38 seconds (19:34:33–19:42:11 UTC). Approximately 7 minutes were spent investigating and reviewing evidence; code-editing time was zero, report creation/update took under 20 seconds, and command/tool wait time was under 30 seconds. Phase estimates are based on the recorded UTC milestones and tool durations, not a stopwatch.
- No builds or tests ran. The PDB inspection command took about 3 seconds combined; individual live RPC calls completed in under one second, and the queried backend handler spans were 1.5–9.3 ms. The focused live project, PDB record, event payload, datatype detail, and generated header provided direct evidence, so a full suite was unnecessary and intentionally skipped.
- The initial invalid PowerShell RPC argument, two invalid search paths, and the PDB's absent optional original-section-header record caused under 5 seconds of retry/diagnostic overhead. No agent delegation, worktree switch, rebase, or source conflict occurred. Other concurrent edits appeared in the shared worktree but were not touched.
- A similar investigation can be faster by starting with the exact address in the generated header, correlating its project symbol event and datatype detail, then checking the matching PDB entry and type-import branch before broad searches.

## Final Outcome

- `$xdatasym` is a PDB local-data symbol on PE unwind metadata. The 12 entries are distinct address-backed records, not one variable repeated at multiple UI locations.
- Listing and generated source diverge because Ghidra's PE datatype is dynamic, while the current GZF datatype normalization materializes it as unknown with zero size. The listing retains the type name; the generated C++ renderer falls back to `uint1[1]`.
- Same-name declarations at different addresses are not handled by the existing same-storage alias merge, and there is no generated-identifier uniqueness pass for this case. Deterministic suffixing after identifier sanitization is the needed follow-up direction.
- No product code or project data was changed. The only task deliverable is this report. No test/build validation or large-binary performance claim is made.