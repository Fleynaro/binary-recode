# Default Analyzer GTA5 Oracle Parity

## Task Statement

Enable the full default analyzer set for GTA5 oracle comparison, excluding Aggressive Instruction Finder, Decompiler Parameter ID, and other analyzers excluded by the applicable default profile. Eliminate all mismatches against the GTA5 oracle. Compare every entity type each analyzer produces, including strings from ASCII Strings. Inspect mismatch reports, form hypotheses, add focused small-fixture tests before implementing fixes, and only then run the full GTA5 comparison.

## Execution Timeline

- 2026-10-21 14:20:35 UTC вЂ” Started the goal and created this execution report. Continuing in the existing `analyzer-oracle-min` worktree.
- 2026-10-21 14:27 UTC вЂ” Confirmed the checked-in `default` profile enables 23 analyzers. Added an explicit GTA5 profile that disables only Aggressive Instruction Finder among those enabled by `default`; Decompiler Parameter ID, Call Convention ID, PDB, data archives, and the after-code/after-data searches remain disabled as in `default`.
- 2026-10-21 14:27 UTC вЂ” Confirmed the CLI can compare function metadata/body ranges and complete string inventories; the existing GTA5 report contains functions only, so a matched Ghidra string inventory must be generated for this selected analyzer set.
- 2026-10-21 14:32 UTC вЂ” The focused `build.bat analyzer --test` validation built the analyzer test targets and ran 32 CTest entries in 17.23 seconds. It exposed two failures: a default-enabled Windows Resource Reference test incorrectly assumed the PE-loaded context started with zero references, and a PDB Universal test failure outside this profile. The resource analyzer exits before mutation when disabled, so adjusted that fixture assertion to compare against its pre-run reference count.
- 2026-10-21 14:34 UTC вЂ” Rebuilt the analyzer targets successfully (about 39 seconds) and reran the affected Windows Resource Reference test through CTest; the selected test passed (CTest 2.48 seconds). Built `analyzer_cli` successfully in about 38 seconds.
- 2026-10-21 14:44 UTC вЂ” Ran the matching Ghidra selected-analyzer inventory on the integration PE through `scripts/run_ghidra_python.bat`. It completed analysis and wrote function, string, bookmark, and summary inventories; Ghidra reported 22 enabled analyzers and one unavailable analyzer, Constant Propagation. The wrapper returned exit code 1 after producing the artifacts, with no Python traceback; this remains an environment/wrapper outcome to verify.
- 2026-10-21 14:45вЂ“15:00 UTC вЂ” Started the native selected-profile fixture comparison with cache off. At the latest progress snapshot it had 341 functions, 11,131 instructions, 5,817 references, and one string; these are in-progress counts, not final results. The differential trace grew to about 1.61 GB and the scheduler exceeded 5.1 million trace events while repeating callbacks without growing the instruction/function inventory, so I stopped this run before disk use grew further.
- 2026-10-21 15:01 UTC вЂ” Traced the repeated function mutations at `0x140008F60`: Function ID changes the name to `__chkstk`, and Microsoft Demangler changes it back to `_chkstk`; both changes emit `function_changed` and `function_name_changed`, rescheduling both analyzers. The Ghidra fixture inventory reports `__chkstk` at that entry. This is a concrete event-feedback bug to cover with a focused fixture before changing analyzer behavior.
- 2026-10-21 15:04 UTC вЂ” Compared Java source: `AbstractDemanglerAnalyzer` passes `isPrimary`, `DemangledFunction.applyTo()` preserves it while applying labels, and Function ID's `ApplyFidEntriesCommand` adds labels. Added `PreservesFunctionNameWhenDemanglingSecondarySymbol` first; it failed because the C++ analyzer changed the primary function name from `__chkstk` to `_chkstk` for a secondary symbol.
- 2026-10-21 15:09 UTC вЂ” Changed Microsoft Demangler to add secondary aliases without renaming the function and added an OTel aggregate counter for suppressed secondary-name updates. Updated the module `README.md` and `GHIDRA_PORT.md` with the source-level compatibility rule.
- 2026-10-21 15:11 UTC вЂ” The focused regression passed after the fix. The filtered CTest invocation launched 32 registered test executables and completed in 1.74 seconds.
- 2026-10-21 15:16 UTC вЂ” Rebuilt `analyzer_cli` and reran the full 23-analyzer native profile on `test_analyzers_integration.exe`, with cache disabled, both Ghidra inventories enabled, no detailed event trace, and a 50,000-event safety cap. It completed in 4.103 seconds without reaching the cap. Function oracle: 341/342 exact, no body/no-return mismatches, four call-fixup mismatches, one missing function. String oracle: 16 mismatches. This is the first complete native run for the selected profile; GTA5 remains deferred until these small-fixture deltas are addressed.
- 2026-10-21 15:31 UTC вЂ” Inspected the Ghidra Listing probe for `LocaleNameToLCID`: it contains two analysis-sourced `DATA` references from RIP-relative LEAs into mapped non-executable `.rdata`. This confirms a narrow missing relation, not a general rule that every LEA is a reference. The existing code-target LEA fixture remains the guard against inventing subroutine targets.
- 2026-10-21 15:33 UTC вЂ” Updated `Reference` candidate selection to admit LEAs only when their target resolves to mapped non-executable memory; executable or unresolved targets stay filtered. Added `CreatesReferencedAsciiStringFromLeaDestination` against the small integration PE, including the Ghidra-observed target and exact unpadded 17-byte string extent. The focused new test and existing code-target LEA test passed.
- 2026-10-21 15:34 UTC вЂ” Reran the complete small native profile with the refreshed LEA rule. It completed in 2.026 seconds, but the mismatch totals were unchanged: 341/342 functions, four call-fixup mismatches, one missing function, and 16 strings. Reference still emitted 67 strings and ASCII Strings 255, so target-sensitive LEA classification did not explain the full-profile rows.
- 2026-10-21 15:41 UTC вЂ” Extended the Ghidra Listing probe with CodeUnit class, range, datatype, and definition state. Ghidra reports undefined CodeUnits after the extent-mismatch strings. A stricter native padding check then failed two existing ASCII fixture expectations, so that hypothesis and implementation were rejected and reverted.
- 2026-10-21 15:46 UTC вЂ” Probed Ghidra's incoming source for `Entity`: it is an unowned `LEA RAX,[0x14000c328]` at `0x140002090` with an analysis-sourced DATA reference. Added a focused Reference test that decodes this source first, then verifies the reference and exact seven-byte string; it passed. The full native profile still has no incoming edge there, so the unresolved behavior is instruction discovery/callback reachability in the complete schedule.
- 2026-10-21 (late afternoon UTC; exact command durations are recorded below) вЂ” Added a four-way switch/merge fixture for a pointer stored through an unknown destination. Ghidra's Listing probe showed one common STORE with four DATA references to distinct UTF-16 locale strings; the native constant-propagation merge had discarded the alternatives.
- 2026-10-21 (late afternoon UTC) вЂ” Added a path-candidate side channel for stored references while preserving definite scalar-value intersection at CFG joins. The focused regression failed before the change on three missing references and passed after it.
- 2026-10-21 (late afternoon UTC) вЂ” The full selected native profile matched the small branch-join PE at 8/8 function entries and all analyzer-added strings. A post-fix integration-PE run also matched all 342 functions and all Ghidra analyzer-added strings, with zero function/body/call-fixup and analyzer-string mismatches.
- 2026-10-21 18:37 UTC вЂ” Audited string summary semantics. The integration PE has 356 Ghidra final Listing strings versus 328 native strings: 196 analyzer-added Ghidra strings match exactly, while 160 pre-analysis/import-baseline rows differ (28 absent and 132 with different fields/extents). The current CLI excludes these loader-baseline differences from analyzer-output failure counts, but its aggregate `exact` label needs to expose the literal full-inventory difference more clearly.
- 2026-10-21 18:15вЂ“18:38 UTC вЂ” Started and stopped two matched GTA5 Ghidra attempts before artifact export. The first used the system C: temp directory, had about 1 GB free, and grew PyGhidra to 1.2 GB resident; it was stopped after roughly 18 minutes. The second moved temp/output to F: but was stopped after a few minutes to expand oracle entity coverage before another full analysis. One response-file attempt failed immediately because PowerShell added a UTF-8 BOM; the file was rewritten without it. The interrupted C: temp project is a small closed generated project that remains on disk; no broad cleanup was attempted.
- 2026-10-21 18:40вЂ“18:48 UTC вЂ” Added a native `--native-bookmarks-json` exporter and extended Ghidra bookmark rows with type/comment fields. The first CLI build failed in about 35 seconds because the JSON array iterator did not satisfy random-access sorting and JSON values do not support `++`; changed the staging container to `std::vector` and incremented category counts explicitly. The focused CLI build then passed in about 36 seconds.
- 2026-10-21 18:52 UTC вЂ” Re-ran the matched Ghidra profile on the integration PE with the expanded exporter. Ghidra analysis took 10.88 seconds and the report pipeline took 23.75 seconds; it produced 342 functions, 356 strings, and 127 total bookmarks, including 8 import-time PE Header bookmarks.
- 2026-10-21 18:54 UTC вЂ” Compared bookmark rows after a native full-profile run using the repository FID databases: Ghidra has 90 FID-category rows (89 Function ID Analyzer plus one conflict), native has 59, with 33 Ghidra-only rows and 2 native-only rows. With a temporary copy of the installed Ghidra x64 `.fidbf` set, native has 69 FID rows, with 24 Ghidra-only and 3 native-only. This isolates database coverage from remaining candidate/filter/markup behavior; no GTA5 result is inferred from this fixture.
- 2026-10-21 18:56 UTC вЂ” Added `SkipsMarkupWhenTrustedImportedSymbolExists` before the implementation change. The targeted test failed as expected: native added both a FID alias and bookmark despite an imported symbol, contrary to Ghidra `ApplyFidEntriesCommand`.
- 2026-10-21 18:59 UTC вЂ” Added `function_id_always_apply_labels` (default false), implemented the Ghidra trusted-symbol early return, and added an explicit override test. The focused Function ID module build and both selected tests passed. The earlier red test invocation rebuilt the broad analyzer test graph and ran all 32 CTest registrations with one intended failure; it took about 80 seconds. The module-local green build took about 76 seconds despite only one test executable being selected.
- Pending вЂ” Export row-level inventories for references, defined data, symbols, stack variables, instructions, and analyzer-specific outputs; resolve the remaining Function ID, non-returning, and address-table fixture differences with focused tests; then generate a fresh matched full-profile GTA5 comparison without AIF/DPID.

- 2026-10-21 19:03 UTC вЂ” Extended the Ghidra small-fixture snapshot with program language/compiler/source-language identity. Two export-only failures were found and fixed: the installed PyGhidra proxy lacks `getSourceLanguageIDs()` (13.27 seconds), and the count-delta serializer tried to subtract the compiler string (18.68 seconds). A third wrapper run passed in 17.55 seconds and reported `x86:LE:64:default`, compiler `windows`, and no source-language IDs.
- 2026-10-21 19:06 UTC вЂ” Re-ran the full selected native profile against the freshly generated Ghidra function and string inventories on `test_analyzers_integration.exe`; it completed in 2.70 seconds. Functions were 341 exact with one body/no-return mismatch; analyzer-added strings were exact (196/196), while the separate imported-baseline comparison still reports 160 literal inventory differences (28 missing rows and 132 range/type differences).
- 2026-10-21 19:08 UTC вЂ” Exported and compared bookmark rows. Ghidra/native counts were 90/69 for Function ID, 19/20 for Address Table, and 3/5 for Non-Returning Function. Function ID has 24 Ghidra-only and 3 native-only rows plus multiple comment/match-class differences. Address Table has one Ghidra-only and two native-only starts. The two extra native no-return marks are `0x140008CA8` (`_CxxThrowException`, marked late after Function ID) and external IAT `0x14000C028`; Ghidra has neither bookmark.
- 2026-10-21 19:09 UTC вЂ” Compared the no-return Java implementation with the native port. Ghidra's known analyzer is an early byte analyzer that scans primary symbols on memory additions; it does not subscribe to later `function_name_changed` events. Its external branch sets the external function's no-return flag and returns before bookmark creation. The native port currently adds both behaviors, matching the two observed extra marks. Adding focused regressions before changing the port.
## Implementation Details

- Added [`gta5_default_without_aif.json`](../services/analyzers/tests/cli/gta5_default_without_aif.json), based on the checked-in unbounded GTA5 profile with only `aggressive_instruction_finder` disabled. The profile leaves Decompiler Parameter ID and all other default-disabled analyzers off.
- Updated the CLI profile table in [`README.md`](../services/analyzers/tests/cli/README.md).
- Corrected the Windows Resource Reference disabled-option fixture to preserve and compare the PE loader's pre-existing references instead of asserting that the loaded context is empty.
- Existing CLI comparisons cover function entry/body/no-return/call-fixup metadata and string membership/ranges/types/value previews. The Ghidra runner also exports bookmarks and aggregate listing counts; exact parity for other artifact kinds will be assessed against the available Ghidra export surface rather than inferred from function counts.
- Added a standalone native bookmark inventory option and extended Ghidra bookmark rows with bookmark type and comment. The two row sets can now be compared by address/category/comment without retaining all output payloads in the benchmark summary. The runner also exports before/after entity-family counts, but row-level reference/data/symbol/stack inventories are still pending.
- Matched bookmark rows exposed 33 Ghidra-only and 2 native-only FID entries with the repository databases. A temporary native profile pointed at copies of Ghidra's installed x64 FID files and reduced this to 24 Ghidra-only and 3 native-only rows. Three Ghidra-only function identities still had generated `FUN_...` names on the corresponding native-only Concurrency matches, indicating an unresolved FID candidate/filter divergence.
- Added `function_id_always_apply_labels` (default false) to [`analyzer_types.cppm`](../services/analyzers/shared/src/analyzer_types.cppm), CLI parsing/schema, and [`function_id.cppm`](../services/analyzers/function_id/src/function_id.cppm). Native now suppresses all FID aliases/bookmarks when an imported or user-defined symbol already exists at the function entry, unless the Ghidra-equivalent override is true. Two real-database fixture tests cover default suppression and the explicit override.
- Fixed secondary-symbol handling in [`demangler_microsoft.cppm`](../services/analyzers/demangler_microsoft/src/demangler_microsoft.cppm): the analyzer still stores a demangled alias and can apply supported signatures, but it only changes the function name when the input symbol is primary. This matches Java `DemangledFunction.applyTo()` and stops a Function ID/Demangler name-feedback loop. The regression lives in [`demangler_microsoft_tests.cppm`](../services/analyzers/demangler_microsoft/tests/demangler_microsoft_tests.cppm).
- Corrected [`reference.cppm`](../services/analyzers/reference/src/reference.cppm) so candidate indexing and callback processing share the same target-sensitive LEA rule. Concrete LEA operands into mapped non-executable regions can produce data references and referenced strings; code-target or unresolved LEAs remain suppressed. The rule follows the observed Ghidra Listing behavior from the small fixture and avoids changing `Subroutine References` inputs for the existing executable-target fixture.
- Added small-PE regressions in [`reference_tests.cppm`](../services/analyzers/reference/tests/reference_tests.cppm) for Ghidra-observed LEA-to-string DATA relations at `LocaleNameToLCID` and `Entity`, including their exact unpadded extents. The `Entity` test proves native Reference consumes the edge when its unowned source instruction is present in the Listing.
- Extended [`run_ghidra.py`](../tests/ghidra_analysis_oracle/data/run_ghidra.py) Listing probes with CodeUnit class, inclusive range, datatype, and definition state. It exposed the exact Ghidra Listing facts for padding bytes and confirmed the source instruction and outgoing edge for `Entity`.
- Fixed the branch-join Constant Propagation gap in [`constant_propagation.cppm`](../services/analyzers/constant_propagation/src/constant_propagation.cppm). Definite scalar values still intersect at CFG joins; pointer values known only on separate paths are unioned in a stored-reference candidate side channel and consumed by STORE/reference recovery. Added a four-branch UTF-16 pointer-store fixture and a regression asserting all four DATA references. Updated Constant Propagation module/port/fixture documentation.
- The small-fixture result is narrower than whole-listing equality: the CLI checks all functions and the analyzer-added/changed string set, and reports Ghidra import-baseline rows separately. On the integration PE, analyzer-added strings are 196/196 exact, while full `DefinedStringIterator` inventories differ (native 328, Ghidra 356; 160 baseline rows differ). These baseline rows remain visible as loader/listing compatibility deltas and are not presented as analyzer parity.
- The first completed fixture comparison found one missing `0x140005040` function, four call-fixup mismatches, and 16 string mismatches. The Constant Propagation CFG-join fix and subsequent full-profile fixture run now remove these function/call-fixup/analyzer-added-string deltas (342/342 functions and 196/196 Ghidra-added strings match); full import-baseline strings and other artifact families still differ as documented below.
- String mismatch samples include native ranges one or more bytes longer than Ghidra for ASCII strings such as `Entity`, `Player`, and CRT symbols; Ghidra-only Unicode strings such as `api-ms-`, `ext-ms-`, locale tags, and `CONOUT$`; and one native-only DOS stub string. Baseline/import rows are separated from analyzer deltas and will not be counted as analyzer parity unless the native PE loader is expected to model them.

## Problems and Resolutions

- The shared checkout's GTA5 oracle directory contains the large `functions.json` but no `strings.json`; the selected set includes ASCII Strings, so a string oracle is needed before claiming string parity. The Ghidra runner supports fresh function, string, and bookmark inventories.
- The first focused analyzer-suite run had a PDB Universal test failure in a default-disabled analyzer (`PreservesProviderSeededPlaceholdersWithoutDisassembling`). This task will not change PDB behavior unless evidence shows it affects an enabled analyzer or the parity run.
- The default profile contains 23 enabled analyzers. The exact selected names and Ghidra availability will be recorded from the generated run summary so omitted or unavailable analyzers are visible.
- The first native run did not reach a final summary. Its trace shows an unbounded Function ID/Microsoft Demangler name oscillation (`__chkstk` в†” `_chkstk`) and demonstrates why GTA5 must remain deferred until a small regression proves the scheduler reaches quiescence.
- Ghidra's `ApplyFidEntriesCommand` adds FID names as labels (`createLabel`) rather than directly renaming a function; the current native `FunctionIdAnalyzer::apply_match` both adds a symbol and sets the function name. This port difference is a plausible contributor to the observed conflict and will be checked against the exact fixture behavior before choosing the fix.
- The focused imported-symbol regression confirmed a separate markup difference: native previously added an alias and bookmark over a trusted imported symbol. This was fixed with the default-off Ghidra `Always Apply FID Labels` option. Remaining candidate-count differences, including native-only Concurrency matches, are not explained by that fix and remain under investigation.
- Resolved the event loop at the Microsoft Demangler boundary: the focused test reproduced the Java primary-symbol contract failure, and the analyzer now leaves the function name unchanged for secondary input symbols. The full selected fixture then completed in 4.103 seconds. The independent oracle mismatches listed in Implementation Details remain unresolved.
- Ghidra Java `OperandReferenceAnalyzer.addedCore()` iterates existing Listing references, so the native discrepancy begins earlier than string creation: the native listing lacked Ghidra's `DATA` relation for these static data-target LEAs. The initial broad statement that LEA address expressions are always reference-free was contradicted by the concrete `.rdata` probe; target-sensitive handling narrows the rule, and the executable-target regression passes.
- The first LEA test build had already exposed an AutoAnalysisManager harness constraint: it requires the Constant Propagation prerequisite to be registered even when its option is disabled. The test registers it but leaves it disabled, so the fixture exercises only `Reference` behavior.
- The first string-extent hypothesis incorrectly treated missing native DataObjects as proof that Ghidra would not pad. The new probe showed Ghidra's trailing bytes are undefined CodeUnits and the mismatching string CodeUnit is already defined; the short rows are therefore produced through another Listing path. The stricter padding implementation caused two existing fixture failures and was reverted.
- The target-sensitive LEA tests pass, but the full native profile totals did not change (`Reference`: 67 strings, 621 references, 95 data items). Ghidra's exact `Entity` LEA source is at `0x140002090`, outside any Ghidra function, and native Reference reproduces it only after explicit disassembly. The full-pipeline source/callback gap remains unresolved.
- The detailed first-run trace is a 1.61 GB generated artifact under ignored `build/`. A single-file `Remove-Item` was rejected by execution policy; the artifact remains, and no alternate deletion command was attempted.
- The first full GTA5 Ghidra attempt used C: for its temporary project while only about 1 GB remained free; PyGhidra reached about 1.2 GB resident memory without emitting report files, so the run was stopped to avoid a late save/output failure. The next attempt moved temporary storage and reports to F: (NTFS SSD with about 5.8 GB free). A PowerShell-written UTF-8 response file initially contained a BOM and failed argument parsing before analysis; rewriting without the BOM fixed that setup error. The successful launch was then stopped early to add missing entity-family exports before another full analysis. Neither attempt produced GTA5 oracle results.

## Validation

- `.\build.bat analyzer --test` вЂ” completed its build; CTest ran 32 entries (17.23 seconds) and reported the Windows Resource Reference disabled-option assertion plus one PDB Universal test failure. The latter analyzer is disabled in the requested profile and was not changed.
- `.\build.bat analyzer` вЂ” incremental analyzer build passed (about 39 seconds).
- `.\build.bat analyzer --test --gtest_filter=WindowsResourceReferenceAnalyzerTest.HonorsDisableOption` вЂ” passed; CTest ran the filtered registration across 32 test executables in 2.48 seconds.
- `.\build.bat analyzer_cli` вЂ” passed (about 38 seconds).
- `.\build.bat analyzer --test --gtest_filter=MicrosoftDemanglerAnalyzerTest.PreservesFunctionNameWhenDemanglingSecondarySymbol` вЂ” failed before the production change on the intended assertion (`_chkstk` replaced `__chkstk`), then passed after the change. The post-fix filtered CTest run took 1.74 seconds; dependent build/reconfigure and relinks took about 30 seconds.
- `.\build.bat analyzer_cli` after the production change вЂ” passed; rebuild/reconfigure and relink took about 68 seconds.
- Ghidra integration fixture inventory вЂ” function/string/bookmark artifacts were generated; the summary shows 22 enabled analyzers and unavailable `Constant Propagation`. Pipeline analysis reported 17.36 seconds. The wrapper process returned exit code 1 after writing artifacts; no traceback was captured.
- Native integration fixture comparison вЂ” intentionally stopped after about 14 minutes because the callback feedback loop generated over 5.1 million trace events and a 1.61 GB trace while entity counts stayed flat. The partial progress snapshot had one string discrepancy from `Reference` at the DOS-mode text address; it is not a final mismatch count.
- Bounded native full-profile rerun вЂ” passed in 4.103 seconds with cache off and a 50,000-event guard, writing progress and summary JSON under `build/analyzer_cli_results/gta5_default_without_aif/fixture/native_bounded/`. It completed with 341/342 exact functions, zero body/no-return mismatches, four call-fixup mismatches, one missing function, and 16 string mismatches. No detailed trace was enabled.
- `.\build.bat analyzer --test --gtest_filter=ReferenceAnalyzerTest.CreatesReferencedAsciiStringFromLeaDestination:ReferenceAnalyzerTest.IgnoresReferenceFreeLeaAsSubroutineTarget` вЂ” passed after the target-sensitive `Reference` change. The dependency rebuild/relink and filtered CTest invocation took 45.3 seconds wall time; CTest started 32 registered executables due the existing test layout, selected cases completed successfully, and CTest reported 3.06 seconds total test time.
- Small full-profile native rerun after the LEA change вЂ” completed in 3.916 seconds wall time / 2.026 seconds reported analysis time. It still had 16 string deltas; `Reference` remained at 67 strings, 621 references, and 95 data items, while `ASCII Strings` remained at 255 strings and data items.
- `.\build.bat analyzer --test --gtest_filter=AsciiStringsAnalyzerTest.DoesNotPadWhenUndefinedListingUnitsAreMissing:AsciiStringsAnalyzerTest.ReplacesContainedReferenceStringWithAlignedParent:AsciiStringsAnalyzerTest.FindsUtf16StringUsingGhidraWideCharacterRules:ReferenceAnalyzerTest.CreatesReferencedAsciiStringFromLeaDestination:ReferenceAnalyzerTest.IgnoresReferenceFreeLeaAsSubroutineTarget` вЂ” failed during the overly strict padding experiment: the new ASCII-only case passed, but two existing tests failed because their explicit fixture ranges should pad. The padding implementation and ASCII-only test were reverted. Build/filter wall time was 26.96 seconds; CTest reported 1.19 seconds.
- Ghidra Listing CodeUnit/reference probes вЂ” successful wrapper runs took 23.63, 18.05, and 29.58 seconds wall time. One attempted response-file creation failed in 0.31 seconds because the target directory did not exist; it succeeded after creating the directory. The probes show `undefined` units after extent mismatches and identify Ghidra's `LEA` source at `0x140002090` for `Entity`.
- `.\build.bat analyzer --test --gtest_filter=ReferenceAnalyzerTest.CreatesReferencedAsciiStringFromIntegrationDataReference` вЂ” passed; CTest test time was 0.38 seconds and the incremental build plus filtered invocation took 11.26 seconds wall time.
- Ghidra `run_ghidra.py` on `test_stored_pointer_reference.exe` with the full selected profile вЂ” passed through `scripts/run_ghidra_python.bat`; analysis completed in 8.94 seconds. A Listing probe confirmed four DATA references from the common STORE to its UTF-16 locale targets.
- `.\build.bat constant_propagation --test --gtest_filter=ConstantPropagationAnalyzer.PreservesStoredPointerReferencesAcrossBranchJoin` вЂ” the new regression failed before the implementation with three missing DATA refs, then passed afterward; passing focused invocation took 19.43 seconds.
- `.\build.bat constant_propagation --test` вЂ” first run exposed an older assertion that inferred absence of a computed call from absence of its already-seeded target function. The assertion was corrected to check the call edge itself; the rerun passed all 10 Constant Propagation tests (about 46.4 seconds wall including build; CTest 0.74 seconds).
- `.\build.bat analyzer_cli` after the CP change вЂ” passed; build/reconfigure/relink took about 43.8 seconds.
- Full selected native profile on the branch-join fixture вЂ” completed in about 2.96 seconds wall / 2.03 seconds analysis: 8/8 functions exact and zero analyzer-added string mismatches.
- Full selected native profile on `test_analyzers_integration.exe` after CP fix вЂ” completed in about 2.41 seconds: 342/342 functions exact and zero analyzer-added string mismatches. Full string Listing comparison reports 28 missing native baseline rows and 132 baseline field/extent mismatches (160 literal baseline mismatches total), separately classified from analyzer output.
- GTA5 Ghidra attempts вЂ” first attempt ran about 18 minutes on C: and was stopped before inventory output due low disk headroom; second attempt failed before analysis in 0.57 seconds because of a response-file BOM; third attempt launched with temp/output on F: but was stopped after a few minutes when review showed that remaining entity families were not exported. No GTA5 native run has occurred.
- Trace cleanup вЂ” blocked by execution policy when attempting to remove only the generated trace file; it remains in ignored `build/`.
- GTA5 comparison and the requested per-entity analyzer parity have not yet been completed. Historical function-only reports are not accepted as validation for this profile.
- Native bookmark exporter build вЂ” first attempt failed at compile time on JSON range sorting/count increment and was corrected; the next `analyzer_cli` build passed in about 36 seconds. The native full-profile exporter run passed on the small integration PE in 3.061 seconds with the installed-Ghidra FID files and 3.040 seconds with repository FID files.
- `scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py @F:\analyzer_oracle_gta5_20261021\fixture.args` вЂ” passed; matched Ghidra profile ran 22 analyzers on the integration PE, reported 10.88 seconds automatic analysis and wrote updated function/string/bookmark/entity-count inventories.
- `build.bat analyzer --test --gtest_filter=FunctionIdAnalyzerTest.SkipsMarkupWhenTrustedImportedSymbolExists` вЂ” failed before the FID fix exactly as intended: the imported-name case contained both a FID alias and bookmark. The command built the broad analyzer graph and ran 32 CTest registrations (about 80 seconds wall); unrelated registrations passed.
- `services\analyzers\function_id\build.bat --test --gtest_filter=FunctionIdAnalyzerTest.SkipsMarkupWhenTrustedImportedSymbolExists:FunctionIdAnalyzerTest.AppliesMarkupWhenAlwaysApplyFidLabelsIsEnabled` вЂ” passed both focused cases. The module-local build took about 76 seconds wall due C++ module dependency regeneration; CTest ran the single Function ID executable (0.35 seconds). No full analyzer or backend suite was run.

## Performance and Process Reflection

- Elapsed wall time at this update: approximately 4 hours 39 minutes (start 2026-10-21 14:20:35 UTC; current clock 2026-10-21 18:59:15 UTC).
- Time allocation is approximate: about 12 minutes profile/oracle and CLI capability inspection; about 9 minutes in builds/reconfigure (latest Reference test build 11.26 seconds, ASCII rebuild/filter 26.96 seconds); filtered CTest totals include 17.23, 2.48, 2.03, 1.74, 3.06, 1.19, and 0.38 seconds; Ghidra inventory/Listing runs include 17.36, 23.63, 18.05, and 29.58 seconds wall time. The first native fixture ran about 14 minutes before it was stopped; the corrected native profile took 4.103 seconds, and the post-LEA run took 3.916 seconds. About 13 minutes since the prior report update were spent validating/rejecting the padding theory, extending the Listing probe, and isolating the unowned source LEA.
- `build.bat analyzer --test` ran once and failed two entries. After the selected Windows Resource Reference assertion was corrected, the targeted filtered check ran once and passed. The PDB Universal failure is outside the requested profile; it has not been rerun.
- The Ghidra fixture invocation ran once. It generated complete inventories but returned exit code 1 from the wrapper after artifact output; the exact wrapper cause remains unresolved.
- The native full-profile integration fixture ran three times: the first attempt was stopped after about 14 minutes because of analyzer event oscillation and trace growth; the corrected run completed in 4.103 seconds; the post-LEA run completed in 3.916 seconds but retained the same mismatch totals. The latest focused Reference test for the Ghidra `Entity` edge passed with the source decoded first. No GTA5 run was started. Detailed per-event tracing multiplied the first failed attempt into 1.61 GB; routine comparisons should omit it and use compact oracle summaries.
- No worktree conflicts, parallel-agent activity, or duplicated edits occurred. The task includes one corrected test-only assertion and one production analyzer behavior fix with a regression test.
- A more efficient next cycle is to extract only compact mismatch fields from `summary.json`, group deltas by analyzer/entity, then add one narrow fixture assertion and run a bounded native/Ghidra comparison. Detailed trace collection must be opt-in only for short targeted runs because this fixture produced 1.61 GB in 14 minutes.
- Since 18:37 UTC, CLI inventory builds took about 35 and 36 seconds (one compile failure, then one pass); the matched Ghidra small-PE pipeline took 23.75 seconds; native fixture passes took 3.061 and 3.040 seconds; the red broad analyzer test took about 80 seconds; and the green Function ID focused build took about 76 seconds with 0.35 seconds in CTest. Roughly 10 minutes of the latest 22-minute interval went to C++ module rebuilds; the rest went to row comparison and Ghidra/native FID source inspection. Root `analyzer --test` was more expensive than needed for one Function ID case; future analyzer-specific checks should use the module-local wrapper from the beginning.
- No parallel-agent or worktree conflicts occurred. Costs this period were one Ghidra run stopped for low C: space, one 0.57-second response-file BOM failure before analysis, and one short Ghidra run intentionally stopped to expand entity reporting. These were setup/process issues rather than analyzer code failures.

## Final Outcome

- In progress; no analyzer-parity claim is made yet.
- Completed: explicit 23-analyzer profile without AIF, CLI documentation update, correction of the disabled Windows Resource Reference fixture, and matching Ghidra function/string/bookmark inventory for the small PE fixture (with Constant Propagation unavailable in this Ghidra installation).
- Completed: added and passed a focused FID/Demangler regression and confirmed the selected native profile reaches completion on the small PE. The first complete function/string comparison is available with concrete mismatch evidence.
- Completed since the prior report update: Constant Propagation now preserves path-specific stored-pointer references across a CFG join without weakening definite scalar propagation. The focused regression and all 10 Constant Propagation tests pass. Both small full-profile fixture runs match function inventories and analyzer-added strings.
- Completed in this interval: exact native/Ghidra bookmark row export, a Ghidra Function ID trusted-symbol behavior fix with regression tests, and an explicit `Always Apply FID Labels` setting.
- Still open: full row-level comparison for references, defined data, symbols, stack variables, and other analyzer-specific outputs; Function ID database/candidate/filter differences (including the 24 Ghidra-only/3 native-only rows with Ghidra's installed databases); two extra native non-returning bookmarks and an address-table count difference; integration-fixture import-baseline strings; and a fresh matched GTA5 full-profile run. Overall parity and goal completion are not claimed.

## Progress Update вЂ” 2026-10-22 11:43 UTC

### Execution Timeline

- 11:29 UTC: Revisited the integration PE because the previous native inventory had one fewer address table than Ghidra. An isolated Ghidra probe had already shown that `0x140013960` and `0x14000C1F8` were undefined and had no Listing references. Added a native regression for this concrete false edge; it failed before the fix.
- 11:29вЂ“11:39 UTC: Refined Data Reference source eligibility and event handling. The positive pointer-chain fixture initially failed because its `Reference` prerequisite was disabled in the native test setup; enabling it restored the two expected DATA rows. A later run showed target DataObjects were still missing because the first relocation pass completed before `Reference` created the pointer CodeUnits. The final implementation revisits only relocation cells covered by later `data_added` events.
- 11:39 UTC: The targeted negative and positive Data Reference cases passed. The full Data Reference module suite and the full Create Address Tables module suite passed. Removed the temporary address-specific CTA stderr probes.
- 11:40 UTC: Rebuilt `analyzer_cli` and reran the 23-analyzer profile on the integration PE. The native run completed in 2.49 seconds with 342/342 exact functions, zero body-range differences, 196/196 exact analyzer-created strings, and 19/19 matching Address Table bookmarks.
- About 11:43 UTC: Started a fresh GTA5 Ghidra run with the 22 analyzers available in the installed build. It writes complete function, string, bookmark, and aggregate entity-count inventories, skips per-function decompilation, and is still running at this update.

### Implementation Details

- [`data_reference.cppm`](../services/analyzers/data_reference/src/data_reference.cppm) now ignores relocation cells unless their source bytes are covered by a defined native DataObject. On later `data_added` events it looks up and processes only relocation cells covered by newly defined ranges, keeping the immutable relocation index cached and avoiding another whole-image scan.
- [`data_reference_tests.cppm`](../services/analyzers/data_reference/tests/data_reference_tests.cppm) now verifies both the negative unowned-relocation case and the valid positive pointer-chain case with its `Reference` prerequisite enabled. [`README.md`](../services/analyzers/data_reference/README.md) and [`GHIDRA_PORT.md`](../services/analyzers/data_reference/GHIDRA_PORT.md) document the boundary and the native proxy for Ghidra's Listing source iterator.
- Removed temporary `CTA_C1E8_PROBE` diagnostics from [`create_address_tables.cppm`](../services/analyzers/create_address_tables/src/create_address_tables.cppm). With the false incoming DATA edge gone, native now discovers the Ghidra address table at `0x14000C1E8`; all 19 table bookmark addresses match on the fixture.

### Current Matched Fixture Counts

The following numbers are for `test_analyzers_integration.exe`, not GTA5:

| Entity | Native | Ghidra | Notes |
| --- | ---: | ---: | --- |
| Functions | 342 | 342 | All 342 exact; 0 body-range mismatches |
| Instructions | 11,144 | 11,114 | Native has 30 more Listing instructions |
| Final strings | 328 | 356 | 196 analyzer-created/changed strings match exactly; 160 import/baseline rows differ (28 missing, 132 field/extent mismatches) |
| References | 7,888 | 5,524 | Aggregate-only comparison; the models classify reference kinds differently |
| Defined data items | 1,047 | 2,678 | Aggregate-only comparison; Ghidra has loader Listing types absent from the native data model |
| Symbols | 98 | 2,778 | Aggregate-only comparison; SymbolTable includes Ghidra default/dynamic/import symbols |
| Address tables | 19 | 19 | Bookmark addresses match exactly after the Data Reference fix |
| Bookmarks | 88 | 127 | Ghidra includes 8 PE Header import bookmarks and separates 90 FID-category rows; native has 59 Function ID rows |
| Stack variables | 845 | 727 | Aggregate-only comparison |
| External entries | 71 | 71 | Counts match |
| Embedded media | 5 | 5 | Counts match |
| Non-returning bookmarks | 3 | 3 | Counts match |
| Windows resource bookmarks | 2 | 2 | Counts match |

These fixture counts do not establish GTA5 parity. The installed Ghidra run exposes 22 analyzers because it has no separate `Constant Propagation` analyzer; the native profile enables 23 and excludes AIF, Decompiler Parameter ID, and the other analyzers disabled in the default profile.

### Problems and Resolutions

- The relocation index was previously treated as proof that every relocation source was a Listing data reference. Ghidra's isolated Listing probe disproved that assumption at `0x140013960 -> 0x14000C1F8`. Native now requires source DataObject ownership.
- A one-time scan cannot assume source data already exists: the `Reference` prerequisite can materialize pointer data after that scan. The fix rechecks only newly defined data ranges on callbacks, and the positive pointer-chain regression guards against losing valid rows.
- Several intermediate focused runs failed while refining this behavior. The first strict gate suppressed a valid test because the test disabled `Reference`; enabling the prerequisite exposed the later-callback omission; temporary diagnostics then confirmed relocation entries at `0x140002048`, `0x140002050`, `0x140002058`, and `0x140002060`. The final targeted-range replay resolved both cases.
- F: had only about 45 MB free while C: had about 41 GB free, so the GTA5 Ghidra output and temp project use the ignored worktree build directory on C:. Java emitted upstream deprecation warnings; no analysis failure had been reported by 11:43 UTC.

### Validation

- `services\analyzers\data_reference\build.bat --test --gtest_filter=DataReferenceAnalyzerTest.DoesNotFollowUnownedRelocationCell:AnalyzerPipelineTest.FollowsDataSectionPointers` вЂ” final run passed; 13.55 seconds wall, 0.53 seconds CTest.
- `services\analyzers\data_reference\build.bat --test` вЂ” passed the complete Data Reference module suite; 3.76 seconds wall, 0.96 seconds CTest.
- `services\analyzers\create_address_tables\build.bat --test` вЂ” passed the complete Create Address Tables suite; about 73.7 seconds wall including CMake/vcpkg and shared-module regeneration, 4.19 seconds CTest.
- `build.bat analyzer_cli` вЂ” passed in about 70 seconds wall after shared C++ module graph regeneration.
- Full selected native profile on `test_analyzers_integration.exe` вЂ” passed in 2.49 seconds with cache and telemetry disabled. Oracle: 342/342 functions exact, 0 missing, 0 body-range/no-return/call-fixup mismatches. String analyzer delta: 196/196 exact; literal final string baseline remains different. Native and Ghidra Address Table bookmark sets: 19/19 exact.
- Fresh GTA5 Ghidra inventory вЂ” launched through `scripts\run_ghidra_python.bat` around 11:43 UTC with the matching available analyzer set, `--max-functions 0`, all requested entity-count exports, and `--skip-function-reports`. Still active; no GTA5 counts or mismatch totals are available yet.
- No full project tests were run; they are outside the currently established focused validation boundary. No commit was made.

### Performance and Process Reflection

- Total elapsed wall time since task start is about 21 hours 23 minutes at 2026-10-22 11:43:42 UTC. This includes long inactive periods between work sessions; it is not 21 hours of continuous execution.
- Latest 14-minute work interval: roughly 5 minutes of source/oracle investigation; five failed red-test iterations took 20.0, 22.7, 28.6, about 50.3, and 11.7 seconds; the final focused regression took 13.55 seconds; the Data Reference suite took 3.76 seconds; the Address Table suite took about 73.7 seconds; the CLI build took about 70 seconds; and the full native fixture pass took 2.49 seconds. Durations come from command-runner wall times; the 50.3- and 73.7-second values sum yielded command sessions.
- Build time dominated test time because module-local wrappers reconfigured the shared CMake graph and regenerated many C++ module dependencies. CTest itself took 0.53вЂ“4.19 seconds. One CTA module suite run was sufficient and was not repeated.
- No parallel-agent or worktree conflicts occurred. The fresh Ghidra run uses C: because F: is nearly full; it avoids the earlier disk-headroom failure. The next cycle should collect that run's final files, then run native GTA5 with the exact profile and compare functions, strings, bookmarks, and available entity inventories before choosing the next fix.

### Final Outcome

- Completed on the integration fixture: false unowned-relocation reference removed; valid pointer-chain behavior preserved; 19/19 address tables match; 342/342 functions and all body ranges match; 196/196 analyzer-created strings match.
- Still in progress: the fresh matched GTA5 Ghidra inventory and native GTA5 run; GTA5 function/body/string totals; Function ID and string-baseline deltas; row-level parity for references, data, symbols, stack variables, and analyzer-specific output entities. No overall parity claim is made.
### Progress Update вЂ” 2026-10-22 12:02 UTC

- Added one narrower Data Reference ownership case while the GTA5 oracle run is active: a native `DataObject` typed `undefined` or `undefined*` is only a placeholder and must not make its relocation bytes eligible as a Ghidra Listing source. The negative regression now explicitly supplies such a placeholder. This follow-up has not yet been built or run; its test-first red check and green verification remain pending.
- Fresh GTA5 Ghidra analysis remains CPU-active after about 20 minutes. The process working set has fluctuated between roughly 1.0 and 3.2 GB; at this update it is about 2.7 GB. It has not emitted errors, but the wrapper exports the inventories only after `project.analyze()` returns, so no GTA5 entity counts are available yet.
- The full native GTA5 profile is deliberately not running concurrently, to avoid unnecessary memory contention. It will use the staged x64 Function ID databases and Ghidra x86 pattern directory after the oracle artifacts are ready.
- The recent focused integration-PE result remains 342/342 exact functions and zero body-range mismatches; it is explicitly a fixture result and is not evidence about GTA5.
### Progress Update вЂ” 2026-10-22 12:15 UTC

#### GTA5 Ghidra oracle completed

- The paired Ghidra run completed successfully through `scripts\run_ghidra_python.bat`. `project.analyze()` took 1,447.62 seconds (24m 7.62s); collecting 157,146 function rows, relationships, and the complete JSON inventory took another 191.21 seconds (3m 11.21s). No per-function decompiler reports were generated.
- Oracle entity inventory after analysis: 157,146 local functions (85,231 before analysis, net +71,915), 6,381,692 instructions, 24,972 strings (436 before, net +24,536), 2,907,847 references (171,544 before, net +2,736,303), 545,534 defined-data objects (294,286 before, net +251,248), 809,185 symbols (98,710 before, net +710,475), and 418,187 stack variables.
- Ghidra also reports 13,634 Address Table bookmarks, 22,110 bookmarks total, 1 external entry point, 5 embedded-media marks, 9 non-returning marks, and 2 Windows-resource marks. These are oracle totals; native matching has not completed.
- The selected installed Ghidra build exposed 22 requested/default-enabled analyzer names; it does not expose a separate Constant Propagation analyzer. The native config enables 23 analyzers, including its Constant Propagation port, and excludes AIF, Decompiler Parameter ID, and profile-disabled analyzers. Both runs use the same executable, FID databases copied from this Ghidra installation, and x86 pattern directory.

#### Placeholder regression and native run

- Proved the `undefined*` source-ownership regression in test-first order. Temporarily removing the guard made `DataReferenceAnalyzerTest.DoesNotFollowUnownedRelocationCell` fail with both the invented DATA relation and pointer data at the target; restoring the guard made the test pass. The full Data Reference module test then passed.
- Rebuilt `analyzer_cli` successfully after the source change. The build took about 54 seconds and produced existing MSVC DLL-interface/conversion warnings; no build errors.
- Started native GTA5 with the completed Ghidra function and string oracles, the matched native config, progress/summary/bookmark exports, telemetry and dashboard disabled, and the default 50-minute watchdog. At the 12:15 UTC snapshot it was 71 seconds into `Disassemble Entry Points`, with 85,231 pre-existing functions, 1,837,681 decoded instructions, and zero oracle errors so far. No final native entity counts or GTA5 mismatch totals are available yet.
### Native GTA5 Mid-Run Snapshot вЂ” 2026-10-22 12:20 UTC

- At 12:19:38 UTC, native analysis was 5.4 minutes into `Constant Propagation`: 20,990 of 148,596 functions visited. Current context held 148,597 functions, 6,195,284 instructions, 2,436,245 references, 85,309 data objects, and zero strings so far. The ASCII Strings analyzer had not run yet.
- The realtime oracle had recorded one confirmed unexpected native entry, `0x1407C79E1`, attributed to `Shared Return Calls`; the Ghidra functions inventory has no entry at that address. This is a live discrepancy to investigate after the run, not yet a completed fix. The current event history attributes it to a function-scope backward jump at `0x1407C79F6`.
- The progress snapshot also contained 4 body-range mismatch functions, 2 call-fixup mismatch functions, and 8,550 missing-or-pending functions while analysis was still active. At least one body mismatch (`0x14069A0B0`) was explicitly pending reconciliation after `Decompiler Switch Analysis`; these live counters must not be reported as final mismatches.
- Completed native analyzer deltas at this point included +3,107 functions and +6,187,555 instructions from `Disassemble Entry Points`, +50,416 functions from `Shared Return Calls`, +9,847 functions from `Subroutine References`, and +28 functions / +64 instructions from `Function Start Search`. These are scheduler deltas, not disjoint semantic categories (later analyzers can change entities created earlier).
- The run continues under its 50-minute per-pass watchdog with `--allowed-errors` set to the maximum unsigned value so detected oracle differences are recorded without prematurely stopping the profile.### Progress Update - 2026-10-22 17:29 UTC

#### Matched GTA5 totals and discrepancy counts

- The matched input is the same GTA5 executable hash in both runs. The profile uses the 22 analyzer names available in installed Ghidra 12.1.3; native also counts its Constant Propagation port. AIF and Decompiler Parameter ID are disabled.
- Final functions: native 148,931; Ghidra 157,146; net native deficit 8,215. The function differential index contains 8,678 discrepant entries: 8,427 Ghidra-only, 212 native-only, and 39 shared-address records with other differences.
- Body ranges differ for 27 functions. The same 27 rows also have a different instruction count. Eleven other function records have different thunk status. The remaining shared-address category is not yet revalidated against the raw diff rows.
- Final Listing instruction counts are 6,288,363 native and 6,381,692 Ghidra.
- Final defined-string counts are 24,589 native and 24,972 Ghidra, a net difference of 383. The analyzer-output comparison finds 389 differences: 377 expected added strings are missing or differ in fields, and 12 strings are native-only. The broader final inventory also includes baseline/import rows, so its row-difference totals are separate.
- Other final totals: stack variables 410,095 native / 418,187 Ghidra; bookmarks 14,266 / 22,110; address tables 13,855 / 13,634; references 4,057,086 / 2,907,847; data objects 296,139 / 545,534; symbols 452 / 809,185. References, data, and symbols are not one-to-one comparable inventories because the implementations include different reference categories and baseline objects.
- The native function report is at [functions/index.md](../build/analyzer_cli_results/gta5_default_without_aif/matched_20261022/native_diagnostics/functions/index.md); the string report is at [strings/index.md](../build/analyzer_cli_results/gta5_default_without_aif/matched_20261022/native_diagnostics/strings/index.md).

#### Evidence about missing functions and body ranges

- Of the 8,427 Ghidra-only entries, 8,423 are in executable memory. Native has no instruction at the entry for 8,010, although standalone decoding succeeds there. All 8,427 have zero native incoming CALL references; Ghidra records at least one caller for 5,846 of them. This is a narrowing signal, not a proven cause.
- Native analyzer function deltas were +50,472 for Shared Return Calls, +10,124 for Subroutine References, +3,107 for Disassemble Entry Points, +28 for Function Start Search, and -31 for Non-Returning Functions - Discovered. These are ordered mutations, not disjoint attribution of the final missing set.
- For 0x1400066B0, the native body initially matched the Ghidra range [0x1400066B0-0x140006B94]. A later Non-Returning Functions - Discovered mutation removed byte 0x140006B78, producing the final two-range body. This confirms an analyzer mutation associated with one body discrepancy, but is not a fix or evidence that the other 26 share this cause.

#### Ghidra trace setup and fixture check

- Installed Ghidra 12.1.3 is PUBLIC and lacks AnalyzerTelemetry.configureDifferentialTrace; an attempted small run with that option failed in about 13 seconds before analysis.
- The version-matched source worktree is C:\RE\wt\ghidra-sra-trace-1213. It was prepared with gradlew projects (42s), :Utility:jar :LaunchSupport:jar (38s), and prepDev (2m50s). The first dev-mode launch then lacked ghidra.pyghidra.
- Follow-up targeted builds succeeded: :Project:jar (21s), :SoftwareModeling:jar :BytePatterns:jar (34s), :Docking:jar :FileSystem:jar :Graph:jar :Emulation:jar (33s), :DB:jar (30s), and :Decompiler:jar (63s). Initial fixture retries exposed missing runtime modules or incomplete dev initialization; the DB filter initialization failure was resolved after building the DB runtime jar.
- Final version-matched smoke command succeeded through the required wrapper in 26.98s total, with Ghidra analysis itself taking 1.33s and analyzing the integration fixture's 342 functions: scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --input services\analyzers\tests\data\test_analyzers_integration.exe --analyzers "Disassemble Entry Points,Function Start Search,Shared Return Calls,Subroutine References" --analysis-only.
- No Ghidra analyzer differential trace was captured by this smoke run. Tempo search for service.name = "ghidra-analyzer-fixture" returned no traces, so instrumentation export is not yet verified. No GTA5 re-run was performed in this update.

### Problems and Resolutions

- The installed PUBLIC build is version-matched but lacks source-branch trace APIs. Retrying with the source DEV worktree initially failed on missing build outputs and RMI filter initialization. Building specific Java module jars advanced launch to a successful fixture analysis; no code-level fix was made as part of this environment setup.
- A Gradle invocation from the nested Ghidra directory failed immediately because gradlew.bat is at the worktree root. Re-running from the root succeeded in 21 seconds.
- The source fixture proves only that version-matched Ghidra DEV starts and runs the selected four analyzers. It does not prove that the OTel collector receives events or that GTA5 runtime comparison is available.

### Validation

- Native GTA5 full-profile run: completed in 653,532 ms (10m 53.532s). Differential-diagnostics run: completed in 704,110 ms (11m 44.110s), with identical final entity counts. Phase caching was disabled.
- Ghidra GTA5 oracle: project.analyze() took 1,447.62s (24m 7.62s); total pipeline through artifact generation took 1,754.10s (29m 14.10s).
- Successful Ghidra source fixture smoke run: 26.98s total, 1.33s analysis, 342 local functions, analysis-only output.
- No C++ source changed and no C++ tests or build were run in this update. Focused C++ validation from the prior Data Reference fix is documented above.

### Performance and Process Reflection

- This continuation segment took approximately 15m 39s wall time (17:14:07-17:29:46 UTC, estimated from tool timestamps). Around 3m was spent waiting for targeted Gradle builds; the remainder went to inspecting differential outputs, tracing one native body mutation, and diagnosing version-matched Ghidra startup.
- The source setup encountered several fast failures caused by missing module jars, then one successful small smoke run. The root cause of those attempts was dev-mode classpath completeness, not analyzer logic. The next diagnostic should first prove trace export on the fixture before any GTA5 instrumentation run.
- No parallel agents or worktree conflicts occurred. No full backend test suite or expensive project-wide build was run.

### Final Outcome

- Current GTA5 totals and exact function/body/string discrepancy counts are recorded for the ongoing task. One body mismatch has a confirmed native mutation sequence involving Non-Returning Functions - Discovered; the mass of missing functions still lacks a proven root cause.
- No analyzer behavior changed in this update. Continue with focused analyzer and fixture work, compare against original Ghidra behavior, and retain the current full GTA5 artifacts as the baseline.
### Progress Update - 2026-10-22 17:44:03 UTC

- Built the version-matched Ghidra modules required by the enabled profile: MicrosoftCodeAnalyzer, MicrosoftDemangler, FunctionID, DecompilerDependent, PDB, and x86. Command: gradlew.bat :MicrosoftCodeAnalyzer:jar :MicrosoftDemangler:jar :FunctionID:jar :DecompilerDependent:jar :PDB:jar :x86:jar --console=plain --no-daemon. Result: BUILD SUCCESSFUL in 42s (70 tasks, 20 executed).
- Started one source-instrumented GTA5 Ghidra analysis with the matched 22 analyzer names, AIF and Decompiler Parameter ID excluded, analysis-only export, TRACE-level analyzer telemetry, and Shared Return address probes for target 0x140001432 and source 0x143149C73. Command is the run_ghidra_python.bat invocation from the current turn; the unified exec session is still running. No progress or result is claimed yet.

### Progress Update - 2026-10-22 17:50 UTC

- The source-instrumented GTA5 Ghidra run is still active (Python process started 17:43:29 UTC; no terminal output/result yet). It has reached `Call-Fixup Installer` callbacks in Loki; an early sample records a function count rising from about 138,743 to 138,752. This is live stage evidence, not a final count.
- Ghidra application.log records `NoClassDefFoundError: mdemangler/MDException` while constructing `MicrosoftDemanglerAnalyzer`. `AutoAnalysisManager` continued to invoke other analyzers, but this analyzer is not validly covered in this run. The missing runtime dependency belongs to the separate `MicrosoftDmang` module; the class is present in its Java sources but its module jar was not among the jars built. Rebuild that module before accepting any Microsoft Demangler result or rerunning a complete profile.
- Ghidra application.log also records `PngDataType` invalid PNG data at `0x141D20378`; treat as an input-data warning unless its analyzer outcome proves material.
- OTel export is now confirmed for this GTA5 run: Loki has the `ghidra-gta5-default-diff` stream, and Tempo returns a partial active trace with 4,738 spans. The root analysis trace has not finished, so these spans cannot yet be used as a final per-analyzer timing table. Loki contains enough analyzer lifecycle records to inspect stage transitions; avoid broad repeated scans while the run is active.
- The full command used `scripts\\run_ghidra_python.bat tests\\ghidra_analysis_oracle\\data\\run_ghidra.py --input C:\\Users\\Fleynaro\\Downloads\\GTA5.exe --analyzers "ASCII Strings,Call-Fixup Installer,Condense Filler Bytes,Create Address Tables,Data Reference,Decompiler Switch Analysis,Demangler Microsoft,Disassemble Entry Points,Embedded Media,External Entry References,Function ID,Function Start Search,Non-Returning Functions - Discovered,Non-Returning Functions - Known,Reference,Scalar Operand References,Shared Return Calls,Stack,Subroutine References,WindowsPE x86 Propagate External Parameters,WindowsResourceReference,x86 Constant Reference Analyzer" --analysis-only`, with analyzer TRACE and address-scoped Shared Return probes enabled.
### Progress Update - 2026-10-22 17:56 UTC

- Parsed the 608 MB native differential trace against the 27 final body-range mismatch addresses. There is an explicit function_body_changed trace event for 25 of them: Shared Return Calls 11, Disassemble Entry Points 4, Non-Returning Functions - Discovered 4, Subroutine References 3, and Decompiler Switch Analysis 3. Two mismatched entries (0x140A60584 and 0x14101F423) have no explicit body-changed event for their own entry in the trace. These counts identify the last directly recorded body edit, not the ultimate algorithmic root cause; later unrelated metadata mutations preserve the body state.
- The exact Native mutation for 0x1400066B0 changed the body from the full [0x1400066B0-0x140006B94] range to [0x1400066B0-0x140006B77, 0x140006B79-0x140006B94] during Non-Returning Functions - Discovered. This one-byte carve is confirmed, but no fixture reproducing it or cause beyond the analyzer callback is established yet.
- The profile mapping needs care: the native profile enables both constant_propagation and x86_constant_reference, while the matched Ghidra list contains the single x86 Constant Reference Analyzer. Source review confirms Ghidra's X86Analyzer extends ConstantPropagationAnalyzer and adds x86-specific LEA handling. These two native modules correspond to one composite Ghidra analyzer; do not interpret the names as an unmatched extra Ghidra stage.
- No C++ behavior was changed in this segment. The source-instrumented Ghidra run remains active and has not reached Shared Return Calls target 0x140001432 in the available address-scoped log output.
\n\n### Progress Update вЂ” 2026-10-22 18:42 UTC\n\n#### Focused Ghidra probes on the missing-function chain\n\n- Confirmed by an import-only probe that x141419B17 does not exist in the PE import Listing; the full matched oracle later identifies it as a one-instruction thunk to x14178F03E. This excludes loader-created function metadata as the source of this mismatch.\n- Scanned executable bytes for direct relative branches and reconstructed one exact tail-jump chain: x143AC5D7B -> 0x143AF75E1, then the instruction at x143AF75E9 -> 0x141419B1F -> 0x141790EF9. The first two source addresses are outside all Ghidra function bodies in the final unctions.json; they therefore explain why ordinary call-relationship reports do not expose this path. No direct branch or full-width pointer to x143AC5D7B was found in the executable scan, so its discovery source remains unknown.\n- The Ghidra per-function reports show the later portion as a thunk chain: x141419B1F is a thunk to x141790EF9; x141419B90 and x141419B17 are further thunks in the adjacent helper cluster. Native has no Listing instructions or references at these starts in the final differential.\n- Ran the installed Ghidra with only Function Start Search, plus Listing probes for eight chain addresses. It completed analysis in 38.84 seconds and produced 85,257 local functions from 85,231 imported functions. Every probed chain address remained an undefined data unit with no instruction, function owner, or reference. This rules out Function Start Search as the sole creator for this chain; it does not rule out a later delayed FSS action in the full profile.\n- A separate Disassemble Entry Points-only GTA5 probe is currently running with the same address probes. Its result will establish whether that stage first materializes the unowned source instructions.\n\n#### Tooling and validation notes\n\n- The source-instrumented Ghidra run from earlier has finished, but it is not a matched result: its missing mdemangler/MDException and decompile.exe prevented valid Microsoft Demangler and Decompiler Switch coverage. Its 1,561.21-second analysis-only runtime is kept as diagnostic evidence only.\n- No native C++ implementation or test changed in this update. The next code change still requires a small fixture that reproduces a source-creation or callback-scope discrepancy before applying a GTA5 fix.\n- Three initial commands failed before analysis because PowerShell/cmd argument forwarding split the comma-separated Listing probe, and Windows PowerShell 5.1 did not support utf8NoBOM. The response-file workaround now works. One owner-index script also had a transient Python syntax typo; it was corrected before the JSON scan.\n
### Progress Update - 2026-10-22 18:45 UTC

- The Disassemble Entry Points-only GTA5 probe completed in 237.76 seconds, analyzing 88,338 local functions. Its eight Listing probes all remained undefined DataDB bytes with no instruction, function owner, or incoming/outgoing reference. Together with the earlier Function Start Search-only result, neither analyzer alone creates the observed missing-wrapper chain.
- This remains source attribution work; no native implementation or test changed. The next bounded experiment uses the matched five-analyzer foundation (Disassemble Entry Points, Function Start Search, Reference, Subroutine References, Shared Return Calls) with the same probes to establish whether their event interaction creates any of the chain.
- Validation command: scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py @build\analyzer_cli_results\gta5_default_without_aif\matched_20261022\native_diagnostics\ghidra_dsep_probe.rsp; result: success, analysis-only, 237.76 seconds. No C++ build or test was relevant because no C++ code changed.
- This targeted run is expensive relative to a fixture, but it isolates a complete analyzer stage and avoids another full 22-analyzer GTA5 pass. If the combined probe still leaves all addresses undefined, further single-analyzer reruns will stop; effort will shift to evidence from the already completed matched profile and local fixtures.
### Progress Update - 2026-10-22 18:54 UTC

- The combined five-analyzer Ghidra probe (Disassemble Entry Points, Function Start Search, Reference, Subroutine References, Shared Return Calls) completed successfully in 311.62 seconds and analyzed 148,588 local functions. All eight probes on the observed missing-wrapper chain still had no instruction, owner function, or incoming/outgoing reference. The chain is therefore not created by interaction among this foundation alone.
- The higher-likelihood next source for both these code candidates and the outstanding string extents is a later address/reference producer. A bounded GTA5 probe is prepared for the same foundation plus Create Address Tables, Data Reference, Scalar Operand References, x86 Constant Reference Analyzer, and ASCII Strings. It probes each byte of the known SG_FAILED_ON_QUIT string and the eight chain addresses. The point is to determine whether those stages materialize an interior reference that suppresses Ghidra Reference string creation and lets ASCII Strings add the padded extent.
- No C++ implementation or test changed; no analyzer correctness claim is made from these Listing probes alone. The five-analyzer analysis-only run used the repository PyGhidra wrapper and completed without errors; no native build/test was applicable.
- The first two single-analyzer experiments plus this combined run cost 38.84s, 237.76s, and 311.62s of Ghidra analysis respectively. The combined run replaces further isolated FSS/DSEP retries; the next one is selected to answer a concrete reference-source question and will not be repeated without new evidence.
### Progress Update - 2026-10-22 19:08 UTC

#### Address/reference probe outcome

- The five-analyzer foundation probe finished in 311.62 seconds and left all eight selected function-chain addresses undefined and unreferenced.
- A second probe was started with that foundation plus Create Address Tables, Data Reference, Scalar Operand References, x86 Constant Reference Analyzer, and ASCII Strings. It included each byte from 0x14183C9F8 through 0x14183CA0B to collect Ghidra incoming-reference and Listing facts for the SG_FAILED_ON_QUIT extent.
- The second probe was manually stopped after approximately 14m24s without progress output or its final JSON. The Python process had reached 4.46 GiB working set and 19.2 CPU-minutes. This is an incomplete diagnostic run, not an analyzer failure; no claims are based on it. The next step is to prefer bounded fixture evidence and existing traces over another large GTA5 oracle rerun.
- A broad recursive rg command that included build artifacts was also manually interrupted after about 15 seconds once it had printed the needed hits; it was scanning the 608 MB native trace. No source files were affected.

#### Confirmed body-range mutation and test-first hypothesis

- The existing native dossier for 0x1400066B0 records a matching initial provider range [0x1400066B0-0x140006B94], then a Non-Returning Functions - Discovered mutation to [0x1400066B0-0x140006B77, 0x140006B79-0x140006B94]. The only dropped byte is 0x140006B78.
- The Ghidra function report shows a six-byte indirect CALL at 0x140006B72, with the next instruction beginning at 0x140006B79. Ghidra's FindNoReturnFunctionsAnalyzer.findRepairLocations() asks the instruction for its fall-through at 0x140006B78; because no instruction begins there, it puts the address in clearDataSet, whose code only clears bad bookmarks. It does not clear a byte from the existing function body. The native implementation calls rebuild_function_body() after changing call flow, which reconstructs body ranges solely from reachable instruction byte spans and drops that unowned gap byte.
- This gives a focused, testable hypothesis for one of the 27 body-range mismatches: the native recomputation shrinks an existing provider body across a one-byte non-instruction gap, while the Java repair path preserves the provider body when the fall-through has no instruction. It is not yet fixed. A small fixture that creates the same gap and no-return repair state is required before any implementation change.
- No C++ source or tests changed in this interval; no build/test was run.

#### Validation and process note

- Ghidra probe command: scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py @build\analyzer_cli_results\gta5_default_without_aif\matched_20261022\native_diagnostics\ghidra_reference_string_probe.rsp. It did not finish; no output JSON was produced. This targeted run was abandoned because it exceeded 14 minutes and 4.4 GiB without stage-level progress.
- Completed probes: Function Start Search only (38.84s), Disassemble Entry Points only (237.76s), and the five-analyzer foundation (311.62s). All probes for the selected chain addresses were absent in all three results.
- Total measured analysis time for those three completed Ghidra probes was 588.22 seconds. The stopped command consumed approximately 14m24s wall time; the time was not wasted on repeated polling but the runner provides no live stage counters for this profile.
- No parallel agents or worktree conflicts occurred. The current objective remains active; the matched GTA5 baseline still has 8,678 function discrepancy records, 27 body-range mismatches, and 389 string analyzer-output mismatches (377 Ghidra expected missing/different plus 12 native-only).
### Progress Update - 2026-10-22 19:19 UTC

#### Current matched GTA5 discrepancy baseline

- No complete GTA5 native or Ghidra run was performed after the matched 2026-10-22 baseline. The stable totals remain: 148,931 native functions versus 157,146 Ghidra functions; 8,678 differential function rows (8,427 Ghidra-only, 212 native-only, 39 shared-address field/state differences); 27 body-range mismatches; 6,288,363 versus 6,381,692 Listing instructions; and 24,589 versus 24,972 defined strings, with 389 ASCII/reference string-output mismatches (377 missing or field-different expected strings and 12 native-only).
- The other final count pairs remain stack variables 410,095/418,187; bookmarks 14,266/22,110; address tables 13,855/13,634; references 4,057,086/2,907,847; defined data 296,139/545,534; and symbols 452/809,185. These are inventory totals, not fully normalized per-entity mismatch counts.

#### Body-gap fixture hypothesis check

- Added a temporary gap_victim_caller assembly case and a focused native test intended to reproduce the 0x1400066B0 one-byte provider-body gap. Rebuilt the fixture successfully in 1.96 seconds.
- The installed Ghidra probe completed in 26.98 seconds overall (0.67 seconds of analysis, 7 local functions). At the fixture call fall-through address 0x140001057, Ghidra reports one undefined DataDB byte, no instruction, and no containing function. The containing caller body ends before that byte. This fixture therefore does not reproduce the GTA5 provider-body state.
- The focused native test executable was run once with --gtest_filter=AnalyzerPipelineTest.PreservesProviderBodyAcrossUndefinedNoReturnFallthrough. It ran the case in 0.354 seconds and failed its precondition: after DSEP/Subroutine References, the provider body's ranges did not contain the undefined fall-through byte. This is a fixture mismatch, not evidence of an analyzer defect.
- Removed the temporary test and assembly/export changes rather than leaving a failing regression or implementing an unverified behavior change. Rebuilt the original fixture successfully in 1.96 seconds. No analyzer implementation was changed.

#### Validation and process reflection

- The focused-test command was invoked through cmd /c build.bat analyzer --test --gtest_filter=AnalyzerPipelineTest.PreservesProviderBodyAcrossUndefinedNoReturnFallthrough. The wrapper built the aggregate analyzer test targets before the filtered case; its full wall duration was not preserved in the truncated command output. The filtered executable case itself took 0.354 seconds and failed as described above. This aggregate build was run once because the module wrapper owns the analyzer target graph; no full backend test suite was run.
- The Ghidra fixture command used scripts\\run_ghidra_python.bat tests\\ghidra_analysis_oracle\\data\\run_ghidra.py @build\\analyzer_cli_results\\nonreturning_body_gap\\ghidra_probe.rsp; it succeeded. No GTA5 rerun was warranted because the intended initial state was absent in the small fixture.
- Since the previous report update, approximately 11 minutes elapsed. Most time went to checking the fixture and confirming the original Java repair semantics; measured fixture build and selected test times were under two seconds and under one second respectively. A better next iteration should first synthesize the exact provider-owned function body in a controlled test state before adding a regression or changing rebuild_function_body.

### Current Outcome

- Latest confirmed GTA5 mismatch counts remain unchanged. The proposed byte-gap regression was not valid for the natural fixture and was removed. The exact cause of the 0x1400066B0 difference remains unproven; no fix is claimed. Continue against the current matched artifacts and require a fixture that reproduces the Ghidra provider-body state before changing native body reconstruction.

### Progress Update - 2026-10-22 19:28 UTC

#### Oracle snapshot correction

- Read-only inspection of the main-checkout oracle at C:\\RE\\re\\tests\\ghidra_analysis_oracle\\data\\report\\gta5\\functions.json found it was generated at 2026-10-13T14:39:04Z and contains 169,485 functions. Its GTA5 SHA-256 matches, but it is a different, older analyzer snapshot than the current matched worktree oracle generated 2026-10-22T12:11:49Z with 157,146 functions.
- The old main-checkout FUN_1400066B0.md records a split body ending/starting around 0x140006B78 and 314 original instructions, while the current worktree oracle row records a contiguous body and 315 original instructions. Do not use that old report to explain the current 27 body-range differences. This is a profile/snapshot difference; its exact configuration delta was not established in this check.

#### Corrected body-gap investigation

- Read the GTA5 executable bytes directly through PE section mapping. At RVA 0x6B72 the bytes are FF 15 A0 F8 77 01 (an indirect CALL ending at 0x140006B77); byte 0x140006B78 is CC (INT3), and the next instruction starts at 0x140006B79. The earlier description of the byte as an unowned non-instruction gap was premature: the raw byte is a valid one-byte trap instruction, and the current Ghidra final Listing state at this exact address has not been inspected.
- Built a temporary fixture variant with an exported gap_victim_caller whose CALL fall-through is INT3. Ghidra's final probe showed the fall-through removed from the function body, leaving [0x14000104E-0x140001056] and [0x140001058-0x140001058].
- Generated a Ghidra functions.json for exactly Disassemble Entry Points, Subroutine References, and Non-Returning Functions - Discovered, then ran native analyzer_cli with the corresponding temporary profile. Native completed in 1.009 seconds; oracle.errors_detected=0, exact_functions=7/7, body_mismatch_functions=0. Analyzer callback durations were DSEP 9.801 ms, Discovered 2.823 ms, and Subroutine References 0.087 ms. The fixture does not reproduce the current GTA5 mismatch.
- Removed the temporary assembly, export, and C++ test changes and rebuilt the original fixture in 1.69 seconds. The targeted mismatch remains unproven; no analyzer source changes were made.

#### Failed attempts and process note

- The first wide-probe response file used PowerShell UTF-8 output with a BOM; Ghidra rejected the first token as malformed input in 0.34 seconds. Rewriting the ASCII-only response file as ASCII fixed the invocation.
- A temporary profile-generation command attempted to set non_returning_repair_flow_damage on a PSCustomObject property that did not exist in minimal.json. PowerShell reported the property error; adding it with Add-Member produced a valid profile. No repository source was affected.
- A broad read-only Get-ChildItem over the 169,000-file old report directory produced excessive output and was manually interrupted after more than 10 seconds. It did not alter files; future inspection should target known filenames directly.
- Since the 19:19 UTC update, about 9 minutes elapsed. Measured focused work included a 0.354-second failing precondition test on the first incorrect fixture, Ghidra analysis-only probes (0.20-0.40 seconds of analysis), a 1.009-second native matched fixture run, and two fixture builds under 2 seconds. Ghidra process startup/teardown dominated the small probes. No full GTA5 analysis was repeated.

### Current Outcome

- The 2026-10-22 matched baseline counts are still the current stable comparison. The Oct 13 main-checkout oracle is a separate older snapshot and must not be mixed into the current mismatch counts.
- The provider-body explanation for 0x1400066B0 is not confirmed. A direct INT3 fixture matches Ghidra and native, so the remaining cause is likely context/profile-specific; continue by comparing the current Ghidra/native analyzer state around this indirect call rather than changing no-return body reconstruction based on the old snapshot.

### Progress Update - 2026-10-22 22:41 UTC

#### Raw-RVA indirect-call mismatch reproduced and fixed locally

- Built `services/analyzers/constant_propagation/tests/data/test_indirect_rva_call.exe` from a new MASM fixture containing three `CALLIND` callers whose 8-byte cells store a 32-bit `IMAGEREL` value. The module fixture build completed in 2.5 seconds.
- Ran the matched Ghidra profile `Disassemble Entry Points, Function Start Search, Subroutine References, Non-Returning Functions - Discovered, x86 Constant Reference Analyzer` through `scripts\\run_ghidra_python.bat`. Ghidra completed setup and export in 9.68 seconds (0.14 seconds auto-analysis), found four functions, recorded only the three direct `READ` references from the indirect call sites to their memory slots, and left the RVA target at `0x140001030` undefined with no incoming references or function.
- Added `ConstantPropagationAnalyzer.DoesNotRebaseIndirectCallTargetFromPeRva`. Before the production change, the focused case failed both relevant assertions: native added computed-call references to the preferred-base address and disassembled the rebased target. One earlier test invocation also failed its fixture precondition because zero-length flow placeholders were counted as instructions; the test now counts only decoded instructions with nonzero length and assembly text.
- Compared the implementation with `Ghidra/Features/Base/src/main/java/ghidra/program/util/SymbolicPropogator.java`: `CALLIND` creates a code-space address from the p-code offset via `getNewTruncatedAddress`; the native PE-RVA-to-VA fallback had no Java equivalent. Removed only that fallback for both `CALLIND` and `BRANCHIND`, preserving mapped absolute indirect targets. Updated the Constant Propagation README and port evidence.
- The entire focused Constant Propagation test target passed: 1 CTest executable, 4 explicitly selected `ConstantPropagationAnalyzer` cases passed in 0.131 seconds. The full Constant Propagation test target passed in 0.22 seconds. The final module test command took 2.6 seconds wall time.
- A native differential CLI run of the fixture is still pending: `build.bat analyzer_cli` is currently rebuilding the shared target graph after CMake rediscovered the VS 2026 Insiders toolchain. The invocation had run for 30.2 seconds at this update and the Ninja/MSVC processes were verified active; no CLI fixture result is claimed yet.

#### Failed invocations and process reflection

- Two Ghidra command attempts each stopped before analysis because comma-separated addresses were split by Windows batch argument forwarding (0.29 and 0.20 seconds). A response file resolved this. The first attempt also omitted the required `--entity-counts-json` path (0.29 seconds). Two PowerShell formatting commands failed to parse before execution (under 0.5 seconds each).
- The first build/test invocation took 30.2 seconds and exposed only a test setup assumption (6 flow entries including 3 zero-length placeholders, not 3 Listing instructions); after tightening the fixture's instruction filter, the test reached analyzer behavior and failed for the expected pre-fix RVA-rebase defect. The focused test then passed after the code change.
- No GTA5 run has been started after this change. Next: finish the native differential fixture check, then run the profile-matched GTA5 validation and compare function bodies, strings, and all inventory artifacts against the existing 2026-10-22 matched oracle.

### Progress Update - 2026-10-22 22:45 UTC

#### Differential fixture result after the fix

- Rebuilt `analyzer_cli` after the Constant Propagation change. CMake reconfigured and Ninja rebuilt the shared analyzer target graph because the selected MSVC toolchain had changed since its previous configuration. The command first yielded after 30.2 seconds; process inspection then confirmed the same build command had completed, and the generated CLI timestamp advanced. No duplicate build was launched.
- Ran the selected native profile against the fresh Ghidra `functions.json` generated from the tracked RVA fixture. Native completed in about 1 second. The differential is now 3 native / 4 Ghidra functions, exactly one discrepancy (the PE entry function at `0x140001000`, unrelated to this fix), **zero body-range mismatches**, and no function at the rebased RVA target. The three indirect callers match Ghidra's body ranges. The matching index is `build/analyzer_cli_results/indirect_rva_call_probe/native-diff-fixed/index.md`.
- The previous fixture differential had 5 discrepancy rows: one unrelated missing entry, three caller body mismatches, and one native-only no-return target. Removing RVA rebasing eliminated the three body mismatches and the extra target, reducing the fixture to one known unrelated row.
- The Constant Propagation module suite and four related indirect-call cases all pass. This establishes the specific local behavior before GTA5 validation; it does not establish global parity.

#### Current next step

- Run the exact `gta5_default_without_aif.json` profile against the existing matched 2026-10-22 Ghidra function and string oracles. The next run will use a separate output directory and retain compact progress/summary plus targeted trace addresses for the relevant GTA5 indirect-call chain; do not overwrite the stable baseline. Do not claim the GTA5 mismatch count changed until that run completes.

### Current Outcome

- One concrete mismatch mechanism is now reproduced on a small fixture and fixed in native Constant Propagation. Fixture-level Ghidra/native parity and GTA5 effect remain pending. The global GTA5 counts above remain the last completed pre-fix baseline until a full post-fix run completes.

### Progress Update - 2026-10-22 22:49 UTC

#### Current matched GTA5 comparison status

- The last completed profile-matched native run (`matched_20261022/native/summary.json`) produced 148,931 functions, 6,288,363 Listing instructions, 4,057,086 references, 296,139 defined data items, 24,589 strings, 410,095 stack variables, 14,266 bookmarks, 13,855 address tables, and 452 symbols. The corresponding Ghidra inventory was 157,146 functions, 6,381,692 instructions, 2,907,847 references, 545,534 defined data items, 24,972 strings, 418,187 stack variables, 22,110 bookmarks, 13,634 address tables, and 809,185 symbols.
- In that completed run, the function differential contained 8,678 rows: 8,427 Ghidra-only functions, 212 native-only functions, and 39 shared-address field/state differences. There were 27 body-range mismatches. The string analyzer comparison had 389 mismatches (377 missing or field-different expected strings and 12 native-only strings). Inventory deltas alone are not normalized entity mismatches; this is especially important for references and symbols.
- The post-RVA-fix profile-matched GTA5 run is still active in `build/analyzer_cli_results/gta5_default_without_aif/post_fix_raw_rva_20261023`. The progress snapshot at 2026-10-22T22:49:20Z showed 148,596 current functions against the same 157,146-function oracle, 8,550 missing-or-pending functions, 4 live body-mismatch candidates, 2 call-fixup mismatches, 0 no-return mismatches, and 17 provisional functions. It had run 189,916 ms (about 3m10s), with Constant Propagation at 13,600/148,596 functions and 1,839,029 instructions examined. These are intermediate values, not the final differential.
- Strings had not run in this new pass at the snapshot (`ASCII Strings` pending; current string comparison incomplete). Therefore the last completed string counts above remain the only valid full-run string comparison. No current post-fix string result is claimed.
- Current progress and prior final inventory were read from `progress.json` and `summary.json` only; no large oracle JSON was reparsed. The native process session remained active with no terminal output. The run retains the 50-minute watchdog, phase cache disabled, and no dashboard/telemetry as configured for this test.

#### Validation and process reflection

- Read-only progress inspection used PowerShell `Get-Content | ConvertFrom-Json` on the 314 KB progress artifact and the completed summary. Each inspection took under one second. One broad serialization of all progress fields was attempted before narrowing the query; it emitted excessive output and was truncated, but did not change files or affect the run. Future status reads should select only top-level oracle/string/analyzer counters.
- The new GTA5 pass has been launched once and is still running; no test/build was rerun for this status request. Its wall time at the snapshot was 3m10s. The prior focused Constant Propagation module suite remains the latest completed validation.

#### Intermediate body-range candidates observed at 2026-10-22T22:49Z

- The four current body-range mismatch candidates in `progress.json` were `0x14053079C`, `0x14069A0B0`, `0x141709BB0`, and `0x1403E16EC`. Three were last attributed to Disassemble Entry Points; `0x14069A0B0` was attributed to Decompiler Switch Analysis. These are pending live oracle checks during the still-running analysis and must not be presented as the final post-fix mismatch count.

### Progress Snapshot - 2026-10-22 22:50 UTC

- The active post-fix GTA5 run advanced to 250 seconds elapsed. Constant Propagation had reached 100,864/148,596 functions and examined 12,662,403 instructions. The live function differential counters were unchanged: 157,146 expected, 148,596 current, 8,550 missing-or-pending, 4 body-range candidates, 2 call-fixup mismatches, and 0 no-return mismatches. String comparison remains incomplete with zero strings observed because its analyzer is still pending.
- The session remains active; a five-second terminal status read produced no output, and the progress artifact was updated through 2026-10-22T22:50:20Z. The concise progress read completed in under one second. No final post-fix counts are available yet.

### Progress Update - 2026-10-22 22:54 UTC

#### Post-RVA-fix full GTA5 result

- The single no-cache `default` pass completed successfully with CLI exit code 0 and status `completed_with_tolerated_errors`. Analysis elapsed time was 495,933 ms (8m15.933s); wrapper-measured wall time was 498.77 seconds. Artifacts: `build/analyzer_cli_results/gta5_default_without_aif/post_fix_raw_rva_20261023/summary.json` (10,330,043 bytes) and `progress.json` (1,473,914 bytes). The 50-minute watchdog was not reached. The process peaked at about 14.4 GiB working set while system-available RAM briefly fell to about 0.3 GiB; after exit, available RAM rose to about 13.9 GiB. No other command was run concurrently that could materially increase memory use.
- Function comparison against 157,146 Ghidra functions ended with 148,697 exact matches, 8,427 expected entries absent, 22 body-range mismatches, one call-fixup mismatch, zero no-return mismatches, and zero provisional entries; the run recorded 8,457 function-related oracle errors. The native final inventory has 148,726 functions, implying 7 native-only entries after accounting for 148,697 exact and 22 body-mismatched expected functions. The final body-range mismatch addresses are `0x14053079C`, `0x1405E21A0`, `0x14069A0B0`, `0x1407B18C0`, `0x1407B57AC`, `0x1407C79DC`, `0x140A1DA50`, `0x140A2E658`, `0x140A60584`, `0x140C8B0E8`, `0x140DD0D30`, `0x14101F423`, `0x14129EFC4`, `0x14134F468`, `0x14137754C`, `0x14141976C`, `0x1415026D0`, `0x141665218`, `0x141706D40`, `0x141709BB0`, `0x14170E041`, and `0x143DE1965`. Fourteen are extra native body coverage; eight are missing or differently decoded oracle ranges.
- Relative to the prior completed matched run, total function error rows fell from 8,678 to 8,457 and body-range mismatches fell from 27 to 22. Expected missing entries remained 8,427. Native-only function count fell from 212 to 7. This is consistent with the raw-RVA Constant Propagation fix removing false computed-call targets: computed-call references fell from 1,952 to 356. This full GTA5 validation does not establish zero mismatch.
- The completed native inventory is 148,726 functions, 6,286,470 instructions, 4,109,803 references, 296,461 defined data items, 24,911 string entities, 410,003 stack variables, 14,266 bookmarks, 13,855 address tables, and 453 symbols. Corresponding Ghidra inventory from the matched oracle is 157,146 functions, 6,381,692 instructions, 2,907,847 references, 545,534 defined data items, 24,972 strings, 418,187 stack variables, 22,110 bookmarks, 13,634 address tables, and 809,185 symbols. These are raw inventory totals; function and string oracle checks below are address/field-aware, while other categories still need normalized differential reports before their count deltas can be called mismatch counts.
- String comparison completed and remained at 389 mismatches: 27 expected addresses missing, 350 same-address field/extent mismatches, and 12 native-only strings. Mismatch attribution was 246 to `Reference`, 116 to `ASCII Strings`, and 27 with no native analyzer event. Extent differences included Ghidra ranges shorter by 1/2/3 bytes in 49/39/28 cases and native ranges longer by 1/2/3 bytes in 65/79/90 cases. The string analyzer result did not improve from the previous completed run. Current inventory has 24,911 native strings versus 24,972 Ghidra strings.

#### Focused body-range evidence and next regression target

- The stable GTA5 differential dossier for `0x14069A0B0` shows Subroutine References initially committed the oracle-matching body `[0x14069A0B0-0x14069A0DF, 0x14069A0EB-0x14069A0ED]`. Decompiler Switch Analysis later changed it to one continuous interval `[0x14069A0B0-0x14069A0ED]`. Bytes `0x14069A0E0-0x14069A0EA` decode as a valid switch case block (`TEST RDX,RDX; JE 0x14069A0E8; MOV byte ptr [RDX],1; MOV AL,1; RET`), so native's expanded body may be semantically better than the Ghidra oracle here. The older Ghidra function report records a decompilation failure (`Flow exceeded maximum allowable instructions`) and excludes that case block. Do not blindly change the body builder to imitate this failed oracle result; first create a small switch fixture that exercises the same initial gap, switch recovery, and body repair, then establish both runtimes' final bodies.
- Compared implementations: Java `DecompilerSwitchAnalysisCmd` disassembles jump-table targets and calls `CreateFunctionCmd.fixupFunctionBody`; native `DecompilerSwitchAnalysisAnalyzer` decodes validated targets, adds computed-jump references, and calls `AnalysisContext::rebuild_function_body`. Both intentionally repair the body after switch recovery; the likely difference is switch/decompiler flow evidence or Ghidra's decompilation failure, not an obvious omitted call. No production DSA fix has been made.

#### Validation and process reflection

- The native command ran once with phase cache disabled and no dashboard/telemetry; the existing Ghidra oracle was reused rather than running a duplicate large Ghidra analysis. Final result summary and progress JSON were parsed after the run. Summary parsing was narrowed after an initial attempt to serialize the entire nested `runs[0].oracle`/strings payload generated excessive output; no files were modified by that inspection.
- A read-only Capstone diagnostic initially failed because PowerShell's multiline native argument quoting truncated an inline `python -c` string (under one second). Rewriting the same diagnostic to a short temporary `.py` file succeeded in under one second and confirmed the switch-case bytes above; the temporary script was removed. Capstone 5.0.7 was already installed. The direct original Ghidra report is an older Oct 13 artifact, so its body/decompile details are corroborating evidence only; the Oct 22 `functions.json` remains the authoritative oracle.
- Runtime was about 8m19s wall, no retries or rebuilds were needed for the GTA5 pass. The native process used 13.8-14.4 GiB working set; a system-memory snapshot showed only 0.3 GiB available near peak, then 13.9 GiB after exit. Keep the next iteration limited to the small fixture build/Ghidra run and focused analyzer test. Do not launch another full GTA5 pass until a fix has passed the fixture gate.

### Status Snapshot - 2026-10-22 23:03 UTC

- Re-read the completed `post_fix_raw_rva_20261023/summary.json` and matched `matched_20261022/ghidra/entity_counts.json` for the user's request for current inventory totals. The run used the `default` profile, with phase cache disabled and the same matched oracle. Disabled analyzers included Aggressive Instruction Finder, Decompiler Parameter ID, Call Convention ID, PDB analyzers, Variadic Function Signature Override, and the two after-code/data Function Start Search actions.
- Function comparison: native 148,726 final functions versus 157,146 Ghidra functions. There are 148,697 exact address/body matches, 8,427 expected functions missing natively, 7 native-only functions, 22 shared-address body-range mismatches, one call-fixup mismatch, and zero no-return mismatches. The net inventory difference is 8,420, while the function oracle records 8,457 affected rows/errors because missing entries, body mismatches, and the call-fixup mismatch are counted separately.
- String comparison: native final artifact inventory 24,911 versus Ghidra 24,972. The oracle comparator reports 389 mismatches: 27 expected strings absent, 350 same-address field/extent mismatches, and 12 native-only strings. The comparator's observed native address count is 24,940; it is a separate comparator field and should not be substituted for the final artifact inventory count. Attribution remains Reference 246, ASCII Strings 116, and 27 with no native analyzer event.
- Other final inventories, native versus Ghidra: instructions 6,286,470 / 6,381,692; references 4,109,803 / 2,907,847; defined data items 296,461 / 545,534; stack variables 410,003 / 418,187; bookmarks 14,266 / 22,110; address tables 13,855 / 13,634. These are raw inventory totals, not normalized mismatch counts. Native reports 453 emitted symbols while Ghidra's inventory includes 809,185 total SymbolTable rows, so those symbol totals are not directly comparable.
- Source artifacts: native summary `build/analyzer_cli_results/gta5_default_without_aif/post_fix_raw_rva_20261023/summary.json`; matched Ghidra inventory `build/analyzer_cli_results/gta5_default_without_aif/matched_20261022/ghidra/entity_counts.json`. No build, test, or GTA5 analysis was run for this status-only check; each JSON inspection completed in under 3 seconds.

### Progress Update - 2026-10-23 00:07 UTC

#### DSA mismatch reproduced, fixed conservatively, and verified on a small matched fixture

- Inspected Ghidra `DecompilerSwitchAnalysisCmd.analyzeFunction`: Java returns immediately when `decompileCompleted()` is false. The GTA5 function `0x14069A0B0` has a Ghidra decompile error (`Flow exceeded maximum allowable instructions`), so the command leaves its initial body `[0x14069A0B0-0x14069A0DF, 0x14069A0EB-0x14069A0ED]` unchanged.
- Converted the exact switch bytes and 445-byte selector map into `services/analyzers/decompiler_switch_analysis/tests/data/test_switch_map_fixture.asm`, then rebased `.text` to GTA5 RVA `0x69A000` with `rebase_switch_fixture.py`. The fixture's executable virtual extent intentionally covers the same speculative destinations; the PE metadata sections remain in their linker-produced positions so the native loader accepts the file.
- Before the source change, the native CLI fixture run took 1.69 seconds and reproduced one `body_ranges_differ`: native merged the two oracle ranges into `[0x14069A0B0-0x14069A0ED]` and added three local computed-jump references.
- Added `RejectsIncompleteGtaSwitchMapFixture`, which failed before the fix because `switch_recovered` became true and the two oracle ranges merged. The analyzer now rejects the whole recovered table when any executable target lies outside the owner's body envelope. The matching fixture run then completed in 1.01 seconds with 1/1 exact functions, zero function mismatches, and strict `--allowed-errors 0`.
- Added an aggregate telemetry counter and warning for those rejected tables, documented the completion-gate limitation in `services/analyzers/decompiler_switch_analysis/GHIDRA_PORT.md`, documented the fixture in both module READMEs, and made the fixture builder change to its own directory before compiling.
- The guard is intentionally conservative and is not an exact implementation of Ghidra's decompile-completion status. A valid switch that deliberately targets executable code outside its owner body may be skipped; follow-up is to expose structured native decompilation completion and replace the heuristic.

#### GTA5 verification attempt and oracle selection correction

- A full no-cache GTA5 run completed in 12m30.766s with 148,726 functions, 6,286,362 instructions, 4,109,688 references, and 24,911 strings. It produced 389 string mismatches against the correct matched string oracle. However, this attempt accidentally used the older main-checkout `functions.json` (169,485 functions) instead of the same matched `matched_20261022/ghidra/functions.json` used by the 148,726 / 157,146 baseline. Its function results (20,815 function discrepancies, 29 body mismatches) are not comparable to the stable baseline and are not used to claim GTA5 improvement.
- The same CLI command is running again against the correct matched function and string oracles with `RECODE_ANALYZER_PHASE_CACHE=0`; separate output is under `build/analyzer_cli_results/gta5_default_without_aif/post_fix_raw_rva_20261023_dsa_target_guard_matched/`. At 00:07:38 UTC it had run 1m42s in Disassemble Entry Points, accumulated 87,422 functions, and had 73 provisional body candidates. These live counts are not final.

#### Validation and process reflection

- `build.bat analyzer` completed in about 62 seconds after a CMake reconfigure. An initial `ctest -R analyzer_decompiler_switch_analysis_tests` took 5.6 seconds but used the previously built test executable, so it did not validate the newly edited test. The proper `.\build.bat analyzer --test --gtest_filter=DecompilerSwitchAnalysis.RejectsIncompleteGtaSwitchMapFixture` compile/test pass took about 65 seconds and correctly failed before the fix. After the fix, `.\build.bat analyzer --test --gtest_filter=DecompilerSwitchAnalysis.RejectsIncompleteGtaSwitchMapFixture:DecompilerSwitchAnalysis.RecoversFixtureSwitchTargets` completed in about 33 seconds; all 32 registered test executables passed their filtered invocation, including the DSA target.
- Rebuilding the CLI with `.\build.bat analyzer_cli` took about 58 seconds because its dependency graph was reconfigured and rebuilt. The strict fixture differential took 1.25 seconds and had zero errors. The wrong-oracle GTA5 run took 12m30.766s and therefore duplicated a costly full run; root cause was choosing the top-level old report path instead of the matched oracle path already recorded in the earlier baseline. The path is corrected for the active rerun.
- At the wrong-oracle run's peak, `analyzer_cli.exe` used about 14.1 GiB working set and system free memory briefly fell to 0.4 GiB before recovering. This is close to the previous run's peak; no unrelated build or test was run alongside the current GTA5 pass. The focused test command rebuilt all analyzer test binaries because of changed project inputs, so the incremental time was higher than a single DSA build.
- The active correct-oracle pass was still running at the time of this report update; its final duration and test outcome remain pending and will be recorded before the final update.

### Progress Update - 2026-10-23 00:15 UTC

#### Correct matched-oracle GTA5 result after the DSA guard

- The corrected run finished with CLI status `completed_with_tolerated_errors`, exit code 0, cache explicitly disabled, dashboard disabled, and telemetry disabled. CLI-reported wall elapsed was 7m54.449s; `runs[0].elapsed_milliseconds` was 447,552 ms (7m27.552s of analyzed-run time). The per-run output is `build/analyzer_cli_results/gta5_default_without_aif/post_fix_raw_rva_20261023_dsa_target_guard_matched/summary.json`; the final progress JSON is 1,278,942 bytes.
- Compared with the same matched Ghidra oracle (157,146 functions), native finished with 148,726 functions, 148,698 exact address/body matches, 8,427 Ghidra-only entries, 7 native-only entries, 21 body-range mismatches, one call-fixup mismatch, zero no-return mismatches, and zero provisional functions. The oracle recorded 8,456 affected rows. The previous same-oracle pass had 148,697 exact functions, 22 body mismatches, and 8,457 affected rows, so one body-range mismatch was removed.
- The exact target `0x14069A0B0` is no longer present in the final function differential index, confirming that this body's final native ranges now match Ghidra. The other 21 body-range mismatches remain; they are listed in `build/analyzer_cli_results/gta5_default_without_aif/post_fix_raw_rva_20261023_dsa_target_guard_matched/functions/index.md`.
- String results remain unchanged: native has 24,911 final string records versus 24,972 in the matched Ghidra inventory, with 389 normalized mismatches (27 missing expected strings, 350 same-address field/extent mismatches, and 12 native-only strings). Attribution is 246 Reference, 116 ASCII Strings, and 27 without a native analyzer event.
- Other raw inventories, native versus matched Ghidra: instructions 6,286,362 / 6,381,692; references 4,109,688 / 2,907,847; defined data 296,461 / 545,534; stack variables 410,003 / 418,187; bookmarks 14,255 / 22,110; address tables 13,855 / 13,634. These are raw totals, not normalized mismatch counts. Native emits 436 symbols while Ghidra's inventory counts 809,185 total symbol-table rows, so those totals are not like-for-like.
- Compared with the previous same-oracle native pass, DSA's recorded additions changed from 6,890 to 6,782 instructions and from 2,478 to 2,395 references. Whole-run native inventories also changed by -108 instructions, -115 references, -11 bookmarks, and -17 symbols; defined data, functions, strings, stack variables, and address tables stayed the same. These extra entity changes are observable, but the current run does not identify which rejected switch tables account for each row. Assess whether any were valid out-of-body switch destinations before treating the heuristic as final.
- DSA ran 10 times for 38.96 seconds total, reporting 6,782 instruction records, 2,395 references, and 18 symbols. This is analyzer aggregate data; the execution used `--no-telemetry`, so no Grafana spans were captured for the run.

#### Focused final validation

- Rebuilt the fixture from the repository root with `cmd /c services\analyzers\decompiler_switch_analysis\tests\data\build.bat`; it completed in 2.15 seconds, confirming the builder now changes into its own directory. MSVC emitted `LNK4216` because the fixture intentionally exports `fixture_entry` while using it as the PE entry point; the executable rebased successfully to RVA `0x69A0B0`.
- Ran `ctest --test-dir build -R '^analyzer_decompiler_switch_analysis_tests$' --output-on-failure` once after rebuilding the fixture. The entire DSA test executable passed: 1/1 CTest target in 5.76 seconds, including the malformed-map regression and existing positive switch cases.
- The strict small CLI fixture comparison remains 1/1 exact functions and zero mismatches. The separate Ghidra fixture report records `decompileCompleted=false`, the maximum-instructions error, and no body or reference changes.
- Full backend tests were not run; the current strategy remains focused analyzer validation. The remaining work is to investigate the 21 body ranges, 389 string mismatches, and the DSA side-effect inventory differences rather than claim parity.

#### Updated process reflection

- Since the previous report update, this turn consumed about 29 minutes wall-clock time. Two complete GTA5 runs accounted for about 20m25s: the first 12m30.766s run accidentally used the stale 169,485-function checkout oracle and was invalid for function-diff comparison; the corrected matched-oracle run took 7m54.449s. The incorrect oracle selection was an avoidable full-run retry; the next run must verify the oracle path/count against `matched_20261022/ghidra/SUMMARY.md` before launch.
- Build and test durations in this turn: `build.bat analyzer` about 62s; pre-fix filtered analyzer build/test about 65s (expected regression failure); post-fix filtered build/test about 33s (pass); `build.bat analyzer_cli` about 58s; root fixture build 2.15s; complete focused DSA CTest target 6.34s wall. A 5.6s direct CTest call was run before the test binary rebuilt and therefore did not validate the new test; the later filtered build and final complete DSA CTest did.
- The second GTA5 run peaked around 14.5 GiB process working set and 0.9 GiB system-free memory, then completed and released memory. Avoid another full GTA5 pass until the out-of-body rejection counts and its 108-instruction/83-reference DSA delta are better attributed.
- One PowerShell attempt used `build.bat analyzer` without `.` and failed command resolution in under one second; rerunning as `.\build.bat analyzer` succeeded. A source patch initially used unmatched README context and was reapplied after reading the exact lines. One progress-summary read raced final file creation; waiting for the CLI exit made `summary.json` available. No parallel agents or worktrees were used.

### Progress Update - 2026-10-23 00:28 UTC

#### Revalidated string and function evidence

- Re-read the authoritative native `summary.json`, matched Ghidra `entity_counts.json`, and current differential indexes in `build/analyzer_cli_results/gta5_default_without_aif/post_fix_raw_rva_20261023_dsa_target_guard_matched/`. No GTA5 analyzer process remained active before this investigation.
- The completed native pass has 148,726 functions against 157,146 Ghidra functions: 148,698 exact address/body matches, 8,427 Ghidra-only functions, 7 native-only functions, 21 same-entry body-range mismatches, one call-fixup mismatch, and zero no-return mismatches. Function count difference is 8,420; the comparator counts 8,456 affected rows because function membership and attribute mismatches are separate rows.
- Strings: 24,911 native records versus 24,972 Ghidra. The comparator reports 389 mismatches: 350 same-address field/extent mismatches (Ghidra shorter by 1/2/3 bytes in 49/39/28 cases; native shorter by 1/2/3 bytes in 65/79/90 cases), 27 missing native strings, and 12 native-only strings. First native event attribution is Reference 246, ASCII Strings 116, and no event 27; this attribution does not identify the final Ghidra producer.
- Raw final inventories (native/Ghidra) remain: instructions 6,286,362/6,381,692; references 4,109,688/2,907,847; defined data 296,461/545,534; stack variables 410,003/418,187; bookmarks 14,255/22,110; address tables 13,855/13,634. These category totals are not normalized row-difference counts. Native symbol emission and Ghidra's whole symbol-table count are not comparable.
- The completed run's DSA aggregate delta is 6,782 instructions, 2,395 references, and 18 symbols. Its 605.5 MB native function trace shows only committed function mutations, not switch-rejection addresses. Telemetry was disabled in this pass, so no DSA span samples can be queried for rejected targets.

#### Ghidra listing probe for a Reference-attributed string extent

- The exact Java sources were checked: `OperandReferenceAnalyzer.getStringLength()` includes the terminator and only adds processor-alignment bytes when `Align End of Strings` is enabled; the matched oracle records that option as false. Ghidra `StringsAnalyzer.createStringIfValid()` can add up to its separate end alignment but first applies its defined-range and contained-string Listing gates. Native and Ghidra therefore may reach the same displayed text through different final Listing states; the string preview alone is insufficient to identify a fix.
- A focused existing response file targets `0x14183C9F8` and captures Listing bytes after the selected string-analysis analyzer set. The Ghidra run was started through the required wrapper: `cmd /c scripts/run_ghidra_python.bat tests/ghidra_analysis_oracle/data/run_ghidra.py @build/analyzer_cli_results/gta5_default_without_aif/matched_20261022/native_diagnostics/ghidra_reference_string_probe.rsp`. It is still active as of this update; no output JSON has been committed or assumed. The next evidence gate is to inspect this post-analysis Listing snapshot, then reproduce the observed transition with a small fixture before changing code.

#### Process reflection for this update

- Since the prior progress entry, about 13 minutes wall time have elapsed. Approximately 7 minutes have been spent waiting on the one focused Ghidra GTA5 Listing probe; it is a necessary authoritative check for a current 2-byte string extent mismatch and was not run concurrently with compilation or native GTA5 analysis. The probe process has remained live and used about 1.0-1.6 GiB working set; system free memory stayed around 10 GiB.
- Read-only JSON parsing and source inspection took under 20 seconds combined. No build, test, native GTA5 rerun, code edit, worktree conflict, or parallel-agent work occurred in this interval. The previous DSA full run still lacks per-rejection addresses; do not infer that the 108-instruction/83-reference aggregate reduction is globally safe from its function diff alone.

### Progress Update - 2026-10-23 00:55 UTC

#### Current GTA5 baseline and answer to the user's status question

- The latest completed matched-oracle GTA5 run is still `build/analyzer_cli_results/gta5_default_without_aif/post_fix_raw_rva_20261023_dsa_target_guard_matched/summary.json`; this predates the LEA Reference correction below. It records 148,726 native functions versus 157,146 Ghidra functions, 8,427 Ghidra-only entries, 7 native-only entries, 21 body-range mismatches, and one call-fixup mismatch. Net function count delta is 8,420; membership and attribute mismatches total 8,456 affected function rows.
- That baseline records 24,911 native strings versus 24,972 Ghidra strings, with 389 normalized string mismatches: 350 same-address field/extent differences, 27 expected strings missing natively, and 12 native-only strings. Other raw inventories are 6,286,362/6,381,692 instructions, 4,109,688/2,907,847 references, 296,461/545,534 defined data items, 410,003/418,187 stack variables, and 14,255/22,110 bookmarks. These are inventory totals, not per-row mismatch counts. No GTA5 run has yet been repeated after the LEA fix, so these remain pre-fix numbers.

#### LEA-to-string mismatch reproduced against original Ghidra and corrected natively

- Built `test_reference_ascii_alignment.exe` using `cmd /c build_reference_ascii_alignment.bat` from its fixture directory (1.65s). The wrapper-driven Ghidra probe first failed after 6.9s because PyGhidra returned a Java `ArrayList` where the script assumed an iterator; changing the probe to materialize the Java collection fixed the diagnostic.
- Ghidra 12.1.3 ran `Disassemble Entry Points` and `Reference` first, leaving the target undefined, then ran `ASCII Strings` and created `The quick brown fox jumps over the lazy dog.` as a 48-byte string at `0x140002000`. The exact same three-analyzer native CLI fixture run before the fix showed `Reference` had prematurely created a 45-byte string, preventing the expected three-byte end alignment.
- Read the original `OperandReferenceAnalyzer.java` and `StringsAnalyzer.java`. Ghidra Reference processes relations already present in Listing and does not synthesize a DATA relation for the LEA in this fixture. Ghidra's later ASCII pass owns the padded string. Native `is_reference_free_lea_operand()` had allowed every LEA into mapped non-executable memory, synthesizing an extra relation and string.
- Updated `services/analyzers/reference/src/reference.cppm` to leave LEA effective-address calculations out of native Reference synthesis. Added `CreatesAlignedAsciiExtentAfterReferenceLeavesStringUnclaimed` and changed the integration LEA test to assert that Reference leaves these targets alone while ASCII Strings creates the expected result.
- The same original-source check found two existing tests that had manually disassembled Ghidra-undefined bytes and described those manufactured LEA relations as Java evidence. The integration probe confirms the locale LEAs have no incoming/outgoing Listing relations; `Entity` at `0x14000C328` is an 8-byte string with no incoming reference, and `0x140002090` remains undefined with no instruction or reference. Replaced those assertions with the actual three-analyzer behavior rather than retaining unsupported claims.

#### Validation during this interval

- The first `build.bat analyzer --test --gtest_filter=ReferenceAnalyzerTest.CreatesAlignedAsciiExtentAfterReferenceLeavesStringUnclaimed` rebuilt 127 Ninja steps and took 59.4s; it failed exactly as intended before the production fix because native length was 45 rather than Ghidra's 48. The wrapper launched 32 test executables with the requested GoogleTest filter; the reference executable failed and the other 31 filtered invocations passed.
- After correcting LEA handling, the first focused wrapper invocation took 16.2s and ran three tests: the two new/corrected LEA tests passed, while the still-unmodified `Entity` test failed because it asserted a relation from the nonexistent `0x140002090` instruction. The Ghidra listing probe then established the correct expected state, and the test was rewritten.
- `services/analyzers/reference/build.bat --test --gtest_filter=ReferenceAnalyzerTest.LeavesLeaStringTargetsForAsciiStringsAnalyzer:ReferenceAnalyzerTest.CreatesAlignedAsciiExtentAfterReferenceLeavesStringUnclaimed:ReferenceAnalyzerTest.DiscoversIntegrationEntityAsAnUnreferencedAsciiString` passed in 13.8s (build plus test; test body 0.59s). Then the full focused Reference test binary passed in 16.9s (1/1 CTest target, 1.72s test execution), and the full ASCII Strings test binary passed in 3.88s (1/1 target, 1.09s test execution).
- Wrapper-driven Ghidra checks on the 96KB integration PE took 13.2s and 12.0s. They used exactly `Disassemble Entry Points,Reference,ASCII Strings`, emitted 181 new Ghidra strings, and recorded the targeted Listing state. A native integration CLI comparison took 2.5s but used an analyzer CLI binary not yet relinked after the source change and stopped on the strict string-oracle error allowance; it is not treated as post-fix validation.
- Two early ad hoc native CLI invocations failed in 0.3-1.7s from profile-name and incomplete synthetic string-oracle JSON setup. They changed only build-tree diagnostic files. These were avoided by using the supported `default` profile with analyzer overrides and by supplying the complete `before`/`after`/`added`/`changed`/`removed` oracle arrays.

#### Remaining work and process reflection

- About 27 minutes elapsed between the preceding report update (00:28 UTC) and this one. Approximate time allocation: 14-17 minutes source/oracle investigation and diff inspection; under 2 minutes editing and report updates; about 2 minutes fixture builds and focused native tests; about 1 minute total waiting on small Ghidra probes and ad hoc CLI runs; the remaining time was interactive tool/workflow overhead and repeated evidence checks. These are estimates based on command wall times and update timestamps.
- Before the code correction was available, the largest run was the 862.66-second targeted GTA5 Ghidra probe from the previous interval. No full GTA5 analysis was launched in this interval. The current next step is to rebuild `analyzer_cli`, verify the function/string oracle paths and counts, then repeat the complete no-cache GTA5 profile to measure the Reference fix. The old 389-string and 21-body mismatch counts must not be represented as post-fix results.
- No full backend suite was run, by design; validation is focused on the changed analyzer and its downstream string scanner. No parallel agents or worktree conflicts occurred. A faster path was to correct the stale LEA-based native tests as soon as the small matched Listing showed that Ghidra had no relation, instead of carrying their assumptions into the larger GTA5 comparison.

### Progress Update - 2026-10-23 01:17 UTC

#### Post-LEA full default GTA5 validation

- The fresh no-cache GTA5 run using `services/analyzers/tests/cli/gta5_default_without_aif.json`, the matched Ghidra function and string oracles, and the rebuilt `analyzer_cli.exe` completed with exit code 0 and `completed_with_tolerated_errors`. The analyzer elapsed time was 688,960 ms (11m28.960s). Differential artifacts are in `build/analyzer_cli_results/gta5_default_without_aif/post_lea_reference_20261023/`; the progress and summary JSON files were written, and the differential report contains the 605,781,865-byte native trace.
- Function totals are 148,721 native and 157,146 Ghidra. There are 148,693 exact address/body matches, 8,432 Ghidra entries missing in native, 7 native-only entries, and 21 body-range mismatches. The oracle also reports one call-fixup mismatch and zero no-return mismatches, for 8,461 function-related errors. The body-range mismatch count did not change from the preceding completed pass.
- String totals are 24,119 native and 24,972 Ghidra. The latest comparison reports 8,871 mismatches: 8,056 field/range mismatches, 811 missing expected strings, and 4 native-only strings. Analyzer attribution is 8,040 to `ASCII Strings`, 20 to `Reference`, and 811 with no native event. This is a substantial regression from the preceding completed pass's 389 string mismatches and is not accepted as an improvement. A representative ASCII mismatch at `0x14183AFA8` is native length 12 (`iostream`, including three zero padding bytes) versus Ghidra length 9; the current dossier has no targeted Ghidra Listing snapshot, so the row's creator and reference context remain unverified.
- The current raw native inventory is 6,286,343 instructions, 4,024,327 references, 293,657 defined data items, 410,003 stack variables, 14,245 bookmarks, 13,845 address tables, 4,839,310 constants, 436 symbols, and 24,119 strings. The reused matched Ghidra oracle has 6,381,692 instructions, 2,907,847 references, 545,534 data items, 418,187 stack variables, 22,110 bookmarks, 13,634 address tables, 809,185 symbols, and 24,972 strings. Except for functions and strings, these are inventory totals, not row-level differential counts.
- The largest native analyzer measurements were Disassemble Entry Points (192.5s), Constant Propagation (70.6s), and Decompiler Switch Analysis (68.7s). These per-analyzer elapsed values are measured independently and should not be summed to infer total wall time.

#### Targeted Ghidra probe for the string extent regression

- The wrapper-driven Ghidra analysis-only probe with `Disassemble Entry Points,Reference,ASCII Strings` completed in 255.20 seconds and analyzed 88,338 local functions. At `0x14183AFA8`, the final code unit is a string spanning `0x14183AFA8-0x14183AFB3` (12 bytes) with no incoming or outgoing references. This matches the native 12-byte ASCII result from the full profile but differs from the reused full-profile Ghidra oracle's 9-byte row, so an analyzer outside this three-analyzer subset changes the final Listing state.
- The second analysis-only probe with the full matched list completed in 1,524.62 seconds and analyzed 157,878 local functions. At the same target, Ghidra's final string spans `0x14183AFA8-0x14183AFB0` (9 bytes) and has one incoming `DATA` reference: source `0x140001B44`, operand 1, source type `ANALYSIS`. This confirms that an analyzer in the full profile provides a relation absent from the three-analyzer run and from the native full-run dossier. The Ghidra Java `OperandReferenceAnalyzer.addedCore()` iterates references already attached to CodeUnits in its callback set and processes each `CodeUnit.getReferencesFrom()` row, which is the relevant consumption path; the analyzer that produced this DATA relation is not yet identified.
- A follow-up three-analyzer Ghidra probe is now running for source `0x140001B44` to capture its instruction and function context. It uses the required wrapper and writes to `build/analyzer_cli_results/gta5_default_without_aif/probe_iostream_source_20261023/listing_probe.json`. The result is needed before selecting a native small-fixture hypothesis.
- The first wrapper attempt omitted the Python script path and failed in 0.14 seconds with вЂњPython script was not found.вЂќ The documented invocation was then used: `scripts/run_ghidra_python.bat tests/ghidra_analysis_oracle/data/run_ghidra.py @build/analyzer_cli_results/gta5_default_without_aif/probe_iostream_20261023.args`.
- Two PowerShell-only summary extraction attempts also failed while formatting nested object properties (under one second and 3.6 seconds); simpler targeted property selection produced the metrics above. These were reporting-command errors, not analyzer or build failures.

#### Performance and process reflection

- The GTA5 native run took 11m28.960s measured by the CLI and approximately 11m30s wall-clock from process start through summary output. It was run once with cache disabled, dashboard disabled, and telemetry disabled; the existing matched Ghidra oracle was reused. The long run was necessary to validate the aggregate behavior after the Reference changes, not repeated for iteration.
- Focused Reference and ASCII Strings test targets had already passed in 16.9s and 3.88s respectively in the preceding interval. The 96KB Ghidra fixture checks each took 13.2s and 12.0s. This GTA5 result uncovered a large string regression despite those fixture checks; Ghidra's three-analyzer GTA5 probe took 255.20s and its full matched analysis-only probe took 1,524.62s. Peak working set observed during the full probe stayed below about 2.3 GiB. A second small-scope Ghidra probe is running to inspect the DATA-reference source before a local fixture and native correction are chosen.
- Time spent after the previous update: about 12 minutes for the full native run, about 3 minutes so far for the targeted Ghidra probe, and approximately 3 minutes parsing inventories and differential samples. No parallel agent or worktree conflict occurred. The main inefficiency was starting the GTA5 run before proving the revised string behavior against a Ghidra fixture covering both referenced and unreferenced candidates; add that case before the next full run.

### Progress Update - 2026-10-23 04:39 UTC

#### Partial-register PARAM mismatch isolated with a small fixture

- Investigated the latest matched GTA5 string dossier for `0x1418488F0` (`INIT_LANDING_PAGE`). Ghidra records an interior PARAM at `0x141848901` from `MOV DL,1` at `0x1401AC4C4`; that instruction follows `LEA RDX,[0x141848920]`. Native had not materialized the same parameter reference, so Reference claimed a shorter same-start string before ASCII Strings could retain Ghidra's aligned extent.
- Extended [`test_parameter_pointer_reference.asm`](../services/analyzers/constant_propagation/tests/data/test_parameter_pointer_reference.asm) with a second 256-byte-aligned string and a `LEA RDX` / `MOV DL,1` / `CALL` sequence. The aligned base guarantees the byte write produces `text + 1`. Updated the Ghidra probe to check source, target, operand index, and 48-byte final Listing extent.
- The Ghidra probe passed: `MOV DL,1` at `0x14000101F` produced a PARAM to `0x140003101` with operand index 1, and both fixture strings ended at length 48. Before the native correction, the focused Constant Propagation test failed only on the partial-register assertion, reproducing the hypothesis.
- Original-source comparison: `SymbolicPropogator.addParamReferences()` reads the full register storage and uses the register value's last-set address; `VarnodeContext.addSetVarnodeToLastSetLocations()` also updates a parent register when a child register is written. Native previously stored p-code values only under exact Varnode identities and always emitted operand index zero for PARAM references.
- Updated [`constant_propagation.cppm`](../services/analyzers/constant_propagation/src/constant_propagation.cppm) so a partial write inside RCX/RDX/R8/R9 merges the written byte range into a known parent value, invalidates the parent on an unresolved write, and attributes the PARAM source to the child write. A 32-bit write zero-extends into its 64-bit x64 parent. PARAM operand indices now follow ABI argument positions. The patch remains a bounded x64 argument-register model; it does not claim full register-alias emulation for unrelated register families.
- Extended [`reference_tests.cppm`](../services/analyzers/reference/tests/reference_tests.cppm) so the selected Constant Propagation в†’ Reference в†’ ASCII Strings pipeline checks both PARAM relations and both final 48-byte strings. Updated analyzer README, port evidence, and fixture README to document the supported behavior and its limits.

#### Validation

- `scripts\\run_ghidra_python.bat services\\analyzers\\constant_propagation\\tests\\data\\run_ghidra_parameter_pointer_reference.py services\\analyzers\\constant_propagation\\tests\\data\\test_parameter_pointer_reference.exe . build\\analyzer_cli_results\\gta5_default_without_aif\\parameter_pointer_partial_write_20261023.json` passed in 29.65s.
- Before the fix, `services\\analyzers\\constant_propagation\\build.bat --test --gtest_filter=ConstantPropagationAnalyzer.AddsParameterReferenceForInteriorPointerArgument` reached the test and failed on the expected missing `MOV DL,1` PARAM relation. After the fix, that focused case passed; `services\\analyzers\\constant_propagation\\build.bat --test` passed the complete Constant Propagation test executable (0.61s test time).
- `services\\analyzers\\reference\\build.bat --test --gtest_filter=ReferenceAnalyzerTest.ParameterInteriorReferenceProducesAlignedString` passed the end-to-end relation/string regression (0.48s test time).
- `cmd.exe /d /c build_parameter_pointer_reference.bat` successfully rebuilt the final fixture in 3.29s after correcting the batch wrapper's delayed expansion of `ProgramFiles(x86)` inside a parenthesized block. Earlier fixture build attempts failed on MASM's unsupported segment `ALIGN 100h`, an invalid location-counter expression, and then a batch-path parsing error; these were fixture setup errors, not analyzer failures.
- `.uild.bat analyzer_cli` rebuilt the CLI successfully in about 58s. A filtered all-analyzer build first spent roughly 4m38s waiting at CMake/vcpkg configuration while another checkout held the shared vcpkg lock, then failed in an unrelated variadic analyzer test's missing module dependency. Two parallel focused retries hit an MSVC C3474 BMI output failure; serializing the focused module build (`CMAKE_BUILD_PARALLEL_LEVEL=1`) removed that transient failure. No broad clean was run, preserving the large GTA5 results and oracle files.
- The latest matched GTA5 baseline still predates this partial-register fix. A new no-cache 50-minute-watchdog GTA5 run is the next validation step; results must be compared against the matched `matched_20261022/ghidra/functions.json` and `strings.json` and written to a separate output directory.

#### Performance and process reflection

- Approximately 49 minutes of wall-clock time elapsed since the previous report update. Active source/oracle inspection and editing are estimated at 15 minutes; Ghidra fixture analysis took 29.65s; focused builds/tests took approximately 4 minutes of actual compiler/test time; the first broad build incurred roughly 4m38s of vcpkg/CMake lock wait. The failed unrelated filtered build added about 2m20s before failing, and the two parallel focused build failures took 19.4s and 11.6s. These durations are estimates from tool wall times and the build's reported configure duration.
- The first root build invocation omitted the PowerShell current-directory prefix and failed command resolution in 0.66s; it was rerun through the module wrapper. Two MSVC module builds failed due output/ordering errors before the focused build was limited to one job. The one-job build passed the regression before the native code change (expected red) and passed afterward (green); then the full Constant Propagation target and the Reference pipeline regression both passed.
- The build script defaults to Visual Studio 18 Insiders, while the fixture builder's `vswhere` path selects VS 2022. The C++ build passed after lowering parallelism to one job; no source/toolchain changes were made in response to those environment failures. No agent or worktree conflict occurred, although a main-checkout CTest delayed the shared vcpkg lock.
- Efficiency improvement for the next iteration: reuse the already-configured module build, set `CMAKE_BUILD_PARALLEL_LEVEL=1` while the C++ module BMI issue is active, and use the focused fixture/pipeline tests before spending another 10-16 minutes on GTA5.

### Progress Update - 2026-10-23 02:06 UTC

#### Narrow Ghidra probe for the `iostream` source address

- Ran the wrapper-driven, analysis-only Ghidra profile with `Disassemble Entry Points`, `Function Start Search`, `Reference`, and `ASCII Strings`, probing both `0x140001B44` and `0x14183AFA8`. The measured Ghidra auto-analysis time was 331.11 seconds; it analyzed 88,359 local functions. The source remains undefined at `0x140001B44`, with no instruction, function, or references; the `iostream` target remains a 12-byte unreferenced string. Therefore Function Start Search by itself does not explain the full-profile source instruction/reference.
- The full matched profile probe still shows a 9-byte `iostream` string with an incoming analysis DATA reference from `0x140001B44`. The source address is not present in the function oracle. The behavior requires an analyzer interaction beyond the four-analyzer probe; the result does not identify which analyzer supplies that interaction.
- Read the original Ghidra `FunctionAnalyzer.java`, `OperandReferenceAnalyzer.java`, `DataOperandReferenceAnalyzer.java`, `ScalarOperandAnalyzer.java`, and `ConstantPropagationAnalyzer.java`. The original Subroutine References analyzer creates functions only for existing direct-call references. The Reference analyzer can validate and disassemble eligible memory-reference targets, so a relation that first points to this code address could explain an unowned instruction remaining in Listing; no such incoming edge has yet been captured for this address.
- Examined the executable bytes at the candidate source. `0x140001B44` is `LEA RAX,[RIP+0x183945D]; RET`, whose effective target is `0x14183AFA8`. The raw PE also has a relocated DIR64 pointer cell at `0x14183AF80` (`.rdata`, raw file offset `0x1838980`) containing `0x140001B44`; this cell is 0x28 bytes before the `iostream` string. This is new concrete evidence that a pointer-table or pointer-reference path may expose the source code, but its incoming Listing relation and the analyzer that interprets it remain unverified.
- No production source or fixture was changed in this interval. Do not treat the 331-second probe as validation of a fix; it only rules out Function Start Search running alone as the cause.

#### Validation and process reflection

- Exact command: `scripts\\run_ghidra_python.bat tests/ghidra_analysis_oracle/data/run_ghidra.py @build/analyzer_cli_results/gta5_default_without_aif/probe_iostream_fss_20261023/probe.args`; it exited 0 and wrote `probe_iostream_fss_20261023/listing_probe.json`. The process initialized through the required wrapper and completed its analysis normally. Its only runtime artifact is this bounded Listing snapshot and the wrapper log; no GTA5 oracle was regenerated.
- This probe took 331.11 seconds for analysis. The surrounding source inspection and raw PE pointer scan took under two minutes. No fixture test or native build ran because no implementation hypothesis was confirmed; running either now would not verify a code change. No full backend suite, full Ghidra re-run, cache, telemetry, or parallel worktree was used.
- The first observation of the wrapper session returned only an intermediate status, and the final Python output was collected from the existing command session after completion. One premature directory check ran before the probe wrote its JSON, then the completed result was read successfully; this added one unnecessary read but did not require re-running the expensive analysis.

#### Remaining diagnostic question

- Determine which full-profile analyzer creates the incoming reference or otherwise schedules disassembly of the relocated pointer target `0x140001B44`. The next experiment should first reproduce the `.rdata` relocated code pointer plus the `LEA`-to-string leaf in a small PE fixture and compare Ghidra/native Listing changes under the smallest analyzer set that exercises pointer-table and Reference handling. Then add a focused native regression test before modifying production behavior.

### Progress Update - 2026-10-23 03:50 UTC

#### Latest completed GTA5 comparison

- The latest full matched-oracle run remains `build/analyzer_cli_results/gta5_default_without_aif/post_reference_event_replay_20261023/`. It used the `default` profile with AIF and Decompiler Parameter ID disabled, cache disabled, unlimited instruction/event limits, and a 50-minute analysis watchdog. Elapsed time was 624,734 ms (10m24.734s); status was `completed_with_tolerated_errors`.
- Final counts: Ghidra/native functions 157,146/148,723; strings 24,972/24,292; instructions 6,381,692/6,287,698; references 2,907,847/4,033,916; defined data 545,534/295,785; stack variables 418,187/410,004; bookmarks 22,110/14,245. These are entity inventory totals, not normalized mismatch counts.
- The function differential has 8,470 rows: 8,430 Ghidra-only entries, 7 native-only entries, 21 functions with different body ranges, 11 thunk-status differences, and one call-fixup difference. Net function count deficit is 8,423. Strings have 7,534 differential mismatch rows; the final inventory reports 17,007 matching rows, 685 missing native rows, 5 native-only rows, and 7,280 rows with field mismatches. Inventory mismatch categories overlap with analyzer-output mismatch accounting.
- The summary remains the pre-PARAM-fix baseline. This report entry does not claim that the current uncommitted reference change has reduced any GTA5 mismatch.

#### PARAM reference discrepancy and local correction

- The targeted Ghidra fixture confirmed that `SymbolicPropogator.handleFunctionSideEffects()` adds a PARAM reference for an interior pointer passed in the Windows x64 RCX argument register. Ghidra attributes the relation to the last instruction that wrote RCX and points it to the interior byte in the mapped string.
- Added the typed `ReferenceKind::parameter` mapping through analyzer events, durable core reference events, SQLite projection, and CLI differential/reporting switches. Native Constant Propagation now checks mapped pointer values in RCX/RDX/R8/R9 before call clobbering, emits the relation at the last register write, and records aggregate telemetry counts.
- Added and Ghidra-verified `test_parameter_pointer_reference.asm`, a Constant Propagation unit regression, a Reference pipeline regression asserting the exact 48-byte string extent, and a project projection replay assertion for PARAM persistence. Updated module README, port evidence, fixture README, and core domain navigation.
- Validation passed: `build.bat project --test --gtest_filter=SoftwareModelReferenceProjection.AnalyzerReferenceSetsReplaceReplayAndFingerprintExactRows` (27.58s); `build.bat constant_propagation --test --gtest_filter=ConstantPropagationAnalyzer.AddsParameterReferenceForInteriorPointerArgument` (28.77s); `build.bat reference --test --gtest_filter=ReferenceAnalyzerTest.ParameterInteriorReferenceProducesAlignedString` (31.64s including the final CTest wait; test execution 4.55s). The project test initially failed because assertions assumed a fixed ordering of heterogeneous reference rows; the test was corrected to match stable IDs, then passed.

#### GTA5 rerun build blockage

- The first `build.bat analyzer_cli --start ...` invocation did not reach analysis. MSVC failed while producing the `pe_loader@synth_0` module interface with C3474, `could not open output file ...3cb1a8930b61.bmi`. A retry of `build.bat analyzer_cli` with `CMAKE_BUILD_PARALLEL_LEVEL=2` failed at the same generated BMI in 33s. The BMI is an old build artifact, no process held it open, free disk was about 8.8 GB, and free physical RAM about 10.7 GiB; an independent main-checkout CTest and another worktree build were present but had separate build directories, so they are not established as the cause.
- A direct attempt to remove only that generated BMI was rejected by command policy as blocked. The supported root clean mode removes the entire build directory, which currently contains about 27.4 GB including 3.5 GB of analyzer results and the matched oracle; it was not run because that would erase the active evidence and reports. The next step is to find a supported way to regenerate only the stale module artifact or otherwise rebuild without deleting those results, then rerun the full no-cache GTA5 profile into a new directory.

#### Process reflection

- The overall objective has been active for approximately 37h30m since this task report was created; that includes unattended intervals and is not equivalent to focused labor. This update's focused commands spent about 4m42s in builds/tests, plus roughly 20s in inventory/process checks; editing and source reading are estimated at 2-3 minutes. There was no full GTA5 runtime in this interval because both CLI build attempts failed before analysis.
- The first project test build took about 141.6s because changing a core enum invalidated a wide C++ module dependency graph; its filtered test then failed in 2.56s on a brittle ordering assumption. The incremental corrected test took 27.58s. Two analyzer regressions passed on their first focused run. The initial `rg` attempt to inspect clean-mode syntax failed in 0.3s because the pattern began with `--`; rerunning with `rg --` succeeded. A first report-size command returned an uncollected session result; it was rerun once and took 5.0s.
- Avoid another broad clean of `build/`: it would remove the oracle and current differentials, and could consume significant rebuild time and storage. Prefer preserving the analysis artifacts while resolving the single stale BMI issue.

### Progress Update - 2026-10-23 13:44 UTC

#### Win64 CALL stack-state correction and full GTA5 validation

- Added a focused x64 MASM fixture for a return-address stack alias and retained a positive computed-call control case. The fixture is built by [`services/analyzers/constant_propagation/tests/data/build.bat`](../services/analyzers/constant_propagation/tests/data/build.bat), and the Ghidra comparison is recorded by [`run_ghidra_computed_call_within_parent.py`](../services/analyzers/constant_propagation/tests/data/run_ghidra_computed_call_within_parent.py). Ghidra does not infer the indirect target from the return address left by a prior CALL; the uncorrected native implementation did. The native correction restores the caller-visible Windows x64 RSP abstract state after p-code CALL while retaining the return-address store below RSP.
- The regression `ConstantPropagationAnalyzer.RestoresCallerStackBeforeResolvingLaterIndirectCall` failed before the source change and passed afterward. The valid in-body computed-call control `ConstantPropagationAnalyzer.PreservesValidComputedCallIntoExistingFunctionBody` also passed. The focused invocation passed both tests, and the complete Constant Propagation test target passed with `cmd.exe /c build.bat constant_propagation --test`.
- A GTA5 pass started at `2026-10-23T05:56:16.393Z` failed after `191,968` ms with `bad allocation` while `Non-Returning Functions - Known` indexed references. It had not completed analysis and produced no usable comparison. A retry with more available memory completed with cache disabled, the 23-analyzer `default` profile, AIF and Decompiler Parameter ID disabled, both matched function and string oracles, and no telemetry. It took `492,150` ms and returned `completed_with_tolerated_errors`.
- The completed retry counted 157,146 Ghidra functions and 148,724 native functions, a net native deficit of 8,422. It reported 8,424 missing oracle entries, 2 native-only entries, 19 body-range/instruction-count differences, 11 thunk-status differences, and 1 call-fixup difference. There were no no-return mismatches. The previous complete differential had 21 body-range differences; the two absent entries are `0x14137754C` and `0x14129EFC4`. Only `0x14137754C` is attributed here to the CALL stack-state correction: the progress trace shows the expected body `0x14137754C-0x141377B02` and 401 instructions, with no function created at the earlier spurious split addresses `0x141377583` or `0x1413776D9`. The cause of the other removed body mismatch has not been established.
- A second full run with differential dossiers and native bookmark export completed successfully in `671,240` ms. Its current function report is [`build/analyzer_cli_results/gta5_default_without_aif/after_call_stack_restore_differential_20261023/differential/index.md`](../build/analyzer_cli_results/gta5_default_without_aif/after_call_stack_restore_differential_20261023/differential/index.md); its string report is [`strings/index.md`](../build/analyzer_cli_results/gta5_default_without_aif/after_call_stack_restore_differential_20261023/differential/strings/index.md), with 256 sampled per-string dossiers; the full bounded progress, summary, bookmark export, and run log are alongside it. The function report lists 8,457 rows: 8,424 missing native entries, 2 native-only entries, 19 body/instruction differences, 11 thunk-status differences, and 1 call-fixup difference. The function oracle's `errors_detected` is 8,446 because that tally excludes the 11 thunk-status rows.
- String inventory: Ghidra has 24,972 defined strings and native has 24,291 (net deficit 681). The string differential reports 7,524 mismatches: 639 missing expected additions, 4 native-only rows, and 6,881 field mismatches in the live oracle accounting. The final inventory also reports 685 missing native rows, 7,271 field mismatches, 436 baseline mismatches, and 390 address overlaps with 297 extent differences; those inventory categories overlap and must not be added to the 7,524 analyzer-output mismatches.
- Other final counts are Ghidra/native instructions `6,381,692 / 6,287,709`, references `2,907,847 / 4,116,239`, defined data `545,534 / 295,740`, and stack variables `418,187 / 409,988`. References and data include different native and Ghidra type scopes, so these raw totals identify scale and drift, not a normalized equality check.
- Compared bookmark rows by address, category, and comment (the Ghidra file also has a `type` field that the native export does not). Ghidra has 22,110 rows and native 14,236; 11,624 rows match exactly. Ghidra categories absent natively include 8,000 `Found Code`, 2 `Bad Instruction`, 14 `Function ID Conflict`, and 7 `PE Header` rows. Native has 28 `Function Start Search` and 4 `Embedded Media` rows absent from the Ghidra inventory. `Address Table` counts are 13,634 versus 13,836. This comparison is a row-level count, not a claim that the analyzer-specific bookmark policy is already aligned.
- The current report identifies `0x14170E041` as a remaining Shared Return Calls body discrepancy: native added the function during that callback with many disjoint ranges, while Ghidra's oracle body contains only three instructions at `0x14170E041-0x14170E04F`. This is now the leading candidate for the next small fixture investigation; no production change has been made for it yet.

### Investigation continuation - 2026-10-23 13:51 UTC

- Resumed the active default-profile oracle-differential task in `C:\RE\wt\analyzer-oracle-min\re`. The latest detailed GTA5 run is still `after_call_stack_restore_differential_20261023`; no native analyzer process was running when this segment began.
- Next diagnostic target: inspect the per-function dossier and captured Shared Return Calls decisions for `0x14170E041`, then compare native body construction and the corresponding Ghidra `CreateFunctionCmd` path. No production changes are authorized by this investigation step until a focused Ghidra/native fixture demonstrates a reproducible behavioral delta.

#### Validation and performance/process reflection

- Focused validation: the two selected Constant Propagation regressions passed after the fix, then `cmd.exe /c build.bat constant_propagation --test` passed the complete analyzer test target (one CTest executable, `6.50` seconds in the prior measured invocation). No full backend suite was run, following the user's instruction to keep validation focused on analyzer tests.
- `cmd.exe /d /c "build.bat analyzer_cli > build\analyzer_cli_rebuild.log 2>&1"` completed in `11.5` seconds and reported `ninja: no work to do`; no duplicate broad build was needed. The invalid first retry command failed before launching because its output directory had not been created (`0.7` seconds); after creating the directory, the subsequent command ran normally.
- GTA5 runtimes in this update were `191.968` seconds for the failed allocation attempt, `492.150` seconds for the successful summary-only pass, and `671.240` seconds for the full function/string differential and bookmark export. The last run was longer because it wrote `8,457` function dossiers, 256 sampled string dossiers, a `607,290,572`-byte native trace, and JSON inventories. Its summary is `10.3 MB`, progress file `1.36 MB`, and bookmark export `1.78 MB`. The C: volume had about `59.6 GiB` free after the run.
- The successful analysis used about `14.9 GiB` private memory at sampled peaks; the lowest sampled available physical memory during the differential run was about `2.7 GiB`. The first `bad allocation` occurred under higher system pressure, and the later pass succeeded, so transient memory pressure is consistent with the failure, but the exact failed allocation has not been isolated.
- Bookmark comparison initially used a quadratic per-row lookup and was terminated after about `10` seconds when it showed no progress. Replacing it with address/category/comment hash sets produced the row counts in about `2.4` seconds. This is the only significant diagnostic retry beyond the GTA5 allocation retry. No agents or worktrees conflicted; all edits and artifacts remain in `analyzer-oracle-min`.

### Progress Check and Secondary-Range Probe - 2026-10-23 14:08 UTC

#### Current matched GTA5 differential

- The latest completed comparison remains `build/analyzer_cli_results/gta5_default_without_aif/after_call_stack_restore_differential_20261023/`, using 23 default-profile analyzers with AIF and Decompiler Parameter ID excluded. The matched Ghidra/native totals are 157,146/148,724 functions, 24,972/24,291 strings, 6,381,692/6,287,709 Listing instructions, 2,907,847/4,116,239 references, 545,534/295,740 defined data items, 418,187/409,988 stack variables, and 22,110/14,236 bookmarks.
- The function differential has 8,457 rows: 8,424 Ghidra-only entries, 2 native-only entries, 19 body-range/instruction-count differences, 11 thunk-status differences, and one call-fixup difference. The net function count deficit is 8,422. The string comparison has 7,524 mismatch rows; inventory difference is 681 fewer native strings. Reference and data-item totals have not been normalized to matching entity definitions.

#### Focused `0x14170E041` investigation

- Re-ran the existing Ghidra fixture probe through the required wrapper: `cmd.exe /d /c "scripts\run_ghidra_python.bat services\analyzers\shared_return_calls\tests\data\run_ghidra.py services\analyzers\shared_return_calls\tests\data\test_shared_return_calls.exe build\analyzer_cli_results\shared_return_body_symbol_probe_20261023.md"`. It passed in 17.525 seconds.
- On the ordinary-function fixture, the target at the higher owner's secondary body range has primary symbol type `Label`. Ghidra's raw `CreateFunctionCmd.getFunctionBody()` includes that target; the final candidate body excludes it only after `subtractBodyFromExisting()` carves the bytes already owned by the higher function. The general hypothesis that every secondary body-range start is a flow boundary is disproved. The fixture README now documents this distinction.
- The matched oracle body at `0x14170E041` is exactly three instructions: `CMP R15,0x14`, `JC 0x14133B405`, and `JMP 0x14133AF12`. The conditional branch reaches the secondary range of the existing thunk at `0x14133AE9C`; that thunk's second range contains `JMP 0x140C7DCD9`.
- Native trace chronology shows `0x140C7DCD9` was created by Shared Return Calls at sequence `428353` / about `135.664` seconds, before `0x14170E041` was requested at sequence `834010` / about `272.674` seconds. Thus the native extra final range `0x1447C4996-0x1447C499F` is not yet explained by failure to stop at the `0x140C7DCD9` function entry. No production behavior was changed; the extra native range remains an open tracing question.
- The Ghidra runner diagnostic itself was already added immediately before this continuation and is covered by the successful wrapper invocation above. This continuation changed only the fixture documentation and this execution report.

#### Process reflection

- This checkpoint spans about 17 minutes from the previous report marker; focused command execution took under a minute, with the remainder spent reading the dossier, oracle artifacts, and trace chronology. The Ghidra fixture probe took 17.525 seconds; no native build, native test, or GTA5 rerun was appropriate because no production hypothesis was confirmed. One streamed native-trace search needed a single completion read after the command runner yielded early; no analysis rerun was needed.
- The next efficient step is to isolate which native control-flow edge reaches `0x1447C4996` and verify whether the corresponding code unit was in Ghidra's Listing when its function body was constructed. Only after a fixture reproduces that timing/flow difference should production code or a native regression be changed.

### Default-Profile Goal Reconfirmed - 2026-10-23 14:20 UTC

- The user reconfirmed the active objective: compare the complete default GTA5 analyzer profile, excluding Aggressive Instruction Finder and Decompiler Parameter ID (and analyzers disabled by the checked-in default profile), and eliminate mismatches across every produced entity type. The existing active goal already has this scope; it remains active.
- Confirmed the latest completed GTA5 comparison is still [`after_call_stack_restore_differential_20261023`](../build/analyzer_cli_results/gta5_default_without_aif/after_call_stack_restore_differential_20261023/differential/index.md). No native `analyzer_cli` or Ghidra analysis process was active. A GUI `javaw` Ghidra process was present and was left untouched.
- Rechecked the matched Ghidra configuration against the native profile. Ghidra's summary records `Subroutine References.Create Thunks Early = true`; native `AnalysisOptions` has only `create_only_thunks`, which is a target filter and is `false` in the GTA5 profile. This is a concrete scheduling/configuration mismatch to resolve before treating the two runs as fully paired.
- Source comparison: Ghidra's `CreateThunkAnalyzer` extends `FunctionAnalyzer`, is default-enabled, and runs at `BLOCK_ANALYSIS.after().after()` (priority 202); ordinary `FunctionAnalyzer` runs at `CODE_ANALYSIS.before()` (priority 399), which matches the native `SubroutineReferencesAnalyzer` priority. The native registry currently has no separate priority-202 early-thunk callback. Ghidra's `getThunkedAddr()` checks already-present Listing instructions and recognizes simple flow before its bounded p-code side-effect analysis.
- This is only a verified profile/scheduler discrepancy so far, not a proven explanation for the full 8,424 Ghidra-only function entries. The next step is a small fixture that isolates early thunk scheduling and verifies its output before implementing a native equivalent. No production source was changed and no test/build/GTA5 rerun was performed in this segment.

#### Validation and process reflection

- Commands run in this segment were read-only source, configuration, report, process, and worktree inspections. The process check took about 0.37s; the latest-output listing took about 0.19s; source searches and reads took under 3s each. No expensive GTA5 or Ghidra analysis was repeated.
- Failed inspections were tooling errors, not product failures: one guessed Ghidra source path for `AnalysisPriority.java` was wrong (0.15s); two `rg` patterns had over-escaped braces (about 0.06s each); and a PowerShell wildcard passed literally to `rg` for a fixture directory failed with path error 123 (about 0.17s). Re-running with the actual source path and fixed-string search succeeded. No worktree conflict or build lock occurred.
- Investigation time was about 2m13s from 14:20:06 to 14:22:19 UTC; editing/build/test/wait time was zero in this segment. Next, use the existing fixture PE and its Ghidra runner to make one focused behavior test before touching scheduler or analyzer code.

### Progress Update - 2026-10-23 14:39 UTC

#### Current GTA5 mismatch counts and new validation

- The latest completed whole-GTA5 comparison is still `build/analyzer_cli_results/gta5_default_without_aif/after_call_stack_restore_differential_20261023/`; its native run completed at `2026-10-23T13:44:13.073Z` after 671.240 seconds. It predates the early-thunk implementation below and must not be represented as post-fix evidence.
- That saved snapshot has 157,146 Ghidra functions and 148,724 native functions (native deficit 8,422). Its 8,457 differential rows comprise 8,424 Ghidra-only entries, 2 native-only entries, 19 body-range/instruction-count differences, 11 thunk-status differences, and one call-fixup difference.
- It has 24,972 Ghidra strings and 24,291 native strings (681 fewer native inventory entries); the string differential has 7,524 mismatch rows: 7,520 missing-or-mismatched expected strings and 4 native-only strings. The matched string rows number 17,016. Other snapshot counts remain 6,381,692/6,287,709 instructions, 2,907,847/4,116,239 references, 545,534/295,740 defined data, 418,187/409,988 stack variables, and 22,110/14,236 bookmarks. Reference and defined-data totals use different row scopes and are not direct equality checks.
- The Ghidra fixture now enables the nested `Subroutine References.Create Thunks Early` option and exports thunk targets. The fixture oracle reports two thunks, at `0x140001144 -> 0x140001050` and `0x140001208 -> 0x140001068`, among eight newly created functions.
- The new native `EarlyThunkPassCreatesOnlyRecognizedThunkTargets` regression was first run before implementation and failed on the missing thunk function as expected; after implementing the priority-202 pass, the focused Subroutine References CTest passed, including `MatchesGhidraDeltaAndCreatesBodiesSynchronously` and the new early-thunk case. The early pass processes code-added source addresses and uses outgoing-reference indexes; candidate targets are sorted/deduplicated in a vector. This avoids scanning the global edge list per callback and avoids a tree node per source instruction. No GTA5 performance benefit is claimed until the new whole-image run completes.
- `build.bat analyzer_cli` completed successfully in 67.7 seconds at `CMAKE_BUILD_PARALLEL_LEVEL=1`. `analyzer_cli --help` ran successfully after locating the actual executable at `build/analyzer_cli.exe`. A CLI smoke run using the checked-in `minimal` profile on `test_analyzers_integration.exe` completed in 1.026 seconds and parsed `create_thunks_early=true`; it produced 340 functions and 10,977 instructions in its local inventory.
- A new uncached full-profile GTA5 native comparison has started at `build/analyzer_cli_results/gta5_default_without_aif/after_early_thunks_20261023/`. It uses the matched Ghidra `functions.json` and `strings.json`, the `gta5_default_without_aif` profile, no analysis time limit, and writes progress, summary, function/string differential dossiers, and native bookmark inventory. Results are pending; until this finishes, the counts above remain the last valid complete-GTA5 totals.

#### Validation commands and process reflection

- Passed: `services/analyzers/subroutine_references/build.bat --test --gtest_filter=SubroutineReferencesIntegrationTest.EarlyThunkPassCreatesOnlyRecognizedThunkTargets:SubroutineReferencesIntegrationTest.MatchesGhidraDeltaAndCreatesBodiesSynchronously` (CTest executable runtime 0.85s; CTest total 1.93s; the dependent serial build completed with the tests).
- Passed: `build.bat analyzer_cli` (67.7s; `RelWithDebInfo`; one build job; MSVC emitted pre-existing DLL-interface and CRT deprecation warnings but no errors).
- Passed: `build/analyzer_cli.exe --help` (0.25s), and `build/analyzer_cli.exe --exe services/analyzers/tests/data/test_analyzers_integration.exe --config minimal --no-oracle --summary-json build/analyzer_cli_results/thunk_early_cli_fixture_summary.json --progress-json build/analyzer_cli_results/thunk_early_cli_fixture_progress.json --no-dashboard --no-telemetry` (1.23s process wall time, 1.026s reported analysis).
- Started, pending: `build/analyzer_cli.exe --exe C:/Users/Fleynaro/Downloads/GTA5.exe --config services/analyzers/tests/cli/gta5_default_without_aif.json --oracle build/analyzer_cli_results/gta5_default_without_aif/matched_20261022/ghidra/functions.json --strings-oracle build/analyzer_cli_results/gta5_default_without_aif/matched_20261022/ghidra/strings.json --summary-json build/analyzer_cli_results/gta5_default_without_aif/after_early_thunks_20261023/summary.json --progress-json build/analyzer_cli_results/gta5_default_without_aif/after_early_thunks_20261023/progress.json --differential-report build/analyzer_cli_results/gta5_default_without_aif/after_early_thunks_20261023/differential --native-bookmarks-json build/analyzer_cli_results/gta5_default_without_aif/after_early_thunks_20261023/native_bookmarks.json --no-time-limit --no-dashboard`. It is a no-cache full correctness run; the profile has AIF and Decompiler Parameter ID disabled and permits all oracle mismatches so the report can finish.
- Small tooling retries: the first guessed executable path (`build/services/analyzers/tests/analyzer_cli.exe`) failed in 0.39s; `rg --files build` could not find the ignored build output (5.3s). `Get-ChildItem -Recurse -Filter analyzer_cli.exe` found the correct root-level executable in 1.59s. These were path/discovery errors, not code or CLI failures.
- For the new run, sampled pre-launch resources were 14.21 GiB free physical memory and 54.89 GiB free on C:. The prior full differential peaked near 14.9 GiB private memory, so this run may put pressure on physical memory; no memory failure has been observed in this run so far. No cache is configured, no full backend test suite was run, and no worktree/agent conflict occurred.
- This interval spans approximately 20 minutes from the 14:20 UTC report checkpoint. Source/oracle inspection and coding accounted for roughly 10 minutes; the focused analyzer build/test and CLI build/smoke commands used about 2 minutes of process wall time; the Ghidra fixture and final GTA5 run account for the remaining wait, with the latter still active. The CLI output-path mistake and build-directory discovery added roughly 7 seconds. The CLI target build rebuilt 70 tasks because of changed shared analyzer/configuration modules; subsequent focused validation can reuse the configured build.

### Progress Update - 2026-10-23 14:59 UTC

#### Fresh post-thunk GTA5 differential

- The uncached `gta5_default_without_aif` run completed with `completed_with_tolerated_errors`; Aggressive Instruction Finder and Decompiler Parameter ID were disabled, the 50-minute limit was disabled, and both matched `functions.json` and `strings.json` oracles were supplied. Analysis stages completed in about 914 seconds; CLI finalization and differential output completed in `1,018.298` seconds total (16m58s). Artifacts are under [`after_early_thunks_20261023`](../build/analyzer_cli_results/gta5_default_without_aif/after_early_thunks_20261023/).
- Final functions are 148,722 native versus 157,146 Ghidra (net deficit 8,424). The function index contains 8,452 discrepancy rows: 8,425 Ghidra-only entries, 1 native-only entry, 19 body-range/instruction-count differences, 6 thunk-status differences, and 1 call-fixup difference. Relative to the pre-thunk run, total discrepancy rows fell by 5 and thunk-status mismatches fell from 11 to 6; body mismatches stayed at 19, while the net function-count deficit grew from 8,422 to 8,424. Therefore the early phase is paired with Ghidra and removes some thunk-status differences, but it does not explain or materially resolve the missing-function gap.
- Strings remain 24,291 native versus 24,972 Ghidra, with 7,524 mismatch rows: 7,520 missing-or-mismatched expected string rows and 4 native-only rows. The string differential did not improve. Other inventory totals are 6,287,709 native versus 6,381,692 Ghidra instructions; 4,116,243 native versus 2,907,847 Ghidra references; 295,740 versus 545,534 defined data items; 409,988 versus 418,187 stack variables; and 14,236 versus 22,110 bookmarks. Reference and data totals are not equivalent row scopes, and only function/string rows currently have detailed differential indexes.
- Current oracle evidence for the 8,425 missing native entries: 8,421 are in executable memory; native decoded an instruction at only 732 of those entry points; 8 addresses lie inside another native function body; zero have a retained native function-candidate proposal; 758 have some incoming native reference, including 711 with an incoming jump and 157 with incoming data (these reference categories can overlap); none has an incoming native CALL. This directs the next investigation toward function-start discovery/initial disassembly rather than another thunk-only change.
- Representative missing entry `0x141042D78` has a 15-byte Ghidra body with four instructions, no incoming CALL/JUMP, no native function owner or candidate, and no native instruction decoded during analysis; an isolated native decode succeeds with a six-byte first instruction. The raw GTA5 `.text` bytes at that address begin `38 91 0E 3B 00 00 74 06 88 91 0E 3B 00 00 C3`, which is a small unreferenced leaf without a conventional prologue. This is a promising Function Start Search case, but its exact Ghidra discovery path is not yet proven.
- Analyzer aggregate deltas in the fresh run: `Create Thunks Early` ran 16 times for 1.52 seconds and reported 687 function creations; `Disassemble Entry Points` created 3,107 functions; `Subroutine References` created 9,441; `Function Start Search` ran once, created 28 functions, and proposed 5,297 candidates. These producer totals support the need to compare native candidate matching and delayed action handling against the Java source, but they do not assign the missing entries to a single analyzer.

#### Validation, telemetry, and process reflection

- Passed in the prior checkpoint: the focused Subroutine References tests for early-thunk-only behavior and the Ghidra synchronous-body delta; `build.bat analyzer_cli`; and a 1.026-second minimal CLI fixture smoke run that parsed `create_thunks_early=true` and completed. The Ghidra fixture report confirmed two thunk targets (`0x140001144 -> 0x140001050`, `0x140001208 -> 0x140001068`).
- The full GTA5 CLI run produced the function and string differential indexes, 8,452 function dossiers, 256 sampled string dossiers, a 607,759,172-byte native trace, bookmarks JSON, progress JSON, and summary JSON. The saved run has no cache and did not time out. No full backend suite was run; validation remained focused on the changed analyzer and CLI.
- The terminal emitted at least 882,600 OpenTelemetry SDK warning occurrences during finalization, printed in hundred-event increments by the existing handler in [`telemetry.cppm`](../observability/cpp/telemetry.cppm). The CLI still completed and wrote its summary; the warning messages themselves are intentionally discarded by the handler, so their cause is not yet known. They are not the oracle discrepancy count. Future correctness runs may use `--no-telemetry` when OTel diagnosis is not the purpose, while retaining analyzer instrumentation and native differential traces; no such rerun is planned solely to reproduce this completed result.
- A first attempt to read `summary.json` occurred before CLI finalization wrote the file and failed in about 2.2s; a later read succeeded after completion. One PowerShell formatting expression for analyzer state failed to bind `-join` (about 0.6s) and was corrected. These were timing/shell-query mistakes, not product failures. The earlier wrong CLI executable path and ignored-build `rg` lookup are recorded in the preceding update.
- This interval spans about 20 minutes from the prior report checkpoint. The GTA5 native analysis and artifact finalization took 16m58s; focused JSON/index review, Ghidra/native source inspection, and run monitoring used roughly 3 minutes. Peak observed native private memory was about 14.9 GiB; free physical memory remained above 2.5 GiB and recovered to 7.5 GiB after process exit. No allocation failure, timeout, worktree collision, or cache use occurred. The next step is a function-start fixture reproducing a valid, unreferenced leaf start, followed by a source-level comparison with Ghidra's BytePatterns analyzer before another GTA5 pass.

### Oracle Scope and Current Count Check - 2026-10-23 15:08 UTC

- Re-read the matched Ghidra snapshot's [`SUMMARY.md`](../build/analyzer_cli_results/gta5_default_without_aif/matched_20261022/ghidra/SUMMARY.md) and the native differential index to verify the count comparison scope. The Ghidra snapshot explicitly lists 22 enabled analyzers and reports zero Aggressive Instruction Finder bookmarks; AIF and Decompiler Parameter ID are absent from the explicit selected analyzer list. Thus the 157,146/148,722 function and 24,972/24,291 string counts are from the requested matched analyzer set, not the older all-analyzer oracle.
- The fresh native run finished at `2026-10-23T14:56:12Z` with 148,722 functions and 24,291 strings; the matched Ghidra snapshot has 157,146 functions and 24,972 strings. The net deltas are 8,424 functions and 681 strings. The 8,452 function-diff rows comprise 8,425 Ghidra-only, one native-only, 19 body-range/instruction-count, six thunk-status, and one call-fixup rows. The 7,524 string-diff rows include missing or field-mismatched strings and four native-only strings; they are not the net string-count delta.
- Rechecked the representative Ghidra function records: `0x1403AB974` is an ordinary function with a two-instruction body, one called function, and one calling function; `0x141042D78` is an ordinary four-instruction function with no recorded callers or callees. This confirms the current missing-function samples are not all one call-reference case. The matched Ghidra export does not include analyzer-origin tracing, so function provenance still needs a focused fixture or a targeted instrumented Ghidra run.
- No code or tests changed during this count/scope check. A broad `ConvertTo-Json -Depth 7` accidentally serialized the 10 MB summary's nested per-string comparison into tool output; it yielded no additional finding and should not be repeated. The next investigation remains a small fixture for an unreferenced no-prologue leaf, with Ghidra and native behavior checked before any analyzer modification.

### Count checkpoint and differential tracing progress - 2026-10-23 15:46 UTC

#### Current matched GTA5 inventory

- Reconfirmed the latest completed no-cache native run against the matched Ghidra 12.1.3 oracle. Ghidra/native inventories are: functions `157,146 / 148,722`; strings `24,972 / 24,291`; instructions `6,381,692 / 6,287,709`; references `2,907,847 / 4,116,243`; defined data `545,534 / 295,740`; stack variables `418,187 / 409,988`; bookmarks `22,110 / 14,236`.
- Function diff rows: `8,425` Ghidra-only entries, `1` native-only entry, `19` body-range/instruction-count differences, `6` thunk-state differences, and `1` call-fixup difference (`8,452` rows total). The net function deficit is `8,424`, distinct from the Ghidra-only row count.
- String diff rows: `7,524` (missing or field-mismatched expected rows plus `4` native-only rows); the net string inventory gap is `681`. Raw references and defined-data counts have differing entity scopes and are not normalized mismatch totals.

#### Differential tracing implementation and fixture checks

- Completed an optional, address-filtered JSONL differential trace in the isolated Ghidra 12.1.3 source worktree `C:\RE\wt\ghidra-sra-trace-1213`. The trace records analyzer callback entry/exit, filtered function candidates queued through `AutoAnalysisManager.createFunction`, and function creation events when the command path reports them. Filtering an `AddressSetView` iterates only the configured filter values; for the usual small diagnostic filter, cost scales with that filter rather than the full code range.
- The prepared source worktree builds `:Base:jar`. Its output is copied only into a disposable install under the native worktree's ignored `build` directory. PyGhidra loads `AnalyzerTelemetry` from `Ghidra/Framework/Generic/lib/Base.jar`, so the smoke setup updates both packaged copies. Compatibility overloads preserve the installed 12.1.3 telemetry call signatures.
- The Function Start Search fixture passes under this instrumented runtime. Its valid filter has two addresses; the JSONL records a `function_candidate` for `0x140005003` from `Function Start Search` and records no candidate for the GTA5-derived no-prologue leaf at `0x140005010`. Ghidra leaves that leaf without a function. The separate native focused target passed earlier with `cmd.exe /d /c "build.bat function_start_search --test"` (8.995 seconds; all four tests passed).
- Three attempts were needed to bring up the instrumented Ghidra fixture: a compact filter JSON was ignored by the line-based reader (exit 2, about 9 seconds); first runtime replacement targeted the wrong duplicate jar (missing API, exit 1, about 5 seconds); partial class replacement then exposed a stale inner-class field linkage error (exit 1, about 11 seconds). The isolated copy was corrected by replacing all compiled `AnalyzerTelemetry*.class` files and preserving the packaged API; the next fixture run passed in about 8 seconds. One PowerShell trace-format command also failed due to an `else` separator typo (under 1 second) and was corrected. These were diagnostic harness/runtime assembly issues, not analyzer failures.
- Gradle `:Base:jar` was run three times while evolving the trace: approximately `37`, `23`, and `37` seconds, each successful. The repeated builds were limited to the Java module whose instrumentation changed; no whole Ghidra distribution build was run.

#### GTA5 trace in progress

- Started a fresh analysis-only run on the same `GTA5.exe`, using the exact 22 enabled analyzers listed in the matched `matched_20261022/ghidra/SUMMARY.md` and excluding AIF and Decompiler Parameter ID by explicit selection. The run uses the version-matched isolated Ghidra 12.1.3 copy and filters candidate events to `0x141042D78`, `0x1403AB974`, and `0x14170E041`; it does not write per-function Markdown or JSON inventories. Command response file: [`build/gta5_differential_trace.args`](../build/gta5_differential_trace.args). Trace destination: [`build/gta5_candidate_trace_20261023.jsonl`](../build/gta5_candidate_trace_20261023.jsonl).
- Pre-launch free physical memory was about `13.9 GiB`. The analysis is still running; no GTA5 trace conclusions have been drawn yet.

#### Process reflection

- From the prior report checkpoint at 15:08 UTC through this checkpoint, roughly 38 minutes elapsed. Focused Java builds consumed about 97 seconds total; five short Ghidra fixture/probe attempts consumed about 42 seconds, while most of the interval was spent tracing duplicate runtime class loading and preserving API compatibility. The isolated runtime required one full 720 MB copy, then only module-jar replacement. No agent or worktree conflicts occurred.
- The failed first filter attempt showed that `read_differential_address_filter` expects one `entry_address` property per line; using the existing oracle JSON formatting fixed it. Before another large trace, verify the filter count in `trace_started` so an empty filter cannot accidentally enable every event.

### x86 propagation analyzer mapping and trace progress - 2026-10-23 15:54 UTC

- Investigated the apparent `Constant Propagation` profile difference. The native [`constant_propagation/GHIDRA_PORT.md`](../services/analyzers/constant_propagation/GHIDRA_PORT.md) documents a split port of Ghidra's `ConstantPropagationAnalyzer` and its x86 integration. In the original source, [`X86Analyzer.java`](../../../../wt/ghidra-sra-trace-1213/Ghidra/Processors/x86/src/main/java/ghidra/app/plugin/core/analysis/X86Analyzer.java) extends `ConstantPropagationAnalyzer`; its `canAnalyze()` claims x86 programs, so Ghidra registers one concrete `x86 Constant Reference Analyzer` rather than a separate x86 `Constant Propagation` toggle. The native default runs both `constant_propagation` and `x86_constant_reference` implementations, so the correct mapping is two native components to one Ghidra analyzer family. The 22-analyzer Ghidra list includes the x86 analyzer and is the expected source-side family count.
- Verified by a small PyGhidra probe using the instrumented 12.1.3 runtime and `--analyzers "Constant Propagation"`: configuration returned `Analyzer configuration failed: Ghidra exposed no enabled analyzers after configuration` (14.3 seconds). This is expected for the x86 executable; it does not prove that Ghidra lacks the base class. The subsequent source read established the inheritance and x86 registration behavior. The currently running GTA5 trace remains on the correct explicit set and is not being restarted.
- The GTA5 trace started at `2026-10-23T15:47:27Z` and its filter reports exactly three addresses. At the 15:53 checkpoint it had written about `31.6 MB` and passed sequence `100,121`; most volume is scheduler analyzer lifecycle callbacks, not candidate addresses. The target-address filter is working (`rg` found no target mutation/candidate event yet at this checkpoint). Ghidra remained active with about `12.9 GiB` physical RAM free. This is trace-volume overhead to assess after completion; it has not caused a stall or memory pressure.

### Filtered Ghidra trace completed - 2026-10-23 16:08 UTC

- The instrumented Ghidra 12.1.3 process exited after its last analyzer callback at `2026-10-23T16:07:56Z` (about 20m29s of analysis). The JSONL contains 159,821 `analyzer_started` and 159,821 matching `analyzer_completed` events, plus exactly the three filtered function candidates and mutations. The process exit code was not captured by the detached shell, so this records callback completion rather than claiming a verified script exit status. At the last resource sample it used about 3.0 GiB private memory and Windows reported 10.46 GiB available physical RAM; the trace was 97.2 MiB.
- The trace confirms `0x14170E041` was proposed by Ghidra's `Shared Return Calls`, then added with only `[0x14170E041-0x14170E04F]`. It confirms `0x141042D78` was also proposed by `Shared Return Calls` and added with `[0x141042D78-0x141042D86]`. `0x1403AB974` was proposed by the auto-analysis scheduler without an analyzer name in the event and added with `[0x1403AB974-0x1403AB97C]`. This separates its creation path from the explicit Shared Return candidates but does not identify the scheduler's original caller.
- Decoded the raw GTA5 bytes at `0x14170E041`: `cmp r15, 0x14; jb 0x14133B405; jmp 0x14133AF12`. The native first mutation for this function, from `Shared Return Calls`, contained 27 disjoint ranges and 65 instruction starts. Those ranges form a chain of short jump stubs; later function creations carved most of them away, but `[0x1447C4996-0x1447C499F]` remained. Its bytes decode as `call 0x1442B7894; jmp 0x143BAFE43`. The final Ghidra function has only the entry's three instructions.
- Source comparison confirms both sides build function bodies by forward flow and stop at existing function entries: Ghidra `CreateFunctionCmd.getFunctionBody()` uses `FollowFlow(..., includeOtherFunctions=false)`, while native `follow_function_body()` rejects exact entries when `allow_shared_function_body=false` (the GTA5 profile sets it to false). This rules out a simple setting mismatch. The currently supported hypothesis is that the two runtimes see different decoded flow/reference/function-boundary state when Shared Return creates the entry; it remains unproven until a focused fixture isolates the earlier boundary/event ordering.
- The first inline disassembly command failed because a PowerShell-escaped `python -c` string passed literal `\n` characters and produced a Python `SyntaxError`; rerunning as a PowerShell here-string succeeded and decoded the relevant blocks. No analyzer code has been changed for this body mismatch yet.

#### Focused follow-up and process reflection

- Next, create or extend a small Shared Return fixture for a short branch/jump chain that is an existing function boundary in Ghidra before the containing candidate is finalized. Compare the same fixture through the repository PyGhidra wrapper and focused native analyzer tests before considering any body-builder or scheduling change. The full GTA5 run is not repeated for this hypothesis until that fixture demonstrates the difference.
- From 15:54 through 16:08 UTC, source/trace inspection took about 14 minutes. The single instrumented full Ghidra pass took 20m29s of wall time and ran concurrently with source inspection; this is more expensive than a focused fixture but produced exact creation events for all three selected targets. No build or test command was run in this interval. Earlier command failures were diagnostic quoting/path issues; the full Ghidra pass showed balanced analyzer callback start/completion events but the detached-shell exit code remains unavailable. The next iteration should keep the address filter small and use a fixture first, reserving another GTA5 Ghidra run for a narrowed question that cannot be answered from the existing trace.

### GTA5 ASCII string extent isolation - 2026-10-23 16:23 UTC

- Recounted the 256 sampled string dossiers in the latest native differential: 252 contain both rows with identical value previews; 236 are first attributed to native `ASCII Strings`, and all 236 have a native extent 1-3 bytes longer than Ghidra. The remaining 16 length differences are attributed to `Reference` and are shorter on native. This sample is representative-only and does not establish a distribution for every one of the 7,524 mismatches.
- Ran Ghidra 12.1.3 on the same 60,339,200-byte GTA5 executable with only `ASCII Strings`, through `scripts/run_ghidra_python.bat tests/ghidra_analysis_oracle/data/run_ghidra.py @build/gta5_ascii_strings_only_probe.args`. Ghidra's analysis call took 3.53 seconds; the command completed within about 30 seconds. It exported [`gta5_ascii_strings_only_inventory_20261023.json`](../build/gta5_ascii_strings_only_inventory_20261023.json) and [`gta5_ascii_strings_only_listing_20261023.json`](../build/gta5_ascii_strings_only_listing_20261023.json); complete output is in [`gta5_ascii_strings_only_probe.log`](../build/gta5_ascii_strings_only_probe.log).
- At `0x14183CB20`, standalone Ghidra ASCII Strings produced length 36 (including three zero pad bytes); at `0x14183B010`, it produced length 8 (including one pad byte). The matched full-profile Ghidra oracle has lengths 33 and 7 at those same addresses. The standalone Listing probe confirms the padded bytes are included in the created string. This rules out a general StringSearcher or end-alignment calculation defect for these examples; the full analyzer run changes the Listing state or creates an earlier short string. `Reference` is a candidate source based on the native event attribution, but this isolation probe does not identify the Ghidra producer.
- No production source or regression test was changed. Next, make a small fixture that exercises the suspected `Reference`-then-`ASCII Strings` ordering and compare both runtimes before changing code. The probe was intentionally narrower than a second full Ghidra run because it answered whether the standalone ASCII pass itself pads these exact GTA5 strings.

#### Validation and process reflection

- Exact command: `cmd.exe /d /c "scripts\\run_ghidra_python.bat tests\\ghidra_analysis_oracle\\data\\run_ghidra.py @build\\gta5_ascii_strings_only_probe.args > build\\gta5_ascii_strings_only_probe.log 2>&1"`; result exit code `0`. Ghidra analyzed 85,231 imported functions without running other analyzer families. No native build, test, or full native analysis was repeated because no production code changed.
- The command runner returned a live session after 30.0 seconds and the verified process handle reported completion on the next read. Ghidra's measured `project.analyze()` duration was 3.53 seconds; end-to-end command time is approximately 30 seconds. No retries, worktree conflicts, or test failures occurred. This isolation pass was substantially faster than rerunning the complete matched Ghidra profile and directly narrowed the next fixture hypothesis.

### GTA5 string extent probe narrowed the issue - 2026-10-23 16:37 UTC

- Extended [`probe_gta5_unmatched_candidates.py`](../services/analyzers/ascii_strings/tests/data/probe_gta5_unmatched_candidates.py) to inspect `0x14183B010` (`global`) and `0x14183CB20` (`commoncrc:/data/contentpatch.xml`) alongside existing string-delta targets. The first run selected only `Disassemble Entry Points`, `Create Address Tables`, `Reference`, and `Data Reference` through the canonical PyGhidra wrapper.
- Exact command: `scripts\\run_ghidra_python.bat services\\analyzers\\ascii_strings\\tests\\data\\probe_gta5_unmatched_candidates.py C:\\Users\\Fleynaro\\Downloads\\GTA5.exe build\\gta5_ascii_extent_sources_20261023.json`. The command completed with exit code `0`; the probe measured 209.785 seconds in `project.analyze()` and 237.376 seconds total.
- At both target starts, import-time Listing state was a one-byte undefined `DataDB` and there were no incoming references. After those four analyzers, both starts were still undefined and had no incoming references. Calling Ghidra's `ASCII Strings.added()` callback then created the standalone aligned extents: 8 bytes for `global` and 36 bytes for `commoncrc:/data/contentpatch.xml`. This confirms that the early entry/table/reference subset alone does not explain the shorter rows in the matched full-profile inventory.
- No production analyzer logic or regression test changed. The diagnostic was expanded to run the exact 22-analyzer matched profile and then record full-profile Listing state plus Ghidra's clear-and-replay ASCII callback result. This next pass is needed because the current four-analyzer probe does not include Function Start Search, scalar/x86 constant references, and the other enabled analyzers that can change Listing ownership before the full-profile string inventory is created.
- The completed probe process peaked at approximately 2.9 GiB working set; system memory remained available. No native build or test was run because this segment changed only the diagnostic harness and documentation.

#### Validation and process reflection

- Validation command: `scripts\\run_ghidra_python.bat services\\analyzers\\ascii_strings\\tests\\data\\probe_gta5_unmatched_candidates.py C:\\Users\\Fleynaro\\Downloads\\GTA5.exe build\\gta5_ascii_extent_sources_20261023.json`; result: exit code `0`, 237.376 seconds end-to-end per the probe timer.
- The first run was limited to four Ghidra analyzers, but still took about four minutes because entry-point disassembly processes the large GTA5 image. This was a useful staged check before committing to another full run: it ruled out the early Reference/CTA path and established a measurable reason to widen the probe.
- No code build, analyzer test, full native run, worktree conflict, or retry occurred in this checkpoint. Next validation runs the matched 22-analyzer Ghidra set because only that state can answer whether a preceding default analyzer leaves a Listing owner that blocks alignment padding.

### Full GTA5 string mismatch extent distribution - 2026-10-23 16:42 UTC

- Parsed the completed native run's full `strings_oracle` counters rather than extrapolating from the 256-dossier sample. There are 6,881 common-address string field mismatches: 6,865 have `expected_length - native_length` equal to `-1`, `-2`, or `-3` (`2,274`, `2,384`, and `2,207` rows respectively), while 16 have positive deltas (`4`, `5`, and `7` rows at `+1`, `+2`, and `+3`). The negative sign means native's recorded extent is longer than Ghidra's by one to three bytes.
- The CLI attributes 6,865 of the 7,524 total differential rows to the first native `ASCII Strings` mutation; 20 are attributed to `Reference`; 639 have no native mutation event. The same summary reports 639 expected strings missing natively and 4 native-only rows. Analyzer attribution identifies the first native event, not necessarily the Ghidra producer.
- This confirms that the dominant string discrepancy is a systematic one-to-three-byte extent difference, not text recognition: the 6,865 ASCII-attributed field mismatches account for about 99.8% of all common-address field mismatches (`6,865 / 6,881`). The 16 opposite-direction extents and 643 membership mismatches remain separate cases.
- The full-profile Listing probe started after this counter review; its process handle is still active. It will test whether the exact full-profile Listing ownership/replay behavior explains the extent distribution before any native padding rule is changed.

#### Validation and process reflection

- Read-only JSON extraction from [`summary.json`](../build/analyzer_cli_results/gta5_default_without_aif/after_early_thunks_20261023/summary.json) completed in under two seconds. The sign convention was verified directly in [`analyzer_cli_oracle.cppm`](../services/analyzers/tests/cli/analyzer_cli_oracle.cppm), where extent delta is `expected_length - actual_length`.
- This analysis avoided rerunning the native 16-minute GTA5 analysis and converted the full aggregate into a testable hypothesis. No build or test was run in this checkpoint; the Ghidra full-profile probe is the active validation process.

### Full-profile GTA5 string probe completed and diagnostic plan narrowed - 2026-10-23 17:01 UTC

- The matched 22-analyzer PyGhidra probe completed successfully and wrote [`gta5_ascii_full_profile_extents_20261023.json`](../build/gta5_ascii_full_profile_extents_20261023.json). Its measured `project.analyze()` duration was `1,330.312` seconds (22m10s); total probe duration was `1,354.49` seconds (22m34s). The exact 22 analyzer names were present in the JSON.
- At `0x14183B010`, Ghidra's full-profile string has extent 7 (`global` plus terminator), while clearing it and replaying `ASCII Strings.added()` creates the expected 8-byte extent. At `0x14183CB20`, the full-profile extent is 33 bytes, while clearing and replaying creates the expected 36-byte extent. At control address `0x14183C9F8`, both the full result and replay are 20 bytes. The two short extents each end before bytes that the later replay accepts; this demonstrates that the final Listing state alone does not explain why the original full pass stopped early. The producer or scheduling point that created the short data remains unidentified.
- The log contains a `NullPointerException` from Ghidra's `WindowsResourceReference` script lookup because `GhidraScriptUtil.bundleHost` is null. The process nevertheless completed and wrote its result JSON. Treat this as a failed analyzer callback and a validity caveat for that analyzer's output, not as proof that the complete selected profile ran successfully in every respect.
- Tactical plan change: do not repeat another 22-analyzer GTA5 pass for the same string hypothesis. Use the completed native/oracle inventories and these three addresses; trace only the candidate Listing writers around ASCII string creation, then encode the relevant bytes and reference context in a small analyzer fixture. Batch related hypotheses in that fixture, compare Ghidra and native there, and use a narrowly selected GTA5 analyzer pass only after a fixture result identifies the candidate behavior. Keep the remaining analyzer/entity mismatches in the broader audit rather than restarting the full default profile at every iteration.
- One first PowerShell extraction attempt failed to parse (`0.4s`) because it placed a pipeline directly after a `foreach` statement; its first correction also failed to parse (`0.3s`) due to a missing closing block. The multiline extraction then succeeded in under a second and returned the three target rows without dumping their large reference-context payloads. A report patch attempt initially targeted the main checkout and failed to locate this worktree's report (under 1s); the report was then updated using the explicit worktree directory. These were command/tool targeting errors, not analyzer failures.

#### Validation and process reflection

- Validation command: `scripts\\run_ghidra_python.bat services\\analyzers\\ascii_strings\\tests\\data\\probe_gta5_unmatched_candidates.py C:\\Users\\Fleynaro\\Downloads\\GTA5.exe build\\gta5_ascii_full_profile_extents_20261023.json`; exit code `0`, `1,354.49` seconds by the probe timer. No native build or analyzer test was run because this checkpoint changed no production code or fixture.
- This was a costly diagnostic pass (22m34s) and its callback failure is a concrete reason to avoid repeating it as the default loop. The four-analyzer probe already established that the early subset leaves both targets as undefined data and targeted ASCII replay pads them; the full run adds the key observation that another part of the profile leaves strings at lengths 7 and 33. The next iteration will investigate candidate writers and validate multiple hypotheses together on a fixture before spending GTA5-scale time again.

### Existing isolated ASCII-only GTA5 run proves an analyzer interaction - 2026-10-23 17:04 UTC

- Read the already completed ASCII-only run artifacts, avoiding another Ghidra launch. Its exact selection was `ASCII Strings`; it scanned GTA5 in `3.53` seconds and produced `gta5_ascii_strings_only_listing_20261023.json`.
- The isolated Listing contains an 8-byte string at `0x14183B010` and a 36-byte string at `0x14183CB20`, with the expected full extents. The matched 22-analyzer run left extents 7 and 33 at the same addresses; replaying only the ASCII callback after clearing those strings restored 8 and 36. This triangulates the issue to analyzer interaction or callback ordering, rather than a different byte sequence or a basic ASCII scanner decision.
- Updated diagnostic plan: next run only a candidate set that can create instructions, define competing data, change references, or scan the same resource ranges, and export Listing probes at these two targets plus the 20-byte control target. This set tests several candidate mechanisms at once. If it recreates the short extents, split that candidate set once; if not, add the remaining switch/constant-reference producers in one second targeted run. Keep results address-only; do not export a fresh full function inventory. The expensive full-profile probe will be reserved for a later milestone.
- Source review reconfirmed Ghidra's `StringsAnalyzer` pads only when every padding byte is an existing undefined `Data` CodeUnit; its final Listing check after the full run shows undefined padding at these targets, and the replay accepts it. The code does not identify what the earlier callback observed, so no production fix has been made yet.
- Additional failed read-only command attempts while finding local source/artifact paths: a recursive Ghidra source search used the wrong subdirectory (exit `1`, about `4.0s`); a test-file read used a guessed filename (exit `1`, under `0.2s`); listing a non-existent oracle report directory in this worktree returned exit `1` (about `4.1s`). Correct paths were found from `GHIDRA_PORT.md` and `rg --files`. These are navigation errors, not code/test failures.

#### Validation and process reflection

- The isolated ASCII-only evidence came from the previously completed command recorded above; no new build or analyzer test was run in this checkpoint. Current new work is source/artifact inspection only. No production code or test fixture changed.
- The user steered the workflow away from repeated whole-profile runs. The next validation is intentionally an address-only, selected-analyzer probe, expected to be substantially shorter than the 22m34s full run; the exact duration will be recorded after it completes. No worktree or agent conflicts occurred.

### Focused GTA5 candidate set did not reproduce shorter strings - 2026-10-23 17:11 UTC

- Ran the canonical Ghidra inventory script through `scripts\\run_ghidra_python.bat` with an address-only probe and this nine-analyzer candidate set: `ASCII Strings`, `Condense Filler Bytes`, `Create Address Tables`, `Data Reference`, `Disassemble Entry Points`, `Embedded Media`, `Function Start Search`, `Reference`, and `Subroutine References`. Exact command arguments are in [`gta5_ascii_candidate_set_20261023.args`](../build/gta5_ascii_candidate_set_20261023.args); result is [`gta5_ascii_candidate_set_listing_20261023.json`](../build/gta5_ascii_candidate_set_listing_20261023.json).
- All three representative strings matched the full ASCII-only extents: 8 bytes at `0x14183B010`, 36 bytes at `0x14183CB20`, and 20 bytes at `0x14183C9F8`. Thus this combination of early disassembly, address tables, reference analysis, function search, filler handling, and embedded media does not explain the 7/33-byte rows from the 22-analyzer result.
- Ghidra reported `334.15` seconds for auto-analysis and wrote the result roughly `377` seconds after the process start (about 6m17s by file timestamp). This is around 3.6 times faster than the previous 22m34s full-profile probe and produced only the requested address states.
- Revised hypothesis set for the next check: the excluded likely Listing/reference producers are `Decompiler Switch Analysis`, `Scalar Operand References`, `x86 Constant Reference Analyzer`, and `External Entry References`, possibly in combination with the proven nine-analyzer base set. The next run will add this group to that base and inspect the same addresses. If it still produces full extents, the mismatch is tied to the remaining mostly function-metadata analyzers, an analyzer scheduling interaction, or a difference between this headless runtime and the saved full-profile run; no production fix will be made until then.
- The candidate-set log contains only normal JVM warnings; the `WindowsResourceReference` analyzer was excluded because its full-profile callback previously threw a null `bundleHost` exception in PyGhidra. It remains a separate harness issue and is not silently treated as validated.
- During status extraction, one PowerShell pipeline command failed to parse (`0.4s`) and was immediately replaced with a multiline form; one Java source `rg` expression was malformed (`0.1s`). These were diagnostic-command errors, not analyzer or fixture failures.

#### Validation and process reflection

- Validation command: `scripts\\run_ghidra_python.bat tests\\ghidra_analysis_oracle\\data\\run_ghidra.py @build\\gta5_ascii_candidate_set_20261023.args`; exit code `0`, Ghidra auto-analysis `334.15s`, end-to-end estimated at `377s` using process start and result-file timestamps. It analyzed `98,794` local functions. No native build or focused test was run because this pass changed no production or fixture files.
- The candidate-set experiment validates the faster staged approach: it ruled out nine plausible analyzers with one run under seven minutes and preserved the existing full native/oracle inventories. Further selection will be based on this result rather than repeating the full 22-analyzer profile.

### Expanded analyzer set stopped at the ten-minute cap; switch checks will be direct - 2026-10-23 17:22 UTC

- Started a second address-only GTA5 run with the nine-analyzer base plus `Decompiler Switch Analysis`, `External Entry References`, `Scalar Operand References`, and `x86 Constant Reference Analyzer`. Arguments are in [`gta5_ascii_extended_candidate_set_20261023.args`](../build/gta5_ascii_extended_candidate_set_20261023.args). The intended output [`gta5_ascii_extended_candidate_set_listing_20261023.json`](../build/gta5_ascii_extended_candidate_set_listing_20261023.json) was not written before the cap.
- The whole-program run remained CPU-active and used under 2 GiB of working set, with more than 14 GiB free system memory. At ten minutes wall time and about 14.3 minutes of accumulated CPU, it still had no address output. I stopped the PyGhidra process deliberately at the announced cap; the command wrapper returned exit `-1`. This is an intentionally cancelled diagnostic, not a reported analyzer crash or an out-of-memory failure.
- The run cost shows that the 13-analyzer set is still too broad for iteration, likely because it includes whole-image disassembly and decompiler switch analysis. The next test will avoid invoking Decompiler Switch over the whole image: use the five source functions already seen in the string reference dossiers (`0x14133AB64`, `0x141812B64`, `0x140015DF0`, `0x1400066B0`, and `0x1405B7274`) plus the one reference source without a defined function only if needed. First make a compact fixture that models the string, its aligned zero padding, and the plausible transient Listing owner; use Ghidra and the native focused ASCII test on that fixture before considering any source fix. Any GTA5 validation after that will be analyzer-targeted and address-only.
- A new candidate probe was not launched in this checkpoint. Existing nine-analyzer evidence remains valid and says that set leaves the three target extents at 8, 36, and 20 bytes. No production code was changed.

#### Validation and process reflection

- Validation command: `scripts\\run_ghidra_python.bat tests\\ghidra_analysis_oracle\\data\\run_ghidra.py @build\\gta5_ascii_extended_candidate_set_20261023.args`; process was active for 10 minutes before deliberate termination, wrote no result JSON, and returned `-1`. It did not reach the analyzer-output validation stage.
- The ten-minute diagnostic consumed time without producing its intended final snapshot. The user-requested speed correction is to stop treating a subset run as cheap just because it has fewer analyzer names: whole-program DSA still scans the image. Continue from the successful six-minute candidate set and test the suspected transient-owner mechanism with the existing small PE fixture; use a direct function-limited callback only if the fixture supports that hypothesis.
- Command-authoring/tool failures in this checkpoint: one `rg` expression was malformed (under `0.1s`); one PowerShell process-summary pipeline failed to parse (under `0.4s`) and was corrected with a multiline form. These are distinct from the intentionally cancelled Ghidra run.
### Batched local hypothesis check and revised iteration plan вЂ” 2026-10-23 17:38 UTC

#### Task steering and plan change

The user asked to accelerate investigation by combining plausible hypotheses in one local fixture and avoiding repeated 25-minute whole-image runs. The earlier investigation overused broad GTA5/Ghidra profiles: the 22-analyzer Ghidra pass took 22m34s, the 13-analyzer candidate pass was stopped after 10 minutes without output, and the 9-analyzer pass took about 6m17s but omitted x86 constant references and therefore did not reproduce the full profile state.

The next iterations use this sequence:

1. Treat the existing matched GTA5 reports as the frozen baseline. Rank mismatch clusters by entity type, extent/signature, source analyzer, and frequency before choosing a target.
2. For each cluster, combine the top 3-5 plausible causes into a single small PE fixture with separate exports/targets for each case. Capture Ghidra Listing state and incoming references after the relevant analyzer phases, then compare the same targets using one native focused test or CLI pass.
3. Change production code only after a fixture produces a confirmed native/Ghidra delta. Run the analyzer-specific focused tests and retain the fixture oracle.
4. Reuse the existing GTA5 inventories first. Run one reduced analyzer chain on GTA5 only when fixture evidence identifies a candidate fix; compare the exact target addresses and the affected entity totals.
5. Defer another complete default GTA5 pass until the relevant mismatch families are fixed, then use one final full pass to check all default entities.

This replaces trial-and-error analyzer subsets with an evidence-ranked, fixture-first loop. Small fixture checks run in seconds; the expensive GTA5 pass is reserved for a validated fix.

#### New fixture evidence

- The Ghidra parameter/reference fixture was corrected to assert observed Listing behavior instead of expecting ASCII Strings to widen a string already created by Reference. Ghidra's original Reference phase creates `PAUSE_MENU_SHARED_COMPONENTS_MP_01` as a 35-byte string; after ASCII Strings, it remains 35 bytes. The phase output also records the `ANALYSIS` DATA reference from `LEA R8,[target]`.
- A native focused test now asserts the same LEA DATA relation and 35-byte final extent in [`reference_tests.cppm`](../services/analyzers/reference/tests/reference_tests.cppm). The Ghidra script records and checks the corresponding reference and extent in [`run_ghidra_parameter_pointer_reference.py`](../services/analyzers/constant_propagation/tests/data/run_ghidra_parameter_pointer_reference.py), with fixture behavior summarized in [`README.md`](../services/analyzers/constant_propagation/tests/data/README.md).
- The native analyzer CLI compared a one-row strings oracle for `0x140003300`: one expected string matched exactly at length 35, with no missing or field-mismatched expected row. The 15 `native_only_strings` were from the intentionally one-row oracle and are not evidence of a 15-string fixture delta.
- This proves that a directly referenced LEA can make Reference claim a short string on both implementations; it does not explain the GTA5 strings whose native reports show only a PARAM relation while the full Ghidra probe has several DATA sources. The supported next hypothesis is therefore missing or differently timed per-source DATA reference creation in those GTA5 locations, not a general ASCII end-padding bug.
- The saved full native GTA5 summary reports 206,281 references emitted by `x86 Constant Reference Analyzer`, 278,097 by `Reference`, and 6,226 strings by `Reference`. This confirms that x86 constant analysis is active at scale but does not prove coverage of the specific GTA5 LEAs.

#### Validation and failures

- Initial Ghidra fixture invocation exited `1` after 8.9s because the old harness expected 36 bytes but Ghidra returned 35. This was a stale oracle assertion, not an analyzer crash. After correcting the assertion and adding the LEA DATA check, the canonical wrapper command exited `0` in 9.86s.
- `build.bat analyzer --test --gtest_filter=ReferenceAnalyzerTest.ParameterInteriorReferenceProducesAlignedString` completed successfully with all 32 registered analyzer CTest entries passing. It unexpectedly took about 82.7s and still ran all registered analyzer test executables despite the filter. Use compile-only `build.bat analyzer` followed by the target test executable with `--gtest_filter` for future iterations.
- Compile-only `build.bat analyzer` succeeded in about 39.7s. The build regenerated/recompiled a large analyzer dependency graph, so compile cost remains higher than the 162ms test itself.
- Direct filtered native command `build\services\analyzers\reference\analyzer_reference_tests.exe --gtest_filter=ReferenceAnalyzerTest.ParameterInteriorReferenceProducesAlignedString` passed 1/1 in 0.35s.
- Native CLI targeted fixture run completed in 1.31s; the one-row strings-oracle run completed in 1.40s and confirmed the target match. The first custom profile attempt exited `1` in 0.6s because the embedded `profile` field used an unsupported name; changing it to the supported `default` base profile while retaining the custom analyzer toggles resolved this.
- A Tempo search for the existing GTA5 run window returned no matching spans, so this checkpoint uses saved analyzer summaries and differential dossiers rather than claiming a trace-based root cause.
- `git diff --check` passed for the touched fixture/test files; Git emitted only its existing LF-to-CRLF working-copy notice. No production analyzer logic was changed in this checkpoint.

#### Performance and process reflection

This checkpoint spent an estimated 10-12 minutes of wall time on reading the existing run artifacts/source, revising the fixture, running Ghidra and native checks, and updating the report; this estimate uses the UTC clock at the first and final work notes, not a process timer. Validation time was dominated by the broad analyzer CTest invocation (~82.7s) and compile-only analyzer rebuild (~39.7s); the Ghidra fixture check took 9.86s, the direct native test took 0.35s, and the native CLI run took 1.31-1.40s. One stale 36-byte assertion, one unsupported profile name, and one overly broad CTest invocation consumed avoidable time. Future runs will use the direct GTest filter and a single fixture matrix per mismatch family; no parallel agents or worktree conflicts were involved.

#### Current status

The targeted ASCII/Reference/x86 fixture now has matching Ghidra and native evidence. No GTA5 mismatch count has been reduced yet, and no production fix has been made. Next: compare the exact x86 DATA references for the three Ghidra GTA5 source instructions against native analyzer behavior, then build a single fixture that models the relevant code-layout/callback-order cases before attempting a GTA5 validation run.

### Branch-joined absolute LEA mismatch reproduced and fixed вЂ” 2026-10-23 18:02 UTC

#### Baseline cohort and hypothesis selection

- Re-read the saved full-profile comparison instead of launching another GTA5 analysis. The frozen native inventory has `148,722` functions versus `157,146` in the matched Ghidra inventory, with `8,452` differential function dossiers; the summary records `8,425` missing-or-pending entries, `19` body-range mismatches, and `1` call-fixup mismatch. These are baseline values, not post-fix counts.
- The same run has `24,305` native string addresses versus `24,972` Ghidra-defined strings and `7,524` string mismatches (`639` missing expected rows, `4` native-only rows, and `6,881` common-address field mismatches). Of the common-address field mismatches, `6,865` have native extents one to three bytes longer than Ghidra (`2,274` at +1, `2,384` at +2, and `2,207` at +3); `20` mismatches are first attributed to Reference, and `6,865` to ASCII Strings. Attribution is the first native mutation, not proof of the Ghidra producer.
- The saved Ghidra full-profile probe for `0x14183B010` records three `ANALYSIS DATA` references from absolute LEAs, including a branch arm that writes `R8`. The native dossier has only a `PARAM` relation from one source. This made stale register-fact override of an absolute LEA a falsifiable local hypothesis. The large alignment-padding cluster remains open; no padding rule was changed.

#### Implementation and fixture result

- Expanded [`test_parameter_pointer_reference.asm`](../services/analyzers/constant_propagation/tests/data/test_parameter_pointer_reference.asm) with branch and later-LEA labels so the native test identifies each reference by its exact source. The Ghidra runner now asserts the same exact source addresses, rather than accepting any LEA to the same target.
- The focused native test failed before the source fix: the later absolute `LEA R8,[target]` did not add its own DATA edge, and Reference/ASCII left the same-start string at 36 bytes instead of Ghidra's 35. A target-only assertion could have been satisfied by the wrong edge from the later LEA to the branch's earlier target.
- Updated [`x86_constant_reference.cppm`](../services/analyzers/x86_constant_reference/src/x86_constant_reference.cppm) so a complete absolute address operand on LEA cannot be replaced by an older register fact. Register-relative LEA operands still use the incremental stable-fact index. Updated unit fixtures to spell their propagated-fact cases as register-relative operands, preserving coverage for the intended fallback.
- Added the aggregate `recode.analyzer.absolute_lea_operands` span attribute so the next GTA5 run can show how often the direct-target path was exercised without emitting per-instruction telemetry.
- Updated [`GHIDRA_PORT.md`](../services/analyzers/x86_constant_reference/GHIDRA_PORT.md), module README, and fixture README to record the rule and its evidence.
- The Ghidra fixture passed with both the branch LEA and later absolute LEA bound to their individually labeled targets. After the native fix, the Reference pipeline test passed and verified the 35-byte Ghidra extent, exact LEA source, and absence of the wrongly redirected edge.

#### Validation and process reflection

- Initial native filtered test, before the fix: `ReferenceAnalyzerTest.ParameterInteriorReferenceProducesAlignedString` failed as expected, in a test body of `196 ms`; this was a code-level fixture delta, not an environmental failure.
- Focused build/test after the fix: `build.bat reference --test --gtest_filter=ReferenceAnalyzerTest.ParameterInteriorReferenceProducesAlignedString`; exit `0`, one CTest executable selected, `19.27 s` total. The separate `build.bat x86_constant_reference --test` run passed all tests in that target in `8.52 s`.
- Fixture rebuild: `build_parameter_pointer_reference.bat`; final attempt passed in `1.69 s`. One preceding attempt failed in `4.62 s` because a patch duplicated the MASM label; the duplicate was removed. The assembler's вЂњout of memoryвЂќ text was misleading; the actual source defect was the duplicated label.
- Ghidra fixture command: `scripts\\run_ghidra_python.bat services\\analyzers\\constant_propagation\\tests\\data\\run_ghidra_parameter_pointer_reference.py services\\analyzers\\constant_propagation\\tests\\data\\test_parameter_pointer_reference.exe . build\\parameter_pointer_reference_targeted_20261023.json`; exit `0`, about `13.00 s`. Ghidra emitted a JVM reflective-field warning but completed the fixture and wrote its JSON.
- `git diff --check` passed for the touched implementation, fixture, and documentation paths; Git only reported its existing LF-to-CRLF working-copy notice.
- After adding the aggregate span counter, repeated `build.bat reference --test --gtest_filter=ReferenceAnalyzerTest.ParameterInteriorReferenceProducesAlignedString` (exit `0`, `14.87 s`) and `build.bat x86_constant_reference --test` (exit `0`, `7.04 s`); each selected only its analyzer-specific CTest executable.
- This checkpoint took approximately 24 minutes from the revised-plan note at 17:38 UTC to this update. Roughly 12 minutes went to inventory/dossier/source investigation, 6 minutes to fixture and source edits, under two minutes to direct fixture builds and Ghidra/native focused checks, and about three minutes were lost because a build/CTest session from the prior step had outlived its command handle. The remaining time covered reading and updating the execution report and rerunning the focused targets after adding telemetry. No parallel-agent or worktree conflicts occurred. No full backend suite or full GTA5 rerun was run: the former would broaden feedback beyond the changed analyzer, and the latter would repeat a 16-minute pass before another mismatch family is covered.

#### Current status and next iteration

The x86 absolute-LEA branch-join defect now has a fixture-backed native/Ghidra match. This is a correctness fix for a confirmed local mismatch; the saved GTA5 totals have not yet been recomputed, so no GTA5 mismatch reduction is claimed. The next pass will rank the 6,865 one-to-three-byte string extent rows by shared source/reference pattern and add multiple candidate Listing/reference scenarios to one fixture matrix. It will then run only the relevant focused analyzer chain on GTA5 once the fixture identifies a matching source pattern. Function-entry and body-range cohorts remain separate and will be addressed after the string/reference cohort is measured.

## Additional steering вЂ” faster hypothesis cycles

The user asked to speed up mismatch work by testing related hypotheses together and focusing on the affected analyzers, instead of spending a long GTA5 run after each idea. Preserve the original acceptance criteria: compare the default analyzer outputs against the oracle across all produced entity types, prove behavioral hypotheses on small native/Ghidra fixtures first, and use GTA5 as a checkpoint rather than the inner development loop.

### 2026-10-23 18:12 UTC вЂ” Narrow GTA5 probe and revised execution plan

#### Execution timeline

- 2026-10-23 18:06:07вЂ“18:12:45 UTC вЂ” Ran the prepared no-cache GTA5 probe with nine explicitly enabled analyzers: ASCII Strings, Constant Propagation, Create Address Tables, Data Reference, Disassemble Entry Points, Function Start Search, Reference, Subroutine References, and x86 Constant Reference. Automatic support stages also ran (Create Thunks Early, Function Start Pre Search, and Function Start Search In Functions). The probe compared strings only against the saved full-profile Ghidra string oracle; it did not perform a function-oracle comparison.
- The process completed in 397.740 seconds (6:37.740), status `completed_with_tolerated_errors`, exit code 0. It reported 439 string mismatches. This is a nine-analyzer subset compared with a full-profile oracle and must not be treated as a post-fix full-profile mismatch total.
- The progress monitor recorded about 6.28 million instructions, 3.50 million references, 98,856 functions, and 24,905 strings. The sampled working set reached about 13.68 GiB; this is an observed sample, not a guaranteed peak measurement.
- Analyzer timings from the summary: Disassemble Entry Points 140.434 s; Constant Propagation 81.766 s; Reference 39.516 s; Create Address Tables 11.221 s; Subroutine References 6.024 s; x86 Constant Reference 3.068 s; Create Thunks Early 1.705 s; ASCII Strings 1.582 s; Function Start Search 0.460 s; Data Reference 0.504 s. The analyzer timings do not sum to the end-to-end wall time; the remaining time is not attributed by these per-analyzer fields.

#### Implementation details and findings

- No production code changed during this checkpoint. The run validates the preceding absolute-LEA fix against a GTA5 example and measures the cost of a supposedly targeted analyzer subset.
- At `0x14183B010` (`global`), the native string length is 7, matching Ghidra. The native trace now contains DATA references from `0x14133AC14` (the branch LEA) and `0x141812B68`; the branch-joined absolute-LEA regression is therefore confirmed on this GTA5 target. The previously observed Ghidra DATA edge from unowned instruction `0x141814E9F` is still absent, so the reference cohort is not fully resolved.
- At `0x14183CB20` (`commoncrc:/data/contentpatch.xml`, length 33) and `0x14183C9F8` (`SG_FAILED_ON_QUIT`, length 20), native lengths match the saved Ghidra rows and the expected source DATA references appear in the trace. These addresses are absent from the generated string mismatch index.
- The string differential report records 24,905 native strings versus 24,972 Ghidra strings, with 430 missing or mismatched expected rows and 9 native-only strings (439 total mismatch rows). It says Ghidra targeted context was not supplied, so it supports triage by cohort but does not explain each candidate's rejection.
- Artifacts: [`summary.json`](../build/gta5_x86_reference_probe_20261023/summary.json), [`progress.json`](../build/gta5_x86_reference_probe_20261023/progress.json), and [`strings-diff/index.md`](../build/gta5_x86_reference_probe_20261023/strings-diff/index.md). The exact profile is [`gta5_x86_reference_probe_20261023.json`](../build/gta5_x86_reference_probe_20261023.json).

#### Problems and resolutions

- A nine-analyzer profile still took 6:37 because it starts from the executable and reruns global dependencies: entry-point disassembly inspected roughly 6.98 million flow addresses, and Constant Propagation examined 98,794 functions / 14.1 million instructions. Selecting an analyzer subset does not make analysis address-local. Do not repeat this GTA5 command for each source-level hypothesis.
- Loading the 100 MB-class JSON oracle through a PowerShell object conversion exceeded the 10-second command window without returning useful output. Replaced that inspection with `rg`, which located the three rows in under one second. The addresses' absence from the 44 KB differential index confirms no mismatch dossier exists for them.
- The attempted second `rg` search of the mismatch index returned exit code 1 because none of the three target addresses is present; this is the expected no-match result, not a code/test failure.

#### Validation

- Exact GTA5 command: `build\\analyzer_cli.exe --exe 'C:\\Users\\Fleynaro\\Downloads\\GTA5.exe' --config 'build\\gta5_x86_reference_probe_20261023.json' --no-oracle --strings-oracle 'build\\analyzer_cli_results\\gta5_default_without_aif\\matched_20261022\\ghidra\\strings.json' --strings-differential-report 'build\\gta5_x86_reference_probe_20261023\\strings-diff' --progress-json 'build\\gta5_x86_reference_probe_20261023\\progress.json' --summary-json 'build\\gta5_x86_reference_probe_20261023\\summary.json' --no-dashboard`; exit 0, 6:37.740 wall time.
- Read-only inspection of `progress.json`, `summary.json`, saved Ghidra rows, and the differential index verified the target extents and the emitted DATA edges. The full-profile baseline remains the earlier recorded 7,524 string mismatches / 8,452 function dossiers; no fresh full-profile result was produced here, so those counts remain baseline figures.
- The fixture and focused analyzer tests from the preceding checkpoint remain the validation for the production change: the Ghidra parameter-pointer fixture passed, `build.bat reference --test --gtest_filter=ReferenceAnalyzerTest.ParameterInteriorReferenceProducesAlignedString` passed, and `build.bat x86_constant_reference --test` passed. No full backend suite was run.

#### Updated plan

1. Treat each saved report as a frozen inventory. Do not rerun GTA5 to rediscover the same rows. First group existing mismatches by entity type, first native mutation, source pattern, and exact field delta; distinguish counts from different analyzer profiles.
2. Work one behavioral cohort at a time, beginning with strings/references. From its report, select several representative rows that share a plausible mechanism. For this LEA cohort, include the already fixed branch-owned absolute LEA and the still-missing unowned LEA in the same fixture matrix; include string boundary/ownership cases only where the saved dossier shows the same reference path.
3. Put multiple independent hypotheses into one small fixture build and one Ghidra fixture script. Keep source-address-specific assertions for each case so one passing edge cannot accidentally mask another. Compare the native unit test and Ghidra fixture before changing production logic.
4. Implement only the hypotheses that the fixture disproves, then run the directly affected native analyzer tests together once. Re-read the original Java behavior for those exact cases and update the port evidence.
5. Run a GTA5 checkpoint only after a coherent cohort of fixture-confirmed fixes is ready. Use one combined probe with trace addresses and the relevant entity oracle; do not treat analyzer-subset counts as full-profile parity. Since even nine analyzers cost 6:37, reserve the full default-profile GTA5 run for integrated milestones and final confirmation.
6. For other entity types, use their existing saved differential artifacts and choose focused analyzer tests rather than broadening every run to strings/functions. Keep AIF, Decompiler Parameter ID, and other default-disabled analyzers out of this task's profile.
7. The current next hypothesis is specifically why the DATA edge from unowned `0x141814E9F` is absent: determine whether native disassembly contains that instruction and whether the x86 constant-reference analyzer receives unowned instructions. Prove both branches in the same compact fixture before deciding on a fix.

#### Performance and process reflection

This checkpoint's GTA5 command took 6:37.740 end to end. The CLI build took about 56 seconds in the preceding step. The large-file PowerShell JSON probe consumed one 10-second window without producing output; switching to `rg` reduced the equivalent address lookup to under one second. The current analyzer subset was still a whole-image pass, so it was too expensive for per-hypothesis iteration. No tests were repeated in this checkpoint, and no parallel agent/worktree conflict occurred. The faster loop is one fixture matrix and one focused native/Ghidra validation per mismatch cohort, with GTA5 only after a batch of confirmed fixes; that should eliminate repeated whole-image runs while preserving large-binary evidence.

#### Final outcome of this checkpoint

The absolute branch-LEA fix is confirmed for one GTA5 source edge and the three probed string extents are exact. One expected unowned-source edge remains missing. The nine-analyzer probe still has 439 string mismatches and is not comparable to the full-profile baseline. The overall mismatch-elimination task remains open; the next step is the combined owned/unowned LEA fixture matrix, not another full GTA5 run.
#### Follow-up refinement вЂ” 2026-10-23 18:16 UTC

Reviewing the existing native x86 constant-reference test shows that `X86ConstantReferenceAnalyzerTest.AddsLeaDataReference` inserts an LEA into the analysis context without creating a function and expects a DATA edge. Therefore unowned function status alone is not a demonstrated rejection cause. The nine-analyzer probe's missing edge from `0x141814E9F` only proves that this edge was absent from that run's emitted references; the leading hypothesis is that the instruction was not present in its decoded instruction inventory or was introduced only by an analyzer omitted from the subset. Check instruction-creation coverage in the saved Ghidra context and use a small disassembly fixture before changing the x86 analyzer. The full-profile post-fix result remains unknown.
### 2026-10-23 18:23 UTC вЂ” Analyzer-profile integrity audit

#### Execution timeline

- Read the saved Ghidra profile summary and exact invocation, compared the selected analyzer names with the native GTA5 profile, then inspected the original Java x86 analyzer and the native split stages.
- Verified that the saved oracle corresponds to the intended 22 visible Ghidra analyzers: the explicit list contains neither Aggressive Instruction Finder nor Decompiler Parameter ID. The native GTA5 profile enables the same 22 named behaviors while representing Ghidra's x86 analyzer through the native `constant_propagation` and `x86_constant_reference` stages. The original `X86Analyzer` extends `ConstantPropagationAnalyzer`, supporting this internal split; the extra native boolean is not by itself evidence of a profile mismatch.
- The last complete native comparison available remains pre-LEA-fix: `after_early_thunks_20261023`, 1,018.3 seconds, 148,722 functions, 6,287,709 instructions, 4,116,243 references, 24,291 strings, and 7,524 string-oracle mismatch rows. It cannot establish the result after the absolute-LEA fix.
- The live Ghidra MCP instance currently has `test_analyzers_integration.exe` open, not GTA5. No Ghidra analysis or code mutation was started during this audit.

#### Implementation details and source evidence

- [`matched_20261022/ghidra/SUMMARY.md`](../build/analyzer_cli_results/gta5_default_without_aif/matched_20261022/ghidra/SUMMARY.md) reports an explicit selection of 22 analyzers and records their settings. Its section list matches the 22 named true entries in [`gta5_default_without_aif.json`](../services/analyzers/tests/cli/gta5_default_without_aif.json); that profile disables AIF, and Decompiler Parameter ID is false.
- [`gta5_differential_trace.args`](../build/gta5_differential_trace.args) captures the exact 22-name Ghidra selection used for the saved oracle. The total of 22 refers to visible Ghidra analyzer names; native reports also expose helper stages such as early thunks and the constant-flow stage.
- Original source [`X86Analyzer.java`](../../../../Users/Fleynaro/Desktop/GTA-5-Android/ghidra/Ghidra/Processors/x86/src/main/java/ghidra/app/plugin/core/analysis/X86Analyzer.java) extends Ghidra's `ConstantPropagationAnalyzer` and overrides `flowConstants()` for x86 LEA/reference behavior. The native analyzer set separates that combined Java responsibility across the constant propagation engine and x86 LEA reference pass.
- This resolves the profile concern without a new Ghidra run. It does not resolve any of the recorded function, string, reference, or body-range mismatches.

#### Problems and resolutions

- A broad `rg --files build` inventory was too wide and produced truncated output; switched to listing only the GTA5 result directory and exact report files.
- A PowerShell summary loop initially failed to parse (exit 1, under 0.2 seconds); corrected it and obtained the result summaries.
- The MCP-reported Ghidra project path was not a filesystem directory in this checkout (read-only lookup failed under 0.2 seconds). `list_open_programs` provided the authoritative live state instead.
- One requested dossier path was not sampled into `after_early_thunks_20261023`; this is a missing optional artifact, not a mismatch result. The full summary and indexed sample reports remain available.

#### Validation and performance reflection

This audit ran no builds, tests, or analyzer passes. The exact profile comparison and Java source review took roughly 10 minutes wall time from the 18:17 UTC progress update to the 18:23 UTC report note. A broad recursive file listing and two diagnostic command-authoring errors added avoidable overhead; subsequent reads were bounded to known result directories and source files. No worktree or agent conflicts occurred. Future profile checks will compare the explicit Ghidra argument list against native profile booleans before launching any large run.

#### Outcome and immediate next work

The matched 22-analyzer oracle is valid for the current goal; there is no need to spend another full Ghidra pass to repair analyzer selection. The full post-fix GTA5 outcome is still unmeasured. Continue from existing mismatch dossiers, batch related cases into a fixture matrix, and only then run one native full-profile checkpoint. For the missing edge from `0x141814E9F`, keep the current finding narrow: the x86 analyzer supports unowned instructions, while the nine-analyzer run did not prove whether that instruction was decoded or whether the remaining full-profile stages would produce it.

### 2026-10-23 18:23вЂ“18:31 UTC вЂ” Status correction and mismatch cohorting

#### Execution timeline

- 18:23вЂ“18:31 UTC вЂ” Re-read the saved full-profile native summary, the later nine-analyzer probe, the sampled string differential rows, and the saved 18-target Ghidra callback probe. No full GTA5 or Ghidra run was started in this interval.
- The latest complete full-profile native run is [`after_early_thunks_20261023/summary.json`](../build/analyzer_cli_results/gta5_default_without_aif/after_early_thunks_20261023/summary.json). It ran 1,018.298 seconds (17:00.298), with the default profile and function/string oracles enabled.
- The later nine-analyzer run [`gta5_x86_reference_probe_20261023/summary.json`](../build/gta5_x86_reference_probe_20261023/summary.json) took 397.740 seconds (6:37.740), but it is not a full-profile parity checkpoint.

#### Verified current status

- Full-profile native artifacts: 148,722 functions, 6,287,709 instructions, 4,116,243 references, and 24,291 strings. Against the saved Ghidra oracle (157,146 functions), the run reports 8,425 missing/pending functions, 19 body-range mismatches, one call-fixup mismatch, and 8,446 total function-oracle errors. String comparison reports 7,520 missing or mismatched expected strings, four native-only strings, and 7,524 total mismatches. The saved run is pre-LEA-fix and is not evidence of the present post-fix full-profile result.
- The post-fix nine-analyzer probe reports 439 string mismatches (430 missing/mismatched expected outputs and nine native-only outputs) over 98,856 functions. Since it omits most default analyzers, this count cannot be subtracted from the full-profile 7,524.
- In the 256 sampled full-profile string dossiers, 244 rows have comparable visible strings but different extents: native is shorter by 1 byte in 65 rows, 2 bytes in 79, and 3 bytes in 90; native is longer by 1 byte in six, 2 bytes in two, and 3 bytes in two. Twelve sampled rows are native-only. This is a sampled cohort, not a count of all mismatches.
- The saved 18-target Ghidra probe (1,330.312 seconds of analysis; 1,354.49 seconds total) shows that a full-analysis Listing string at `0x14183B010` remains length 7 when the targeted ASCII callback runs, while clearing it and replaying the callback yields length 8. At `0x14183CB20`, the existing length 33 remains 33, while clear-and-replay yields 36. This points to existing Listing ownership/order as a key condition for the short-extent cohort; it does not alone establish the native fix.
- The full-profile function summary reports 8,425 expected entries missing or pending, 732 entries decoded in aggregate, and zero function-start candidates or candidate proposals for the missing set. The bounded sample contains 32 rows, so its per-entry instruction/ref distribution must not be generalized to all missing functions.

#### Problems and revised approach

- The slow progress came from spending this interval auditing profiles and reconciling multiple saved runs rather than producing a new fixture or fix. The profile/run confusion also made earlier status comparisons easy to overstate. No long analyzer run was repeated during this audit.
- A broad serialization of the nested oracle result was truncated; follow-up queries were restricted to scalar counters and small samples. A broad source search also produced excessive output; subsequent inspection was limited to the relevant files and symbols.
- Next, freeze the full-profile baseline and stop using subset counts as progress claims. For the string cohort, build one fixture matrix that covers the shared hypotheses together: Reference-created same-start short strings, terminator-only differences, and end-alignment padding, with exact extents asserted in native and Ghidra. Reuse existing fixture cases where they cover a branch rather than duplicating them.
- Separately classify missing functions and body-range mismatches from the saved oracle evidence. Add one combined fixture matrix per root-cause cohort, then run the focused native/Ghidra fixture checks. Run a new full default GTA5 pass only after the fixture-confirmed string/function changes are ready, and report all entity counts from that one matching run. Keep cache disabled.

#### Validation and performance reflection

- No build, test, or new analyzer run was executed in this interval. No source or fixture was changed.
- The prior expensive validations remain: the full native pass took 17:00.298; the nine-analyzer probe took 6:37.740; the saved full Ghidra 18-target probe took 22:34.49. This interval spent roughly eight minutes reconciling their profiles and output artifacts; that was avoidable. For the next iteration, extract cohorts from the saved JSON/Markdown reports first and run a fixture matrix rather than launching another full image pass per hypothesis.

#### Outcome

The task is not complete. There is no post-LEA-fix full-profile parity result yet, and no total reduction in GTA5 mismatches has been demonstrated. The immediate next work is the batched string-extent fixture, followed by a focused fix and grouped function-mismatch fixtures; the complete default profile remains the acceptance target.

### 2026-10-23 18:31вЂ“18:36 UTC вЂ” Batched fixture check for the string-extent cohort

#### Execution timeline

- Audited the existing Reference/ASCII regression matrix before adding tests. It already covers same-start extent stability, contained-string replacement, padding barriers, and delayed interior reads, so duplicating those fixtures would add little value.
- Ran the focused native Reference string tests, then the matching ASCII padding/replacement tests. The Reference wrapper unexpectedly rebuilt 63 C++ module targets and linked the test executable; the selected CTest itself passed in under one second.
- Ran the existing Ghidra mixed-table fixture with exactly `Create Address Tables`, `Reference`, and `ASCII Strings`; then ran the native counterpart. Both report `reference-table-code-target!` as a 29-byte string at the same address.
- Ran two native delayed-interior-read regressions and the corresponding Ghidra fixture. The first Ghidra invocation exited 1 after 4.471 seconds because that script expects the repository root as its second argument; corrected it and the fixture completed in 8.208 seconds.

#### Implementation details and findings

- No production code or fixture source changed in this interval. Added no duplicate tests.
- Existing local coverage is in [`reference_tests.cppm`](../services/analyzers/reference/tests/reference_tests.cppm), [`ascii_strings_tests.cppm`](../services/analyzers/ascii_strings/tests/ascii_strings_tests.cppm), and the corresponding fixtures under [`reference/tests/data`](../services/analyzers/reference/tests/data/README.md).
- Ghidra mixed-table fixture output is [`reference_table_code_target_probe_20261023.json`](../build/reference_table_code_target_probe_20261023.json). Ghidra and native both produce the 29-byte same-start string despite three zero bytes after its terminator. This rules out the generic CTA в†’ Reference в†’ ASCII ordering and trailing-zero case as a sufficient explanation for the remaining GTA5 extent mismatches.
- The interior-read fixture output is [`reference_table_interior_read_probe_20261023.json`](../build/reference_table_interior_read_probe_20261023.json). Ghidra leaves the string undefined before analysis, then after scheduled code discovery has a 31-byte string with an interior READ at `0x14000200A`. The paired native tests pass. This shows that delayed CTA-discovered interior reads are already covered and matching in this small case.
- The post-fix nine-analyzer progress trace gives exact native Listing facts at three addresses from the saved 18-target probe: `0x14183B010` is 7 bytes, `0x14183CB20` is 33 bytes, and `0x14183C9F8` is 20 bytes. The saved full-profile Ghidra snapshot has the same extents at those addresses. These are three verified point matches, but the latest full-profile run still predates the LEA fix.
- The sampled GTA5 strings with 1вЂ“3 byte extent differences therefore need a more specific source-path cohort. The next fixture should model the native dossierвЂ™s constant-propagated pointer stored to stack and later consumed as a reference, rather than another CTA-only table. This targets the actual native mutation path reported for strings such as `0x14184E4E8` (`Reference`, source `MOV [RSP+0x40],RAX`).

#### Validation

- `.\services\analyzers\reference\build.bat --test --gtest_filter=ReferenceAnalyzerTest.*String*` вЂ” passed; build plus dependency rebuild took 77.7 seconds, selected test executable passed in 0.85 seconds. Build emitted existing MSVC C4251/C4267 warnings.
- `.\services\analyzers\ascii_strings\build.bat --test --gtest_filter=AsciiStringsAnalyzerTest.ReplacesContainedReferenceStringWithAlignedParent:AsciiStringsAnalyzerTest.StopsEndAlignmentPaddingAtDefinedData:AsciiStringsAnalyzerTest.ReplacesUndefinedPaddingUnitsWhenAligningString` вЂ” passed in 4.238 seconds; three selected cases passed.
- `.\services\analyzers\reference\build.bat --test --gtest_filter=ReferenceAnalyzerTest.DiscoversCodeFromCreateAddressTablePointerCell` вЂ” passed in 2.086 seconds; one selected case passed.
- `.\services\analyzers\reference\build.bat --test --gtest_filter=ReferenceAnalyzerTest.DefersAddressTableStringsUntilInstructionReferencesAreIndexed:ReferenceAnalyzerTest.CreatesTableStringBeforeDiscoveredCodeInteriorRead` вЂ” passed in 2.628 seconds; two selected cases passed.
- `scripts\run_ghidra_python.bat ... run_ghidra_table_code_target.py ...` вЂ” passed in 9.519 seconds.
- `scripts\run_ghidra_python.bat ... run_ghidra_table_interior_read.py ...` вЂ” corrected invocation passed in 8.208 seconds. The first invocation with the wrong repository-root argument failed in 4.471 seconds before the script could import the shared runner.
- No GTA5 pass or broad analyzer suite was run. Cache remained unused.

#### Performance and process reflection

This checkpoint took roughly five minutes wall time. About 1 minute 49 seconds was spent in build/test/Ghidra commands; the rest was spent selecting and interpreting the existing fixture/report evidence. The Reference test build took 77.7 seconds because the preserved CMake graph rebuilt 63 dependency targets, a one-time local build cost; subsequent focused native checks took 2вЂ“4 seconds. The first Ghidra command failed due to a script-specific argument contract and cost 4.471 seconds; reading its usage contract before launch would have avoided that retry. No parallel agents or worktree conflicts occurred. The next iteration should add one stack-propagation fixture only if no existing constant-propagation fixture already expresses this exact source path, then validate the combined native/Ghidra case before touching GTA5.

#### Outcome

The existing small fixtures confirm two Reference/ASCII interaction paths but do not explain the remaining GTA5 strings. Three previously suspicious target extents now match point-for-point after the native LEA fix. Overall default-profile mismatch reduction is still unmeasured; continue with the stack-propagated pointer cohort and hold the next full GTA5 pass until a focused fixture establishes a production change.
### 2026-10-23 19:04 UTC вЂ” Faster hypothesis validation plan

#### Execution timeline

- Reframed the next iteration around the measured cost of the last complete GTA5 run (17:00.298) and the saved Ghidra callback probe (22:34.49). No new large-binary analysis was started.
- Added a read-only `AnalysisContext::active_analyzer_name()` accessor and a test-local mutation trace to the stored-pointer/ASCII fixture. The next focused test run will show which analyzer callback wrote the target data and its extent.

#### Implementation details and plan

The revised loop is:

1. Treat the existing full-profile artifacts as the frozen baseline. Build mismatch cohorts offline from saved JSON/Markdown first, separating functions/body ranges, references, strings, and other analyzer outputs. Do not compare counts from different profiles or runs.
2. Select one high-volume cohort and inspect several representative rows together. Write down up to three compatible root-cause hypotheses that share a source path; keep unrelated analyzer classes in separate batches.
3. Add or reuse one small native fixture per cohort and exercise the hypotheses in the same focused test invocation. Use Ghidra only on those fixtures unless the existing oracle has no relevant evidence. Keep exact profile parameters and initial Listing state matched.
4. Attribute mutations to the active native analyzer using the new test observer. Compare the equivalent Java callback and result; implement only changes supported by that paired evidence.
5. Run the focused analyzer tests once for the whole batch. If they pass, run only the smallest GTA5 analyzer profile that contains the changed analyzer plus required producers, using the saved oracle and no cache. Run the full default GTA5 profile once after a batch has credible broad impact, then update every entity count from that same run.

This replaces the previous pattern of spending one long GTA5 run per individual hypothesis. The 17-minute full profile is reserved for integrated checkpoints; fixture and focused-profile results remain explicitly provisional and cannot be presented as full-profile mismatch reductions.

#### Problems and resolutions

- The final string extent alone did not reveal which analyzer made the conflicting same-start write. The fixture now records committed mutations at the target address with analyzer name, sequence, datatype, and size. This is diagnostic-only test instrumentation; it adds no per-instruction logging.
- The current fixture still has an unresolved 22-byte native versus 24-byte Ghidra expectation. No production fix or correctness claim has been made from the failing test so far.

#### Validation

- Started `.\services\analyzers\reference\build.bat --test --gtest_filter=ReferenceAnalyzerTest.AlignsAsciiStringAfterStoredPointerReference` to rebuild the changed context/test modules and emit the target mutation trace. The command had run for 30.0 seconds when this report section was written and was still compiling; its final status and duration will be appended after completion.
- Latest valid integrated baseline remains [`after_early_thunks_20261023/summary.json`](../build/analyzer_cli_results/gta5_default_without_aif/after_early_thunks_20261023/summary.json); it predates the LEA fix and is not a current result.

#### Performance and process reflection

The last saved report interval spent about eight minutes reconciling run profiles and artifacts without producing a fix; that was avoidable. The new diagnostic API and fixture instrumentation are narrowly scoped so the likely next feedback comes from one focused build/test rather than another 17-minute integrated run. At this checkpoint, the focused build had consumed 30 seconds and had not completed. No agent, worktree, or cache conflicts occurred. Future checkpoints will record time spent on analysis, edits, builds, tests, and waits separately instead of treating total elapsed time as a proxy for progress.

#### Outcome

The execution plan is now explicit and the fixture can attribute its target-data mutation to the responsible native callback. No mismatch has yet been corrected and the full default GTA5 result remains unknown after the earlier LEA change. The immediate next step is to capture this focused test's trace, then combine the resulting evidence with the existing string cohort before selecting a source fix.

### 2026-10-23 20:11 UTC вЂ” Batched string-hypothesis checkpoint

#### Task statement

Continue reducing mismatches across the enabled default GTA5 analyzer profile, excluding AIF, Decompiler Parameter ID, and other explicitly disabled analyzers. Speed up the investigation by testing several compatible hypotheses in the same focused fixture batch instead of paying for a large GTA5 run after each individual guess. Keep each entity family in scope, preserve the small-fixture-before-GTA rule, and report progress candidly when no verified reduction has occurred.

#### Execution timeline

- 19:04вЂ“20:11 UTC (about 67 minutes): resumed the Reference/ASCII string investigation, inspected the saved GTA5 mismatch index and target dossier, completed the callback-generation change and focused tests from the preceding checkpoint, rebuilt the CLI, ran one current 9-analyzer native GTA5 pass, and started one targeted Ghidra phase probe.
- The first Ghidra probe attempt failed in 4.5 seconds because the requested standalone `Constant Propagation` analyzer is unavailable in this Ghidra installation. The probe was adjusted to use the available x86 Constant Reference Analyzer and to record the unavailable selection explicitly.
- The adjusted Ghidra GTA5 probe started at 20:07 UTC and was still running at 20:11 UTC. No result JSON had been written at the checkpoint; this is an in-flight measurement, not a completed validation.

#### Implementation details and current evidence

- The current native Reference implementation tracks instruction-code callback generations and analysis-run generations. This prevents old code callbacks from being replayed as if they were newly discovered in a later manager run. The cache snapshot schema was advanced to version 7 to preserve that state contract. Relevant changes are in [`reference.cppm`](../services/analyzers/reference/src/reference.cppm), [`analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm), and their focused tests.
- Reference's 44-test suite passed, the shared function-body suite passed, and the four targeted Reference regressions passed. These validate the callback behavior, but do not demonstrate an improvement on the full GTA5 differential.
- A current native GTA5 run with nine analyzers completed in 4:57.761. It produced 98,856 functions, 6,278,348 instructions, 3,500,709 references, and 24,904 strings. It ran without an oracle because the saved full `strings.json` is absent; therefore it provides current native counts but no current aggregate mismatch count.
- The tested string at `0x14184E4E8` remains 35 bytes in native versus 36 bytes in the saved Ghidra oracle. The production change did not resolve this mismatch. Two sources create native DATA references to the same start (`0x1401B0846` LEA and `0x1401B0850` stack store). The saved report has no Ghidra phase snapshot, so the exact Ghidra Listing state before ASCII Strings is still unverified.
- The saved 9-analyzer string differential is an older result: 439 analyzer-output mismatches (430 missing or mismatched expected strings and 9 native-only strings), from a 24,905 versus 24,972 final inventory. It must not be compared to the new native-only run as though it were current.
- In the saved sample of 256 string mismatch dossiers, 185 have Ghidra extents 1вЂ“3 bytes longer than native. This is a useful cohort for one combined null-padding/alignment/reference-ownership fixture matrix. It does not establish a common root cause for all 185 rows.
- The native run's longest measured stages were Disassemble Entry Points (96.2 s), Constant Propagation (71.5 s), and Reference (30.5 s). This confirms that one analyzer-subset GTA pass is still a multi-minute confirmation step; it should validate a batch, not one speculative change.

#### Problems and resolutions

- The initial hypothesis that the callback replay gate would fix the GTA5 target string was too broad: the test suite passed, but the native target stayed at 35 bytes. Marking noncandidate instructions at the callback boundary fixed a local callback-state distinction, not this GTA5 extent mismatch. Do not count it as a GTA5 mismatch reduction.
- The original Ghidra diagnostic requested an analyzer name not exposed by this configured Ghidra build. The corrected probe now requests only available analyzers and records unavailable analyzers as profile evidence. A remaining caveat is that the all-analyzer oracle includes additional analyzers that may have contributed to code/reference state.
- The attempt to move directly from fixture evidence to another GTA run would repeat the expensive feedback loop. The revised next iteration groups the 1вЂ“3-byte extent cohort and exercises multiple reference schedules and Listing states in one fixture batch.
- The current worktree has many pre-existing uncommitted changes across analyzer modules. This checkpoint did not commit, reset, or discard them; any future commit must preserve that shared work and be scoped deliberately.

#### Validation

- `.\services\analyzers\reference\build.bat --test --gtest_filter=ReferenceAnalyzerTest.X86ReferenceClaimsRawExtentBeforeAsciiAlignment:ReferenceAnalyzerTest.DefersLateX86ReferenceToAlignedAsciiPass:ReferenceAnalyzerTest.ParameterInteriorReferenceProducesAlignedString:ReferenceAnalyzerTest.PropagatesReturnedStringPointerFromReferenceDiscoveredUnownedCode` вЂ” passed; 17.039 seconds.
- `.\services\analyzers\reference\build.bat --test` вЂ” passed; all 44 tests, about 3.8 seconds for the full suite after the incremental build.
- `.\services\analyzers\shared\build.bat --test` вЂ” passed; about 21.98 seconds including wrapper/build time.
- First `.\build.bat analyzer_cli` вЂ” failed while MSVC attempted to open an output `.bmi`; available disk space was 62.91 GB, so disk exhaustion was not indicated. Retry with `$env:CMAKE_BUILD_PARALLEL_LEVEL='4'; .\build.bat analyzer_cli` succeeded in about 34 seconds.
- `build\analyzer_cli.exe --exe 'C:\Users\Fleynaro\Downloads\GTA5.exe' --config 'build\gta5_reference_batch_20261024\profile.json' --no-oracle --progress-json 'build\gta5_reference_batch_20261024\progress.json' --summary-json 'build\gta5_reference_batch_20261024\summary.json' --no-dashboard` вЂ” passed; 297.761 seconds. The target still differs from the saved oracle (35 versus 36 bytes).
- `scripts\run_ghidra_python.bat services\analyzers\reference\tests\data\probe_gta5_reference_string_context.py ...` вЂ” first attempt failed after 4.5 seconds due to the unavailable standalone Constant Propagation analyzer; adjusted run is pending at this checkpoint. Its exact command and eventual result will be recorded in the next update.
- No current full-default native/Ghidra comparison was run. No current full-profile mismatch totals are available.

#### Faster batch plan

1. Finish the current Ghidra probe and capture the target Listing plus incoming references before and after ASCII Strings. Do not launch another GTA analysis to rediscover the same state.
2. Cluster the saved reports by exact pattern, beginning with the 1вЂ“3-byte padded string cohort. Select several GTA examples with different source shapes, then encode the axes together in one fixture matrix: same-batch versus late x86 references, interior-reference presence, pre-existing string ownership, and one-to-three trailing NUL bytes.
3. Run the native focused Reference/ASCII tests as one grouped command, then run the matching small Ghidra fixture once. Change production behavior only for a case where the paired results differ.
4. After the entire batch passes, run one GTA subset probe with multiple trace addresses and a saved entity oracle. Recompute a current differential for that subset; do not use old 439-row counts as current.
5. Move to the next high-volume cohort only after classifying the current one. Save one full default GTA5 run for an integrated checkpoint with complete entity-oracle inputs. Keep the profile hash, analyzer list, and oracle artifact set next to every summary.

#### Performance and process reflection

About 67 minutes elapsed since the prior report checkpoint. Measured expensive commands in this interval include the native GTA5 subset (4:57.761), focused Reference tests (17.039 seconds), the 44-test Reference suite (about 3.8 seconds after incremental build), shared tests (about 21.98 seconds), and the successful CLI build retry (about 34 seconds). The Reference test build also rebuilt dependencies and took about 77.7 seconds. The failed CLI build, with retry, cost about 34 seconds before the successful rerun. The adjusted Ghidra GTA5 probe had consumed roughly four wall-clock minutes and remained active; it is the main current wait. The balance of time was source/profile inspection and analysis. No agent or worktree conflicts occurred. The avoidable waste was treating a passing local callback test as evidence for the target GTA5 string; the next batch makes the shared mechanism explicit and validates several rows together before another whole-image run.

#### Final outcome

The callback-generation behavior is covered by focused tests, but the current GTA5 string mismatch is not fixed. The latest native nine-analyzer counts are recorded, but they are not comparable to the older oracle differential because its string JSON is missing. The full-default mismatch goal remains open; the next actionable result is the in-flight Ghidra phase state followed by the combined string fixture batch. No commit was made.

### 2026-10-23 20:17 UTC вЂ” String cohort source audit

#### Execution timeline

- Re-checked original Ghidra's `OperandReferenceAnalyzer` after hypothesizing that valid x86 decoding at a string start could suppress Reference creation. The source audit took under a minute and falsified that hypothesis.
- Parsed all 256 saved string dossiers offline (without rerunning analyzers) to group extent differences and native source-reference classes. This took under four seconds.
- The Ghidra GTA5 phase probe remained active at 20:17 UTC, approximately 10 minutes after launch, with about 888 seconds of process CPU time and 2.19 GiB working set; no final result file was yet present.

#### Implementation details

- `OperandReferenceAnalyzer.isValidInstruction()` has its entire disassembly loop commented out and unconditionally returns `false`; it cannot explain why Reference declined these strings. This proposal was rejected before any production edit.
- The Java path first checks `desiredDataMemoryContainsReference()` for a destination at `target + 1` or later within the candidate range. Native saved dossiers show no native incoming-reference rows into string interiors for the 256 sampled cases. This does not rule out a Ghidra-only interior reference, so the in-flight Ghidra probe is checking that exact evidence.
- Offline cohort grouping found 185/256 sampled strings where the Ghidra extent is 1вЂ“3 bytes longer. Across all recorded native references for these dossiers, the source forms are dominated by LEA (308 rows overall), with MOV/MOVZX also present; source relations include both `data (analysis)` and `parameter (analysis)`. For the positive 1вЂ“3-byte cohort alone, LEA accounts for most rows: 248 data-source and 40 parameter-source rows. This is one multi-case fixture cohort, not 288 distinct causes.

#### Problems and resolutions

- The attractive pseudo-disassembly explanation was contradicted by the original Java method. It was discarded immediately; no code change was made from it.
- The current targeted Ghidra experiment is more expensive than the native pass and still has no result after about 10 minutes. Its output is valuable because the saved oracle does not include a `strings.json`, but it will be bounded: if it reaches 15 minutes without a result, stop this one-address whole-image probe and switch to the combined small-fixture path rather than waiting for another 25-minute pass.
- The user's earlier broad oracle folder contains 169,485 function dossiers but no `strings.json`, `references.json`, or data/address-table JSON. The 9-analyzer saved string differential is therefore a sampled, older artifact and cannot supply a current full-entity baseline.

#### Validation

- Read-only source check of `OperandReferenceAnalyzer.java` around `checkForAscii()`, `isValidInstruction()`, `getStringLength()`, and `desiredDataMemoryContainsReference()` confirmed the no-op instruction check and the interior-reference gate.
- Offline parse of `build/gta5_x86_reference_probe_20261023/strings-diff/STR_*.md`: 256 dossiers, 185 positive 1вЂ“3-byte extent deltas; 9 cases have no Ghidra string row; no native interior-reference row in the sampled dossiers.
- No fixture or GTA result changed during this audit. The current native 35-byte versus Ghidra 36-byte mismatch remains unresolved.

#### Performance and process reflection

The source check and dossier grouping were fast (<1 minute and <4 seconds respectively), exactly the type of work that should precede a large run. The single active Ghidra diagnostic has already cost about 10 minutes and is still pending; this is not an acceptable repeated per-hypothesis loop. The 15-minute stop condition caps the sunk time, while the next Ghidra validation will batch representative source forms in one small fixture execution. No additional native GTA run was started.

#### Final outcome

The latest source hypothesis was disproved without a code edit. A large, coherent string-extent cohort is now quantified and the next evidence question is whether Ghidra has interior references or different Listing/callback state at these candidate addresses. The full-default mismatch goal remains open.

### 2026-10-23 21:56 UTC вЂ” Batched validation plan and candidate-merge result

#### Task statement

Speed up the ongoing GTA5 oracle-differential work by batching related hypotheses and targeting the analyzer cohort that can distinguish them. Avoid paying for a long whole-image run for every individual guess. Preserve the existing acceptance criteria: compare native output with Ghidra for the complete selected default profile, include every output entity type, add fixture coverage before production fixes, and do not claim a mismatch reduction without matched evidence.

#### Execution timeline

- 21:44вЂ“21:45 UTC: rebuilt and ran the focused Constant Propagation and Reference fixtures after changing stored-reference candidate insertion. The selected fixture tests passed.
- 21:45вЂ“21:46 UTC: rebuilt `analyzer_cli`; the build took about 53 seconds because edits to shared C++ modules caused Ninja to regenerate and rebuild many dependent module targets.
- 21:46:33вЂ“21:54:43 UTC: ran one GTA5 pass using the same focused nine-analyzer profile as the prior cap-32 baseline. The CLI completed successfully. The profile did not load an oracle, so this was a result-parity and timing check, not an oracle-differential run.
- 21:55 UTC: compared all aggregate entity counts with the prior cap-32 run and fetched the current Tempo trace. The counts are identical. The current trace ID is `e4c96f4a902eb34463764151c7d61804`.
- 21:56 UTC: checked the earlier string-probe artifacts because the preceding report section still described that process as pending. Its saved progress and summary show it completed with tolerated oracle mismatches; no matching probe process is currently running.

#### Implementation details

- The stored-reference candidate bound remains 32 per varnode. A local fixture with a 20-way branch join matches Ghidra's 20/20 interior PARAM references; the former bound of 16 lost three of those references. The supporting source and test are in [`constant_propagation.cppm`](../services/analyzers/constant_propagation/src/constant_propagation.cppm) and [`constant_propagation_tests.cppm`](../services/analyzers/constant_propagation/tests/constant_propagation_tests.cppm).
- Candidate insertion now finds an existing value/source pair, the current primary path, and the first replaceable non-primary candidate in one vector pass. This preserves the fixed 32-entry working-set bound and the primary-path replacement policy while avoiding repeated scans.
- The GTA5 profile enabled nine selected analyzers: ASCII Strings, Constant Propagation, Create Address Tables, Data Reference, Disassemble Entry Points, Function Start Search, Reference, Subroutine References, and x86 Constant Reference. The manager also ran supporting scheduled invocations; this was not the complete default profile. The profile is [`profile.json`](../build/gta5_cp_branch_optimized_20261024/profile.json).
- The current aggregate output exactly matches the previous cap-32 pass: 98,856 functions; 6,278,341 instructions; 3,503,393 references (1,257,106 DATA and 70,324 PARAM); 24,904 strings; 258,245 data items; 13,856 address tables; 13,877 bookmarks; and 4,907,040 constants. This establishes parity with that native baseline only; the run had `--no-oracle`.
- Reproducibility identity: GTA5 input SHA-256 `9bd5e3e471900734d605aefbb0de3a931b021c16b1ea0a2dff7cdc44d6ed2f63`; profile SHA-256 `a203d889d2e03fa392dc8b93bc50ddfdc93f462291cf651cb9a0163b01426fe7`.
- The current main Constant Propagation span examined 16,815,021 instructions, added 4,906,597 facts, joined 14,422,681 stored-reference candidates, truncated 26,371 candidates, and hit the worklist iteration limit in 22 functions. Compared with the cap-16 run, candidate truncations fell from 176,331 to 26,371; the broader cap-32 result was separately checked against its matching native artifact counts.

#### Problems and resolutions

- The single-run timing signal is modest and noisy. The CLI benchmark span was 490.36 seconds (8:10), versus 554.36 seconds (9:14) in the previous cap-32 run. The analyzer pass's own measured elapsed time was 462.33 seconds versus 484.90 seconds, a 22.57-second (4.7%) decrease. Disassembly itself was slower in the new run (185.5 versus 172.4 seconds), while Constant Propagation was 157.6 versus 163.4 seconds. These two runs do not establish a repeatable 11.6% speed improvement; only one paired run was measured, and telemetry/finalization overhead varied.
- The current worktree does not contain entity-oracle files for this nine-analyzer profile. The run was explicitly made without an oracle, and its counts must not be presented as current Ghidra mismatch totals.
- The previous status note about the GTA5 string probe being in flight was stale. Its saved progress shows `completed_with_tolerated_errors` after 369.008 seconds; its summary reports 397.740 seconds total and 439 string mismatches (512 tolerated errors overall). It compared against the saved string oracle, so this is a real string differential result for that earlier profile, but it does not provide matched results for the current cap-32 run or the complete selected default profile.
- A stale terminal session ID from the prior checkpoint was no longer valid. The attempt to poll it failed immediately and did not affect the build or analysis.

#### Validation

- `scripts\\run_ghidra_python.bat services\\analyzers\\constant_propagation\\tests\\data\\probe_ghidra_parameter_candidate_budget.py services\\analyzers\\constant_propagation\\tests\\data\\test_parameter_pointer_reference.exe . build\\parameter_candidate_budget_ghidra.json` вЂ” passed; Ghidra reported PARAM references to all 20/20 interior targets.
- `services\\analyzers\\constant_propagation\\build.bat --test --gtest_filter=ConstantPropagationAnalyzer.PreservesEveryInteriorParameterAcrossWideBranchJoin:ConstantPropagationAnalyzer.PreservesStoredPointerReferencesAcrossBranchJoin:ConstantPropagationAnalyzer.AddsParameterReferenceForInteriorPointerArgument` вЂ” passed; 3 selected tests.
- `services\\analyzers\\reference\\build.bat --test --gtest_filter=ReferenceAnalyzerTest.ParameterInteriorReferenceProducesAlignedString` вЂ” passed; 1 selected test.
- `build.bat analyzer_cli` вЂ” passed in about 52.6 seconds; the reconfigure/rebuild included dependent shared analyzer modules.
- `build\\analyzer_cli.exe --exe "$GTA5_EXE" --config 'build\\gta5_cp_branch_optimized_20261024\\profile.json' --no-oracle --progress-json 'build\\gta5_cp_candidate_budget_32_onepass\\progress.json' --summary-json 'build\\gta5_cp_candidate_budget_32_onepass\\summary.json' --no-dashboard` (with the GTA5 input identified by the SHA-256 above) вЂ” completed; 462.332 seconds of analysis-pass time and a 490.36-second benchmark span. Summary: [`summary.json`](../build/gta5_cp_candidate_budget_32_onepass/summary.json); progress: [`progress.json`](../build/gta5_cp_candidate_budget_32_onepass/progress.json).
- Tempo query for `{ resource.service.name = "recode-analyzer-cli" && name = "analysis.analyzer_cli.benchmark" }` over 2026-10-23 21:46вЂ“21:56 UTC found the completed trace above. The main Constant Propagation span lasted about 156.8 seconds and reported the candidate counts listed above.
- Earlier string-probe artifacts: [`summary.json`](../build/gta5_x86_reference_probe_20261023/summary.json) and [`progress.json`](../build/gta5_x86_reference_probe_20261023/progress.json) show completion and a 439-row string mismatch count. This resolves the stale in-flight status without rerunning the GTA5 probe.
- No full default GTA5 differential or full backend suite was run in this checkpoint.

#### Faster batch plan

1. Freeze the exact binary hash, selected analyzer IDs/options, oracle files, and output schema before comparing any runs. Keep one current baseline directory per profile so older reports cannot be mistaken for the latest results.
2. Triage the saved differential by entity family and common signature: function entry/body ranges; reference kind and source; strings by address/content/extent; data items by type; constants; address tables; and analyzer-specific bookmarks or symbols. Select the largest actionable cohorts first.
3. For one cohort, bundle three to five closely related hypotheses into one small fixture matrix. Vary only the dimensions that distinguish those hypotheses, and run Ghidra once for the fixture matrix plus the native focused tests in one command. Reject any explanation that does not reproduce the paired difference locally.
4. Make a production change only after the fixture identifies a shared mechanism. Run the complete focused suite for the affected analyzer and verify that all fixture rows still match Ghidra.
5. Run GTA5 once for the whole validated cohort, with multiple trace addresses covering its representative cases. Compare every available entity output and use OTel spans/progress JSON to identify which stage changed. Do not run GTA5 for a hypothesis already falsified by the fixture.
6. Keep performance-only checks separate from correctness claims: reuse the identical profile and options, compare exact aggregate outputs, and repeat a benchmark only when a speed signal is close to normal run-to-run variance. Use the full selected default profile at milestone/final checkpoints, not after each small edit.

This batches hypotheses that share a data path while keeping the change set and its evidence attributable. The next cohort should be chosen from the most frequent still-unexplained oracle mismatch rows, not from whichever analyzer is easiest to edit.

#### Performance and process reflection

From the 21:44 UTC checkpoint to 21:56 UTC, about 12 minutes elapsed. The CP fixture build and selected test took about 43 seconds; the Reference test took 7.5 seconds; the analyzer CLI dependency rebuild took 52.6 seconds; and the integrated nine-analyzer GTA5 check took 8 minutes 10 seconds including the benchmark/telemetry span (462.3 seconds for the analysis pass). The remainder was profile/artifact inspection and Tempo verification. The full default profile was intentionally not rerun because this batch was scoped to checking candidate-cap parity and cost. No agent or worktree conflicts occurred. Reusing a narrower C++ target and keeping unrelated shared-module edits out of the dependency path would reduce rebuild time; batching fixture cases and running one GTA pass only after the batch passes is the main reduction in investigation time.

#### Final outcome

The local wide-join behavior now matches Ghidra, and the one-pass candidate insertion preserved every aggregate entity count in the matching native cap-32 GTA5 profile. The timing signal is not yet repeatable enough to call a durable optimization. This checkpoint establishes a concrete batched workflow, but it does not resolve the complete default-profile oracle mismatches. The GTA5 run was a nine-analyzer, no-oracle check, so no current Ghidra mismatch total can be inferred from it.

### 2026-10-23 22:15 UTC вЂ” Bounded string-cohort diagnostic

#### Execution timeline

- 22:07вЂ“22:14 UTC (approx.): revisited the saved ASCII Strings differential and checked the pending GTA5 probe. The probe had reached about 7.5 minutes and 4.7 GiB RSS without writing its output, so I stopped it rather than spending another whole-image wait on a one-address question.
- 22:14 UTC: checked the completed saved run metadata without loading or printing its large per-run JSON payload. It completed with tolerated oracle errors in 397.740 seconds; its string comparison recorded 439 mismatches.
- 22:14 UTC: ran the small Ghidra transient-Listing-owner fixture through `scripts/run_ghidra_python.bat`. It completed in 17.842 seconds wall time (7.2 seconds reported by the script).
- During this checkpoint, stopped a stale recursive file enumeration after it began emitting an unbounded listing of the oracle tree. No files were changed by that command.

#### Implementation details

- No production code was changed. The Ghidra fixture confirms a precise callback rule: with the byte after the terminator temporarily defined, ASCII Strings creates a 7-byte string; removing the byte owner and retrying with the short string still present leaves the extent at 7; clearing that string and replaying ASCII Strings grows it to 8 bytes. This matches Ghidra's same-start existing-string rule and shows that a transient padding barrier alone does not explain why the saved oracle contains a longer string than the native result.
- Existing native tests already cover the adjacent states: `StopsEndAlignmentPaddingAtDefinedData`, `ReplacesUndefinedPaddingUnitsWhenAligningString`, and `ReusesCompletedScanForLaterDataEvents`. The Ghidra fixture is recorded in [`ascii_transient_alignment_barrier_20261024.json`](../build/ascii_transient_alignment_barrier_20261024.json); its reproduction command and limitation are in [`probe_transient_alignment_barrier.py`](../services/analyzers/ascii_strings/tests/data/probe_transient_alignment_barrier.py).
- The older saved GTA5 run reports 24,905 native strings versus 24,972 Ghidra strings, and 439 string mismatches. Its run summary has 98,856 native functions. This is not a current matched full-profile comparison: its native profile has nine analyzers, while its saved strings oracle is from a 22-analyzer Ghidra profile. The 439 count is a historical cohort signal, not the current full-default mismatch total.
- The broad GTA5 strings oracle JSON is absent from the canonical oracle folder, and the generated `build/analyzer_cli_results/gta5_default_without_aif/matched_20261022/ghidra/strings.json` file referenced by the saved summary is also missing. The summary retains the path and mismatch count, but the rows cannot be independently regenerated from that missing artifact.

#### Problems and resolutions

- The one-address GTA5 Ghidra probe did not produce usable evidence before consuming about 4.7 GiB. It was stopped and will not be repeated; the existing phase artifacts and small fixtures are a better iteration loop.
- The earlier full-profile phase-probe log contains a headless `WindowsResourceReferenceAnalyzer` null-pointer exception (`GhidraScriptUtil.bundleHost` is null). That is a confounder for interpreting those probe results as a clean authoritative run.
- A recursive `Get-ChildItem` attempt against the generated oracle tree produced millions of listing tokens and had to be interrupted. Future inventory commands will stay at known paths and inspect only scalar metadata.
- The transient-owner fixture did not establish a root cause for the GTA5 extent delta, so no production behavior was changed on this evidence.

#### Validation

- Ghidra fixture command: `scripts\\run_ghidra_python.bat services\\analyzers\\ascii_strings\\tests\\data\\probe_transient_alignment_barrier.py services\\analyzers\\ascii_strings\\tests\\data\\test_ascii_strings.exe build\\ascii_transient_alignment_barrier_20261024.json` вЂ” passed; observed extents 7, 7 after retry, and 8 after clean replay.
- Focused Reference command: `services\\analyzers\\reference\\build.bat --test --gtest_filter=ReferenceAnalyzerTest.CreatesAlignedAsciiExtentAfterReferenceLeavesStringUnclaimed:ReferenceAnalyzerTest.X86ReferenceClaimsRawExtentBeforeAsciiAlignment:ReferenceAnalyzerTest.DefersLateX86ReferenceToAlignedAsciiPass:ReferenceAnalyzerTest.ParameterInteriorReferenceProducesAlignedString:ReferenceAnalyzerTest.AlignsAsciiStringAfterStoredPointerReference` вЂ” passed, one CTest executable; selected tests took 0.87 seconds, with about 40 seconds total wrapper/build time.
- Focused ASCII Strings command: `services\\analyzers\\ascii_strings\\build.bat --test --gtest_filter=AsciiStringsAnalyzerTest.ReplacesContainedReferenceStringWithAlignedParent:AsciiStringsAnalyzerTest.StopsEndAlignmentPaddingAtDefinedData:AsciiStringsAnalyzerTest.ReplacesUndefinedPaddingUnitsWhenAligningString:AsciiStringsAnalyzerTest.ReusesCompletedScanForLaterDataEvents:AsciiStringsAnalyzerTest.FindsGhidraAcceptedGta5MismatchSpellings` вЂ” passed, one CTest executable; selected tests took 0.57 seconds, with 9.69 seconds total wrapper time.
- The GTA5 probe was intentionally stopped and wrote no JSON; it is recorded as a failed diagnostic due to its resource cost, not as a code or analyzer failure. No full backend suite or new GTA5 analysis was run.

#### Performance and process reflection

From the previous report checkpoint at 21:56 UTC to this update at 22:15 UTC, about 19 minutes elapsed. The focused native test batches took about 50 seconds including builds, and the small Ghidra fixture took 17.842 seconds. Approximately eight minutes were spent on the unproductive GTA5 Ghidra probe before cancellation; the recursive inventory command also caused a short output/tooling interruption. No agent or worktree conflicts occurred. The key workflow correction is to run paired fixture matrices first, keep Ghidra output bounded, and only pay for a GTA5 pass after a local case demonstrates a native/Ghidra difference.

#### Final outcome

The transient padding-owner hypothesis is now tested against Ghidra and does not justify a production fix by itself. The large GTA5 probe was stopped for memory cost, and the previously saved string mismatch count is explicitly marked as a cross-profile historical result. The full selected-default oracle goal remains open. The next investigation batch should combine same-batch versus late reference visibility and reference-source variants in one fixture cohort, then use one GTA5 run only if at least one paired case diverges.

### 2026-10-23 22:38 UTC вЂ” Data-origin string cohort confirmed and fixed

#### Execution timeline

- 22:15вЂ“22:21 UTC (approx.): checked the old 439-row string result and found it was not a current matched-profile differential. Its summary had `oracle.enabled=false`, enabled only nine native analyzers, and referenced a missing strings oracle. Kept that count labeled historical and did not use it to choose a production fix.
- 22:21вЂ“22:24 UTC: inspected the exact selected-profile integration artifacts. The earlier 4-string cohort was isolated to `Data Reference`: Ghidra's Java `DataOperandReferenceAnalyzer.added()` calls `super.added()`, inheriting `OperandReferenceAnalyzer`'s ASCII and Unicode checks.
- 22:24вЂ“22:30 UTC: the dedicated Ghidra fixture initially failed because the runner omitted the nested `Unicode String References` option. Updated the runner to set it explicitly. Ghidra then completed in 8.86 seconds and reported the same three data-origin rows expected from the fixture, including the 12-byte `ja-JP` Unicode record.
- 22:30вЂ“22:32 UTC: the first native fixture run failed because adding the locale/pointer data shifted the fixture addresses while the expected rows still referred to the previous layout. Updated the expected pointer rows to the Ghidra report. The next run then failed only on the expected missing Unicode string, establishing a focused native regression.
- 22:32вЂ“22:34 UTC: exported the existing Reference string-probe result/API and reused it in Data Reference. The native callback deduplicates string destinations per call and tracks visited source ranges as intervals, matching Ghidra's callback guard without a byte-per-address set.
- 22:34вЂ“22:38 UTC: the focused Data Reference fixture passed; the full Data Reference and Reference test executables passed. Rebuilt `analyzer_cli` and reran the exact selected profile on the integration PE; function and string oracles both matched.

#### Implementation details

- `DataOperandReferenceAnalyzer.java` explicitly inherits `OperandReferenceAnalyzer.added()`. The previous native port handled pointer relations and executable data targets, but skipped the inherited reference-string side effects. The shared helper is now exported from [`reference.cppm`](../services/analyzers/reference/src/reference.cppm) and called while Data Reference examines mapped outgoing DATA references from changed data objects.
- [`data_reference.cppm`](../services/analyzers/data_reference/src/data_reference.cppm) records bounded aggregate telemetry for checked data-string targets, accepted ASCII/Unicode candidates, and added records. It preserves the current data-to-code checks after the inherited string probe.
- [`run_ghidra.py`](../services/analyzers/data_reference/tests/data/run_ghidra.py) now explicitly enables `Unicode String References`; its diagnostic failure output is bounded and reports only the source unit, incoming/outgoing references, locale state, and row count.
- [`data_reference_tests.cppm`](../services/analyzers/data_reference/tests/data_reference_tests.cppm) now checks the three oracle rows and confirms that the data-only UTF-16 string is recorded at the exported locale address.
- Updated [`data_reference/README.md`](../services/analyzers/data_reference/README.md), [`data_reference/GHIDRA_PORT.md`](../services/analyzers/data_reference/GHIDRA_PORT.md), the fixture README, and the Reference port evidence to document the shared callback behavior and remaining source-range limitations.
- The exact selected full profile on `test_analyzers_integration.exe` completed in 2.53 seconds: 342/342 oracle functions exact, zero body-range mismatches, 196 expected added/changed strings matched, and zero string mismatches. Native final counts were 342 functions, 11,144 instructions, 7,907 references, 1,047 data objects, 328 strings, 88 bookmarks, and 98 symbols. The old pre-fix matched run had four missing strings; the new run has none.
- GTA5 artifacts remain an important limitation: the available 99.7 MB `functions.json` exists in the main checkout and comes from a profile with additional analyzers. The canonical GTA5 `strings.json` is absent. No current exact full-profile GTA5 mismatch count can be asserted from those inputs.

#### Problems and resolutions

- A Ghidra fixture failure was initially misattributed to native behavior. Its nested Unicode option was not explicitly enabled. Setting it true made Ghidra produce the expected row; this was a harness defect, not evidence of a Java/native difference.
- The first native test failure was caused by stale expected addresses after changing the fixture's data layout. Updating the oracle rows exposed the real missing behavior: Data Reference did not add the inherited string record.
- The old 439-string count came from an oracle-disabled nine-analyzer run with a missing strings-oracle artifact. It was not a valid comparison for the current profile and has not been presented as a current mismatch count.
- A bare PowerShell invocation of `build.bat analyzer_cli` failed immediately because the current directory is not implicitly searched for batch files. ` .\build.bat analyzer_cli` succeeded.

#### Validation

- `scripts\\run_ghidra_python.bat services\\analyzers\\data_reference\\tests\\data\\run_ghidra.py services\\analyzers\\data_reference\\tests\\data\\test_data_reference.exe build\\data_reference_unicode_reference_fixture_20261024.md` вЂ” passed; three rows, including the Unicode string.
- `services\\analyzers\\data_reference\\build.bat --test --gtest_filter=AnalyzerPipelineTest.FollowsDataSectionPointers` вЂ” initially failed on stale pointer addresses (22.3 seconds), then failed only on missing `ja-JP` (16.8 seconds), then passed after the implementation (25.2 seconds including build).
- `services\\analyzers\\data_reference\\build.bat --test` вЂ” passed the complete registered Data Reference test executable in 3.3 seconds wrapper time.
- `services\\analyzers\\reference\\build.bat --test` вЂ” passed the complete registered Reference test executable in 18.4 seconds wrapper time.
- ` .\\build.bat analyzer_cli` вЂ” passed in about 66 seconds. The command reconfigured the project and rebuilt 62 build steps due to the current dependency graph; MSVC emitted existing DLL-interface warnings. The failed bare `build.bat analyzer_cli` attempt took under one second.
- `build\\analyzer_cli.exe --exe services\\analyzers\\tests\\data\\test_analyzers_integration.exe --config services\\analyzers\\tests\\cli\\gta5_default_without_aif.json --oracle build\\default_profile_fixture_20261024\\matched\\ghidra\\functions.json --strings-oracle build\\default_profile_fixture_20261024\\matched\\ghidra\\strings.json ...` вЂ” passed in 2.53 seconds; function oracle exact 342/342, zero body mismatches, string oracle exact 1/1 passes and zero mismatches.
- No full GTA5 run was started in this checkpoint because the exact selected-profile GTA5 strings oracle is unavailable. A native run against the larger all-analyzers function oracle can check matched function bodies, but cannot certify full-profile string or entity equality.

#### Performance and process reflection

From the previous report checkpoint at 22:15 UTC to this update at 22:38 UTC, approximately 23 minutes elapsed. Ghidra's dedicated fixture took 8.86 seconds; the failed focused fixture checks took 39.1 seconds combined; the successful focused builds/tests took about 47 seconds; the analyzer CLI rebuild took about 66 seconds; and the exact integration-profile run took 2.53 seconds. The remaining time was Java source tracing, artifact/profile validation, diagnosis, and documentation. No parallel agents or worktree conflicts were involved. The costly detour was caused by a missing nested Ghidra option and stale fixture addresses; the next batches will freeze fixture layout and print the active analyzer option values before interpreting a failed oracle case. Shared-module edits still trigger a broad CMake dependency rebuild; where possible, keep the export/API change to one checkpoint and run the relevant module suites immediately afterward.

#### Outcome at this checkpoint

The data-origin Unicode string mismatch is fixed and exact on the dedicated fixture and the selected full-profile integration PE. The larger GTA5 comparison remains pending. The current GTA5 functions oracle is a superset-profile artifact, and no canonical strings oracle is available, so a full GTA5 exact-equality result cannot yet be claimed. Continue with one GTA5 matched-function validation only after confirming the oracle/profile mapping, then generate or locate a matching GTA5 strings oracle before interpreting string counts.

### 2026-10-23 22:44 UTC вЂ” Matched GTA5 oracle generation started

#### Execution timeline

- 22:39 UTC (approx.): checked the current GTA5 artifacts by exact path. Only the old 99,738,362-byte `functions.json` exists in the main checkout; `strings.json`, `bookmarks.json`, `entity-counts.json`, and the previously referenced 2026-10-22 matched run files are absent.
- 22:40 UTC: verified inputs. GTA5 SHA-256 is `9bd5e3e471900734d605aefbb0de3a931b021c16b1ea0a2dff7cdc44d6ed2f63`; current selected-profile SHA-256 is `e8ffb8ddd37a1440478810e642b85363939099ee41ef96e3a4ee62d2592c5c05`. The selected native config enables 23 analyzer IDs; the exact Ghidra list has 22 available analyzers because Ghidra 12.1.3 does not provide the native Constant Propagation analyzer.
- 22:40 UTC: started one Ghidra analysis of GTA5 through the required `scripts/run_ghidra_python.bat` wrapper with the explicit 22-analyzer list, early thunks enabled, complete functions JSON, strings JSON, bookmarks JSON, and entity-counts JSON. `--skip-function-reports` avoids generating roughly 100,000 individual Markdown reports. Outputs target [`build/gta5_default_profile_oracle_20261024/ghidra`](../build/gta5_default_profile_oracle_20261024/ghidra).
- 22:43 UTC: polled the live command session once; it remained active and had not emitted completion output yet. No GTA5 native pass has started, avoiding simultaneous large analyses.
- A top-level `Get-ChildItem -File` of the GTA5 report directory exceeded the 10-second tool yield because that directory contains many per-function reports. The exact PowerShell process was identified and stopped; subsequent checks use known file paths only. This was a read-only inventory command, not an analysis failure.

#### Implementation details

- The Ghidra analyzer list is the same list used on the integration fixture: ASCII Strings, Call-Fixup Installer, Condense Filler Bytes, Create Address Tables, Data Reference, Decompiler Switch Analysis, Demangler Microsoft, Disassemble Entry Points, Embedded Media, External Entry References, Function ID, Function Start Search, both Non-Returning Functions analyzers, Reference, Scalar Operand References, Shared Return Calls, Stack, Subroutine References, WindowsPE x86 Propagate External Parameters, WindowsResourceReference, and x86 Constant Reference Analyzer.
- The runner writes the complete function inventory and final string, bookmark, and entity-count inventories. It intentionally omits the function Markdown/decompilation pass to reduce runtime and disk use. Ghidra's unavailable Constant Propagation analyzer will be called out as an explicit profile difference rather than represented as an enabled analyzer.
- Host capacity at launch was approximately 16.2 GiB free RAM and 55.2 GiB free on C:. The existing GUI Ghidra process was open on `test_analyzers_integration.exe` with about 22 MiB working set; it was left untouched.

#### Problems and resolutions

- The matched GTA5 artifacts were missing, so the existing all-analyzer functions file could not establish exact full-profile string or entity equality. Rather than comparing incompatible output, one explicit matched-profile Ghidra oracle run is now generating the required inventories.
- A broad report-directory listing was too expensive because of the many `FUN_*.md` entries. The process was stopped and file checks were narrowed to exact expected paths. The new output location is outside the oracle report tree, so it will not enumerate or overwrite the old reports.

#### Validation

- `scripts\\run_ghidra_python.bat tests\\ghidra_analysis_oracle\\data\\run_ghidra.py --help` вЂ” completed in 0.25 seconds; confirmed the runner supports explicit analyzer selection, all-function JSON export, string/bookmark/entity-count inventories, and skipping per-function reports.
- The GTA5 run command is active in command session `40256`; an initial 30-second wait returned no completion output and confirmed the session remains live. This is a verified wait, not a completed validation.
- No GTA5 native/Ghidra differential has been claimed yet. The previous integration-fixture result remains the latest completed matched-profile comparison.

#### Performance and process reflection

From the previous checkpoint at 22:38 UTC to this update at 22:44 UTC, approximately six minutes elapsed. The exact-path inventory checks completed quickly; the first directory-wide report listing consumed one 10-second yield and was stopped after identifying its process. The Ghidra `--help` probe took 0.25 seconds. The actual Ghidra analysis is still running, so its wall time and resource peak are pending. One explicit large oracle generation is the next necessary milestone; local hypotheses will continue to be validated on fixtures before another GTA5 run.

#### Outcome at this checkpoint

The current worktree now has a live Ghidra analysis producing a profile-matched GTA5 oracle for the selected default set. No new mismatch totals are available until that run completes and the native profile is run against its artifacts. The overall goal remains open.

### 2026-10-23 22:48 UTC вЂ” Captured native GTA5 loader baseline

While the matched Ghidra run remains active in session `40256`, a no-analyzer native pass captured the PE-loader baseline so later totals can be compared as analyzer-produced deltas rather than as unlike final inventories.

- Creating a profile named `gta5_loader_baseline` was rejected immediately because the CLI accepts only `all`, `default`, or `minimal` profile labels. The config was corrected to `profile: default` with every analyzer boolean set to `false`; the failed attempt took less than one second and did not start analysis.
- `build\\analyzer_cli.exe --exe C:\\Users\\Fleynaro\\Downloads\\GTA5.exe --config build\\gta5_native_baseline_profile.json --no-oracle --progress-json build\\gta5_default_profile_oracle_20261024\\native-baseline-progress.json --summary-json build\\gta5_default_profile_oracle_20261024\\native-baseline-summary.json --no-dashboard --no-telemetry` completed in 2.46 seconds.
- Native loader baseline: 85,231 functions; 85,305 `_IMAGE_RUNTIME_FUNCTION_ENTRY` data objects; 170,610 default DATA references; zero decoded instructions, strings, bookmarks, or symbols. This isolates the PE provider metadata that must be subtracted from the selected analyzers' net changes.
- The Ghidra session remained active after another 30-second wait and had not produced completion output yet. No second large analysis was started.
- The available exact-profile integration comparison showed 196/196 Ghidra-added/changed strings matched, even though Ghidra's final string total (356) and native final total (328) differ. This confirms why baseline-relative deltas are required before interpreting entity totals.

This checkpoint's extra native baseline cost about 2.5 seconds; one invalid config attempt cost under one second. The active Ghidra wait is still pending, and no full GTA5 differential result is claimed yet.

### 2026-10-23 22:51 UTC вЂ” Confirmed the oracle run is active and revised the feedback loop

- The live Ghidra script process is still running as PID 12836. Its command line confirms the intended 22-analyzer profile, `--create-thunks-early`, complete JSON inventories, and `--skip-function-reports`. At the latest check it had accumulated about 510 CPU seconds and used about 988 MiB of working memory. The expected output files had not appeared yet.
- The script calls `project.analyze(program)` synchronously and only writes the entity, bookmark, string, and function inventories after that call returns. Thus a quiet console and an empty output directory during auto-analysis are expected behavior, not evidence of a deadlock.
- Grafana Tempo currently lists only `recode-backend` and `recode-analyzer-cli` service names; this Ghidra process is not exporting spans there. There is therefore no reliable live analyzer-stage trace for this run. CPU use confirms it is active, but it does not identify the current analyzer.
- The earlier delay came from establishing a valid matched oracle: the previously referenced GTA5 JSON was from another analyzer profile, so using its counts would have produced misleading conclusions. This run is needed once to create a complete profile-matched baseline and the missing strings/bookmark/entity-count inventories.
- Revised iteration plan: (1) let this one authoritative Ghidra run finish; (2) run the native profile once against its outputs and classify mismatches by entity family and address; (3) batch compatible hypotheses from that report; (4) add and run small native/Ghidra fixtures for each hypothesis before changing production behavior; (5) run focused analyzer suites; (6) use one GTA5 rerun after a validated batch, not once per individual hypothesis. This prioritizes targeted feedback without treating aggregate totals as proof of parity.
- The next-run observability gap is recorded: the Ghidra runner should emit bounded periodic progress (elapsed time and analyzer/task message where the API supports it), so future long runs are distinguishable from stalls. This cannot be added retroactively to the currently executing Python process.

Validation at this checkpoint: one process-state check and one exact-path output check; no new build or test was run. The run remains active, so no GTA5 mismatch totals are available yet. The goal remains open.

- Follow-up check: PID 12836 remained responsive and its CPU time increased from about 510 to 653 seconds; working set rose from about 988 to 1,505 MiB. This confirms continued work rather than a static hang. The five expected JSON/summary outputs still had not been created. The CLI help check completed in 0.4 seconds and confirmed the native comparison supports function and string differential reports plus native bookmark export.
- The cost of the initial wait is now clear: this is one complete Ghidra analysis pass over GTA5 (about 60 MB, with roughly 85,000 loader-created functions) using 22 analyzers, followed by JSON inventory export. It is not a sequence of small experiments. Subsequent iteration will spend the long-run budget only on batches already checked on small fixtures.

### 2026-10-23 22:53:56 UTC вЂ” Verified ongoing analysis and ruled out a readable live project snapshot

- The same session `40256` and PID `12836` are still live. CPU time increased to 913.9 seconds, working set was about 1,060 MiB, and Windows reported the process responsive. The process started at 2026-10-24 03:42:52 local time, so the elapsed wall time is about 11 minutes.
- The temporary Ghidra project database exists, but its main database file has remained 121,438,208 bytes with a last-write time shortly after import (03:43:24 local time). Analysis updates are not being committed to a readable on-disk snapshot while `project.analyze()` runs. Do not query or reopen the live project database as a progress workaround.
- After a further 30-second wait, the same session remained active with no stdout. Expected output JSON files are still absent. No analysis was restarted and no native full-profile run has been launched concurrently.
- Checked the current worktree's expected `build/analyzer_cli_results` location for reusable GTA5 summaries or differential reports; the directory does not exist, so there is no local matched-profile run to reuse.
- Checked the known integration oracle in both the worktree and main checkout: only `functions.json` exists there; matched `strings.json`, `bookmarks.json`, and `entity-counts.json` are absent. Therefore none of those older fixture artifacts can substitute for the pending full GTA5 inventories.
- This turn's validation was one live session wait, one process/resource check, and one bounded inspection of the known temporary project directory. The wait returned no output; the independent process check confirms it is still active. This is evidence of work in progress, not a completed oracle run.
- The native no-analyzer summary provides the comparison baseline by entity family: 85,231 functions, 0 instructions, 170,610 references (all DATA/DEFAULT), 85,305 `_IMAGE_RUNTIME_FUNCTION_ENTRY` data items, and zero strings, bookmarks, symbols, or stack variables. Compare native final counts minus this baseline against Ghidra `net_count_changes`; this avoids confusing PE-import state with analyzer output.
- The prepared family mapping is: functions/body ranges through the exact function oracle; strings through `--strings-oracle`; bookmarks by exact exported rows; and instructions, references (by kind/source), defined data (by datatype), symbols (by type/source), stack variables, and external entry points through Ghidra's before/after counts versus native deltas. This covers the persisted output families exposed by both current runners.
- Current live check at 22:58:22 UTC: session `40256` and PID `12836` remain active; CPU time is 1,259.5 seconds and working set about 933 MiB. The four JSON inventories and summary still do not exist. A source-search command failed once in under one second because its regex used invalid escaping; it was immediately rerun with valid literal patterns. No build or test was run in this investigation.
- Current live check at 22:59:38 UTC: the same session and PID remain active; CPU time is 1,285.2 seconds and working set about 947 MiB. A further 30-second session wait returned no text. The expected inventory files are still absent. Windows reports about 14 GiB free RAM, so this process is not currently under system memory pressure.

### 2026-10-23 23:04:52 UTC вЂ” Located the active Ghidra analyzer stages with JVM thread dumps

- `jcmd <pid> Thread.print -l` attached successfully to the embedded JVM in under two seconds per snapshot; the diagnostic files are confined to the ignored `build/gta5_default_profile_oracle_20261024/ghidra/` directory. This provides stage evidence without restarting or attaching another analysis.
- Successive main-thread stacks show the analysis advancing: `AddressTableAnalyzer.addedCore()` in `AddressSet.subtract()`; the x86 `ConstantPropagationAnalyzer.findLocationsRemoveFunctionBodies()`; `DecompilerSwitchAnalyzer` waiting on `ParallelDecompiler`; a later `AddressTableAnalyzer.removeNonSearchableMemory()`/`subtract()` invocation; and, most recently, `StackVariableAnalyzer.addedCore()` waiting for parallel `NewFunctionStackAnalysisCmd` work. The sequence rules out an idle main thread and shows repeated analysis phases.
- Source review confirms `AddressTableAnalyzer.addedCore()` intentionally stops after the first table, subtracts the scanned interval, and schedules the remaining address set as a one-shot analysis. Subsequent code/data events can invoke it again, so repeated whole-range filtering is a plausible time cost. This is a performance hypothesis only; no mismatch has been measured and no behavior change is proposed yet.
- The minimum-table-size setting was also compared to the port: Ghidra uses a one-in-1,073,741,824 false-run probability and a two-entry lower bound; the native `minimum_entries_for()` uses the equivalent logarithmic calculation. This rules out that setting as the immediate cause of a profile mismatch.
- At 23:04:52 UTC, PID `12836` was still responsive with 1,701.7 CPU seconds and about 3,596 MiB working set. The latest JVM uptime snapshot shows `StackVariableAnalyzer`; the four oracle JSON files and `SUMMARY.md` are still absent. No analyzer build or test was run in this diagnostic step.

### 2026-10-23 23:16:29 UTC вЂ” Captured GTA5 entity totals and fixed a saved-register stack-offset gap

- The Ghidra run remains responsive as PID `12836`, at 2,394.6 CPU seconds and about 2,427 MiB working set. Elapsed wall time is approximately 33.5 minutes from its recorded local start time. `entity-counts.json`, `strings.json`, and `bookmarks.json` are now complete; the large `functions.json` and final `SUMMARY.md` are still being generated. No GTA5 differential has been calculated yet.
- Ghidra entity totals are now available. Before/after/delta: functions `85,231 / 157,185 / +71,954`; instructions `0 / 6,381,692 / +6,381,692`; references `171,544 / 2,907,893 / +2,736,349`; defined data `294,286 / 545,539 / +251,253`; strings `436 / 24,972 / +24,536`; symbols `98,710 / 809,185 / +710,475`; stack variables `0 / 418,218 / +418,218`; bookmarks `7 / 22,110 / +22,103`. Ghidra's initial function count equals the native no-analyzer baseline of `85,231`.
- Extended the Stack fixture with an explicit x64 function that saves RBX before RSP-relative accesses. The generated Ghidra report shows stack-reference offsets `-0x18`, `-0x18`, and `-0x10` at sources `0x140001097`, `0x14000109B`, and `0x1400010A4`; the whole fixture now has six variables and fourteen stack references.
- A first root `build.bat analyzer --test --gtest_filter=AnalyzerPipelineTest.FindsStackVariablesAndReferences` build completed in about 73 seconds but failed the Stack test because its old expected aggregate counts (four variables, eleven references) had not yet been extended for the new fixture. The other 31 CTest entries passed. Invoking `build.bat` without the PowerShell `./` prefix failed immediately in 0.23 seconds and did not run a build.
- Updated the fixture expectations and added the three exact Ghidra offsets. The focused test then failed at all three new references, proving the native linear stack tracker omitted the eight-byte `PUSH RBX` adjustment. Source review of `NewFunctionStackAnalysisCmd.createStackPointerVariables()` confirms Ghidra seeds the stack register and uses `SymbolicPropogator.flowConstants()` over the body; p-code semantics naturally account for PUSH/POP.
- Updated native stack-delta tracking to apply machine-width PUSH/POP adjustments, including register-sized and qualified memory operands. Added the missing module [`GHIDRA_PORT.md`](../services/analyzers/stack/GHIDRA_PORT.md), expanded the module README, and recorded the fixture navigation and current limitations. The focused command `services\\analyzers\\stack\\build.bat --test --gtest_filter=AnalyzerPipelineTest.FindsStackVariablesAndReferences` passed in 29.34 seconds, with one of one CTest entries passing.
- This validates the saved-register hypothesis on the small fixture only. It does not yet establish GTA5 stack parity or full-profile parity. The current comparison still awaits the Ghidra function inventory and a native full-profile run; no GTA5 mismatch count is available at this checkpoint.

This checkpoint used one broad analyzer build/test (about 73 seconds), followed by two module-scoped focused test attempts (about 30 seconds each); the extra broad pass was initially useful to expose that fixture-wide counts had changed, but subsequent iterations use the Stack module wrapper. No full backend suite was run, consistent with the narrowed analyzer-only validation strategy.

### 2026-10-23 23:20 UTC вЂ” Completed the GTA5 Ghidra oracle and started the matched native pass

- The long Ghidra command session `40256` exited successfully (`0`). It analyzed the selected profile in `1,528.36` seconds (25:28.36) and generated reports/inventories in `427.17` seconds (7:07.17), for `1,955.53` seconds total (32:35.53). It wrote `157,185` local functions and zero per-function Markdown reports as requested.
- The complete Ghidra inventory is under [`build/gta5_default_profile_oracle_20261024/ghidra`](../build/gta5_default_profile_oracle_20261024/ghidra): `functions.json` (101,826,896 bytes), `strings.json` (8,892,465 bytes), `bookmarks.json` (3,387,957 bytes), `entity-counts.json` (8,461 bytes), and `SUMMARY.md` (9,048 bytes).
- Ghidra before/after/delta counts: functions `85,231 / 157,185 / +71,954`; instructions `0 / 6,381,692 / +6,381,692`; references `171,544 / 2,907,893 / +2,736,349`; defined data `294,286 / 545,539 / +251,253`; strings `436 / 24,972 / +24,536`; symbols `98,710 / 809,185 / +710,475`; stack variables `0 / 418,218 / +418,218`; bookmarks `7 / 22,110 / +22,103`. The Ghidra and native initial function baselines both contain `85,231` functions.
- Rebuilt and started the native CLI with the updated Stack implementation through `build.bat analyzer_cli --start`, passing the same no-AIF/default profile, the generated function and string oracles, an output path for native bookmarks and differential dossiers, and `--no-time-limit`. Native run PID `36120` began at 04:19:32 local time. At elapsed `35.3` seconds, it was running `Disassemble Entry Points` with about `2,744 MiB` working set.
- Initial native live oracle counters are not final: exact functions `2`, provisional functions `85,203`, expected functions `157,185`, and missing-or-pending functions `71,980`; current body-range drift `0`, no-return drift `8`, call-fixup drift `2`, errors `0` (the profile permits the full mismatch inventory). Most analyzers have not run yet, so these counters will change.
- The detailed progress JSON reports `Disassemble Entry Points` at seed `12,800 / 85,231` (~15%): `2,379,014` flow addresses examined, `2,122,441` decoded instructions currently in context, and new instructions found for `7,333` seeds. This is the active stage's worklist progress, not a final profile-wide instruction total.
- At elapsed `100.9` seconds, the same stage had reached seed `46,592 / 85,231` (~55%), `4,889,097` flow addresses, `4,322,402` instructions in context, and new instructions for `27,573` seeds. Native working set was `7,790 MiB`; system free RAM was `5,219 MiB`. This measured growth is being watched against the remaining machine headroom before heavier later analyzers run.
- The short CLI help command completed in 0.42 seconds. The initial `entity-counts.json` inspection found the before/after/delta totals above. A `jcmd` snapshot during Ghidra's final serialization returned no Java frames for the embedded Python main thread; the process then completed successfully and wrote the expected files, so no restart or intervention was needed.

The native comparison is now the next long validation. Do not interpret its initial live counters as a final discrepancy total; wait for the complete pass and its function/string/bookmark dossiers before classifying mismatch counts.

### 2026-10-23 23:23:07 UTC вЂ” Native entry-point disassembly completed

- Native run PID `36120` advanced from `Disassemble Entry Points` into `Create Thunks Early`; the CLI dashboard shows two of 26 pipeline analyzers completed. At about 189 seconds elapsed, native counts were `88,338` functions, `6,187,555` instructions, `2,324,742` references, and `3,107` function-candidate proposals. The entry-point stage had finished in `2:45.757` with `85,231` seeds processed.
- The online function oracle currently classifies `82,374` exact functions, `5,835` provisional functions, and `68,873` missing-or-pending functions out of `157,185` expected. It currently reports `103` body-range drifts, `8` no-return drifts, and `2` call-fixup drifts. These are partial live counters while only two analyzers have completed, not the final mismatch totals.
- The native process working set reached about `12.5 GiB` (`13.01 GiB` private bytes). Free physical RAM fluctuated between `315 MiB` and `971 MiB`; latest free-virtual headroom was `16.57 GiB` on a `32.0 GiB` system. The process remains active. This is a resource-pressure warning, so continue checking measured memory before later analyzers rather than assuming the instruction stage is the peak.
- At elapsed `224.8` seconds, the active stage was `Shared Return Calls`, at `14,751 / 49,696` work items with `103,870` functions examined in its current accounting. Context counts were `103,871` functions, `6,187,555` instructions, and `2,324,742` references. Online oracle counts had moved to `97,101` exact, `6,751` provisional, and `53,314` missing-or-pending functions; body drift had fallen from `103` to `19`, no-return drift to `0`, and call-fixup drift remained `2`. Working set was `13,104 MiB`, with `956 MiB` free physical and `16,325 MiB` free virtual memory. These changing counts confirm the earlier dashboard numbers were transient.
- At 23:24 UTC and elapsed `255.1` seconds, Shared Return Calls had reached `38,066 / 49,696` items (~77%) and `127,115` context functions. Oracle counters were `121,716` exact, `5,389` provisional, `30,070` missing-or-pending, `10` current body drifts, `0` no-return drifts, and `2` call-fixup drifts. The bounded function-event history contained 100 body-mismatch-resolved events and no unresolved events. Working set was `12,471 MiB`; free physical RAM had recovered to `2,569 MiB`.
- At 23:25:48 UTC and elapsed `370` seconds, `Decompiler Switch Analysis` was checking `133,884 / 148,529` candidate functions and had examined `117,633,522` decompiler instructions. Context counts were `148,529` functions, `6,194,337` instructions, and `2,327,137` references. Oracle counters: `148,509` exact, `17` provisional, `8,656` missing-or-pending, `3` body drifts, `2` call-fixup drifts, and `0` no-return drifts. Working set was `11.92 GiB`; free physical RAM was `4,916 MiB`. The observed body-drift count has fallen `103 -> 19 -> 10 -> 3` as analysis proceeds, so only the final pass can establish the mismatch total.
- At 23:27:06 UTC and elapsed `446` seconds, `Constant Propagation` had processed `27,638 / 148,729` functions and `5,489,079` instructions. Context counts were `148,595` functions, `6,194,543` instructions, `2,493,895` references, `41` bookmarks, and `18` symbols. Oracle counters: `148,575` exact, `17` provisional, `8,590` missing-or-pending, `3` body drifts, `2` call-fixup drifts, and `0` no-return drifts. Working set was `10.46 GiB`; free physical RAM was `5,071 MiB`.
- The two live call-fixup candidates are Ghidra `__chkstk -> alloca_probe` at `0x1417065D0` and `__security_check_cookie -> security_check_cookie` at `0x1417175D0`. A focused Tempo TraceQL query for `analyzer.call_fixup_installer` showed five analyzer spans, each with `rule_count=7` and `functions_matched=0`. Native priorities are Call-Fixup Installer `301` and Function ID `799`; therefore a name-availability/order gap is a testable hypothesis, not a confirmed root cause. A full `get_tempo_trace` retrieval exceeded the MCP server's 10 MiB response limit; the narrow TraceQL attribute query succeeded and returned the needed aggregate evidence.
- At 23:29:40 UTC and elapsed `598.9` seconds, Constant Propagation had processed `97,030 / 148,729` functions and `15,400,960` instructions. Context counts were `148,595` functions, `6,196,149` instructions, and `2,777,851` references. Oracle counts remained `148,575` exact, `17` provisional, `8,590` missing-or-pending, `3` body drifts, and `2` call-fixup drifts. Working set was `12.35 GiB`; free physical RAM was `3,716 MiB`.
- Rechecked the pending-fixup interpretation at elapsed `598.9` seconds: `Function ID` was still pending (priority `799`), while Call-Fixup Installer (priority `301`) had completed 20 callbacks with zero matches. `Function ID` applies names through `set_function_name()`, which emits `function_changed`; Call-Fixup Installer subscribes to that event. Therefore the two `analysis_setup` mismatches remain pending reconciliation until Function ID runs; do not count them as proven final defects unless they survive those later callbacks.
- At elapsed `701.9` seconds, `Function ID` completed four callbacks and Call-Fixup Installer had 24 callbacks. The `__chkstk` call-fixup mismatch was resolved by a `function_changed` event from Call-Fixup Installer; only `__security_check_cookie` remained. The Oracle error list contains one `confirmed_mismatch`: Subroutine References created `0x14137D408`, and the address is absent from Ghidra `functions.json`. A later analyzer could still remove it, but it is a confirmed extra at this checkpoint. Current context counts: `148,714` functions, `6,202,281` instructions, `3,339,375` references, `104,363` defined data items, `4,992,550` constants, `11,578` strings, `435` symbols, and `399` bookmarks. Oracle counters: `148,693` exact, `17` provisional, `8,472` missing-or-pending, `3` body drifts, `1` call-fixup drift, and `0` no-return drifts. Working set was `13.86 GiB`; free physical RAM `3,914 MiB`.
- At 23:33:18 UTC and elapsed `814.7` seconds, Create Address Tables had completed in `69` seconds and created `13,856` tables; total bookmarks were `14,255`. Reference was active with `278,280` new references, `25,631` data items, `11,449` instructions, and `15,864` strings in its accumulated callback deltas. Context totals: `148,722` functions, `6,287,708` instructions, `3,526,977` references, `249,573` data items, `16,154` strings, `435` symbols, `4,992,694` constants, and `14,255` bookmarks. Oracle: `148,702` exact, `16` provisional, `8,464` missing-or-pending, `3` body drifts, `1` call-fixup drift, and `0` no-return drifts. The confirmed extra `0x14137D408` remained. Working set was `13.55 GiB`; free physical RAM `3,874 MiB`.

### 2026-10-23 23:35:21 UTC вЂ” Numeric oracle checkpoint during string scanning

- At elapsed `930.0` seconds (`15.5` minutes), native context totals were `148,722` functions, `6,287,708` instructions, `4,160,862` references, `249,611` data items, and `16,181` strings. The matched Ghidra oracle contains `157,185` functions. Current function buckets partition the oracle inventory into `148,702` exact, `16` provisional, `3` body-range mismatches, and `8,464` missing-or-pending; the native inventory also has one unexpected function, `0x14137D408`. The separate call-fixup counter is `1`; no-return mismatches are `0`. These are live, not final, because later analyzers may add or revise entities.
- `ASCII Strings` is now active and has scanned `25,165,824 / 76,039,240` bytes (`33.1%`). The string oracle expects a Ghidra delta of `24,536`; current incremental comparison reports `22,054` matched additions/changes, `256` field mismatches, and `11` native-only strings. The comparison is explicitly incomplete, so do not treat the unaccounted remainder as a final missing-string count.
- The live Oracle error count remains `1`, the unexpected function discovered by Subroutine References. The CLI process remains running and the progress JSON timestamp is `23:35:03.959 UTC`; no final differential report is available yet.

### 2026-10-23 23:36 UTC вЂ” Native GTA5 pass completed and final differential totals captured

- The full native pass completed with status `completed_with_tolerated_errors` in `989.3 s` (`16:29.3`). `ASCII Strings` scanned `76,039,240 / 76,039,240` bytes. The run used the matched profile with AIF and Decompiler Parameter ID excluded; Ghidra's `project.analyze()` plus report pipeline took `34:29.3`.
- The final function differential has `8,491` entries: `8,464 missing_native_entry`, `19 body_ranges_differ / instruction_count_differs`, `6 thunk_status_differs`, `1 call_fixup_differs`, and `1 native_only_entry`. Native has `148,722` functions against Ghidra's `157,185` (net `8,463` fewer). The progress callback recorded `8,485` errors because it does not count the six thunk-status discrepancies; the completed differential index does.
- The completed string differential has `285` mismatches: `18` expected strings missing in native, `256` field/range mismatches, and `11` native-only rows. It matched `24,262` of Ghidra's `24,536` analyzer-added/changed strings. Native's final string inventory has `24,919` rows; Ghidra's has `24,972`.
- A focused PowerShell scan of the `8,464` missing-function dossiers took `1.7 s`: `7,732` entries have no native instruction at the entry despite a successful standalone decode probe; `732` already have an instruction at the entry but no native function. All `8,464` have zero native CALL references; `711` have at least one JUMP reference, and `159` have at least one data/scalar/stack reference. This points the next investigation toward function-start discovery and disassembly/listing coverage rather than call-reference discovery alone. It is a cohort observation, not yet a proven root cause.
- Aggregate analyzer-added counts (native baseline subtracted) versus Ghidra `net_count_changes`: functions `63,491 vs 71,954` (`-8,463`), instructions `6,287,708 vs 6,381,692` (`-93,984`), references `3,990,252 vs 2,736,349` (`+1,253,903`), defined data `211,123 vs 251,253` (`-40,130`), stack variables `373,225 vs 418,218` (`-44,993`), and bookmarks `14,256 vs 22,103` (`-7,847`). These are family totals, not row-level mismatch counts; reference/data/symbol semantics need per-kind comparison before drawing compatibility conclusions.
- The detailed report is `build/gta5_default_profile_oracle_20261024/native-differential/index.md`; it links one dossier per differential function. The native trace JSONL is `593,229,827` bytes and currently retained because it is evidence needed for the requested mismatch investigation. No fixes for this final 8,491-function cohort have been made yet; the next step is to group the 8,464 missing entries by start-pattern/bytes/ownership evidence and test the leading function-start hypothesis on a small Ghidra/native fixture.
- Validation in this checkpoint: native full-profile run completed once; differential category aggregation ran once; the missing-entry dossier scan ran once; no analyzer tests or production source changes were run in this checkpoint. Investigation time for the dossier scan was `1.7 s`; the expensive native and Ghidra passes were each run once because matched complete inventories are required for a valid baseline.

### 2026-10-23 23:50:31 UTC вЂ” Candidate-producer coverage check

- Read the final `native-summary.json`: its wall time is `1,023.011 s` (`17:03.0`), while the progress file's analysis elapsed is `989.3 s` (`16:29.3`). The difference is report/finalization work. Both full runs were performed once; no repeat was requested.
- Reconciled the analyzer count: the native profile enables 23 analyzer IDs; the matched Ghidra selection has 22 visible analyzers because this Ghidra build does not provide the native `Constant Propagation` analyzer. Native `Create Thunks Early` and the Function Start phase callbacks are helper stages, not additional Ghidra visible analyzers. The 22-name selection and Ghidra limitation were already recorded in the run report. Ghidra's Function Start Search also had `Bookmark Functions=false`; native emitted 28 such bookmarks under its global bookmark option, so this is a bookmark-option mismatch, not a function-count cause.
- One-pass scan of the `593,229,827`-byte native trace processed `373,315` function-candidate lines in `9.948 s`. None of the `8,464` missing oracle entries had a candidate event from `Disassemble Entry Points`, `Shared Return Calls`, `Subroutine References`, `Create Thunks Early`, or `Function Start Search`. This narrows the failure to discovery/listing coverage before candidate creation; it does not identify which Ghidra analyzer first materialized those functions.
- Ghidra source review confirms the shared-return port maps two Java callback classes (`SharedReturnAnalyzer` function callbacks and `SharedReturnJumpAnalyzer` instruction callbacks) into one native descriptor. The original Java defaults in `SharedReturnAnalyzer.java` are contiguous-only enabled and conditional jumps disabled, matching the captured Ghidra options. The port documentation already lists merged callback/event batching and deferred mutation as compatibility risks. No production change is justified from the aggregate trace alone.
- Updated numeric breakdown for cross-family analysis-added totals (native baseline subtracted versus Ghidra `net_count_changes`): `functions +63,491 vs +71,954`, `instructions +6,287,708 vs +6,381,692`, `references +3,990,252 vs +2,736,349`, `defined data +211,123 vs +251,253`, `strings +24,919 vs +24,536`, `stack variables +373,225 vs +418,218`, `bookmarks +14,256 vs +22,103`, and `symbols +436 vs +710,475`. These are count deltas, not row-level mismatch totals; symbol and reference schemas differ and require subtype/source breakdowns before semantic comparison.
- Failed or non-informative diagnostics in this interval: the five-producer `ConvertFrom-Json` trace scan did not finish in the 30-second synchronous window; replaced it with the one-pass .NET line reader above. A per-dossier graph-count aggregation returned zero because its filter expression did not match in the loop; a direct single-file check confirmed dossier fields, but the aggregate was discarded. An initial Ghidra source lookup used a nonexistent `Framework/Utility` path (the byte-search package is under `Features/Base`), and a read of `tests/ghidra_analysis_oracle/data/README.md` failed because that README does not exist. An initial `rg` invocation with PowerShell glob paths and an earlier quoted-regex invocation also failed argument parsing. No source/test result depended on those failed checks.
- A later trace aggregation first attempted five independent JSON parses of the large trace and exceeded `30 s`; the successful streaming implementation reads it once, uses bounded address sets for the `8,464` expected gaps, and retains no trace rows in memory. This is the selected evidence-gathering approach for the next phase.

### 2026-10-23 23:53:58 UTC вЂ” Numeric status reconfirmed

- Rechecked the saved native summary, Ghidra entity inventory, differential index, and three missing-function dossiers before reporting current progress. Function counts partition as `148,695` exact oracle rows + `8,464` missing + `26` oracle rows with body/thunk/call-fixup differences = `157,185` Ghidra rows; native has the `148,695` exact rows, `26` variants, and one native-only row = `148,722` total.
- Reconfirmed final function mismatch categories: `8,464` missing entries, `19` body-range/instruction-count differences, `6` thunk-status differences, `1` call-fixup difference, and `1` native-only function (`8,491` differential rows). The real-time progress counter reported `8,485` errors because its current classification omits the six thunk-status cases.
- Reconfirmed string comparison: `24,262 / 24,536` Ghidra analyzer-added/changed strings matched; `18` expected strings were absent, `256` had field/range differences, and `11` were native-only (`285` row-level differences). Final inventory totals are `24,919` native and `24,972` Ghidra (`53` fewer native); these totals and the row-level differential answer different questions.
- The saved native FSS summary reports `5,303` function-start candidates, `5,297` candidate proposals, and `28` newly created functions. The prior one-pass candidate trace scan found no candidate event for any of the `8,464` missing oracle entries across the five checked producers. This remains a discovery-coverage lead, not a confirmed root cause.
- Aggregate final inventory counts also reconfirmed: native/Ghidra instructions `6,287,708 / 6,381,692`; references `4,160,862 / 2,907,893`; strings `24,919 / 24,972`; stack variables `373,225 / 418,218`; and bookmarks `14,256 / 22,110`. References and other families have not yet been fully row-diffed, so these are counts rather than proven mismatch-row totals.
- Validation for this status checkpoint was read-only: three direct dossier reads, saved JSON/index recounts, and Ghidra FSS source/config review. No tests or GTA5 rerun were needed. The expensive native/Ghidra run durations remain `17:03.0` and `34:29.3` total respectively; no new runtime was incurred in this checkpoint.

### 2026-10-23 23:58:00 UTC вЂ” Ghidra trace smoke exposed a stale installed build

- Ran the Ghidra integration script on the small `test_analyzers_integration.exe` with `Disassemble Entry Points`, `Subroutine References`, and `Function Start Search`, requesting `--analysis-only --differential-trace ...`. The command failed in `10.6 s` with `AttributeError: AnalyzerTelemetry has no attribute configureDifferentialTrace` before analysis began.
- Root cause is established: `GHIDRA_SOURCE_DIR` points to the instrumented Ghidra source tree, while `GHIDRA_INSTALL_DIR` points to an older `ghidra_12.1.3_PUBLIC` installation whose `Ghidra/Features/Base/lib/Base.jar` and `Ghidra/Features/BytePatterns/lib/BytePatterns.jar` do not contain the current differential-trace API. The required method exists in source; this is a runtime build mismatch, not an analyzer failure.
- Inspected `C:\Users\Fleynaro\Desktop\GTA-5-Android\ghidra\AGENTS.md`. It requires rebuilding affected Ghidra module jars and ensuring the selected installation contains them. The current Ghidra worktree has user/task edits in Base and BytePatterns that must be preserved; no install files or source files were changed by the failed smoke.
- Next diagnostic step is to build the affected Base and BytePatterns jars, then run a small trace smoke against those jars before deciding whether a filtered GTA5 Java trace is warranted. The Ghidra smoke failure and the existing differential baseline remain separate from native correctness results.
- Validation count: one failed trace smoke; no successful trace validation yet. Its wall time was `10.6 s`; no full-project C++ tests were run.

### 2026-10-24 00:04:36 UTC вЂ” Trace runtime mismatch and candidate-producer counts

- The first small Ghidra trace smoke failed because the selected installed Ghidra did not contain `configureDifferentialTrace`. Built `:Base:jar :BytePatterns:jar` in `24.4 s` (`41` tasks reported up-to-date), verified the rebuilt Base jar exposes the API, and temporarily tested those two rebuilt jars in the installation. A second trace smoke failed in `19.1 s` with the same missing method; `javap` showed a duplicate, older `AnalyzerTelemetry` class in `Ghidra/Framework/Generic/lib/Base.jar`, which shadows the updated `Features/Base` class.
- A Ghidra GUI process (`ghidra.Ghidra GhidraRun`, PID `8780`) was live and held the duplicate Generic jar. I did not close that user process or alter the locked jar. Restored the original installed `Features/Base/lib/Base.jar` and `Features/BytePatterns/lib/BytePatterns.jar` from backups and verified both SHA-256 hashes match; the untouched Generic jar also matches its backup. The installed Ghidra is therefore restored to its pre-check state. The backup copies remain under the build diagnostic directory until the trace investigation is done.
- Grafana Tempo had no traces in `2026-10-23 22:45вЂ“23:20 UTC`; Loki labels in the same interval showed no Ghidra service, only the existing ReCode services. The full Ghidra oracle therefore has no recorded analyzer candidate trace. This supports the stale/mixed Ghidra instrumentation diagnosis, not a native analyzer root cause.
- Re-read the saved native per-analyzer deltas: Shared Return Calls `+50,260` functions, Subroutine References `+9,441`, Disassemble Entry Points `+3,107`, Create Thunks Early `+687`, Function Start Search `+28`, and Non-Returning Functions - Discovered `-32`; together these are the `+63,491` native function increase. This identifies the size of each native producer's contribution but does not yet apportion Ghidra's extra `8,463` functions.
- Examined three missing-function dossiers and PE bytes. `0x14000143B` is an ordinary two-instruction `lea`/direct-`jmp` function with no native instruction or incoming reference; it is not a PE `.pdata` function start. `0x140001432` is a decoded four-byte indirect jump with one incoming native jump. `0x14001447E` has `69` decodable body instructions but no native entry function. These examples show both disconnected and referenced cases, so one call-reference-only hypothesis cannot explain the cohort.
- No implementation or test changes were made because a runtime producer attribution is still missing. Failed commands and timing recorded here: trace smoke `10.6 s` and `19.1 s`; temporary Generic-jar update failed immediately (`~1 s`) because a live GUI held the JAR; focused source/dossier/PE checks completed without analyzer runs. A full GTA5 rerun was intentionally skipped.

### 2026-10-24 00:25:40 UTC вЂ” Rebuilt a coherent Ghidra tracing runtime and started address-filtered attribution

- Revalidated the active worktree as `C:\RE\wt\analyzer-oracle-min\re` on branch `re/analyzer-oracle-min`. The existing broad uncommitted analyzer changes were left untouched. The saved GTA5 baseline remains 8,464 Ghidra-only function entries (8,491 total function differential rows) and 285 string row differences; no new native result has been produced in this checkpoint.
- The earlier Ghidra trace failures were caused by mixing the installed Ghidra 12.1.3 runtime with 12.3 DEV analyzer JARs. The installation contained a stale duplicate `AnalyzerTelemetry`, `AutoAnalysisManager`, and other analyzer classes under `Framework/Generic/lib/Base.jar`. Four isolated-install attempts failed after 51.34 s (`tagFunctionCommand`), 16.96 s (`enterFunctionCommand`), 16.20 s (`recordFunctionCreated`), and 12.35 s (`ElfScalarOperandAnalyzer.isELF`). These are runtime-version/linkage failures, not analysis results. The original installation's JAR SHA-256 values were checked before and after and remained unchanged; the live GUI process was not modified.
- Copied the source-built distribution `ghidra_12.3_DEV_20261017.zip` into the ignored build directory `build/ghidra_source_trace_runtime_20261024/` and verified its complete `support/analyzeHeadless.bat`; extraction took 67.74 s. This runtime has the differential-trace API and the matching Base/BytePatterns event instrumentation.
- Ran the small integration fixture with `Disassemble Entry Points`, `Subroutine References`, and `Function Start Search`: command through `scripts/run_ghidra_python.bat` completed in 13.69 s, Ghidra reported 1.01 s of analysis and 340 functions, and the JSONL trace contained 2,434 events (including 2,397 candidate decisions and 28 function mutations). A second fixture run with the address-filter file completed in 13.74 s and confirmed `address_filter_count=8464` in the trace.
- Generated `build/gta5_default_profile_oracle_20261024/ghidra/missing-function-trace-filter.json` from the saved differential index; it contains exactly 8,464 unique Ghidra-only entries. The filter was corrected to place each `entry_address` on its own JSON line, as required by `read_differential_address_filter`; a direct line-count check confirmed all 8,464 addresses are visible to the parser. An initial `Select-String` validation expression returned zero due to PowerShell pattern handling, then the parser-equivalent `TrimStart().StartsWith()` check passed.
- Started a full address-filtered trace against `C:\Users\Fleynaro\Downloads\GTA5.exe` with the same 22 explicitly selected Ghidra analyzers as the saved profile, excluding AIF and Decompiler Parameter ID. It is analysis-only and uses the 8,464-address filter, so it does not regenerate the large JSON reports. The source-built runtime is 12.3 DEV while the saved oracle is Ghidra 12.1.3; use this run to attribute likely producers/rejections, not to replace or recalculate the baseline.
- At this checkpoint the trace process is still live (PID 34524, started 00:22:57 UTC), with about 1.29 GiB working set and 264.8 CPU seconds. The trace file is opened but remains buffered at zero bytes while analysis runs. No analyzer fix or test was made yet; FSS source comparison remains preliminary until the address-filtered trace completes.
- Failed/non-informative tooling details: the first isolated-copy ZIP patch lacked a loaded .NET compression assembly and printed errors despite a zero PowerShell exit code; reran it with terminating errors and removed the duplicate entries in 1.06 s. Two PowerShell inspection snippets had syntax errors (<1 s each). A broad `rg` over the entire Ghidra source emitted excessive unrelated assembly text and was discarded; later searches were scoped to the relevant source files.

This checkpoint took approximately 15 minutes wall-clock from the 00:09:59 UTC continuation start. The work was mostly diagnosis/runtime setup (about 9 minutes), with roughly 68 seconds extraction, 110 seconds across the three successful fixture/configuration runs, and about 97 seconds in failed mixed-runtime smoke attempts; the address-filtered GTA5 trace is still waiting. No C++ build or analyzer test was run because no native source was changed. The expensive full Ghidra trace is justified by the need for per-address producer decisions; the next implementation loop should use the trace to select one high-impact cause, prove it on a small native/Ghidra fixture, then make one focused GTA5 validation rather than replaying the full profile for speculative edits.
### 2026-10-24 00:34:21 UTC пїЅ Reconciled string mismatch counts and confirmed bookmark row deltas

- Re-read the saved, completed GTA5 run summary and differential index to answer the requested counts from one consistent run. The function report contains `8,491` rows: `8,464` missing native entries, `19` body-range/instruction-count differences, `6` thunk-status differences, `1` call-fixup difference, and `1` native-only entry. Totals are native `148,722` versus Ghidra `157,185` (net `-8,463`). Instructions are `6,287,708` versus `6,381,692` (`-93,984`). References are `4,160,862` versus `2,907,893` (`+1,252,969` native; reference taxonomies differ, so this is an inventory delta, not an equivalence claim). Defined data is `296,428` versus `545,539` (`-249,111`); stack variables are `373,225` versus `418,218` (`-44,993`).
- Explained the string-count arithmetic: final inventory totals are native `24,919` versus Ghidra `24,972` (`-53`). Full row comparison has `721` literal differences (`64` missing native, `11` native-only, `646` field/range differences); `436` are import-baseline mismatches excluded from analyzer-output accounting. The analyzer-output differential is therefore `285` (`18` missing expected additions, `256` field/range mismatches, `11` native-only). Same-address field differences do not change inventory totals.
- Compared bookmark rows by normalized `(address, category, comment)`. Native has `14,256`; Ghidra has `22,110`, of which `7` are pre-analysis PE Header rows. After excluding those baseline rows, Ghidra has `22,103` analysis-added rows: `10,380` are Ghidra-only and `2,533` are native-only (`12,913` differing rows, net `-7,847` native). Ghidra-only rows include `8,000` `Found Code` bookmarks and `2,236` `Address Table` bookmarks. Native has no `Found Code` category in this baseline. The original Ghidra `OperandReferenceAnalyzer.java` records `Found Code` for valid code targets found from instructions; native `reference.cppm` has no corresponding bookmark creation. Treat this as a high-confidence omission to prove with a small fixture before changing implementation.
- The address-filtered source-built Ghidra 12.3 diagnostic remains active (PID `34524`), with `192,768` trace events observed, a `70,963,313`-byte trace file, about `771.75` CPU seconds, and `1.08` GiB working set at the last check. It is attribution evidence only, not a replacement for the saved 12.1.3 baseline.
- This status-only checkpoint took about `8m41s` after the prior report marker. Summary/differential inspections were bounded file reads; no large analysis was restarted. No analyzer source or test changed in this checkpoint. Next, prove the `Found Code` behavior on a small Reference fixture, then add a focused native regression before deciding on a runtime fix.

### 2026-10-24 11:14:50 UTC пїЅ Proved and fixed Reference's instruction-derived code bookmark path

- Reconciled the completed baseline counts: `8,491` function-diff rows (`8,464` missing native, `19` body-range/instruction-count, `6` thunk, `1` call-fixup, `1` native-only); functions `148,722` native vs `157,185` Ghidra. Instructions differ by `-93,984`, references by `+1,252,969` native, defined data by `-249,111`, stack variables by `-44,993`, and bookmarks by `-7,847` after removing Ghidra's seven import-time PE Header rows. Strings are `24,919` vs `24,972`; full row diff is `721` (`64` missing, `11` native-only, `646` changed fields), including `436` import-baseline rows. Analyzer-output accounting excludes the baseline and is `285` (`18` missing, `256` changed fields, `11` native-only). Same-address extent changes explain why the `-53` inventory-count difference is not the `285` analyzer-output mismatch count.
- Reconciled the completed source-built Ghidra 12.3 trace against the saved Ghidra 12.1.3 oracle cohort. Among the oracle's `8,464` Ghidra-only entries, the newer diagnostic runtime recorded `8,337` unique function creations: `7,183` first attributed to Subroutine References and `1,154` attributed to scheduler/import events. It emitted candidate decisions for `7,743` unique addresses (`31,401` events), including `119` scheduled ordinary candidates, `23` thunk candidates, and `71` create-only non-thunk rejections; `15,427` candidate events found the exact function already present. `127` addresses had no matching candidate or mutation trace. The 12.3 run ended at `159,533` functions vs the saved 12.1 oracle's `157,185`, so this trace is attribution evidence only, not a replacement baseline.
- Confirmed Ghidra's exact `Found Code` behavior in a new MASM fixture. The required wrapper command `scripts/run_ghidra_python.bat services/analyzers/reference/tests/data/run_ghidra_found_code_bookmark.py ...` passed after adding x86 Constant Reference Analyzer to the selected fixture phases. At `0x140001008`, Ghidra listed `XOR EAX,EAX`, created no function, and added category `Found Code`, comment `Found code from operand reference`. The original `OperandReferenceAnalyzer.java` explicitly adds instruction-sourced valid targets to this bookmark set and writes it after subtracting rejected targets.
- The native fixture failed before the implementation change: Reference left the hidden LEA target undisassembled. The final test pre-seeds the equivalent x86-derived unspecified DATA relation, then verifies Reference disassembles the code, leaves function creation to later analyzers, and writes the exact bookmark. Implementation in [`services/analyzers/reference/src/reference.cppm`](../services/analyzers/reference/src/reference.cppm) now replays existing instruction-owned unspecified-access DATA references as potential code targets even when the source LEA itself must not synthesize a relation, tracks instruction provenance, and adds a gated bookmark only after the bounded subroutine proof succeeds. Span/log attributes report aggregate `found_code_bookmarks_added`. The unreferenced-LEA string behavior remains separately covered.
- Updated Reference module behavior and port evidence in [`README.md`](../services/analyzers/reference/README.md), [`GHIDRA_PORT.md`](../services/analyzers/reference/GHIDRA_PORT.md), and [`tests/data/README.md`](../services/analyzers/reference/tests/data/README.md). Added `reference_found_code_bookmark.asm`, its builder, its Ghidra runner, and a focused native regression.
- Focused validation: Ghidra fixture passed in `21.5 s`; native focused regression passed; the complete Reference CTest executable passed in `34.60 s`. The broad `build.bat analyzer --test --gtest_filter=...` accidentally built/ran all 32 analyzer executables and failed the new test once because the manual test manager omitted Constant Propagation; the module-local rerun then showed the actual pre-fix behavior (no decoded LEA target). After the fix, the narrow Reference build/test passed. Reconfiguration/toolchain refresh caused one targeted build to enumerate 311 CMake/Ninja graph steps; `build.bat analyzer_cli` succeeded in about `86 s`. Two attempted CLI launches failed immediately (`0.1 s` each) because `cmd.exe` retained quote characters; the corrected PowerShell invocation started the GTA5 pass.
- The post-fix native GTA5 run is live under the exact saved `gta5_default_without_aif.json` profile, using saved functions/strings oracles and writing new progress, summary, bookmark rows, and differential dossiers under `build/gta5_default_profile_oracle_20261024/`. At `11:14:40 UTC`, after `100.1 s`, it was in Disassemble Entry Points at `72,704/85,231` seeds, `6,242,236` flow addresses examined, `5,520,503` instructions listed, zero recorded errors, and about `9.3 GiB` working set. Do not start a competing large run; inspect this exact process and its result files until completion.
- This resumed active checkpoint spans approximately `6 minutes` so far. Work included 4 small Ghidra fixture attempts (`~9пїЅ22 s` each), 3 build/test attempts before the successful narrow run, one full Reference test run (`34.60 s`), one analyzer CLI build (`~86 s`), bounded trace parsing (`~4 s` per pass), and the currently active GTA5 run. The full GTA5 rerun is intentional because the change affects runtime code discovery and bookmarks across the default analyzer profile. No full backend suite was run, consistent with the current focused-analyzer validation scope.
- Goal remains open. Next: finish the GTA5 native run, compare functions and strings against the saved same-profile oracle, row-diff native/Ghidra bookmarks, inspect the Reference span's aggregate bookmark count, and prioritize the next highest-impact entity mismatch with a small fixture.

#### GTA5 attempt interrupted before finalization (2026-10-24 11:21 UTC)

- The post-fix native full-profile run started at `11:12:59 UTC`. Its last complete progress snapshot at `11:19:50.573 UTC` showed `410.552 s` elapsed and the final Constant Propagation worker for that callback finishing. Grafana logs for operation `op_bab399aa341530d54bad737a395b4341`, trace `88bf910e396aedab4c5aab1bc990c1f0`, then showed normal Subroutine References, Shared Return Calls, Call-Fixup, and Non-Returning callbacks through `11:19:48 UTC`, including `61` functions created by Subroutine References. The progress JSON remained `running`; no final summary, bookmark export, or differential index was written.
- The command session handle was invalidated after an incoming user interruption; the matching `analyzer_cli.exe` process no longer existed. Windows Application Error and System Resource-Exhaustion events were absent in the interval, and physical memory returned to about `13 GiB` free. This is an externally interrupted run, not evidence of an analyzer crash or completed GTA5 validation. Preserve the progress JSON and trace metadata as partial evidence only.
- The native code and focused Reference suite remain validated on the small fixture. Restart the identical full-profile GTA5 pass with separate `attempt2` output paths; do not infer the impact on GTA5 function/string/bookmark totals from this partial pass.

### 2026-10-24 11:22вЂ“11:45 UTC вЂ” completed post-Reference GTA5 run and reconciled final counts

- The second post-Reference native run completed on the saved `gta5_default_without_aif.json` profile. The progress file ended with `completed_with_tolerated_errors`; the summary was written after final output collection and the `analyzer_cli.exe` process exited. The profile ran 24 unique analyzers across 316 manager invocations; AIF, Decompiler Parameter ID, Call Convention ID, and other disabled profile entries remained disabled.
- Timing from `native-summary-after-reference-found-code-attempt2.json`: analyzer run `1,240.198 s` (`20:40.198`); total CLI wall time including final result collection and artifacts `1,360.181 s` (`22:40.181`). The sampled process working set peaked at approximately `13.7 GiB` and fell to about `5.1 GiB` before exit. One full GTA5 run completed; no build or test command was repeated in this checkpoint because source was unchanged and the focused Reference fixture/build/CTest validation is recorded above.
- Final function report: `148,726` native entries vs `157,185` Ghidra entries; `8,487` discrepancy rows: `8,460` missing native entries, `19` body-range differences, `6` thunk-status differences, `1` call-fixup difference, and `1` native-only entry. Relative to the prior completed baseline, total discrepancy rows fell from `8,491` to `8,487` (four fewer missing entries); body-range differences remained `19`. The live function-oracle error counter is `8,481`, which excludes some differential categories, so the report's `8,487` row total is the comparison used here.
- Final string report: native inventory `24,919`, Ghidra after-analysis inventory `24,972` (net `-53`). The analyzer-output differential is `285` rows: `18` missing native events, `256` range/field differences, and `11` native-only rows. Attributions are `ASCII Strings: 78`, `Data Reference: 7`, `Reference: 182`, and no native event: `18`. This is unchanged from the prior completed baseline; the Reference change did not fix the remaining string differences.
- Other final artifact totals compared with Ghidra after-analysis: instructions `6,307,436` vs `6,381,692` (`-74,256`); references `4,176,512` vs `2,907,893` (`+1,268,619`, with non-equivalent reference taxonomies); defined data `296,444` vs `545,539` (`-249,095`); stack variables `373,226` vs `418,218` (`-44,992`); analysis bookmarks `18,096` vs `22,103` (`-4,007`). Native bookmarks include `3,839` `Found Code` and `13,857` `Address Table` rows, compared with Ghidra's `8,000` and `13,634` respectively.
- Output artifacts: `build/gta5_default_profile_oracle_20261024/native-summary-after-reference-found-code-attempt2.json`, `build/gta5_default_profile_oracle_20261024/native-progress-after-reference-found-code-attempt2.json`, `build/gta5_default_profile_oracle_20261024/native-differential-after-reference-found-code-attempt2/index.md`, and `build/gta5_default_profile_oracle_20261024/native-bookmarks-after-reference-found-code-attempt2.json`. The function trace is about `597 MB`; it is diagnostic output, not a reusable cache.
- Performance/process reflection for this checkpoint: no source editing or build time; one full native GTA5 run, not a multi-run benchmark; focused Reference tests were not rerun because the code had not changed since their recorded pass. Nearly all wall time was spent waiting for the one long analysis run. Final reporting took roughly two minutes after analyzer stages completed. No full backend test suite was run, matching the active focused-validation scope. The earlier interrupted run is documented separately above and was not counted as a completed attempt.
- Next step remains to inspect the 8,460 missing-function dossiers and group their concrete rejection evidence before selecting the next small-fixture hypothesis. Do not claim overall analyzer correctness: thousands of function and hundreds of string discrepancies remain.

### 2026-10-24 11:47 UTC - grouped missing-function dossier evidence

- Scanned all `8,487` generated function dossiers in `6.5 s`; `8,460` are missing-native entries. Among those missing entries, `7,692` have no native instruction decoded at the entry and `768` do have a decoded entry instruction. None has a native incoming CALL reference; `7,666` have no incoming CALL/JUMP/DATA reference, `744` have an incoming JUMP, and `161` have an incoming DATA/scalar/stack reference. `8,452` entries are not covered by a different native function body. No missing entry has a retained complete native function-body proposal.
- A representative dossier, `FUN_140001432.md`, has one decoded instruction and one incoming unconditional jump, but no incoming call and no candidate proposal. `FUN_140530F9E.md` has a larger split expected body, with the last 12 expected instruction starts owned by `0x14053079C`. These examples show at least two distinct signatures; they do not establish one root cause for all missing functions.
- Profile verification: `ghidra/SUMMARY.md` for the saved oracle lists exactly 22 explicitly enabled analyzers, including Decompiler Switch Analysis, and lists neither Aggressive Instruction Finder nor Decompiler Parameter ID; it reports no analyzers excluded by request. Those exclusions therefore do not explain the current `8,460` missing entries. Native executed 24 unique analyzer stages, including its internal `Create Thunks Early` and `Function Start Pre Search` helpers. The missing entries are genuine mismatches against this saved cohort, subject to remaining configuration or version differences.
- Investigation-only checkpoint: no source edits, build, or tests; one bounded scan of existing markdown dossiers (`6.5 s`). Next, classify the missing entries against matched analyzer provenance and prioritize fixture-backed hypotheses for the 768 already-decoded targets and the larger groups of undisassembled targets.

### 2026-10-24 12:24 UTC - added CALL_RETURN scheduling coverage to Subroutine References

- Reconfirmed the latest completed GTA5 comparison remains unchanged: native `148,726` functions vs Ghidra `157,185`; `8,487` function-difference rows (`8,460` missing native, `19` body-range/instruction-count, `6` thunk, `1` call-fixup, `1` native-only). Strings remain `24,919` vs `24,972`, with `285` analyzer-output difference rows (`18` missing events, `256` changed fields/ranges, `11` native-only). This checkpoint did not rerun GTA5, so these are the latest completed-run figures, not measurements of the new change.
- Confirmed from Ghidra `InstructionDB.getFlowType()` that its effective flow reflects `FlowOverride`. A JMP updated to `CALL_RETURN` is therefore visible as call flow to `FunctionAnalyzer`; native Sleigh flow remains the decoded branch type and the override lives on the reference.
- Completed the native `Subroutine References` scheduling fix: subscribe to `flow_changed`, recheck references carrying `CALL_RETURN` for the changed source, and use `reference_indices_from()` for event-scoped work so late flow changes do not scan the full reference collection. Updated the analyzer contract comments and its README/Ghidra port evidence.
- The small MASM fixture and Ghidra runner had already passed in this worktree: Ghidra reports `JUMP` before the override, `CALL_TERMINATOR` after it, no function at the target before analysis, and a created target afterward. The native regression verifies the decoded branch remains a branch, the reference becomes a call-return edge, and dispatching `flow_changed` creates the target. The earlier red run failed before the implementation change; the current green run covers the whole native test executable.
- Validation in this checkpoint: `services\\analyzers\\subroutine_references\\build.bat --test` completed successfully in `14.59 s`; CTest ran `analyzer_subroutine_references_tests` and passed (`1/1`, `0.27 s`). `git diff --check -- services/analyzers/subroutine_references` passed in `0.22 s`. No full backend tests or GTA5 rerun were run because this callback-specific fixture/build is the narrow proof, and the full GTA5 profile takes over twenty minutes.
- Performance and process reflection for this checkpoint: approximately `4 minutes` wall time (estimated from the first status snapshot and final timestamp); about `2 minutes` investigating and reviewing the existing fixture/report, about `1.5 minutes` editing implementation and documentation, and `14.59 s` building/testing. One focused module command and one diff check were run; neither was retried. No waiting, worktree conflict, or duplicate analysis occurred. A full GTA5 rerun is deferred until a fix has evidence that it can affect the completed-profile counts.
- Remaining limitation: the `CALL_RETURN` path is proven locally, but its impact on the GTA5 cohort is unmeasured. Do not count this as reducing the `8,487` rows until a completed GTA5 run confirms it.

### 2026-10-24 20:31 UTC - reconciled the latest numeric differential and runtime totals

- Re-read the completed native summary and both differential report headers instead of relying on the prior conversational recap. The latest saved GTA5 profile remains `native-summary-after-reference-found-code-attempt2.json`; this checkpoint did not run the analyzers, so the `Subroutine References` CALL_RETURN fix still has no GTA5 measurement.
- Function counts are native `148,726` and Ghidra `157,185`, a net count gap of `8,459`. The function differential report has `8,487` rows: `8,460` missing native entries, `19` body-range/instruction-count mismatches, `6` thunk-status mismatches, `1` call-fixup mismatch, and `1` native-only entry. This separates the net count difference from the total row-level discrepancy count.
- Defined string counts are native `24,919` and Ghidra `24,972` (net gap `53`). The analyzer-output string differential has `285` rows: `18` missing native events, `256` changed fields/ranges, and `11` native-only strings. First-native-mutation attribution for those rows is Reference `182`, ASCII Strings `78`, Data Reference `7`, and no captured native event `18`. The inventory-wide field mismatch count (`646`) has a broader scope and must not be added to the 285 analyzer-output rows.
- Other saved artifact counts: instructions native `6,307,436` vs Ghidra `6,381,692` (gap `74,256`); references native `4,176,512` vs Ghidra `2,907,893` (their classifications differ); defined data `296,444` vs `545,539`; stack variables `373,226` vs `418,218`.
- Reconciled timing from the JSON: total CLI elapsed `22:40.181`; run elapsed `20:40.198`. The listed per-analyzer durations sum to only `17:07.216`, leaving `3:32.982` of run time unattributed to the per-analyzer average table; the extra CLI interval is `1:59.983`. The slowest listed analyzers are Decompiler Switch Analysis `3:45.818`, Disassemble Entry Points `3:39.267`, Constant Propagation `2:47.787`, Shared Return Calls `2:25.681`, and Reference `1:17.097`. The unattributed runtime is unresolved; do not present the run wall time as the sum of analyzer durations.
- Investigation checkpoint only: no code changes, builds, analyzer tests, or GTA5 runs. Two targeted artifact inspections took `1.3 s` and `1.1 s`; one earlier inspection accidentally serialized the full summary JSON and caused excessive tool output (`2.3 s` command duration), after which reads were narrowed to selected properties. Roughly six minutes elapsed in this clarification continuation, including tool and report work; no external-process waiting, retries of analysis, or worktree conflicts occurred.

### 2026-10-24 20:55 UTC - completed post-Subroutine-References GTA5 run and reconciled entity counts

- A new full native run completed successfully using `gta5_default_without_aif.json`, the saved `2026-10-24` Ghidra functions and strings oracles, and phase cache disabled. The command wrote run artifacts to `build/gta5_default_profile_oracle_20261025/`; exit code was `0`, status `completed_with_tolerated_errors`, and the run was not timed out. The earlier focused Subroutine References test (`services/analyzers/subroutine_references/build.bat --test`) passed before this checkpoint; no tests were rerun here.
- Exact function results: Native `148,726`, Ghidra `157,185` (net count gap `8,459`). The differential report contains `8,487` rows: `8,460` Ghidra-only functions, `19` body-range/instruction-count mismatches, `6` thunk-status mismatches, `1` call-fixup mismatch, and `1` native-only function. The summary's live oracle counter is `8,481` because it excludes thunk-status rows. Of the `8,460` missing entries, `8,456` are in executable memory, `768` are decoded as native instructions, and `8` are inside another native function body; these evidence counters overlap and are not a partition.
- Exact string results: Native `24,919`, Ghidra `24,972` (net count gap `53`); there are `285` analyzer-output discrepancy rows: `18` missing native events, `256` field/extent mismatches, and `11` native-only strings. First-mutation attribution is `Reference=182`, `ASCII Strings=78`, `Data Reference=7`, and no captured native event `=18`; the analyzer attribution includes the 11 native-only rows, so those attribution counts must not be added to the three row categories.
- Other aggregate counts: Instructions `6,307,436` vs `6,381,692` (`-74,256`); References `4,176,512` vs `2,907,893` (`+1,268,619`, taxonomies differ); data items `296,444` vs `545,539` (`-249,095`, definitions differ); stack variables `373,226` vs `418,218` (`-44,992`). Analysis bookmarks are `18,096` vs `22,103`. Exact `(address, category, comment)` bookmark rows: `15,559` common, `6,544` Ghidra-only, `2,537` native-only. Found Code is `3,839` native vs `8,000` Ghidra; Address Table is `13,857` vs `13,634`, despite `4,691` category-row differences.
- Runtime: CLI total `17:19.982`, analysis run `16:35.869`, and analyzer durations sum to `13:07.911`, leaving `3:27.958` unattributed inside the analysis run. Slowest measured analyzer durations were Constant Propagation `190.949 s`, Decompiler Switch Analysis `147.992 s`, Disassemble Entry Points `133.349 s`, Shared Return Calls `87.379 s`, Reference `84.282 s`, and Stack `46.305 s`. This single run is `5:20.199` faster than the previous saved full run's CLI wall time `22:40.181`; this pair does not establish a causal performance gain.
- The Subroutine References `CALL_RETURN` update did not reduce GTA5 function output: it still produced `9,444` functions in `42` invocations, matching the previous saved output count (`9,444` in `37` invocations). This feature fix is locally covered, but not a demonstrated reduction in the GTA5 differential.
- Generated [`build/gta5_default_profile_oracle_20261025/entity-comparison.md`](../build/gta5_default_profile_oracle_20261025/entity-comparison.md) plus run `summary.json`, `progress.json`, function differential dossiers, and string differential dossiers. The 26 enabled completed analyzer rows are summarized there. The source's SDK internal telemetry handler reported `880,133` warnings/errors over the run; this is separate from oracle mismatches, and the handler currently suppresses diagnostic message details.
- Process reflection: This clarification/report checkpoint took about `8 minutes` wall time from the prior `20:31 UTC` note to `20:55 UTC` (estimate from task timestamps). Artifact extraction took under `10 s` total of measured command time; the completed GTA5 process itself had already been running from `20:33:39` to `20:50:59 UTC`, so this checkpoint mainly reconciled existing results rather than waiting for a new analysis. No build/test was run and no source changes were made. The accidental broad JSON dump was stopped by narrowing all later queries to named properties. No worktree conflicts or duplicated runs occurred.
- Remaining work: Reduce the `8,487` function rows and `285` string rows; prioritize the dominant missing-function cohort and benchmark row mismatches, then bookmark/address-table differences. Do not treat aggregate reference/data counts as oracle-equivalent until their row semantics are normalized. No correctness goal is complete.

### 2026-10-24 20:59 UTC - traced a concrete missing-function reference-flow discrepancy

- Inspected the existing Ghidra address-filtered trace for missing function `0x140001432`. At trace sequence `467630`, `Subroutine References` observed a target reference from `0x143149C73` as `UNCONDITIONAL_CALL`; the native dossier records the same incoming edge as `unconditional_jump`. The executable bytes at `0x143149C73` are a direct `jmp 0x140001432`; the target begins with `jmp qword ptr [rsp - 8]`. This is direct evidence of different effective flow/reference classification for one missing function, not proof that it explains the whole missing-function cohort.
- Compared against Ghidra `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java`: its `processFunctionJumpReferences()` applies `FlowOverride.CALL_RETURN` to eligible jumps into known function entries. That is a plausible mechanism for Ghidra to expose the JMP as a call to `FunctionAnalyzer`; the saved differential trace has no explicit flow-override event, so attribution to that exact callback remains unproven.
- The trace also records an `exact_function_entry_already_exists` rejection and a later program-change mutation for this address. This means a local fixture must first establish the function's creation/order and override state; changing native jump promotion from the final reference row alone would be premature. The next validation should reproduce the minimal JMP-to-indirect-tail pattern under matched Ghidra/native phases, then assert both the effective reference flow and function creation.
- No implementation or test changed in this investigation. Targeted `rg` reads of the 268 MB saved trace took under `1 s`; a PowerShell `Get-Content` range read took `10.2 s` because it scanned the large file twice from the beginning. This was an avoidable diagnostic cost; future access should use `rg`/streaming range extraction. No build or analyzer run was started.

### 2026-10-24 21:20 UTC - quantified the missing-function cohort and traced a computed-jump example

- Recomputed the latest completed differential counts for the user: native functions `148,726`, Ghidra oracle `157,185`, net `-8,459`; the row-level function diff is `8,487` (`8,460` Ghidra-only, `1` native-only, `19` body/instruction-count, `6` thunk-status, `1` call-fixup). Strings are `24,919` vs `24,972` (net `-53`) with `285` analyzer-output rows (`18` missing, `256` field/extent changes, `11` native-only). Instructions are `6,307,436` vs `6,381,692` (`-74,256`); references are `4,176,512` vs `2,907,893`, but these categories are not directly comparable.
- Parsed all `8,487` function dossiers in `1.66 s`. Among the `8,460` Ghidra-only entries, `929` are oracle thunks and `7,531` ordinary functions; `7,692` have no native decoded instruction, `768` do have an instruction, `7,666` have no incoming native reference, and `794` do. The incoming-reference subsets overlap: `744` have a jump reference and `0` have a call reference. This remains diagnostic cohort evidence, not a partition by cause.
- Inspected Ghidra's `FUN_143A8D7F6` report and the filtered runtime trace for the missing thunk `0x14001685E`. The Ghidra body ends in `JMP qword ptr [RSP - 8]` at `0x143A8D804`; the 12.3 trace says `Subroutine References` observed `0x14001685E` as a `COMPUTED_CALL` target from that instruction, while the native final dossier has no incoming reference and no decoded instruction at the thunk entry. This narrows a plausible discrepancy to computed/overridden indirect-flow handling, but the trace is from Ghidra 12.3 while the saved oracle is 12.1.3 and does not prove this explains other functions. The existing native stack-alias fixture covers `CALL [RSP+8]`, so it does not yet validate this exact jump/callback case.
- No implementation, fixture, build, focused test, or GTA5 analysis changed or ran in this checkpoint. One broad recursive `rg` across the full Ghidra report directory was interrupted after `10.2 s` without output; switching to address-bounded filename discovery and opening the two relevant reports completed in `2.9 s` and `2.1 s`. A separate targeted trace lookup took `1.5 s`. No test/build duration or retry applies. About `21 minutes` elapsed between the previous report timestamp and this checkpoint; measured shell work was only several seconds, and no expensive analyzer run was repeated.

### 2026-10-24 21:24 UTC - verified that the saved GTA5 oracle is profile-matched

- Corrected the prior status caveat by inspecting the actual Ghidra run manifest in `build/gta5_default_profile_oracle_20261024/ghidra/SUMMARY.md` and the native run's completed analyzer rows. The Ghidra manifest has `22` explicitly selected analyzers, and all `22` names exactly match the native profile's analyzer surface. The native run records `26` completed rows because four implementation phases are exposed separately: `Constant Propagation`, `Create Thunks Early`, `Function Start Pre Search`, and `Function Start Search In Functions`. The native configuration disables `Aggressive Instruction Finder` and `Decompiler Parameter ID`; neither appears in the Ghidra selection. `Decompiler Switch Analysis` is present on both sides. The previous claim that this differential was inflated by extra analyzers was wrong; the `8,460` Ghidra-only functions and other reported entity differences are genuine matched-profile discrepancies.
- The comparison took `1.2 s` to extract and normalize the two analyzer lists. No build, fixture, test, GTA5 analysis, or code change was run in this correction. The earlier exploratory report-directory scan was interrupted at `10.2 s`; targeted manifest inspection replaced it. The active checkpoint since the prior report timestamp was about `25 minutes` by UTC report markers, with no large process wait. Next work returns to reducing the actual matched-profile discrepancies, starting with the dominant missing-function cohort and then string/bookmark output mismatches.

### 2026-10-24 21:29 UTC - quantified Found Code bookmarks separately from function mismatches

- Reconfirmed user-facing GTA5 totals from `build/gta5_default_profile_oracle_20261025/entity-comparison.md`: native functions `148,726`, Ghidra functions `157,185` (net gap `8,459`); `8,487` function differential rows (`8,460` Ghidra-only, `1` native-only, `19` body/instruction-count, `6` thunk status, `1` call-fixup). Strings are `24,919` native vs `24,972` Ghidra with `285` row differences (`18` missing, `256` field/extent, `11` native-only). Instructions differ by `74,256` (`6,307,436` vs `6,381,692`). The analysis ran `16:35.869`; the prior checkpoint lists slowest analyzer durations.
- Computed exact bookmark-row overlap: Ghidra `Found Code=8,000`, native `Found Code=3,839`; `3,834` common, `4,166` Ghidra-only, and `5` native-only. Compared all 8,000 Ghidra Found Code addresses against the 157,185 oracle function bodies: only `28` lie in a body, `22` are exact function entries, and `7,972` are outside every function body. Only `22` overlap the Ghidra-only function-entry differential. This establishes that Found Code bookmarks are a separate code-discovery signal and their delta must not be presented as the missing-function count.
- Read the original `OperandReferenceAnalyzer.java`: its `createFunctions()` implementation is intentionally commented out with a comment that pointed-to code should not directly create functions. Its Found Code bookmarks are emitted from a different set of validated instruction-derived targets. Thus the 4,166-row bookmark delta remains real, but its cause is not yet known. The current native implementation emits bookmarks only after its local pseudo-subroutine proof succeeds; the original uses `PseudoDisassembler.isValidSubroutine(target, instr == null)`. The Java proof uses a 4,000-instruction bound, matching the native constant, but exact control-flow and pseudo-disassembly parity still needs a paired fixture.
- Investigation command timings: parsing the 100 MB functions oracle and computing bookmark/body intersections took `2.0 s`; other focused source reads and JSON comparisons took under `2 s` each. No build, tests, source edits, fixture changes, or GTA5 rerun occurred. One broad `rg` over all of `tests/ghidra_analysis_oracle` expanded to 458 lines and was truncated; an attempted bookmark grep matched all 8,000 JSON rows and produced oversized output. Both were avoidable query mistakes; later reads were narrowed to the exact script/source and bounded output. A `Get-Date -AsUTC` command failed immediately (`0.28 s`) because this PowerShell version does not support that parameter; the UTC clock tool provided the timestamp instead. No build/test command was retried, and no process wait occurred. This checkpoint involved roughly `5 minutes` wall time since the prior report marker, mostly source/artifact inspection; measured command time was under `15 s` cumulatively. No worktree conflicts or parallel-agent work occurred.
- Next step: choose a concrete Ghidra-only Found Code address, obtain its inbound-reference/source-instruction and pseudo-disassembly evidence, and reproduce that pattern in a small paired fixture before changing the native proof or candidate collection. Keep the separate `8,460` Ghidra-only function-entry cohort as the primary function mismatch.

### 2026-10-24 21:46 UTC - answered the numeric checkpoint and isolated the dominant missing-function cohort

- Reconfirmed the latest completed matched-profile GTA5 comparison: native/Ghidra functions `148,726 / 157,185` (net `-8,459`), with `8,487` function differential rows (`8,460` Ghidra-only, `1` native-only, `19` body/instruction-count, `6` thunk-status, and `1` call-fixup). Instructions are `6,307,436 / 6,381,692` (`-74,256`). Strings are `24,919 / 24,972` (`-53` inventory rows) with `285` row-level analyzer-output differences. Analysis runtime is `16:35.869`; CLI wall time is `17:19.982`.
- Parsed the saved native differential dossiers for all `8,460` missing entries. `7,692` have no native instruction at the entry; all `7,692` pass the report's isolated decode probe. `7,690` are executable and not covered by another native function body; two are non-executable. Another `768` have an instruction at entry, including `8` covered by another function body. This points to failure to reach/retain valid instruction starts as a major cohort, but does not yet prove why traversal differs.
- Streamed the Ghidra 12.3 filtered differential trace against the saved missing-entry index. Of the `8,460` saved Ghidra-only entries, `8,333` have an added-function mutation in that trace: first mutation is attributed to `Subroutine References` for `7,179`, and `ghidra_scheduler_or_import` for `1,154`; `127` are absent from that trace. The trace contains observed `Subroutine References` candidates for `7,739` unique missing targets: `7,179` targets have an `UNCONDITIONAL_CALL` candidate and `648` a `COMPUTED_CALL` candidate. This is provisional diagnostic evidence because the filtered trace comes from Ghidra 12.3 while the saved matched oracle was generated with Ghidra 12.1.3.
- Cross-joined the mutation trace with native dossiers. Among the `7,179` trace-attributed `Subroutine References` additions, `6,608` have no native entry instruction; `6,588` of those also have no native incoming reference. The corresponding native `SubroutineReferencesAnalyzer` explicitly requires a decoded source instruction plus call flow or `CALL_RETURN` override before it creates a target; see [`subroutine_references.cppm`](../services/analyzers/subroutine_references/src/subroutine_references.cppm). The original Ghidra `FunctionAnalyzer.java` under `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/` scans flow references whose instruction reports `isCall()`. This supports prioritizing upstream instruction/flow coverage over a blanket function-creation change; it is not yet a confirmed root cause.
- Concrete case: Ghidra 12.3 trace observes source `0x1440B1092` to target `0x143ACB23B` as `UNCONDITIONAL_CALL`, while the native dossier reports the executable target as unowned, instruction-absent, and standalone-decodable. This source is outside any oracle function body. It remains a candidate for a focused paired fixture or a targeted Ghidra listing query, not a basis for a GTA-wide fix.
- Source comparison also confirmed the original Ghidra `SharedReturnAnalysisCmd.java` under `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/` applies `CALL_RETURN` flow override to eligible jump references at an existing function target, including source instructions outside the target function body. No source or fixture was changed in this checkpoint; no build, focused test, or GTA5 run was repeated.

#### Problems and resolutions

- Two streaming-report scripts initially failed at output formatting (`json.dumps` rejected tuple keys, `3.66 s`; a second summary attempted `len()` on integer counter values, `3.62 s`). Both were corrected to emit string-keyed, normalized counts (`4.46 s` and `3.01 s`).
- An initial dossier cross-join returned unknown caller/reference columns because the Markdown-field extraction did not normalize the report formatting (`7.53 s`). A line-based parser corrected the extraction (`4.71 s`). A subsequent first pass used an imprecise field prefix for executable-memory/ownership values; a bounded exact-prefix parse corrected it (`1.51 s`). These were diagnostic-script issues, not product failures.

#### Performance and process reflection

- From the prior report marker (`21:29 UTC`) to this checkpoint (`21:46 UTC`) about `17 minutes` elapsed. Within this turn the clock markers span `4 minutes 22 seconds`; editing/building/testing/waiting were each `0`, and investigation consumed the remaining time. The measured streaming and file-read commands took approximately `30 seconds` total across corrected and failed attempts; no expensive 17-minute GTA5 run was repeated.
- This checkpoint used two bounded streaming passes over the filtered trace and targeted reads over the `8,460` already-generated dossiers. The extra parsing retries were avoidable; future report extraction should use explicit line-prefix parsers and JSON-safe string keys from the first pass. The large remaining cost is still the need to validate any fixture-derived fix against the full GTA5 workload, so the next step is to identify a reproducible small control-flow/disassembly case before changing broad traversal behavior.

### 2026-10-24 22:38 UTC - numeric checkpoint and source-address probe

#### Execution timeline

- 21:46-22:29 UTC: added a Constant Propagation regression fixture for the exact GTA5 stack/XCHG/indirect-jump sequence and validated the fixture against native and Ghidra. This portion is summarized from the prior checkpoint; fixture and focused-test edits are in the files referenced below.
- 22:29-22:31 UTC: checked whether the prior report append had landed (it had not), then reconciled summary entity totals and per-analyzer timings for the user.
- 22:31-22:38 UTC: investigated a concrete Ghidra-only function candidate at `0x143ACB23B`, including an import-only Ghidra 12.1.3 listing probe at its traced source `0x1440B1092`, and checked the saved 12.1.3 function oracle for an owner of the source address.

#### Implementation details

- No production analyzer implementation was changed. Added fixture material is `services/analyzers/constant_propagation/tests/data/test_indirect_stack_xchg_jump.asm` and its generated executable; the regression is in `services/analyzers/constant_propagation/tests/constant_propagation_tests.cppm`, with fixture build/documentation updates in the same module.
- The native fixture routes queued `code_added` events through `AutoAnalysisManager`, asserts that Constant Propagation resolves the indirect stack jump, and checks the Shared Return result. Ghidra 12.1.3 also produces `COMPUTED_JUMP` before Shared Return and `COMPUTED_CALL` after it on the fixture.
- The GTA5 candidate dossier for `0x143ACB23B` has no native function, no native instruction at entry, and no native incoming reference. The saved Ghidra 12.3 differential trace observes `0x1440B1092 -> 0x143ACB23B` during Subroutine References. An import-only probe with the oracle's Ghidra 12.1.3 instead confirms the source bytes decode as `JMP 0x143acb23b` (`E9 A4 A1 A1 FF`), with `UNCONDITIONAL_JUMP` and no flow override before analysis. The source address lies in no function body in the saved 12.1.3 oracle. This narrows the question to how/when the unowned source instruction enters Ghidra's Listing and whether a later flow override changes its effective call status; it does not establish a root cause or a native fix.
- The latest completed GTA5 totals remain unchanged: functions native/Ghidra `148,726 / 157,185`; net count gap `8,459`; `8,487` function diff rows (`8,460` missing native, `19` body/instruction-count, `6` thunk, `1` call-fixup, `1` native-only). Strings `24,919 / 24,972`, net `-53` and `285` row differences (`18` missing native, `256` changed fields/ranges, `11` native-only). Instructions `6,307,436 / 6,381,692` (`-74,256`), Found Code bookmarks `3,839 / 8,000`. No GTA5 rerun or production fix occurred in this checkpoint.
- The completed native summary attributes gross entity deltas to Disassemble Entry Points (`+3,107` functions, `+6,187,555` instructions, `133.35 s`), Create Thunks Early (`+687` functions, `2.00 s`), Subroutine References (`+9,444` functions, `10.16 s`), Shared Return Calls (`+50,261` functions, `87.38 s`), and Function Start Search (`+28` functions, `0.56 s`). Constant Propagation was the slowest measured analyzer (`190.95 s`), followed by Decompiler Switch Analysis (`147.99 s`), Disassemble Entry Points (`133.35 s`), Shared Return Calls (`87.38 s`), Reference (`84.28 s`), and Stack (`46.31 s`). These are per-run accumulated deltas/timings, not unique function attribution; they must not be summed as a partition of the final function total.

#### Problems and resolutions

- A broad search across all Ghidra Markdown reports produced no output and was interrupted after approximately `15 s`; it was replaced by bounded address and artifact queries. A first patch attempt missed the README text anchor and was reapplied after reading the exact file contents. Some early reads used stale source paths and were corrected using `rg --files`.
- A raw-byte pointer scan initially used a Python loop over every possible byte offset and was cancelled after `10.0 s` with no output. Replacing it with C-implemented `bytes.count`/`bytes.find` completed in `2.84 s`; no literal 64-bit VA/RVA pointer to the source or target was found. This does not rule out an instruction-relative reference.
- An initial 100 MB PowerShell `ConvertFrom-Json` query returned no visible output after `10.2 s`; a bounded Python JSON query completed in `5.71 s` and confirmed the source address belongs to zero saved Ghidra function bodies.

#### Validation

- `services/analyzers/constant_propagation/tests/data/build.bat` passed twice (`1.85 s`, `4.42 s`; the second build used exact GTA5 offsets).
- `services/analyzers/constant_propagation/build.bat --test` passed three times (`2.53 s`, `5.94 s`, `3.07 s`); the final suite includes manager-dispatched `code_added` coverage. The separately filtered regression passed twice (`9.17 s`, `9.92 s`).
- `services/analyzers/shared_return_calls/build.bat --test` passed once (`13.58 s`).
- `scripts/run_ghidra_python.bat build/inspect_gta5_listing_address.py C:\Users\Fleynaro\Downloads\GTA5.exe 1440B1092` completed successfully through the required PyGhidra wrapper (`56.3 s` total across one initial wait and completion). It reported a direct JMP to `0x143ACB23B`, no preexisting function owner in the import-only project, and no flow override before analysis.
- The exact fixture was also run through Ghidra 12.1.3 twice (`8.28 s` and `13.85 s`) and the earlier targeted GTA5 address probe was run twice (`40.6 s`, `37.4 s`) as recorded in the preceding checkpoint. No full backend suite or GTA5 analysis was run because there was no production change to validate.

#### Performance and process reflection

- Approximately `52 minutes` elapsed between the prior report marker at `21:46 UTC` and this checkpoint. Most time went to inspecting the native/Ghidra address behavior and adding/validating the fixture; builds and focused test commands took about `56 s` combined in the fixture checkpoint, while Ghidra imports/probes took about `156 s` combined (including the two latest source-probe attempts). No full GTA5 run was repeated, avoiding another `17:19.982` CLI wait without a production change.
- The initial brute-force byte scan and broad report scan were unnecessary; bounded `rg` queries and native byte-search primitives were faster. No multi-agent or worktree conflict occurred. No confirmed production correction or reduction in mismatch counts has yet been demonstrated.

#### Final outcome

The numeric baseline is unchanged. The Constant Propagation hypothesis is now covered by an exact local fixture and matches Ghidra on that case, but it does not account for the GTA5 missing-function cohort. The next step is to identify which analyzer first materializes the unowned source instruction in Ghidra and compare that step with native Listing creation before selecting a production change. The overall differential-reduction objective remains incomplete.

### 2026-10-24 22:56 UTC - narrowed the unowned JMP source to upstream code discovery

#### Execution timeline

- 22:38-22:41 UTC: compared the existing reference fixtures with the GTA5 candidate pattern and inspected the Ghidra listing-probe helper.
- 22:41-22:44 UTC: ran the existing `Create Address Tables`, `Reference`, and `ASCII Strings` Ghidra probe on source `0x1440B1092`, target `0x143ACB23B`, and preceding address `0x1440B108D`.
- 22:44-22:45 UTC: the first eight-analyzer invocation failed in argument forwarding (`0.22 s`); replaced positional forwarding with an argparse response file.
- 22:45-22:56 UTC: ran the Ghidra 12.1.3 subset including Disassemble Entry Points, Function Start Search, Reference, CTA, Data Reference, x86 Constant Reference, Subroutine References, and Shared Return Calls. Ghidra reported `612.63 s` for auto-analysis and completed successfully; the command did not produce an intermediate progress stream.
- 22:56 UTC: read the bounded JSON probes and reconciled them with the unchanged full-profile GTA5 differential.

#### Implementation details

- No production code or analyzer behavior changed. The temporary Ghidra response file is `build/gta5_source_probe_args.txt`; the address snapshot is `build/gta5_source_discovery_subset.json`.
- The three-analyzer subset completed in `168.979 s` but left all three sampled addresses as undefined data: no source instruction, target instruction, function, or reference. It cannot decode the source without earlier instructions/analysis.
- The eight-analyzer Ghidra 12.1.3 subset did decode the source and target. At `0x1440B1092` it reports `JMP 0x143acb23b` with `UNCONDITIONAL_JUMP`; the target instruction at `0x143ACB23B` is `MOV qword ptr [RSP],RBP`; its incoming edge is the same unconditional jump. Neither address has a function owner in this subset. The source is reached by fall-through from `0x1440B108D` (`LEA RSP,[RSP + -0x8]`). No sampled address has an Address Table bookmark origin.
- The full saved Ghidra oracle still has a five-instruction ordinary function at `0x143ACB23B`, while the native final state has no function, instruction, or incoming reference there. This shows that an unowned source/target Listing can be materialized without creating the target function; further phase interaction is needed to explain the full oracle. The eight-analyzer subset does not identify which of its enabled analyzers first introduced `0x1440B108B` and its fall-through chain, so attribution remains open.
- The latest full GTA5 counts remain unchanged: native/Ghidra functions `148,726 / 157,185`; `8,487` function difference rows (`8,460` missing native; `19` body/instruction count; `6` thunk; `1` call-fixup; `1` native-only), net function-count gap `8,459`. Strings are `24,919 / 24,972`, net `-53`, with `285` row-level differences. Instructions are `6,307,436 / 6,381,692` (`-74,256`); Found Code bookmarks are `3,839 / 8,000`. No full GTA5 rerun or production fix was made.

#### Problems and resolutions

- Passing a comma-separated address list as a batch-wrapper argument split it into extra CLI arguments on Windows; the rejected command completed in `0.22 s` and ran no analysis. A response file, already supported by `run_ghidra.py`, kept the address list intact.
- The first post-run JSON query assumed the output key was `after_analysis`; it failed in `0.18 s`. The actual runner's `--listing-probes-json` schema uses `probes[]`; a corrected bounded query read all three addresses successfully.
- Ghidra's selected-profile run gives no analyzer-by-analyzer stdout progress. One process check showed the runner was active at about `1.0 GiB` working set. The analysis eventually completed; no stuck process or out-of-memory condition was observed.

#### Validation

- `scripts/run_ghidra_python.bat services/analyzers/reference/tests/data/inspect_gta5_function_listing_deltas.py C:\Users\Fleynaro\Downloads\GTA5.exe . build/gta5_source_reference_delta.json 0x1440B1092 0x143ACB23B 0x1440B108D` passed in `168.979 s` according to the script. It found no Listing changes in that exact-three profile.
- `scripts/run_ghidra_python.bat tests/ghidra_analysis_oracle/data/run_ghidra.py @build/gta5_source_probe_args.txt` passed. The selected set is explicitly listed in the timeline and `build/gta5_source_discovery_subset.json`; auto-analysis took `612.63 s`.
- No native build or analyzer tests were rerun because the production source did not change. The focused Constant Propagation and Shared Return test results are recorded in the preceding checkpoint.
- The failed batch-argument command and the first incorrectly keyed JSON inspection are recorded above; neither indicates an analyzer failure.

#### Performance and process reflection

- Approximately `18 minutes` elapsed since the `22:38 UTC` checkpoint. The eight-analyzer Ghidra run consumed `612.63 s` of measured auto-analysis; the three-analyzer Ghidra probe consumed `168.979 s`. The remaining time was source/fixture review, invocation setup, bounded JSON inspection, and report work (estimated `3-4 minutes`); code editing/build/test time was `0` in this checkpoint.
- The three-analyzer experiment did not answer the question because it lacked the upstream Listing seeds; this limitation is now explicit. The eight-analyzer run materially narrowed the state, but still lacked per-analyzer attribution. Future experiments should avoid repeating that profile and instead use a small fixture that seeds the same unowned fall-through discovery path, then compare native/Ghidra callbacks there.
- No full 25-minute Ghidra analysis, 17-minute native GTA5 analysis, backend suite, or parallel agent was used in this checkpoint. No worktree conflicts occurred.

#### Final outcome

A direct JMP source is present as unowned code in the Ghidra 12.1.3 eight-analyzer subset, but the subset retains its jump classification and creates no target function. The extra phases in the full oracle therefore remain relevant to the `0x143ACB23B` function mismatch. This is diagnostic progress only; the full GTA5 mismatch totals have not improved, and the objective remains incomplete.

### 2026-10-24 23:23 UTC - reconciled current GTA5 mismatch counts and validated the boundary callback fixture

#### Execution timeline

- 22:56-23:23 UTC: verified the most recent GTA5 comparison and analyzer-string differential directly from the saved report indexes, then reconciled count deltas with row-level mismatch categories.
- During this interval, the isolated Reference boundary fixture and its focused native regression were completed. The focused wrapper command took `20.44 s`; the import-only GTA5 listing probe took about `38.3 s`. These measurements are from the fixture/probe outputs; exact editing and investigation split was not captured.

#### Implementation details

- No production analyzer implementation was changed in this checkpoint. The focused regression is [`reference_tests.cppm`](../services/analyzers/reference/tests/reference_tests.cppm), with fixture sources and instructions under [`reference/tests/data`](../services/analyzers/reference/tests/data/README.md).
- The regression confirms that an ordinary matched six-analyzer fixture pass leaves the backward JMP target unpromoted, while a later `function_added` callback for the next boundary lets Shared Return create the target and change the jump override. A direct Ghidra Java callback on the same fixture shows the same promotion after queued analysis drains. This isolates callback timing as a viable mechanism, but does not identify which full-profile analyzer causes the late callback on GTA5.
- The saved GTA5 baseline in [`entity-comparison.md`](../build/gta5_default_profile_oracle_20261025/entity-comparison.md) remains: functions `148,726` native vs `157,185` Ghidra (net `-8,459`); instructions `6,307,436` vs `6,381,692` (`-74,256`); strings `24,919` vs `24,972` (`-53`); references `4,176,512` vs `2,907,893` (`+1,268,619` native); defined data `296,444` vs `545,539` (`-249,095`); stack variables `373,226` vs `418,218` (`-44,992`).
- Function differential is `8,487` rows: `8,460` Ghidra-only/missing native, `19` body-range or instruction-count mismatches, `6` thunk-status mismatches, `1` call-fixup mismatch, and `1` native-only. The live oracle error counter is `8,481` because it excludes the six thunk-status rows.
- The string report [`strings-differential/index.md`](../build/gta5_default_profile_oracle_20261025/strings-differential/index.md) reports `285` analyzer-output mismatches: `274` expected Ghidra additions are missing or mismatched in native output, plus `11` native-only strings. Its final-inventory counters are a different comparison: `64` missing native rows, `11` native-only rows, and `646` field mismatches; these should not be conflated with the `285` analyzer-output count or the net count delta of `-53`.

#### Problems and resolutions

- The earlier summary grouped string differences as `18` absent, `256` field/extent changes, and `11` native-only rows. The saved string report provides the authoritative current analyzer-output totals (`274 + 11 = 285`), while its final-inventory comparison uses separate counters. Status responses should cite the report's named counter and avoid mixing those two comparison modes.
- The fixture result narrows one Shared Return behavior but leaves the GTA5 root cause open. No production fix or reduction in GTA5 mismatch count is claimed.

#### Validation

- Passed: `build.bat analyzer --test --gtest_filter=ReferenceAnalyzerTest.DiscoversBackwardUnknownTargetAfterLateSharedReturnFunctionCallback` (`20.44 s`; named focused test passed; wrapper launched analyzer CTest executables with the filter).
- Passed: the small Ghidra boundary fixture's ordinary profile and direct Java callback comparison; ordinary analysis leaves the target absent, and the explicit callback creates it after queued work drains. The default fixture script measured `analysis_seconds` about `0.679 s`; the six-analyzer profile measured about `0.073 s`.
- Passed: `scripts\run_ghidra_python.bat build\inspect_gta5_listing_address.py C:\Users\Fleynaro\Downloads\GTA5.exe 1440B108B --metadata-only` (about `38.3 s`): no import-time function owner or symbol, and the importer CodeMap does not mark the sampled address.
- No GTA5 analyzer run was repeated; the last full GTA5 measurement remains the existing `16:35.869` analysis / `17:19.982` CLI wall time. No full backend suite was run.

#### Performance and process reflection

- About `27 minutes` elapsed since the previous report checkpoint at 22:56 UTC. The focused native build/test took `20.44 s`; the import-only Ghidra probe took about `38.3 s`. Investigation and report reconciliation account for the remaining interval; their separate durations were not measured. Several prior failed fixture/probe attempts and their causes are recorded in the preceding checkpoint and task history; no long GTA5 retry was incurred here.
- This was a focused fixture checkpoint rather than a full-profile GTA5 validation because no production code changed. It delivered evidence about event timing but no improvement in the actual oracle mismatch totals. The next useful step is to attribute the late boundary `function_added` event to a specific analyzer on a small fixture before spending another full GTA5 run.

#### Final outcome

The requested numeric snapshot is verified against the stored reports. GTA5 mismatches remain at the baseline above; the local Shared Return callback fixture passes, but it has not produced a GTA5 correction. The overall analyzer differential-reduction objective remains incomplete.

### 2026-10-25 00:12 UTC вЂ” measured the queued Shared Return callback change on GTA5

#### Execution Timeline

- 2026-10-24 23:36 UTC: resumed the callback-scope investigation and confirmed the full GTA5 rerun was still required to measure the production change.
- 23:40-23:43 UTC: built `analyzer_cli`. The first attempt failed after about `40.5 s` while MSVC could not open a `pe_loader` BMI output. Retried with `CMAKE_BUILD_PARALLEL_LEVEL=4`; the build passed in about `122.8 s`.
- 23:42:43.757-2026-10-25 00:06:01.425 UTC: ran one uncached GTA5 comparison. CLI wall time was `23:17.668`; analysis time was `21:31.234`. It completed with tolerated oracle errors and exit code `0`.
- 00:06-00:09 UTC: compared final entity counts, all function-dossier filenames, and the string differential with the preceding full run.
- 00:09-00:12 UTC: strengthened and reran the matched Ghidra/native queued-reference fixture; reviewed the 19 body-range dossiers to select the next hypothesis.

#### Implementation Details

- In [`shared_return_calls.cppm`](../services/analyzers/shared_return_calls/src/shared_return_calls.cppm), function-scope Shared Return callbacks no longer filter currently visible references using the earlier function-event mutation sequence. The selected function-entry scope remains unchanged. This models Java's queued `functionDefined()` callback querying the Program's current `ReferenceManager` when it executes.
- Renamed/strengthened the native regression in [`reference_tests.cppm`](../services/analyzers/reference/tests/reference_tests.cppm) to verify that a function callback with an old sequence boundary still sees a later jump reference already present in context.
- Updated [`run_ghidra_shared_return.py`](../services/analyzers/reference/tests/data/run_ghidra_shared_return.py) to enqueue `functionDefined()`, delete and republish the source jump reference after enqueue, then drain Ghidra's analysis queue. The script now asserts that Ghidra creates the target function and changes the jump to `CALL_RETURN`. Updated the fixture README and Shared Return port note with this evidence.
- New results are under [`gta5_default_profile_oracle_20261025_shared_return_callback`](../build/gta5_default_profile_oracle_20261025_shared_return_callback/). The exact function-dossier filename set is unchanged: `8,487` common entries, zero old-only, zero new-only.

#### Problems and Resolutions

- The first CLI build failed with MSVC `C3474` opening `services/pe_loader/...3cb1a8930b61.bmi` at default parallelism. The output was not created; C: had about `19 GB` free. A retry capped at four build jobs succeeded. The root cause of the initial output-open failure is unknown; it was an environment/build scheduling failure, not a source compilation diagnostic.
- During GTA5 analysis, the internal OpenTelemetry SDK warning counter emitted `874,892` warnings to stderr. The analysis progress JSON recorded zero runtime/analyzer errors; the `8,481` oracle errors are a separate category. Telemetry warning volume remains unexplained and noisy.
- The fixture now proves Java's queued callback sees an edge republished after enqueue and applies `CALL_RETURN`. However, the GTA5 function set, function dossier addresses, string totals, and entity counts are exactly unchanged. This callback timing mechanism is not demonstrated as the GTA5 mismatch cause.

#### Validation

- Passed: `scripts/run_ghidra_python.bat services/analyzers/reference/tests/data/run_ghidra_shared_return.py services/analyzers/reference/tests/data/test_reference_shared_return_boundary.exe tests/ghidra_analysis_oracle/data/run_ghidra.py build/reference_shared_return_boundary_queued_late_ref_call_return.json` (`14.0 s`). Oracle result: the source reference was republished after enqueue, target `0x140001000` was created with body `0x140001000-0x140001008`, and the source became `CALL_TERMINATOR` / `CALL_RETURN`.
- Passed: `services/analyzers/reference/build.bat --test --gtest_filter=ReferenceAnalyzerTest.QueuedSharedReturnFunctionCallbackSeesLaterJumpReference` (one focused test, CTest `1/1`, `0.27 s`; wrapper wall time about `51.1 s`).
- Passed: targeted `git diff --check` for the five changed analyzer/source/test/doc files.
- Passed: uncached GTA5 full-profile CLI comparison using `gta5_default_without_aif.json`, the saved Ghidra functions and strings inventories, differential reporting, and progress/summary JSON. Status: `completed_with_tolerated_errors`, not timed out. Artifacts: [`summary.json`](../build/gta5_default_profile_oracle_20261025_shared_return_callback/summary.json), [`progress.json`](../build/gta5_default_profile_oracle_20261025_shared_return_callback/progress.json), and [`differential/index.md`](../build/gta5_default_profile_oracle_20261025_shared_return_callback/differential/index.md).
- Final function counts: native `148,726`, Ghidra `157,185`; `8,487` differential rows = `8,460` Ghidra-only, `19` body-range/instruction-count, `6` thunk-status, `1` call-fixup, and `1` native-only. The live oracle counter is `8,481` because it excludes the six thunk-status rows.
- Final strings: native `24,919`, Ghidra `24,972`; `285` analyzer-output differences (`274` missing or mismatched expected rows and `11` native-only). Other final counts match the preceding run: instructions `6,307,436`; references `4,176,512`; data items `296,444`; stack variables `373,226`.
- The preceding full run was `16:35.869` analysis / `17:19.982` CLI. This run was `21:31.234` analysis / `23:17.668` CLI, slower by `4:55.365` analysis and `5:57.686` CLI. The cause of the increase has not been established. Slowest recorded analyzer totals were Decompiler Switch Analysis `230.879 s`, Constant Propagation `204.660 s`, Reference `175.693 s`, and Disassemble Entry Points `151.392 s`.
- No full backend suite was run; validation remained focused as requested. No commit was made.

#### Performance and Process Reflection

- About `35 minutes` elapsed from the 23:36 UTC status request to this checkpoint. Approximate breakdown: the single GTA5 process and report finalization took `23:17.7`; failed plus successful CLI builds took `2:43.3`; two Ghidra fixture passes took `29.6 s`; the focused native build/test took `51.1 s`; remaining investigation, edits, progress checks, and report comparison took about `8 minutes` (estimate).
- The expensive GTA5 command was run once, not retried. It produced an exact final result but no reduction in mismatch addresses. The first build failure was retried once with capped parallelism; both fixture scripts and the focused native test were each rerun only as needed to add/verify the stronger assertion.
- No parallel agent or worktree conflict occurred. The initial attempt spent unnecessary time on a broad build configuration; later validation used the focused reference wrapper. Future work should target the small set of 19 body-range cases and explicitly distinguish expected AIF-only functions before starting another full GTA5 run.

#### Final Outcome


### 2026-10-25 00:33 UTC вЂ” tested adjacent-jump body ownership on a dedicated fixture

#### Execution Timeline

- 00:12-00:33 UTC: investigated the GTA5 body-range mismatch at `0x1407B57AC` and built an adjacent-jump fixture modeling the observed PE layout. The current checkpoint is about `21m 41s` after the prior checkpoint.
- Built the fixture. An initial invocation from the repository root failed in about `4.2 s` because the fixture script expects its own directory as the working directory; rerunning from `services/analyzers/shared_return_calls/tests/data` succeeded in about `5.94 s`.
- Ran the native test first with an absent target; it failed the expected body-ownership assertions in about `0.27 s`. This established that the scenario outcome is sensitive to whether the target function exists before wrapper body repair.
- Adjusted the native fixture to seed the target before repair, matching the state hypothesized for Ghidra. The focused native test passed: one selected test, about `0.26 s` test time and `11.85 s` wrapper wall time.
- The first Ghidra profile probe failed after about `10.9 s` because this installation does not expose three optional Function Start Search sub-analyzer booleans as root options. The probe was corrected to tolerate unavailable options; rerun passed in about `12.4 s`.

#### Implementation Details

- Added `shared_return_thunk_interleaved_body.asm` and a native integration test for two adjacent direct JMPs, with the destination of the second JMP branching back into the adjacent instruction.
- Extended `run_ghidra.py` to capture two states: destination function preexisting before thunk-placeholder repair, and destination absent until after repair. It also runs a small profile with Aggressive Instruction Finder disabled and enabled.
- Updated the fixture build script and README. The final generated snapshot is [`shared_return_thunk_interleaved_body_ghidra.md`](../build/shared_return_thunk_interleaved_body_ghidra.md).
- Result: when the destination already exists before repair, Ghidra leaves the wrapper as a one-JMP thunk and assigns the adjacent instruction to the destination function. When the destination is absent, Ghidra initially includes the adjacent JMP in the wrapper body. In the ordinary mini profile, both AIF-off and AIF-on runs leave the destination absent and the adjacent JMP owned by the wrapper. Therefore, the fixture confirms state/order sensitivity but does not identify which GTA5 analysis phase creates the target early.
- No production implementation was changed. The fixture does not demonstrate a differential reduction on GTA5.

#### Problems and Resolutions

- The initial native absent-target characterization contradicted the first desired assertion, but the mismatch was a fixture-state mismatch rather than a native-vs-Ghidra algorithm mismatch: both engines make different body decisions under different target-availability states. The test now explicitly seeds the target to verify the alternate state.
- Ghidra rejected optional root analyzer options not exposed in this installation. The runner now applies only available options and documents the limitation; the actual mini profile ran successfully with and without AIF.
- Primary objective remains unchanged: GTA5 differential count is still `8,487`, with `19` body-range/instruction-count rows. No GTA5 function has been shown corrected by this hypothesis.

#### Validation

- Passed native focused test: `services/analyzers/shared_return_calls/build.bat --test --gtest_filter=SharedReturnCallsIntegrationTest.DoesNotAbsorbInterleavedCodeFromResolvedThunkTarget` (one test; about `0.26 s` test time, `11.85 s` wrapper wall time).
- Passed Ghidra fixture: `scripts/run_ghidra_python.bat services/analyzers/shared_return_calls/tests/data/run_ghidra.py services/analyzers/shared_return_calls/tests/data/test_shared_return_calls.exe build/shared_return_thunk_interleaved_body_ghidra.md` (about `12.4 s`; reflective-access warnings from installed Ghidra/Gson remain environmental noise).
- No GTA5 run was performed because no production fix was made. Latest full GTA5 counters remain the 2026-10-25 00:12 checkpoint: native/Ghidra functions `148,726 / 157,185`; total function differential rows `8,487`; strings `24,919 / 24,972`; analyzer-output string mismatches `285`.
- No full backend suite or commit was performed.

#### Performance and Process Reflection

- This checkpoint took about `21m 41s` wall time. Measured command time was about `45 s` across the successful/failed fixture build and Ghidra/native test attempts; the rest was code inspection, fixture authoring, and report review, not separately timed. One failed test characterization and two failed setup/configuration commands were retained and explained above rather than hidden.
- The fixture gave a useful falsifiable condition, but did not resolve GTA5 attribution. The primary progress metric did not improve: `0` of `8,487` differential rows removed. Repeating a full GTA5 run now would add no evidence; the next step must trace creation/provenance of `0x143ADE3FD` and `0x143BF44EB` in the matching Ghidra profile before another production edit or GTA5 run.
- No parallel agent or worktree conflict occurred.

#### Final Outcome

The adjacent-jump boundary case is now reproduced and characterized for both target-present and target-absent timing, with a focused native regression and Ghidra snapshot. This is diagnostic progress only; it has not reduced the GTA5 mismatch count. The overall parity goal remains incomplete, and the current GTA5 baseline remains `8,487` function differential rows and `285` analyzer-output string mismatches.

### 2026-10-25 00:52 UTC вЂ” corrected backward-jump callback hypothesis

#### Execution Timeline

- 00:46-00:52 UTC: revisited the failing interleaved-thunk fixture and compared its event scope with the original Java implementation.
- The first focused native test version selected the function containing the backward jump itself. It failed because its single-range body is removed by `checkBelowFunction()`; the Java source confirms that this callback does not scan its own body.
- Added a successor function and changed the synthetic callback to select that successor. Java `checkAboveFunction()` then scans from the previous function entry through the successor entry, including the previous function's body and the backward jump source.
- Rebuilt the fixture in `2.38 s`; the corrected native test passed. A second focused run including the existing neighboring-boundary test passed in `2.27 s` wrapper time (`0.18 s` CTest time).
- Reran the Ghidra fixture through the required wrapper in `13.86 s`. Both selected profiles (AIF disabled and enabled) created the interleaved function at `0x140001005` and converted the caller's jump reference to `UNCONDITIONAL_CALL`.

#### Implementation Details

- Updated [`shared_return_thunk_interleaved_body.asm`](../services/analyzers/shared_return_calls/tests/data/shared_return_thunk_interleaved_body.asm) with an exported successor boundary after the backward-jump caller.
- Updated [`shared_return_calls_tests.cppm`](../services/analyzers/shared_return_calls/tests/shared_return_calls_tests.cppm) so `DiscoversBackwardJumpFromPreviousFunctionBody` sends the function-added callback for the successor, checks the jump is in the preceding caller body, verifies target creation, then verifies the later target callback applies `CALL_RETURN`.
- Updated [`run_ghidra.py`](../services/analyzers/shared_return_calls/tests/data/run_ghidra.py) to fail if either the successor callback leaves the secondary entry absent or the caller reference is not converted to a call. Updated the fixture README with the callback-range rule.
- Compared these results with original `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java`: `checkAboveFunction()` retains the preceding function's address interval; `checkBelowFunction()` removes the selected function's single-range body.
- No production analyzer logic changed. The corrected fixture confirms native and Ghidra agree for this callback history; it does not establish why the full GTA5 run created or failed to create the boundary event in this order.

#### Problems and Resolutions

- The first fixture hypothesis selected the source owner and expected Shared Return to scan inside its own one-range body. That expectation contradicted the Java source and caused a false lead. The test now models the actual successor callback contract instead of changing production code to match an invalid test.
- The first multi-file patch attempt did not apply because one README context hunk did not match. Reapplied the source/test changes in smaller hunks and verified the resulting test and documentation diffs.
- The Ghidra output includes the existing Java/Gson reflective-access warnings; the fixture completed successfully and both new assertions passed.

#### Validation

- Passed: `cmd /c build.bat` from `services/analyzers/shared_return_calls/tests/data` (`2.38 s`). It rebuilt the interleaved fixture; existing LNK4216 exported-entry warnings remain.
- Passed: `services/analyzers/shared_return_calls/build.bat --test --gtest_filter=SharedReturnCallsIntegrationTest.DiscoversBackwardJumpFromPreviousFunctionBody:SharedReturnCallsIntegrationTest.ScansPrecedingSingleRangeBodyForSelectedBoundaryFunction` (`2.27 s` wrapper time, `0.18 s` CTest time; 2 selected cases in the registered executable).
- Passed: `scripts/run_ghidra_python.bat services/analyzers/shared_return_calls/tests/data/run_ghidra.py services/analyzers/shared_return_calls/tests/data/test_shared_return_calls.exe build/shared_return_thunk_interleaved_body_ghidra.md` (`13.86 s`). Output: [`shared_return_thunk_interleaved_body_ghidra.md`](../build/shared_return_thunk_interleaved_body_ghidra.md).
- Existing full-profile Ghidra differential trace orders the relevant events as follows: Shared Return callback entered at sequence `405130` with `606` input addresses and exited at `405131`; Ghidra added thunk `0x1407B57B1` at `405212` about `57 ms` later; the next Shared Return callback began at `405297`; Subroutine References then saw source `0x1407B57F8` targeting `0x1407B57B1` as `UNCONDITIONAL_CALL` at `405300`. This points to deferred callback/work-queue timing as the next comparison target, but the native counterpart's selected function/range for the earlier callback is not yet recorded.
- Latest full GTA5 results are unchanged: native/Ghidra functions `148,726 / 157,185`, `8,487` function differential rows (`8,460` Ghidra-only, `19` body/instruction-count, `6` thunk-status, `1` call-fixup, `1` native-only); strings `24,919 / 24,972`, with `285` output mismatches. No GTA5 rerun was done because this fixture found no production defect to validate.
- No full backend suite or commit was performed.

#### Performance and Process Reflection

- About `6m 26s` wall time elapsed from the preceding progress checkpoint. Measured commands took about `18.5 s` in total: fixture build `2.38 s`, focused native validation `2.27 s`, and the last Ghidra run `13.86 s`. The initial failing native characterization took about `11 s` wrapper time; code reading, corrections, report update, and one earlier Ghidra pass account for the rest (estimates).
- The incorrect first hypothesis cost one fast test cycle, not a full GTA5 run. The corrected test passed without altering production behavior. No broad tests were run, no GTA5 run was repeated, and there were no agent/worktree conflicts.

#### Final Outcome

The callback-scope fixture now passes on native and Ghidra for the same successor-boundary event history. This narrows the search to GTA5-specific event ordering/provenance; it does not reduce the measured GTA5 mismatch totals. The overall objective remains active and incomplete.

### 2026-10-25 00:59 UTC вЂ” traced the missing GTA5 thunk to an earlier body expansion

#### Execution Timeline

- 00:52вЂ“00:59 UTC: checked whether the previous native run had address-scoped tracing enabled, then followed the exact mutation history for `0x1407B57B1` and its neighboring function `0x143ADE3FD` in native and Ghidra artifacts.
- Confirmed `trace_addresses` is absent from `gta5_default_without_aif.json`. The native differential trace still records function mutations and function-candidate decisions globally; exact search for `0x1407B57B1` finds only the other function's body-range mutations, with no candidate decision or function mutation at the missing entry.
- At native trace sequence `179508вЂ“179511` (`142.939 s`), Disassemble Entry Points created `0x143ADE3FD` with nine disjoint body ranges, including `[0x1407B57B1-0x1407B57B5]`. The GTA5 oracle entry for `0x143ADE3FD` has only `[0x143ADE3FD-0x143ADE412]` (22 body bytes, four instructions); `0x1407B57B1` is a separate five-byte thunk.
- Native Shared Return later reduced the `0x143ADE3FD` body in stages and by sequence `504286` (`199.465 s`) left only the same range as the oracle. The missing thunk still has no candidate or mutation record in the native trace.
- Ghidra's trace records the thunk addition at sequence `405212`, between a Shared Return callback exit and the next Subroutine References callback; that later callback sees the source jump as `UNCONDITIONAL_CALL`.

#### Implementation Details

- No production code changed in this checkpoint. The evidence establishes a concrete runtime difference in the intermediate state: native Disassemble Entry Points temporarily assigns code at the missing thunk to a different function, while Ghidra's oracle keeps the owner body local and records the thunk separately.
- The native owner body eventually converges to the oracle body, so this intermediate expansion alone is not proven to be the complete cause. The unresolved question is why no later native Shared Return pass requests `0x1407B57B1` after ownership has been corrected, while Ghidra materializes it.
- Relevant artifacts: [`native-trace.jsonl`](../build/gta5_default_profile_oracle_20261025_shared_return_callback/differential/native-trace.jsonl), [`Ghidra trace`](../build/gta5_default_profile_oracle_20261024/ghidra/gta5-missing-functions-trace-12_3.jsonl), [`oracle functions.json`](../build/gta5_default_profile_oracle_20261024/ghidra/functions.json), and [`FUN_1407B57B1.md`](../build/gta5_default_profile_oracle_20261025_shared_return_callback/differential/functions/FUN_1407B57B1.md).

#### Problems and Resolutions

- Two initial oracle-file lookups used a source-tree path that does not exist in this worktree; the run's oracle is recorded under the prior run's `build/.../ghidra/functions.json`. The failed lookups took about 2 seconds each and were resolved by reading the recorded path from the native summary.
- An exact JSON-key `rg` query also returned no rows because of the command's quoting/case assumptions. Re-running against the address text found the expected trace entries. This was a search-command issue, not missing artifacts.
- The absence of `trace_addresses` means the previous report's phrase вЂњno address-scoped eventsвЂќ should not be interpreted as the entire trace being filtered to selected addresses. The global function mutation and candidate records are present; only address-selected progress/reference records use that option.

#### Validation

- Read-only inspection passed: the native trace's function mutation for `0x143ADE3FD` contains the nine listed ranges; its later Shared Return mutation converges to `[0x143ADE3FD-0x143ADE412]`; the oracle JSON contains that same single range and a separate thunk at `0x1407B57B1`.
- No build or tests were run because this checkpoint made no code changes. The corrected native/Ghidra Shared Return fixture remains the last focused validation; it passed in the previous checkpoint.
- No GTA5 rerun was performed. The last full GTA5 totals remain unchanged: functions `148,726 / 157,185`, `8,487` differential rows (`8,460` Ghidra-only, `19` body/instruction-count, `6` thunk-status, `1` call-fixup, `1` native-only); strings `24,919 / 24,972`, with `285` mismatches (`274` expected missing/mismatched and `11` native-only).

#### Performance and Process Reflection

- About 7 minutes elapsed from the 00:52 UTC checkpoint to this update. Shell commands took roughly 1 minute total; the remaining time was trace/source inspection and checking the evidence against the report. Two `Get-Content -Skip` reads scanned the 100 MB oracle JSON to line offsets and together took about 16 seconds; next time use address-context search (`rg -n -C`) instead of line-skipping through the full file.
- No test/build command was repeated, no long GTA5 run was started, and there were no agent or worktree conflicts. The previous false fixture hypothesis remains a real detour; this checkpoint adds an address-specific mutation-history lead but has not reduced the mismatch totals.

#### Final Outcome

The latest count is **not better**: no GTA5 differential rows have been removed. There is now direct evidence that native temporarily lets Disassemble Entry Points claim the missing thunk's bytes as part of another function, then later repairs that owner body without creating the thunk. The next useful experiment is a small fixture that reproduces this exact sequence of placeholder/body expansion, neighboring function callbacks, and backward jump; production changes should wait until that callback path is isolated. The parity goal remains active and incomplete.

### 2026-10-25 01:07 UTC вЂ” ruled out a stale-sequence cutoff on function callbacks

#### Execution Timeline

- 00:59вЂ“01:07 UTC: followed the GTA5 callback-order lead into the native Shared Return scan scopes, then built a small synthetic event-sequence fixture.
- The first callback-order variant failed in `16.60 s`: the successor callback found the jump even though its source function had not yet been created. This falsified the narrower claim that a successor callback must be replayed after the source function appears; decoded code in the live interval is enough.
- The first synthetic sequence fixture was invalid because a `RETURN` target is intentionally classified as a possible fallthrough by the Ghidra port. Changed the target to a direct jump thunk to a known terminal function.
- The corrected test then confirmed the source behavior: function-added/function-body-changed scan scope is deliberately unbounded by the scheduling mutation sequence (`function_scope_sequence_limit` is `nullopt`), while the callback sees the current instruction/reference listing.
- Added a focused Shared Return regression and documented the function-callback contract. Ran the filtered native tests and the existing Ghidra fixture through the required wrapper; both passed.

#### Implementation Details

- Added [`FunctionBoundaryCallbackSeesCurrentListingState`](../services/analyzers/shared_return_calls/tests/shared_return_calls_tests.cppm). It records a boundary's function-added sequence, adds a backward jump and thunk afterward, then confirms the queued function callback reads the current listing and creates the target.
- Updated [`shared_return_calls/README.md`](../services/analyzers/shared_return_calls/README.md) with the function-callback sequence contract and the regression link.
- No production analyzer behavior changed. This fixture rules out the event-sequence cutoff as the reason the GTA5 function-boundary callback failed to materialize `0x1407B57B1`; the native implementation already matches Ghidra's live-listing behavior for this callback shape.
- The GTA5 runtime evidence remains: native Disassemble Entry Points temporarily put `[0x1407B57B1-0x1407B57B5]` in `0x143ADE3FD`, later Shared Return reduced that owner to the oracle's single range, but native still emitted no function-candidate decision for the thunk. Ghidra's fixture and trace confirm that split versus merged callback scopes can change whether a backward target is created. The next investigation should compare the exact native versus Ghidra callback batches and the time at which the target's source edge becomes visible, rather than revisiting function-scope staleness.

#### Problems and Resolutions

- The initial ordering experiment was a false lead because the source jump was already decoded and the selected boundary's scan interval included it even before its function record existed. Reverted that test arrangement.
- One focused build initially failed to compile because the edit had moved the analyzer/cancellation declarations out of the existing test. Restored them; the subsequent filtered build compiled and passed.
- The first synthetic test run rejected its candidate as `possible_fallthrough` because the target was a return instruction. Replaced the return with a direct jump to an existing terminal function; this exercises the intended Shared Return path.
- A later assertion expected the stale function event to hide the new jump. The test failed because the function scan is intentionally unbounded; corrected the test to encode the Ghidra-compatible behavior instead of asserting the disproven hypothesis.

#### Validation

- Passed: `services/analyzers/shared_return_calls/build.bat --test --gtest_filter=SharedReturnCallsIntegrationTest.FunctionBoundaryCallbackSeesCurrentListingState:SharedReturnCallsIntegrationTest.DiscoversBackwardJumpFromPreviousFunctionBody` (`10.98 s` wrapper time; selected test executable passed).
- Passed: `.\scripts\run_ghidra_python.bat services\analyzers\shared_return_calls\tests\data\run_ghidra.py services\analyzers\shared_return_calls\tests\data\test_shared_return_calls.exe build\shared_return_thunk_interleaved_body_ghidra.md` (`14.63 s`, exit code 0). Existing Gson reflective-access warnings were non-fatal.
- Failed exploratory validations were retained: wrong callback-order expectation (`16.60 s`), missing test declarations during compile (`5.05 s`), two invalid return-target characterizations (`14.70 s` and `12.28 s`), and the disproven expectation that a stale function event hides current code (`11.49 s`). All failures were in the temporary fixture/test hypothesis, not production behavior.
- No GTA5 rerun was performed. Full-profile counts remain unchanged: functions `148,726 / 157,185`, `8,487` function discrepancy rows, and `285` string mismatches.

#### Performance and Process Reflection

- About 8 minutes elapsed from the 00:59 UTC checkpoint to this update. Measured builds and the Ghidra fixture took about 1 minute total; the rest was code/trace inspection and correcting the test model. The retry chain cost roughly 56 seconds of tool time and exposed two mistakes that a shorter synthetic candidate with a direct-jump target would have avoided.
- The focused Shared Return wrapper was run five times for this hypothesis: four failed during characterization/compilation, and the final filtered run passed. The Ghidra fixture was run once. No broad backend tests, full-profile rerun, agent delegation, or worktree switching occurred.
- Next, instrument/compare callback batches using bounded address probes around `0x1407B57B1`, `0x1407B57F8`, and the neighboring boundary entries. That evidence is required before changing scheduling or Shared Return semantics.

#### Final Outcome

This checkpoint adds one focused regression and rules out stale mutation sequence filtering on function callbacks. It does not fix a GTA5 mismatch or improve the totals; progress remains diagnostic. The exact native/Ghidra callback batch difference at the missing thunk is still unresolved, and the parity goal remains active.

### 2026-10-25 01:38 UTC вЂ” verified the latest GTA5 counts and narrowed one callback sequence

#### Execution Timeline

- 01:35вЂ“01:38 UTC: checked the latest completed native summary and differential index, then correlated the missing thunk `0x1407B57B1` with the surrounding Ghidra lifecycle events.
- The most recent native GTA5 run completed at `2026-10-25T00:06:01Z` in `23.29` minutes. Its function differential index still contains `8,487` discrepant rows; its string comparison still contains `285` mismatches.
- In Ghidra, Shared Return Calls callback `405130` began with 606 changed addresses and exited at `405131`. About 57 ms later Ghidra recorded `0x1407B57B1` as a new thunk. A subsequent Shared Return callback began with 75 addresses; immediately after it exited, Subroutine References observed the call from `0x1407B57F8` to the now-existing thunk.

#### Implementation Details

- No production code changed in this checkpoint. The latest native result remains 148,726 functions and 24,919 strings, compared with 157,185 oracle functions and 24,972 oracle strings. The live oracle summary reports 8,460 missing-or-pending functions and 19 body mismatches; the full differential report lists 8,487 rows, so these counters describe different diagnostic layers and should not be added as if they were a single exhaustive partition.
- The Ghidra trace establishes that the thunk appears between Shared Return callbacks and is visible to the next Subroutine References callback. It does not identify the exact analyzer command that queued the thunk creation: the mutation is attributed to the generic `ghidra_scheduler_or_import` event. This narrows the time window but does not prove the creation cause.
- The focused fixture from the prior checkpoint still shows that GhidraвЂ™s function-body ownership depends on whether the target exists before or during placeholder repair. That fixture has not yet reproduced why native fails to queue this GTA5 thunk.

#### Problems and Resolutions

- Native `trace_addresses` filters event output but does not report the Shared Return callbackвЂ™s actual candidate-address set. The existing Ghidra JSONL trace records callback set sizes rather than its full addresses. Therefore the current artifacts cannot directly prove whether each runtime selected the same callback-local candidate.
- A PowerShell extraction attempted to use `Join-String`, which is unavailable in this environment; reran the extraction with the supported `-join` operator. One malformed quoted search expression also failed before execution. Neither affected source or generated analysis artifacts.
- A broad summary dump expanded nested mismatch samples and generated excessive terminal output; subsequent inspection selected only the needed numeric fields.

#### Validation

- Read and parsed `build/gta5_default_profile_oracle_20261025_shared_return_callback/summary.json`; confirmed the latest entity totals, oracle totals, mismatch counts, and the 23.29-minute duration.
- Read `build/gta5_default_profile_oracle_20261025_shared_return_callback/differential/index.md`; confirmed 8,487 differential rows.
- Queried `build/gta5_default_profile_oracle_20261024/ghidra/gta5-missing-functions-trace-12_3.jsonl` around sequences 405130вЂ“405346; confirmed the callback and thunk ordering described above.
- No build or tests were run because there was no code change in this checkpoint. No GTA5 rerun was needed to refresh the existing counts.

#### Performance and Process Reflection

- This status checkpoint took about 3 minutes wall-clock. Shell inspection and JSON parsing took about 20вЂ“30 seconds total; the rest was trace interpretation. No tests, builds, or external analysis runs were started, so there was no wait time or retry cost beyond the two short command-line query mistakes.
- The latest large run remains expensive at 23.29 minutes and did not improve parity. Avoid another full GTA5 pass until a targeted fixture or address-scoped runtime trace can distinguish callback selection from later candidate materialization.

#### Final Outcome

The direct answer is that the mismatch totals have not decreased: 8,487 function-differential rows and 285 string mismatches remain in the latest completed run. The investigation is not yet a fix; it has narrowed one missing-thunk case to the interval after a 606-address Ghidra Shared Return callback and before a later Subroutine References callback. The unresolved parity goal remains active.

### 2026-10-25 02:01 UTC вЂ” corrected the Constant Propagation applicability hypothesis

#### Execution Timeline

- 01:53вЂ“01:55 UTC: reviewed the latest matched GTA5 differential counts and observed that native reported 19 callbacks / about 204.7 seconds for `Constant Propagation`, while Ghidra's analyzer list named only `x86 Constant Reference Analyzer`.
- 01:55вЂ“01:56 UTC: added a provisional processor-applicability guard and one regression test, then ran its focused case successfully. Running the complete Constant Propagation test executable exposed four failures caused by suppressing the base pass.
- 01:56вЂ“01:58 UTC: read Ghidra's `ConstantPropagationAnalyzer.java` and `X86Analyzer.java`; confirmed `X86Analyzer extends ConstantPropagationAnalyzer`, so the Java x86 analyzer includes the generic propagation behavior. Removed the provisional guard and its incorrect test.
- 01:58вЂ“02:00 UTC: rebuilt analyzer targets, then ran focused analyzer CTest and the complete Constant Propagation executable.
- 02:00вЂ“02:01 UTC: checked the matched Ghidra analyzer summary and inspected representative function and string dossiers to identify more focused follow-up leads.

#### Implementation Details

- No production change from the provisional applicability experiment remains. The native architecture still exposes the inherited behavior as separate `Constant Propagation` and `x86 Constant Reference Analyzer` components; Ghidra exposes one x86 subclass. Therefore the 204.7-second native callback time is not evidence of removable duplicate work.
- The current matched Ghidra inventory is from `build/gta5_default_profile_oracle_20261024/ghidra/SUMMARY.md`: 22 enabled analyzers. Its selected set omits AIF and includes the x86 subclass; native's 24 listed components additionally split `Create Thunks Early` from `Subroutine References` and generic propagation from the x86 specialization.
- A sampled missing function at `0x140001432` has executable bytes, a decoded instruction, and one incoming native unconditional JUMP, but no retained native function proposal. This points to a candidate-search/flow-start question that can be investigated with a targeted `Function Start Search` fixture.
- The string differential report records 285 mismatches: 182 first attributed to `Reference`, 78 to `ASCII Strings`, 7 to `Data Reference`, and 18 with no captured native mutation. For example, `0x14184B500` has the same visible `WARNING_ACTIVE` text but native length 16 versus Ghidra length 15; its dossier already records padding bytes and interior-reference evidence.
- Relevant artifacts: [`Ghidra analyzer summary`](../build/gta5_default_profile_oracle_20261024/ghidra/SUMMARY.md), [`function differential index`](../build/gta5_default_profile_oracle_20261025_shared_return_callback/differential/index.md), [`string differential index`](../build/gta5_default_profile_oracle_20261025_shared_return_callback/differential/strings/index.md), and [`FUN_140001432 dossier`](../build/gta5_default_profile_oracle_20261025_shared_return_callback/differential/functions/FUN_140001432.md).

#### Problems and Resolutions

- The initial inference treated Ghidra's one analyzer name and native's two component names as duplicate execution. The original Java inheritance relation disproved that inference, and the local tests showed that suppressing the base implementation removed expected facts, jump references, and computed-call results. The guard and test were removed before any GTA5 rerun.
- The first broad Constant Propagation run under the provisional guard failed 4 of 19 tests; these failures were caused by the experiment. After the revert and rebuild, all 18 retained Constant Propagation tests passed. One build output included a vcpkg lock wait while another process used the shared package cache; it resolved without intervention.
- One summary inspection command serialized the full nested JSON and produced excessive terminal output. Subsequent checks selected report excerpts and scalar fields only.

#### Validation

- `build.bat analyzer` вЂ” passed; about 67 seconds, including a short vcpkg lock wait and recompilation of 133 analyzer build steps.
- `build.bat analyzer --test --gtest_filter=AnalyzerPipelineTest.PropagatesPcodeArithmetic:AnalyzerPipelineTest.UnknownWriteInvalidatesPreviousConstant:ConstantPropagationAnalyzer.ResolvesUnownedXchgStackIndirectJumpBeforeSharedReturnOverride:ConstantPropagationAnalyzer.PreservesValidComputedCallIntoExistingFunctionBody` вЂ” passed; about 120 seconds including test-target rebuild; CTest reported 32/32 selected analyzer targets passed in 3.02 seconds.
- `build/services/analyzers/constant_propagation/analyzer_constant_propagation_tests.exe` вЂ” passed, 18/18 tests in 0.55 seconds.
- Latest completed GTA5 result remains unchanged: 148,726 native functions versus 157,185 Ghidra functions, 8,487 function differential rows (8,460 missing entries, 19 body/instruction differences, 6 thunk-status differences, 1 call-fixup difference, 1 native-only entry), and 24,919 versus 24,972 strings with 285 string mismatches. Runtime was 1,397,668 ms (23 minutes 17.7 seconds). No new GTA5 run was started because the provisional change was rejected by both source study and the fixture suite.

#### Performance and Process Reflection

- This checkpoint took approximately 8 minutes wall-clock. Roughly 2 minutes were source/report inspection, under 1 minute editing and reverting the false hypothesis, about 3 minutes waiting for two builds, and under 1 minute running focused tests and reading reports; remaining time was command setup and verification. The first filtered test invocation and the complete test run together took under 1 second, and the final full module suite took 0.55 seconds.
- One unnecessary hypothesis/build cycle consumed about 3 minutes. The faster guardrail is to verify the original Java inheritance and analyzer-to-component mapping before implementing an applicability rule, then run the complete module test executable before considering a GTA5 pass.
- No other agents or worktrees were used. No new long GTA5/Ghidra run was repeated. The mismatch counts have not improved; the goal remains active.

#### Final Outcome

The false Constant Propagation suppression was removed, and the analyzer module is back to its previous behavior with its tests green. The mismatch totals did not decrease. The next useful action is to choose one report-backed discrepancy family, starting with either the jump-target function candidate at `0x140001432` or the 285 string mismatches, reproduce it in a small native/Ghidra fixture, and only then decide whether a production change and another GTA5 run are justified.

### 2026-10-25 02:39 UTC вЂ” reported unchanged full-profile parity and started an address-scoped trace

#### Execution Timeline

- 02:34вЂ“02:39 UTC (approximate): checked the prior full GTA5 summary and differential index, then read the original Ghidra implementations in `SharedReturnAnalyzer.java`, `SharedReturnJumpAnalyzer.java`, and `SharedReturnAnalysisCmd.java` against the native `Shared Return Calls` implementation.
- Started a cache-disabled native full-profile run with `trace_addresses` for ten addresses in a cascading missing-function chain. Telemetry export is disabled for this diagnostic; the CLI writes its address-filtered trace to the progress artifact.
- At 02:39 UTC, the run was still active after about 6.8 minutes, in `Shared Return Calls` target materialization: 49,696 deferred targets in the current callback and 106,819 functions in context. The process working set was approximately 11.8 GiB; no selected-address trace event had fired yet.

#### Implementation Details

- No production code changed in this checkpoint. The latest completed full run remains unchanged: 157,185 Ghidra functions versus 148,726 native functions (8,459 net fewer natively); 8,487 function differential rows, including 8,460 missing native entries, 19 body/instruction differences, 6 thunk differences, 1 call-fixup difference, and 1 native-only entry. Strings remain 24,972 versus 24,919, with 285 detailed string mismatch rows; instructions remain 6,381,692 versus 6,307,436.
- The sampled chain includes missing entries `0x1441D7E07`, `0x143B3D20D`, `0x143149C60`, and `0x140001432`. Their incoming jumps form a cascade. The old Ghidra trace also shows a `COMPUTED_CALL` from `0x143A53DB1` and a call-classified jump from `0x143DEE444` targeting missing native thunk `0x140CD0B5E`.
- Ghidra's `SharedReturnAnalysisCmd` can queue function creation after its contiguous jump scan; the native port likewise defers accepted targets. The old trace's mutation analyzer labels can lag the actual creation trigger, so they are not treated as provenance proof.

#### Problems and Resolutions

- The earlier analyzer attribution was not reliable: an observed/rejected Subroutine References candidate can be logged near a later function mutation without proving that analyzer created it. The current experiment records native events only for selected addresses so the function/reference transition can be compared directly.
- A PowerShell progress query initially used a nonexistent `history` property and failed in under 1 second; the correct property is `progress_history`. One attempted read of a legacy `tests/ghidra_analysis_oracle/data/report/gta5` path failed in under 1 second because that directory is not present in this worktree; the active oracle artifacts are under `build/gta5_default_profile_oracle_20261024/ghidra`.

#### Validation

- Previously passed in this investigation: the focused `SharedReturnCallsIntegrationTest.CreatesBackwardTargetForStackIndirectJumpEpilogue` test (one selected test; wrapper/build about 42.5 seconds) and the small full-default integration fixture comparison (2 functions, 10 instructions, zero function or string differential rows).
- The current GTA5 traced run has not completed, so it provides no new parity result yet. It is running without phase cache and without telemetry export; the progress JSON currently reports `disassembling_entry_points` completed and active work in `Shared Return Calls`.

#### Performance and Process Reflection

- Approximately 5 minutes of wall time elapsed from the start of this checkpoint to the 02:39 update; roughly 6.8 minutes of the native run had elapsed according to its own monotonic progress counter. Source inspection and report queries took about 1вЂ“2 minutes; the remainder was the analyzer run and observation. The GTA5 command is still running, so total runtime and final RSS are pending.
- The current working set is about 11.8 GiB, a notable increase from roughly 7 GiB early in the run. The disk has about 57 GiB free. Continue monitoring peak memory and record final values after completion; avoid loading the 100 MiB oracle into a second independent parser while the native process is active.
- No extra full Ghidra run or broad test suite was launched. The address-filtered native trace is intended to avoid another uninstrumented pass, while the already completed small fixture covers the Shared Return epilogue shape.

#### Final Outcome

The user-facing status is now backed by exact counts and a more specific cascading-call lead, but no mismatch totals have improved and no root cause is confirmed. The address-scoped GTA5 trace remains in progress; compare its final events to the old Ghidra trace before changing production behavior.

### 2026-10-25 02:48 UTC вЂ” mapped missing entries to cross-function call chains

#### Execution Timeline

- 02:39вЂ“02:48 UTC: correlated four representative missing entries and their incoming edges across the function dossiers, Ghidra JSONL trace, and native address-filtered trace. Disassembled the relevant GTA5 bytes with `llvm-objdump` and checked whether representative entries were in the AMD64 exception directory.
- Streamed the Ghidra trace and matched all 8,460 missing native entry rows. The candidate graph contains 15,751 `Subroutine References` call-candidate events, 7,739 unique missing targets with at least one observed call candidate, and 2,047 unique candidate edges whose sources lie outside all missing function body ranges.
- The address-scoped native run is still active at 14.0 minutes, currently in `Constant Propagation` (95,096 / 148,613 functions, 15,178,630 instructions in its progress message, about 12 GiB RSS). Its trace has recorded 11 events for the selected chain.

#### Implementation Details

- No production source changed. The key address chain is `0x140CD0B5E` в†’ `0x1441D7E07` в†’ `0x143B3D20D` в†’ `0x143149C60` в†’ `0x140001432`; native decoded the instructions and emitted the direct jump references, but those edges were still `unconditional_jump` with `flow_override=none` at the observed event time. No function-added event for these selected entries has appeared yet.
- The Ghidra trace's call candidates break down to 7,179 targets with `UNCONDITIONAL_CALL` and 648 with `COMPUTED_CALL` (88 targets have both types). Source ownership is important: 2,047 unique candidate edges come from outside missing function bodies, while the other observed edges often form cascades through missing functions. вЂњOutsideвЂќ is a useful prioritization filter, not proof of a causal root.
- The first graph parser undercounted by 178 because it recognized only one contiguous body range per function. Updated it to include every range; the count now matches the differential index's 8,460 missing entries. The corrected diagnostic scripts are in ignored build output: [`trace_graph_analysis.py`](../build/trace_graph_analysis.py) and [`trace_root_candidates.py`](../build/trace_root_candidates.py).
- A bounded PE exception-table parser found no `.pdata` runtime-function records for six representative addresses in this chain, so their definitions are not explained by the native loader's `.pdata` function seeding. The local `llvm-readobj --unwind` dump crashed on GTA5 unwind metadata after about 19.5 seconds; the bounded parser completed in about 0.4 seconds and avoided that failure.

#### Problems and Resolutions

- The old Ghidra listener writes `function_mutation.analyzer` using the most recent candidate label for that address. Because observed and rejected candidate events can occur before a later mutation, this field is not dependable creation provenance; current conclusions use edge/reference evidence and do not treat that label as proof.
- One `llvm-objdump` address window used a malformed stop address and failed immediately; corrected the range and obtained the instructions. One attempted legacy oracle directory path is absent in this worktree; active artifacts are in the build output. These failures did not affect generated results.

#### Validation

- Parsed the corrected differential index and old Ghidra JSONL trace successfully; counts match the known 8,460 missing-entry total. The output also confirms the previously observed 7,179 / 648 call-candidate counts.
- Read the native progress trace for the selected addresses. It confirms exact decoded flow targets and no flow override on the recorded jump references at that stage; the entire GTA5 run has not finished, so these are interim events rather than final results.
- Confirmed with a memory-mapped parser that the selected addresses are absent from the PE exception table. No tests or builds were run because there was no code change.

#### Performance and Process Reflection

- About 9 minutes of wall time elapsed from the prior checkpoint to this update. Trace parsing took 7.0 seconds initially and 5.2 seconds after fixing the multi-range parser; the root-candidate scan took 5.8 seconds; direct PE table inspection took under 1 second. The `llvm-readobj` crash cost 19.5 seconds. Remaining time was address correlation/source inspection plus waiting for the already-running GTA5 pass.
- The native pass was launched once and remains active; the CLI reports about 12 GiB RSS at this stage. No second GTA5 run, full test suite, agent delegation, or worktree switch occurred.
- The next feedback step is to wait for the existing address-scoped run to finish and inspect its final function/reference states. Avoid another full native or Ghidra run until a fixture reproduces the newly narrowed behavior.

#### Final Outcome

The mismatch counts are unchanged, but the investigation has isolated cross-function call chains, bounded the number of candidate edges worth examining, ruled out `.pdata` for the sample entries, and captured live native instruction/reference events. No root cause or production fix is confirmed yet; the parity objective remains active.

### 2026-10-25 02:51 UTC - audited whether the live trace can test the call-source hypothesis

#### Execution Timeline

- 02:48-02:51 UTC: checked the active GTA5 progress snapshot, audited the trace address selection against the Ghidra candidate edges, and compared the relevant Shared Return Java and native code paths.
- The native pass remains active after 17.9 minutes. It is in `Shared Return Calls` callback-local jump destination mapping, has 11 events for the selected addresses, and the process working set is about 13.44 GiB.

#### Implementation Details

- The latest completed full-profile counts remain unchanged: Ghidra 157,185 functions, native 148,726; 8,487 differential rows (8,460 missing native entries, 19 body/instruction, 6 thunk, 1 call-fixup, 1 native-only); 24,972 versus 24,919 strings (285 detailed rows); and 6,381,692 versus 6,307,436 instructions. There is no measured parity improvement.
- The live trace selection contains nodes in the missing-function chain but omits the upstream Ghidra candidate sources `0x143A53DB1` and `0x143DEE444` that propose `0x140CD0B5E`. Therefore the current pass cannot decide whether native applied the expected call-return override at those source jumps. Its observed downstream code/reference events are useful state evidence but are not a sufficient test of the candidate-source hypothesis.
- Read the original `SharedReturnAnalysisCmd.java` target creation and `processFunctionJumpReferences()` paths against native `process_jump_to_function()` and `discover_contiguous_targets()`. No specific behavioral mismatch is confirmed by that source comparison yet. The existing native test `CreatesBackwardTargetForStackIndirectJumpEpilogue` already exercises a synthetic stack-indirect epilogue, so copying that same shape into another test would not add useful coverage.
- No tracked source or test files changed in this checkpoint. No build or tests were run.

#### Problems and Resolutions

- The active trace probe omitted the source addresses needed to test the proposed Shared Return edge. This was a probe-selection error. Do not interpret the 11 downstream events as confirmation of the root cause; retain the run only for its final benchmark totals and selected-node state. The next diagnostic must target the candidate source and target pair, or reproduce the exact candidate boundary setup in a small Ghidra/native fixture.

#### Validation

- Read `native-progress.json` at 02:51:42 UTC: status `running`, elapsed 17.9 minutes (rounded from the progress snapshot), phase `analyzer_work`, last message `Shared Return Calls | mapping new code to callback-local jump destinations`, 11 selected-address trace events.
- Compared the shared-return Java source and native port directly. The expected target creation and flow override paths are present in both, but this inspection alone does not establish equivalent decisions for GTA5's candidate edges.
- The previous completed full-profile differential report remains the quantitative baseline. No fresh final summary is available until the active process exits.

#### Performance and Process Reflection

- About 3.7 minutes of wall time passed since the 02:48 checkpoint. This checkpoint was source/report inspection and a progress read; no edit, build, or test time was spent. The active native run has accumulated about 17.9 minutes and 13.44 GiB working set.
- Starting a full-profile trace before verifying that the probe covers upstream candidate sources was inefficient. Future iterations should validate trace addresses against the Ghidra candidate graph before spending another long run; use a narrow matched fixture or analyzer-only pass where possible. No agent delegation, worktree conflict, or duplicate implementation work occurred.

#### Final Outcome

The global mismatch metrics are still unchanged. The investigation has not yet identified a verified root cause or produced a fix; it also identified a concrete limitation in the current probe design, which prevents this run from closing the candidate-source question. The broad parity goal remains active.
### 2026-10-25 02:54 UTC - confirmed the concrete missing-thunk reference mismatch

#### Execution Timeline

- 02:51-02:54 UTC: inspected the per-function dossier for `0x140CD0B5E`, normalized address formatting in the Ghidra trace parser, and extracted the matching Ghidra candidate events.
- At 02:54 UTC the address-scoped full native pass remained active at 1,217,349 ms (20.3 minutes), in the `Stack` analyzer, with a 13.53 GiB working set.

#### Implementation Details

- The dossier [`FUN_140CD0B5E.md`](../build/gta5_default_profile_oracle_20261025_shared_return_callback/differential/functions/FUN_140CD0B5E.md) establishes the exact final mismatch: Ghidra defines `0x140CD0B5E` as a thunk to `0x1441D7E07`; native has decoded the target instruction, no other function owns its address, but its only incoming edge is `0x143DEE444 -> 0x140CD0B5E` as `unconditional_jump`. Native has zero CALL edges to the entry.
- The Ghidra trace has two `Subroutine References` candidate observations for the same entry at 00:35:42 UTC: `COMPUTED_CALL` from `0x143A53DB1` and `UNCONDITIONAL_CALL` from `0x143DEE444`. The trace then reports the target `0x1441D7E07` as a scheduler/import function addition and the thunk entry as a `Subroutine References` function mutation. Per the earlier provenance caveat, the mutation analyzer label alone is not proof of the creation source; the reference-kind difference is direct evidence.
- This makes a concrete next hypothesis: native fails to expose or retain the call-return flow(s) that Ghidra presents to `Subroutine References` for this thunk target. The current live native probe includes the target chain but excludes both upstream source addresses, so this specific hypothesis cannot be verified by that run.
- The existing Shared Return fixture `CreatesBackwardTargetForStackIndirectJumpEpilogue` models one backward jump to a terminal indirect epilogue, but it does not cover the two Ghidra call sources, thunk promotion, and analyzer event ordering in this exact mismatch. No production source changed in this checkpoint.

#### Problems and Resolutions

- The first focused trace parser returned no output because its address keys included a `0x` prefix, unlike the trace's unprefixed values. Normalizing both formats fixed the query; the corrected extraction found the two candidate edges. This was a diagnostic script bug and did not alter source data.
- The current native probe omitted the two exact source addresses. Treat this as a confirmed limitation of this pass, not as a native analyzer result for those source edges.

#### Validation

- Read the existing differential dossier and verified the native incoming-reference table, decoded-instruction status, body-ownership result, and expected Ghidra thunk target.
- Parsed the 268,713,998-byte Ghidra trace in one streaming pass (about 10.2 seconds) and extracted exact candidate event sequence numbers 467715 and 467723; the events identify the two source addresses and call reference kinds.
- At 02:54 UTC the native run is still active; no final summary is available. No tests/build were run because no code changed.

#### Performance and Process Reflection

- About 2.1 minutes of wall time elapsed since the 02:51 checkpoint. This time was spent on dossier/trace inspection and report updates; no edit, build, or test was performed. The full native pass has reached 20.3 minutes and 13.53 GiB RSS.
- The corrected parser took about 10.2 seconds. The earlier no-output parser attempt took about 5.2 seconds; it was a query-format mistake, not a data or product failure.
- The investigation now has one exact, actionable mismatch to reproduce. The next work should target a small matched fixture with both source flow patterns and a thunk destination before another GTA5 run. Do not claim that this hypothesis is confirmed until the fixture demonstrates Ghidra/native divergence.

#### Final Outcome

The broad GTA5 mismatch totals are still unchanged, but `0x140CD0B5E` is now described by concrete reference evidence: Ghidra sees two call references while native's final graph has one jump reference and no function entry. No fix is confirmed yet; the wide parity objective remains active.
### 2026-10-25 03:07 UTC - traced the native Shared Return allocation failure

#### Execution Timeline

- 02:54-02:57 UTC: the address-traced GTA5 pass reached 23:59.595 and failed. The same CLI process remained alive after progress had recorded failure; it was stopped after confirming the terminal failed status.
- 02:57-03:07 UTC: summarized the failed progress record, inspected the Shared Return callback history and candidate immediately before failure, checked post-failure memory, and correlated the selected missing-function dossiers with the Ghidra/native differential traces.

#### Implementation Details

- The pass did not produce `native-summary.json`; its partial progress file is not a completed benchmark. It ended with `Shared Return Calls: bad allocation` at elapsed 1,439,595 ms. It had nevertheless emitted a 611,890,899-byte native differential trace.
- The first `Failed Shared Return Calls` progress event is timestamped 02:41:09.929 UTC. The immediately preceding work item was function-scope backward-target materialization at 46,779 / 49,696; the candidate was `0x14179901C` from source `0x1442AA1EF`. The oracle describes that target as a 21-byte, five-instruction function, so this particular allocation failure was not caused by one unusually large function body.
- Shared Return ran 38 invocations in the aggregate progress record, with 129,618,857 microseconds total duration, 50,134 function additions, and 257,091 emitted events. A later callback resumed after the failed invocation, leaving the final analyzer row labeled `completed` even though the analysis result retained the earlier failure. Progress state currently hides a failed invocation after a later success.
- The failed pass recorded 8,732 function-oracle errors: 8,590 missing functions, 137 body mismatches, one call-fixup mismatch, and four unexpected entries (three attributed to Shared Return and one to Subroutine References). Its partial artifact inventory was 148,599 functions, 6,307,436 instructions, 4,176,454 references, and 24,919 strings. These counts are not comparable to a successful final run; the last completed profile remains the parity baseline.
- The sample chain is now documented by two dossiers: [`FUN_1441D7E07.md`](../build/gta5_default_profile_oracle_20261025_shared_return_callback/differential/functions/FUN_1441D7E07.md) and [`FUN_140CD0B5E.md`](../build/gta5_default_profile_oracle_20261025_shared_return_callback/differential/functions/FUN_140CD0B5E.md). Both entries are decoded and unowned in native, but absent as functions; the Ghidra trace records CALL candidates through the chain. Native's final graph contains only jump references for these edges.
- A post-failure memory sample showed 6.03 GiB free while the failed process still held 8.68 GiB, with 15.14 GB peak working set; after terminating that process, free RAM was 13.37 GiB. This is consistent with memory pressure but does not prove host-wide exhaustion at the exact allocation point. No source or test files changed.

#### Problems and Resolutions

- The long pass failed inside a large Shared Return callback and did not produce a summary. It is not a usable correctness result. The process had progressed through the remaining analyzer stages, but its accumulated analyzer error made the run unsuccessful.
- The 02:41 invocation failure was followed by retries and later successful callbacks. The aggregate analyzer row therefore reports `completed` while the global analysis records an error. This is an observability defect to address before treating per-analyzer final state as authoritative.
- A streaming oracle-owner diagnostic was mistakenly piped into `python -` and waited 51.9 seconds without reading file data; the process was stopped. A separate `Get-Content | Select-Object -Skip` on the 2.5-million-line oracle also exceeded its 10-second command window and was stopped. Replacing these with `rg` context extraction avoided loading or line-walking the entire file. One attempted `rg` query had PowerShell quoting that split its pattern; corrected queries succeeded.
- The previous trace filter still omitted the upstream candidate sources `0x143A53DB1` and `0x143DEE444`. The current native trace has no candidate proposal for `0x140CD0B5E`; its 11 address events show decoded code/reference changes only. The pass therefore did not test the expected source-side flow overrides.

#### Validation

- Read `native-progress.json` with a bounded Python summary: status `failed`; elapsed 1,439,595 ms; 8,733 errors total (8,732 oracle discrepancies plus one analyzer allocation failure); no summary file.
- Reconstructed the first Shared Return failure window from progress history. It failed while materializing the 46,779th deferred target of a 49,696-target batch, then resumed later callbacks. The CLI process was still alive after the failure and was stopped; the associated shell session subsequently exited with code 1.
- Extracted Ghidra candidate events for the chain: sources `0x143A53DB1` and `0x143DEE444` are recorded as `COMPUTED_CALL` and `UNCONDITIONAL_CALL` to `0x140CD0B5E`; `0x1441D7E0A` points to `0x143B3D20D` as a call candidate; `0x143B3D211` points to `0x143149C60`; and `0x143149C73` points to `0x140001432`. The native trace contains no corresponding candidate decision for these missing entries.
- No tests or builds were run because no source behavior changed. The existing small Shared Return tests include inter-function gap and indirect-epilogue cases, but they do not reproduce this full decoded tail-jump chain or the failed large-batch allocation.

#### Performance and Process Reflection

- About 13 minutes elapsed from the previous report checkpoint to this update. Approximately 3.7 minutes were the remainder of the already-running GTA5 pass; about 9 minutes were failure analysis and source/trace inspection. No edit, build, or test duration was incurred.
- The native pass itself consumed 23:59.595 and peaked at 15.14 GB working set. The selected trace produced a 612 MB JSONL file; trace generation therefore has material disk cost even though it was address-filtered. No Ghidra GTA5 rerun, full test suite, agent delegation, or worktree switch occurred.
- The trace-selection mistake and two slow oracle-reading approaches cost time without advancing parity. The next experiment should use the already identified missing chain in a small paired fixture, include the actual CALL/JMP source addresses in its assertions, and separately stress the Shared Return callback in bounded test batches before another GTA5 run.

#### Final Outcome

The current pass is failed and supplies no new valid parity score. It identifies a repeatable resource-risk point in large Shared Return target materialization, an aggregate progress-state bug that masks earlier invocation failures, and an address chain where Ghidra records CALL candidates while native leaves JMP edges. No parity fix is verified; the complete-default-profile objective remains active.

### 2026-10-25 03:09 UTC - consolidated progress and analyzer timings

#### Execution Timeline

- 03:07-03:10 UTC: extracted a compact analyzer timing/entity-delta table from the failed run's progress JSON and inspected the existing native Shared Return fixture and implementation near its contiguous-target scan.

#### Implementation Details

- No production implementation changed. The compact table confirms that this failed pass performed substantial work but cannot be counted as parity progress: `Disassemble Entry Points` accumulated 285.09 callback seconds and decoded 6,187,555 instructions; `Constant Propagation` accumulated 265.61 seconds and added 520,198 references; `Shared Return Calls` accumulated 129.62 seconds and proposed 50,134 function candidates; `Reference` accumulated 94.58 seconds and added 15,876 strings and 25,727 data items. These are per-analyzer accumulated callback timings, not mutually exclusive wall-clock phases.
- Existing small coverage includes `CreatesBackwardTargetForStackIndirectJumpEpilogue`, which models the terminal stack-indirect JMP, but does not reproduce the multi-step Ghidra call-reference chain documented in the prior checkpoint. The chain remains a hypothesis target, not a confirmed fix opportunity.

#### Problems and Resolutions

- The full native run still fails in `Shared Return Calls` and has no final summary. Its partial analyzer deltas are useful for identifying where work occurred, but not for comparing final function/string counts with Ghidra.
- The investigation is not yet producing corrected output. To avoid repeating the unproductive full-run loop, next validation should first create a small matched fixture that includes the observed multi-step JMP/call-reference chain, inspect Ghidra's result through the repository wrapper, then assert the same expected function/reference outcomes in the focused native analyzer test.

#### Validation

- Read the existing failed-run `native-progress.json` with `build/print_failed_analyzer_deltas.py`; the displayed top 15 analyzers are sorted by accumulated callback time and include their invocation counts and entity deltas.
- Inspected `CreatesBackwardTargetForStackIndirectJumpEpilogue` and the native `discover_contiguous_targets` scan. No build or test was run because no behavior was changed.

#### Performance and Process Reflection

- This checkpoint took about 2 minutes 20 seconds after the prior report update: approximately 1 minute to summarize the progress JSON and 1 minute 20 seconds to inspect the implementation and fixture. No build/test wait, source edit, full analysis, agent delegation, or worktree conflict occurred.
- The compact table gives concrete stage costs without requiring another 24-minute run. The earlier full run remains expensive, failed, and cannot establish a parity delta. For similar diagnostics, extract bounded summaries from the progress artifact before launching another full analysis.

#### Final Outcome

The task has measurable diagnostic progress but no verified reduction in oracle mismatches. The parity baseline remains 8,487 function-level differential rows (8,460 functions missing natively) and 285 string mismatches from the previous successful run. The failed pass's partial entities and analyzer timings are not replacement scores. The all-default-profile mismatch objective remains active.

### 2026-10-25 03:11 UTC - checked the exact Java Shared Return conditions

#### Execution Timeline

- 03:10-03:11 UTC: read the original Ghidra `SharedReturnAnalysisCmd` and `SharedReturnJumpAnalyzer` source around changed-code callbacks, jump-scan ranges, boundary lookup, and function creation.

#### Implementation Details

- Ghidra's contiguous scan forms a range above and below each selected function; it collects reference sources in that range, filters to one unconditional jump flow, then creates a target only when it crosses the cached neighboring function boundary. Function creation is queued through `AutoAnalysisManager.createFunction` after Ghidra checks for possible fallthrough.
- Ghidra's instruction callback first gathers jumps whose destinations are already functions, then delegates those destinations into the shared-return command. This ordering means a newly discovered target can cause a later callback and call-return override; the native fixture must model this callback/queue sequence instead of asserting only the final jump-chain shape.
- No root cause or implementation correction has been confirmed. The previously identified GTA5 chain is still the next small differential fixture candidate.

#### Validation

- Source inspection only; no build or tests run. Original sources read: `SharedReturnAnalysisCmd.java` and `SharedReturnJumpAnalyzer.java` under `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/{cmd/analysis,plugin/core/function}`.

#### Performance and Process Reflection

- This source comparison took about 1 minute 10 seconds. No long-running analysis was repeated. The next experiment should encode the callback ordering explicitly in a paired PE fixture, which will make a failed hypothesis inexpensive to discard.

#### Final Outcome

Ghidra's exact behavior for the Shared Return candidate scan and callback handoff is now documented, but native parity is unmodified. The full-profile mismatch baseline remains unchanged; do not treat source inspection as a fix.

### 2026-10-25 03:28 UTC - rechecked profile counts and completed a matched small-profile pass

#### Task Statement

Continue reducing the GTA5 oracle mismatches for the complete selected default analyzer profile. Use matched analyzer behavior, compare every supported entity family, add focused fixture coverage before behavioral fixes, and keep the previous long-run failures and profile assumptions explicit rather than treating partial runs as parity results.

#### Execution Timeline

- 03:11-03:21 UTC (approximate): generated a fresh Ghidra oracle for the current selected profile on the 3 KB Shared Return PE fixture, then ran the native CLI against the same executable and the resulting function/string oracles.
- 03:21-03:28 UTC: inspected the analyzer selection summary, both native constant-reference modules, and original Ghidra `ConstantPropagationAnalyzer` / `X86Analyzer` sources to audit the apparent 22-versus-23 analyzer count.
- 03:28 UTC: corrected the interim conclusion that the GTA5 baseline was necessarily invalid based on that raw count alone.

#### Implementation Details

- No production source, test, configuration, or fixture behavior changed in this checkpoint.
- The fresh small executable is [`test_shared_return_thunk_interleaved_body.exe`](../services/analyzers/shared_return_calls/tests/data/test_shared_return_thunk_interleaved_body.exe). The selected native profile and Ghidra oracle reported the same 6 function entries. The function differential report has 0 mismatches. The string differential report has 0 mismatches for the 5 analyzer-added strings; the Ghidra final string inventory also contains import/baseline rows that the analyzer-output comparator excludes.
- The raw profile-count concern remains unresolved semantically. Installed Ghidra reports 22 enabled analyzers and one unavailable request (`Constant Propagation`), while the native CLI reports 23 selected descriptor rows. Source inspection confirms Ghidra's `X86Analyzer` extends `ConstantPropagationAnalyzer` and names its concrete x86 analyzer `x86 Constant Reference Analyzer`; the native project exposes the propagation and x86-specific passes separately. Therefore 22-versus-23 is not by itself proof of a mismatched profile. The earlier claim that this alone invalidated the GTA5 score is withdrawn. A precise behavior-to-descriptor mapping is still required before calling the comparison fully matched.
- The last completed GTA5 score remains un-improved: 157,185 Ghidra functions versus 148,726 native; 8,487 differential function rows (8,460 Ghidra-only, 19 body/instruction, 6 thunk, 1 call-fixup, and 1 native-only); 24,972 versus 24,919 strings with 285 detailed string rows; and 6,381,692 versus 6,307,436 instructions. The later 23:59.595 native pass failed in Shared Return Calls and produced no final summary, so its partial inventory is not a new score.
- The native `Constant Propagation` analyzer is implemented in [`constant_propagation.cppm`](../services/analyzers/constant_propagation/src/constant_propagation.cppm), while the x86-specific native pass is [`x86_constant_reference.cppm`](../services/analyzers/x86_constant_reference/src/x86_constant_reference.cppm). The original inheritance was checked in `GHIDRA_SOURCE_DIR/Ghidra/Processors/x86/src/main/java/ghidra/app/plugin/core/analysis/X86Analyzer.java`; no equivalence claim is made from inheritance alone.

#### Problems and Resolutions

- An initial analyzer-filtered `build.bat analyzer --test` invocation ran the selected CTest executables but the supplied colon-separated GoogleTest filter matched zero cases. This was caught by checking `LastTest.log`; it is not counted as successful test coverage. Three relevant Shared Return cases were then run with exact GoogleTest filters and passed.
- A Ghidra fixture invocation with `--differential-trace` failed in about 7.5 seconds because the installed Ghidra runtime lacks `AnalyzerTelemetry.configureDifferentialTrace`. Retrying without optional differential tracing completed; normal oracle artifacts were still produced.
- Two ad hoc PowerShell/Python profile comparison snippets failed due PowerShell quoting/regex parsing (<5 seconds combined). A checked-in-tree ignored helper under `build/compare_profile_selection.py` avoided the quoting issue and produced the 22-versus-23 listing. These failures were diagnostic tooling errors, not analyzer failures.
- The analyzer-count interpretation was too literal. Original Ghidra inheritance means a name count cannot establish whether a split native implementation adds an extra behavior. The report now treats the old GTA5 score as the last completed comparison, pending a behavioral mapping audit, rather than declaring it invalid solely from the count.

#### Validation

- Ghidra small-profile run: `scripts\\run_ghidra_python.bat tests\\ghidra_analysis_oracle\\data\\run_ghidra.py @build\\shared_return_focus\\full_default\\ghidra-arguments.txt`; completed on the fixture, 6 functions, 8 instructions, 5 analyzer-added strings, 7 data additions, and 4 persisted reference additions. Installed Ghidra reports 22 enabled and one unavailable requested name.
- Native small-profile run: `build\\analyzer_cli.exe --exe services\\analyzers\\shared_return_calls\\tests\\data\\test_shared_return_thunk_interleaved_body.exe --config services\\analyzers\\tests\\cli\\gta5_default_without_aif.json --oracle build\\shared_return_focus\\full_default\\ghidra\\functions.json --strings-oracle build\\shared_return_focus\\full_default\\ghidra\\strings.json --differential-report build\\shared_return_focus\\full_default\\native-diff --strings-differential-report build\\shared_return_focus\\full_default\\strings-diff --progress-json build\\shared_return_focus\\full_default\\native-progress.json --summary-json build\\shared_return_focus\\full_default\\native-summary.json --no-dashboard`; completed in 2.058 seconds, 6 functions, 0 function mismatches, and 0 analyzer-added string mismatches.
- Exact focused Shared Return cases passed via `ctest --test-dir build -R "^analyzer_shared_return_calls_tests$" --output-on-failure` with `GTEST_FILTER=*ResolvesThunkTargetDuringRepairMatchesGhidraBodyOwnership` and `GTEST_FILTER=*DiscoversBackwardJumpFromPreviousFunctionBody`; the wrapper's wildcard case `*CreatesBackwardTargetForStackIndirectJumpEpilogue` also passed. Each exact CTest invocation took under 0.3 seconds; the wrapper invocation took about 3.8 seconds.
- No GTA5 rerun, full backend suite, or build was performed in this checkpoint. No implementation change was available to validate.

#### Performance and Process Reflection

- About 17 minutes elapsed since the 03:11 UTC report checkpoint (estimated from command/result timestamps). Approximately 2 minutes were the Ghidra small-fixture run, seconds for the native fixture and focused tests, and the remainder was profile/source audit and report maintenance. No source editing, build, agent delegation, or worktree conflict occurred.
- The small fixture provides fast evidence for function/string behavior but not whole-GTA parity. The 24-minute Shared Return failure is still the largest recent validation cost and did not yield a final score. Avoid spending another GTA-scale run until the candidate-chain hypothesis and profile mapping are explicitly testable on a small fixture.
- The progress metric is clear: no GTA5 mismatch reduction is verified yet. The main useful change in this checkpoint is preventing a raw analyzer-name count from being mistaken for evidence that the old oracle is invalid; next work must establish the split-module mapping and reproduce the exact missing Shared Return call chain before another large pass.

#### Final Outcome

The selected native profile passes the fresh small fixture's function and analyzer-added string comparisons, and the focused Shared Return tests pass. GTA5 remains at the last completed score of 8,487 function-level rows and 285 detailed string rows; no reduction is confirmed. The latest long native run failed before a final summary. Profile semantic mapping and the Shared Return call-chain mismatch remain open, and the full-default GTA5 parity goal is still active.

### 2026-10-25 03:40 UTC - identified the exact GTA5 indirect tail-jump pattern

#### Task Statement

Continue the active GTA5 default-profile parity investigation. Inspect the concrete mismatching functions, use original Ghidra behavior and runtime evidence to narrow the cause, and prefer a small reproducible fixture over another expensive full analysis.

#### Execution Timeline

- 03:28-03:32 UTC: read the Ghidra function dossiers for `0x140CD0B5E`, `0x1441D7E07`, `0x143DEE441`, and `0x143B3D20D`, then compared the observed candidate addresses against the existing native indirect-stack-jump fixture.
- 03:32-03:34 UTC: used `llvm-objdump` on two 0x50-byte windows in GTA5.exe to decode the exact instructions at the recorded candidate sources.
- 03:34-03:36 UTC: inspected Ghidra `SharedReturnAnalysisCmd` and `FunctionAnalyzer` around the call-return override and function-candidate handoff.
- 03:36-03:38 UTC: attempted an import-only PyGhidra diagnostic to inspect instructions directly; stopped it after approximately 90 seconds without output. The disassembler command had already supplied the needed bytes.
- 03:38-03:40 UTC: checked available Tempo data and recorded that a query for backend spans longer than 20 minutes in the failed-run window returned no matching trace.

#### Implementation Details

- No production source, test, or fixture changed.
- `llvm-objdump -d --x86-asm-syntax=intel --start-address=0x143A53D90 --stop-address=0x143A53DE0 GTA5.exe` decoded the computed-jump source as `0x143A53DB1: jmp qword ptr [rsp-0x8]`. The preceding instructions save RBP, load target `0x140CD0B5E` into RBP, exchange RBP with `[RSP]`, and restore RSP. The second window confirms `0x143DEE444: jmp 0x140CD0B5E`.
- Ghidra's reports show `0x140CD0B5E` is itself `jmp 0x1441D7E07`; the latter target begins `mov rax,[rbx]` and then jumps to `0x143B3D20D`. Ghidra's trace records `0x1441D7E07` added immediately before `0x140CD0B5E` added as a thunk. It also records `Subroutine References` candidates from `0x143A53DB1` (`COMPUTED_CALL`) and `0x143DEE444` (`UNCONDITIONAL_CALL`).
- The original Ghidra command sets `CALL_RETURN` on a jump source only after its destination is an existing function. `FunctionAnalyzer` then consumes the effective call flow and schedules the call target. This explains the dependency order that must be reproduced, but it does not yet explain which analyzer first materialized `0x1441D7E07`.
- Existing [`test_indirect_stack_xchg_jump.asm`](../services/analyzers/constant_propagation/tests/data/test_indirect_stack_xchg_jump.asm) reproduces the RBP/XCHG/RSP/indirect-JMP value flow, and its native regression explicitly creates the final destination function first and disables the contiguous-only Shared Return option. Therefore it does not cover GTA5's missing-function discovery order. Do not treat this existing fixture as proof that the full GTA5 chain is fixed.

#### Problems and Resolutions

- The first diagnosis pointed broadly at constant propagation because Ghidra reports a computed call from an indirect stack jump. The actual opcode sequence is already represented by a focused native fixture, so repeating a constant-propagation-only fix would be premature. The missing coverage is the unseeded target and the order in which the final jump target, wrapper thunk, and call-return override are discovered.
- The direct Ghidra import-only script exceeded 90 seconds without emitting decoded output and was interrupted. This was a diagnostic setup/time-cost failure, not an analyzer failure. `llvm-objdump` returned the same address-local byte evidence in under one second, so the temporary script was removed.
- A Tempo query against `resource.service.name = "recode-backend"` for spans longer than 20 minutes from 02:00-03:00 UTC returned no traces. This does not show that the local CLI run had no telemetry; it means Grafana supplied no matching trace for this particular query/window.

#### Validation

- Decoded both GTA5 address windows with LLVM `objdump`; exact instructions are captured above. No full program analysis was run.
- Read the original Ghidra `SharedReturnAnalysisCmd.java` and `FunctionAnalyzer.java` around `getJumpRefsToFunction()`, `SetFlowOverrideCmd(CALL_RETURN)`, and call-reference candidate collection.
- Inspected the existing constant-propagation native fixture and its assertions; no test/build was run in this checkpoint.
- Started `scripts\\run_ghidra_python.bat build\\probe_gta5_jump_chain.py`; interrupted after three 30-second waits (about 90 seconds) with exit code 1 and no output. Removed the temporary probe script afterward.
- Searched Tempo datasource `tempo` with `{ resource.service.name = "recode-backend" && duration > 20m }` for `2026-10-25T02:00:00Z` through `2026-10-25T03:00:00Z`; zero matching traces.

#### Performance and Process Reflection

- About 12 minutes elapsed after the 03:28 checkpoint. Approximately 2 minutes were dossier/source inspection, under one second for `llvm-objdump`, about 90 seconds for the failed PyGhidra probe, and the balance for targeted trace/profile queries and report work. No build or test execution occurred.
- The temporary Ghidra import was an inefficient route because it started a project for a single address-local decoding question. Directly disassembling the PE range with LLVM was substantially faster. Further investigation should use the existing native fixture to vary only target seeding and analyzer ordering, then run the narrow Ghidra oracle script on that fixture.
- There is still no measured GTA5 mismatch reduction. The exact instruction chain is now known, and the next testable question is why Ghidra materializes `0x1441D7E07` before native does; another full GTA5 pass should wait for a fixture that distinguishes the possible discovery paths.

#### Final Outcome

The GTA5 Shared Return mismatch is now grounded in the exact indirect `JMP [RSP-8]` and direct jump chain, and Ghidra's call-return/function-creation order is confirmed from source. Native already has a fixture for the stack value propagation, but not for late discovery of the destination function and thunk. No implementation fix is verified; the last completed GTA5 mismatch score remains unchanged and the complete-default-profile goal stays active.

### 2026-10-25 03:54 UTC - fixed batched external-entry body carving on a small fixture

#### Execution Timeline

- 03:48-03:49 UTC: inspected the native `Disassemble Entry Points` external-entry promotion loop, the analyzer test harness, and Ghidra's `EntryPointAnalyzer.doDisassembly()` / `CreateFunctionCmd` implementation.
- 03:49-03:51 UTC: added a small MASM PE fixture with adjacent exported entries, built it, and ran the new regression against the pre-fix implementation.
- 03:51-03:52 UTC: changed native candidate processing to snapshot all currently unowned decoded entries before creating any of them; updated module and port documentation.
- 03:52 UTC: reran the exact regression and all tests in the `disassemble_entry_points` CTest target; both passed.
- 03:52-03:53 UTC: built and ran the analyzer CLI. The first comparison accidentally paired the new executable with the older xchg executable's oracle; it was discarded as invalid. Re-ran the xchg executable against its matching saved Ghidra oracle.
- 03:53-03:54 UTC: inspected the matched function/string reports and streamed the previous completed GTA5 native trace to determine whether this specific entry-point rejection occurred there.

#### Implementation Details

- Native `DisassembleEntryPointsAnalyzer` previously checked `function_containing(entry)` and immediately called `create_function(entry)` inside one loop. If an earlier export's fall-through body temporarily covered a later export, the later export was rejected before Ghidra's overlap-carving behavior could run.
- Ghidra's original sources `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java` and `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java` show that the analyzer collects the whole `functionEntries` address set before applying one `CreateFunctionCmd`. The command then creates candidates in address order and calls `subtractBodyFromExisting()` for each. Native now uses the same two-pass eligibility/creation shape, allowing later batch members to carve their bytes from an earlier candidate's body. The native change is in [`disassemble_entry_points.cppm`](../services/analyzers/disassemble_entry_points/src/disassemble_entry_points.cppm).
- Added [`test_external_entry_boundary.asm`](../services/analyzers/disassemble_entry_points/tests/data/test_external_entry_boundary.asm), a minimal PE with two adjacent exported code entries, and the regression `CreatesAdjacentExternalEntriesFromOneCandidateSnapshot` in [`disassemble_entry_points_tests.cppm`](../services/analyzers/disassemble_entry_points/tests/disassemble_entry_points_tests.cppm). Before the source change it failed because the later export had no function; after the change both entries exist and the earlier body no longer owns the later entry.
- Updated the analyzer [README](../services/analyzers/disassemble_entry_points/README.md), [test README](../services/analyzers/disassemble_entry_points/tests/README.md), fixture README, and [`GHIDRA_PORT.md`](../services/analyzers/disassemble_entry_points/GHIDRA_PORT.md) with the two-pass contract and regression navigation.
- The matching xchg fixture now agrees with its saved full-profile Ghidra oracle: `4/4` function entries, `0` function discrepancies, `1/1` exact analyzer-output string pass, and `0` analyzer-output string mismatches. Its separate final-inventory baseline counter still reports 9 pre-existing row differences; these are not analyzer-added string mismatches.
- This fix is **not yet a GTA5 parity improvement**. The previous completed GTA5 trace has 3,107 `Disassemble Entry Points` function-creation requests and 85,231 placeholder-body rebuild decisions, but zero `external_entry_is_owned_by_another_function_body` rejections. Thus a new 23-minute GTA5 run would not be justified solely to validate this defect; the total GTA5 differential remains unchanged.
- The xchg fixture reproduces one of the two body-boundary rows found by the full-profile comparison (`0x140001001` / `0x140001015`): native previously reported 3 functions versus Ghidra's 4, with 2 function discrepancies. After the fix it reports 4 versus 4 and zero function discrepancies.
- Corrected an earlier PDATA conclusion for the GTA5 call chain. The first parser checked only whether a target equaled a runtime-function begin address, so its вЂњnot in PDATAвЂќ result for interior addresses was overclaimed. The containment-aware `build/probe_gta5_pdata.py` confirms `0x140CD0B5E` lies inside the row `[0x140CD0B38,0x140CD0B6B)`, although it is not the row entry; `0x1441D7E07`, `0x143B3D20D`, and `0x143DEE441` have no containing row in that probe. The native trace has a provider placeholder at `0x140CD0B38` whose final body excludes `0x140CD0B5E`. This makes the surrounding unwind row relevant evidence, not a confirmed cause.

#### Problems and Resolutions

- The first post-fix CLI invocation used the new PE with `xchg_full_default/ghidra/functions.json` and `strings.json`, which belong to a different executable. It reported 10 string mismatches and was explicitly discarded. The correctly paired xchg rerun completed in 1.47 seconds and supplies the valid comparison above.
- A one-line PowerShell-to-Python pipe query lost the quoted Python dictionary keys and failed in under one second. A PowerShell streaming `Select-String` aggregation replaced it and completed the GTA5 trace query in 29.2 seconds.
- The `analyzer_cli --start` build performed a much broader build than anticipated because the preserved build tree was stale: CMake reconfiguration plus 67 remaining target steps took about 72.5 seconds. No code/build failure occurred. Subsequent CLI validation reused that build.

#### Validation

- Fixture build: `cmd /c build.bat` from `services/analyzers/disassemble_entry_points/tests/data`; passed in 2.05 seconds. MSVC emitted `LNK4216` because the fixture intentionally exports the PE entry point `fixture_entry`.
- Red-phase test: `cmd /c build.bat disassemble_entry_points --test --gtest_filter=*CreatesAdjacentExternalEntriesFromOneCandidateSnapshot`; failed as expected before the implementation change in 15.78 seconds. The assertion identified the missing `later_entry` function.
- Green-phase regression: same command after the fix; passed in 20.33 seconds (build plus CTest, selected case passed in 0.36 seconds).
- Complete focused target: `cmd /c build.bat disassemble_entry_points --test`; passed all tests registered in `analyzer_disassemble_entry_points_tests` in 6.04 seconds (CTest runtime 0.93 seconds).
- Valid matched differential command: `build\\analyzer_cli.exe --exe services\\analyzers\\constant_propagation\\tests\\data\\test_indirect_stack_xchg_jump.exe --config services\\analyzers\\tests\\cli\\gta5_default_without_aif.json --oracle build\\shared_return_focus\\xchg_full_default\\ghidra\\functions.json --strings-oracle build\\shared_return_focus\\xchg_full_default\\ghidra\\strings.json --differential-report build\\shared_return_focus\\xchg_full_default\\native-diff-after-batch-fix --strings-differential-report build\\shared_return_focus\\xchg_full_default\\strings-diff-after-batch-fix --progress-json build\\shared_return_focus\\xchg_full_default\\native-progress-after-batch-fix.json --summary-json build\\shared_return_focus\\xchg_full_default\\native-summary-after-batch-fix.json --no-dashboard --no-telemetry`; completed in 1.47 seconds, functions `4/4`, function diffs `0`, analyzer-output string diffs `0`.
- GTA5 trace query: streamed `build/gta5_default_profile_oracle_20261025_shared_return_callback/differential/native-trace.jsonl`; no external-entry-owned rejection reason occurred in that prior completed pass. No GTA5 rerun was made because this fix does not match the observed GTA5 failure path.
- The full-profile GTA5 baseline is still `8,487` function differential rows and `285` analyzer-output string differences. This small fixture fix must not be presented as a change to those totals.

#### Performance and Process Reflection

- About 6 minutes of wall time elapsed during this checkpoint (03:48-03:54 UTC estimate). The 03:40 report checkpoint was about 14 minutes earlier, but part of that interval preceded the current work segment.
- Measured commands: fixture build 2.05 s; red-phase build/test 15.78 s; green-phase build/test 20.33 s; full focused target 6.04 s; broad CLI build/launch 72.5 s; invalid cross-fixture CLI run included in that 72.5 s build/launch; valid matched CLI run 1.47 s; GTA5 trace aggregation 29.2 s. One malformed helper query failed in <1 s. Source inspection, artifact review, and report editing made up the remaining approximately 4 minutes.
- The red/green fixture avoided a GTA5 run while proving a real Ghidra/native behavior difference. The prior trace then showed this exact issue is absent from the last GTA5 run, so a large validation pass would have added little information. The broad CLI rebuild was the main avoidable wait; for future checks, keep a current `analyzer_cli` target and run fixtures through it directly after focused library/test builds.
- No subagents, worktree conflicts, or concurrent edits occurred. Existing unrelated dirty files were left untouched.

#### Final Outcome

The entry-point candidate batching defect is reproduced, fixed, documented, and covered by a regression that fails before and passes after the source change. The matched small full-profile xchg comparison now has zero function and analyzer-output string discrepancies. GTA5 parity is not yet improved: its last valid score remains 8,487 function rows and 285 analyzer-output string rows, and this specific defect did not appear in its prior native trace. Next work should target the large missing-call chain using the saved address-specific Shared Return trace and a local matched fixture, before another GTA5-scale run.

### 2026-10-25 04:02 UTC - refreshed the GTA5 score and confirmed the latest run failed

#### Execution Timeline

- 04:00-04:02 UTC: checked the newest successful GTA5 summary and differential metadata, then inspected the later failed run's progress JSON. No newer completed GTA5 score was present.
- 04:02 UTC: verified that the native and installed Ghidra AMD64 Windows Function Start Search pattern and constraint files are textually identical; no Function Start Search change was made.
- 04:03-04:05 UTC: checked Grafana Tempo and Loki for the failed CLI run. Tempo returned no matching analyzer CLI trace; the sampled Loki activity in the interval belonged to a separate GZF migration operation.

#### Implementation Details

- No production code, fixture, or test changed in this checkpoint.
- The latest complete full-profile run still reports `148,726` native functions against `157,185` Ghidra functions. Its differential report lists `8,487` discrepant function rows; the oracle summary separately records `8,460` missing functions and `19` body-range mismatches. The same summary reports one call-fixup mismatch. These are distinct report counters and should not be arithmetically conflated into a single total.
- String inventory is `24,919` native rows against `24,972` Ghidra rows. Analyzer-output comparison reports `285` mismatches: Reference `182`, ASCII Strings `78`, Data Reference `7`, and `18` with no matching native event. The final-inventory baseline has a separate `436` mismatches and the literal comparison reports `721`; these counters measure different comparison layers and are not the analyzer-output mismatch total.
- The latest subsequent GTA5 run has no final summary: progress status is `failed` at `2026-10-25T02:57:46.747Z`, after `1,439,595 ms` (about 24 minutes), with stage message `Shared Return Calls: bad allocation`. The recorded error array contains `8,733` entries, most being real-time oracle reports that expected functions had not yet been discovered. The preceding progress event says analyzer stages were complete and result collection was underway. This identifies the failure point but does not yet establish whether the allocation failure is caused by Shared Return's working set, accumulated diagnostics/history, or another memory consumer.
- The failure is caught by `AnalyzerManager` as an exception from a `Shared Return Calls` invocation; the saved analyzer progress still shows 38 completed invocations, consistent with other callbacks having succeeded. The progress JSON retains 1,612 progress events, 244 function-event records, and 11 recent trace events. This narrows the failure to one callback but does not identify the allocation site.
- Grafana Tempo search for `{ resource.service.name = "recode-backend" && span.name = "analysis.analyzer_cli.benchmark" }` in `2026-10-25T02:25:00Z`вЂ“`03:05:00Z` returned no traces. Loki had 7 streams / 76,334 indexed entries / about 92 MB in that interval, but a `Shared Return Calls` line filter returned none; the newest unfiltered sample was for a separate GZF migration operation. Grafana therefore supplies no correlated failure stack for this run.
- The local adjacent-entry fixture fix remains valid, but its specific rejection reason was absent from the last completed GTA5 trace. Therefore it has not reduced the GTA5 differential score.

#### Problems and Resolutions

- Several summary fields describe different units (discrepant function rows, exact functions, missing entries, analyzer-output string mismatches, and final-inventory baseline mismatches). Reporting them as one additive count would be misleading; this checkpoint preserves each named counter separately.
- The later full GTA5 attempt failed before emitting a final comparison, so it cannot replace the prior successful score. The failure is recorded as a run failure, not as a regression in differential correctness.
- The Loki stream was broad and dominated by unrelated migration telemetry, while Tempo had no matching benchmark span. This is an observability coverage gap for the standalone CLI run, not evidence that Shared Return emitted no local progress.
- No cause is claimed for `bad allocation`. The next investigation should inspect Shared Return's allocation sizes and the growth of in-memory oracle diagnostics/result collection, then reproduce the suspected growth on a bounded fixture or instrumented targeted run before another GTA5 run.

#### Validation

- Read-only extraction from `build/gta5_default_profile_oracle_20261025_shared_return_callback/summary.json`: completed run, function/string counters, mismatch breakdowns, and timestamps.
- Read-only extraction from `build/gta5_default_profile_oracle_20261025_shared_return_trace/native-progress.json`: failed stage, elapsed time, recorded errors, and last progress event.
- Rechecked the installed Ghidra and native Function Start Search pattern/constraint resources; text contents match. No build or tests were run in this checkpoint.
- Grafana `search_tempo_traces` and `query_loki_logs` for the failed run's UTC interval; no correlated analyzer CLI trace or matching Shared Return log was returned.

#### Performance and Process Reflection

- Approximately 5 minutes of wall time elapsed for this checkpoint, including the Grafana queries. Read-only summary/progress extraction took roughly 15 seconds; Tempo and Loki queries took under 3 seconds combined; the remainder was spent reconciling counter units, checking analyzer exception handling, and updating this report.
- No build or test was appropriate because this checkpoint changed no code. Re-reading the entire summary through generic JSON serialization produced excessive output once; subsequent queries selected only scalar fields. Continue using focused JSON field extraction and do not print the nested differential dossiers.
- No parallel-agent or worktree conflicts occurred.

#### Final Outcome

The current global score is now stated from the saved artifacts with separate, non-overlapping counter meanings. No GTA5 mismatch reduction has been verified. The latest full run failed in Shared Return Calls during result collection after about 24 minutes, so diagnosing that allocation failure and reducing the known differential remain active work.

### 2026-10-25 04:10-04:22 UTC - traced a concrete missing thunk and tightened the next diagnostic

#### Execution Timeline

- 04:10-04:17 UTC (estimated): reviewed the saved GTA5 Ghidra and native traces around `0x140CD3CB5` / `0x142F8D3F8`, and compared Ghidra's `FunctionAnalyzer`, `CreateThunkAnalyzer`, `CreateFunctionCmd`, `EntryPointAnalyzer`, and shared-return logic with the native implementation.
- 04:10-04:17 UTC (estimated): a PyGhidra probe intended to inspect one GTA5 string entered a whole-program selected-analyzer pass. It was stopped after about seven minutes because it did not provide evidence for the primary missing-function problem and had not produced its output file.
- 04:18-04:20 UTC (estimated): streamed the complete native differential trace against the filtered Ghidra event set. The scan completed in 22.7 seconds and counted candidate decisions without retaining the trace in memory.
- 04:20-04:22 UTC (estimated): confirmed the exact 8,460 missing-entry dossier count with `rg`, inspected the `0x140CD3CB5` dossier and existing CALL_RETURN fixture, and stopped a per-file Python summary after it yielded no output for about a minute.

#### Implementation Details

- No production source or test files changed during this checkpoint. The existing `build/` diagnostic artifacts and temporary scripts are ignored build output.
- The last completed full-profile GTA5 comparison remains unchanged: 157,185 Ghidra functions versus 148,726 native functions, 8,460 oracle entries missing natively, 19 body-range mismatches, one call-fixup mismatch, and 8,487 discrepant function rows. Strings remain 24,972 Ghidra versus 24,919 native, with 285 analyzer-output mismatches (Reference 182, ASCII Strings 78, Data Reference 7, and 18 without a matching native event). No GTA5 analysis was rerun.
- The filtered Ghidra trace has 8,345 function mutation events and 31,401 candidate events; 8,337 unique addresses have an `added` mutation in that trace. Its mutation events include 7,185 Subroutine References rows (7,183 unique addresses) and 1,154 `ghidra_scheduler_or_import` rows. This trace's target filter is not a final-state missing-function list: at least one sampled address, `0x1413C6598`, is present in both final native and Ghidra state. Therefore these counts describe traced event coverage, not the final mismatch root-cause distribution.
- The successful native trace has 946,085 function mutations, 437,377 candidate decisions, and 304 analyzer enter/exit pairs. Only four addresses from that filtered Ghidra added-address set appear in native candidate events. This is a useful signal that many Ghidra additions do not correspond to a recorded native creation attempt, but the trace filter's real-time semantics and the matched final state must be accounted for before treating it as a final mismatch count.
- The concrete missing entry at `0x140CD3CB5` is expected as Ghidra thunk `thunk_FUN_143abce66`, with body `[0x140CD3CB5-0x140CD3CB9]`. Native has a decoded instruction there, but that byte range is still owned by native function `0x142F8D3F8`. Its only final incoming native reference is an unconditional jump from `0x140CD3D2A`; it has no native CALL references, and the dossier has no candidate event for the thunk entry. The filtered Ghidra trace shows the thunk added by an unattributed scheduler/import program-change event, then Subroutine References sees a direct call to it from `0x140CD3D2A` and rejects it only because the exact function already exists.
- The native trace shows D.E.P initially adds `0x142F8D3F8` with seven body ranges, including the thunk bytes. Later events carve five other unrelated chunks as their owners/functions materialize, but `[0x140CD3CB5-0x140CD3CB9]` remains in its body. This gives one precise ordering/body-ownership case to reproduce. It does not yet establish why Ghidra created the thunk earlier or why the native reference at `0x140CD3D2A` never became a call.
- Source comparison confirmed `CreateFunctionCmd.getFunctionBody(..., false, ...)` uses `FollowFlow` with other functions excluded; `FunctionAnalyzer` creates functions from call references; `CreateThunkAnalyzer` is the same analyzer configured to keep only thunk candidates; and Ghidra shared-return processing upgrades jumps only when they target an existing function. Native already has a `CreatesFunctionForCallReturnOverriddenJump` test, so the new fixture must cover the earlier thunk discovery / body-ownership ordering instead of duplicating that tested case.
- The next focused hypothesis is that a thunk entry discovered after an earlier function claimed it is not being promoted or carved when Ghidra's scheduler has already materialized the thunk. The next step is a small fixture reproducing that order, then a matched native/Ghidra check; no fix is justified yet.

#### Problems and Resolutions

- The GTA5 string probe inadvertently selected multiple analyzers and invoked `project.analyze()` on the complete executable. It ran for about seven minutes without producing a result. The probe was canceled; no conclusion was drawn from it. Future address probes should inspect an already exported snapshot or use a small fixture so a supposedly local diagnostic does not rerun a whole-program analyzer phase.
- A Python script attempting to summarize all 8,487 small dossier files ran for about one minute without output and was canceled. `rg` independently confirmed 8,460 dossiers contain `Exact function entry: **missing**` in about four seconds. The broad Python scan did not alter project data and will not be repeated.
- The filtered Ghidra trace is based on real-time target selection, so it contains addresses that were temporarily missing but were later created natively. The trace-to-final-result comparison was corrected to state this limitation explicitly.
- No implementation or focused test failed in this checkpoint because no source or test edits were made.

#### Validation

- `rg -l -F 'Exact function entry: **missing**' build/gta5_default_profile_oracle_20261025_shared_return_callback/differential/functions | Measure-Object`: 8,460 missing-entry dossier files; completed in approximately 4.1 seconds.
- `build/compare_missing_target_native_reasons.py`: streamed the 268.7 MB Ghidra trace and 611.9 MB native trace, completed in 22.7 seconds, and emitted trace-event counts plus the four matching native candidate addresses. This is diagnostic evidence only, not an analyzer correctness test.
- Inspected [`FUN_140CD3CB5.md`](../build/gta5_default_profile_oracle_20261025_shared_return_callback/differential/functions/FUN_140CD3CB5.md), [`FUN_142F8D3F8.md`](../build/gta5_default_profile_oracle_20261025_shared_return_callback/differential/functions/FUN_142F8D3F8.md), Ghidra's `FunctionAnalyzer.java`, `CreateThunkAnalyzer.java`, `CreateFunctionCmd.java`, `EntryPointAnalyzer.java`, `SharedReturnAnalysisCmd.java`, and the existing native CALL_RETURN regression.
- No build, test, source edit, or GTA5 rerun was performed in this checkpoint. The PyGhidra probe and the per-file dossier summary were stopped before producing results; their durations are recorded above.

#### Performance and Process Reflection

- This checkpoint took about 12 minutes of wall time (04:10-04:22 UTC). Approximately 10 minutes were investigation, about one minute was spent waiting for and then stopping the whole-program Ghidra probe, and about one minute was spent waiting for and stopping the dossier script. Editing, building, and tests took zero minutes.
- The 22.7-second streaming trace comparison was the most productive command: it examined roughly 880 MB of trace data with bounded working memory and yielded a specific missing-thunk case. The dossier existence count took about 4.1 seconds. No full validation was repeated.
- The two slow/unproductive attempts had clear causes: the Ghidra вЂњaddress probeвЂќ still performed analysis over all of GTA5, and the Python dossier script paid substantial per-file I/O latency while providing no incremental output. A future probe should be bounded to fixture-sized inputs, and batch report aggregation should use a streaming/optimized tool with periodic progress output.
- No agents, worktree conflicts, blocked edits, or duplicated implementation work occurred.

#### Final Outcome

This checkpoint produced a concrete, trace-backed missing-thunk example and narrowed one likely failure class to discovery order plus body ownership. It did not reduce the GTA5 mismatch totals and does not yet prove the root cause. The active objective remains zero differential mismatches for all analyzer outputs in the matched default profile. The next milestone is a small Ghidra/native fixture reproducing the thunk/body-ownership order before any code change or new GTA5 run.

### 2026-10-25 04:22-04:33 UTC - identified analyzer callback batching as a major parity risk

#### Execution Timeline

- 04:22-04:25 UTC (estimated): checked the exact missing thunk/body-owner dossiers and verified that the native trace contains no Shared Return candidate event for `0x140CD3CB5`; the retained owner range was created by Disassemble Entry Points and later partially carved by Shared Return Calls.
- 04:25-04:30 UTC (estimated): reviewed the saved differential event-count table and native scheduler dispatch path. The trace records 7,160 Ghidra `Shared Return Calls` analyzer-enter/exit pairs versus 38 native pairs. The native manager accumulates pending events by analyzer and event family and dispatches one queued task with the coalesced batch; Shared Return Calls then reconstructs callback scopes from address batches.
- 04:30-04:33 UTC (estimated): checked existing callback-scope regressions (`CreatesExactEntryInsideExistingFunctionBody`, `CreatesBackwardTargetInsideExistingDisjointFunctionBody`, `CoalescedFunctionAndCodeEventsReintroduceNewBoundaryBody`, and `KeepsSeparateFlowDecodeCallbacksInContextEventBatch`). No production fix or GTA5 rerun was made.

#### Implementation Details

- No production code changed in this checkpoint. The observed callback-count gap is a new testable hypothesis, not proof that batching is the root cause: the two runtimes may count callback boundaries differently, and native code already preserves some coalesced source slices.
- The exact oracle difference score is unchanged from the previous completed full run: 157,185 Ghidra functions versus 148,726 native; 8,460 missing native entries; 19 body-range mismatches; one call-fixup mismatch; strings 24,972 versus 24,919 with 285 string-output mismatches.
- The current concrete case remains `0x140CD3CB5`, a Ghidra thunk whose bytes are part of native owner `0x142F8D3F8`; the native report lists one incoming jump from `0x140CD3D2A` and no retained function-candidate proposal at the target.
- The saved event-count table is [`index.md`](../build/gta5_default_profile_oracle_20261025_shared_return_trace/differential/index.md); native scheduler batching is visible in [`analyzer_manager.cppm`](../services/analyzers/shared/src/analyzer_manager.cppm), and Shared Return callback-scope reconstruction is in [`shared_return_calls.cppm`](../services/analyzers/shared_return_calls/src/shared_return_calls.cppm).

#### Problems and Resolutions

- Status did not improve in total mismatch counts. The prior iteration spent too long moving between dossier/trace inspection and a broad GTA5 string probe without a focused fixture result. This checkpoint narrows the next experiment to event granularity and source-slice preservation.
- Existing tests already cover several callback split/merge cases, so adding another generic merge test would duplicate coverage. The next fixture should specifically reproduce the GTA5 combination: a backward direct JMP target inside an existing function body, with the selected function/callback scope that Ghidra sees, and assert whether the candidate is created before the body is carved.
- Callback counts alone cannot be interpreted as a one-to-one expected invocation count. The matched fixture must establish whether Ghidra and native differ in final entity/body outcome under equivalent event histories before changing dispatch semantics.

#### Validation

- Read the saved differential index: Ghidra `Shared Return Calls` callback entries `7,160`; native entries `38`. The same report shows the counts for other analyzers and confirms large event-volume differences across the pipeline.
- Inspected the native dispatch implementation: per-analyzer pending event records are coalesced before analyzer invocation, with `address_batches` retained for code callbacks; the manager dispatches merged event arrays from the pending queue.
- Inspected the concrete native/Ghidra dossiers for `0x140CD3CB5` and `0x142F8D3F8`. No new GTA5 comparison, build, or test was run.

#### Performance and Process Reflection

- This checkpoint took approximately 11 minutes wall time (04:22-04:33 UTC): roughly 8 minutes inspecting traces and source, under 1 minute reading the manager event code, and about 2 minutes composing/validating the report update. Editing production code, builds, focused tests, and full runs took zero minutes.
- Several commands were targeted reads of existing artifacts; one broad file enumeration was truncated and immediately narrowed to named files. No long-running task or retry occurred.
- To make the next iteration productive, avoid another full GTA5 run until a small fixture can distinguish callback-batch behavior. Reuse the existing fixture build and analyzer test executable, then run a single Ghidra script entry only if the fixture's expected callback order cannot be established from the existing Java source/test report.

#### Final Outcome

This checkpoint produced a concrete scheduler-level discrepancy (7,160 Ghidra callbacks versus 38 native callbacks) and traced the native coalescing mechanism. The GTA5 mismatch score did not change, and no correctness fix is claimed. The next milestone is a focused test of the exact backward-jump/body-overlap case under a callback history that matches the Ghidra trace, followed by a targeted fix only if the two runtimes differ.

### 2026-10-25 04:33-04:42 UTC - added a matched backward-owned-thunk fixture

#### Execution Timeline

- 04:33-04:35 UTC (estimated): added a synthetic native regression for a backward jump into an owned thunk target. The first filtered analyzer build recompiled 135 Ninja steps and completed after about 98.5 seconds; the direct GoogleTest invocation confirmed the single new test passed in 246 ms.
- 04:35-04:37 UTC (estimated): added a standalone PE fixture and native test so the same case could run through Ghidra. The first fixture-build command used the repository root as its working directory and failed after 2.7 seconds; running from the fixture directory then exposed duplicate `EXTERN` declarations and failed after 3.0 seconds. Removed those declarations and the fixture build succeeded in 3.0 seconds.
- 04:38-04:40 UTC (measured): a Ghidra invocation requesting differential tracing failed after 8.1 seconds because the configured Ghidra 12.1.3 installation lacks `AnalyzerTelemetry.configureDifferentialTrace()`. Re-running the six-analyzer oracle without that optional trace succeeded; the pipeline took 7.95 seconds and analysis took 0.12 seconds.
- 04:40-04:42 UTC (measured): the incremental filtered build completed in 26.98 seconds, and the direct PE-fixture GoogleTest passed in 140 ms. `git diff --check` passed. Removed generated `.lib`/`.exp` byproducts and updated the fixture README and build cleanup list.

#### Implementation Details

- Added `shared_return_backward_owned_thunk.asm` and `test_shared_return_backward_owned_thunk.exe`. The fixture places the unexported thunk entry at `0x140001000`, its exported destination at `0x140002000`, the owner at `0x140003000`, and the selected successor at `0x140003012`.
- Added `CreatesBackwardOwnedThunkFromPeFixture`. It checks the owner initially holds the target in a disjoint body range, then asserts that Shared Return creates the exact thunk, carves the entry out of the owner body, and turns the incoming jump into `CALL_RETURN` during the later function-added callback.
- Ghidra ran the same six analyzers named in the command documented in [`tests/data/README.md`](../services/analyzers/shared_return_calls/tests/data/README.md): Create Address Tables, Disassemble Entry Points, Function Start Search, Reference, Subroutine References, and Shared Return Calls. It went from three imported functions to four and created `0x140001000` as a thunk with body `[0x140001000-0x140001004]`.
- The native filtered test passes against that PE fixture. This falsifies the simple hypothesis that the backward-jump/body-owner/thunk shape alone is unsupported by the native algorithm. It does not explain the full GTA5 callback history or justify a production-code change.
- The fixture build script now removes the new import-library and export-file byproducts after linking. No analyzer implementation was changed.

#### Problems and Resolutions

- The first Ghidra command requested a differential trace, but the installed Ghidra runtime does not contain the custom telemetry API expected by this worktree's `run_ghidra.py`. I reran the same small oracle without tracing. Final entities and function state are available, but callback-level Java events for this fixture remain unavailable in that environment.
- The fixture build initially ran from the wrong directory and then had redundant external declarations. Both causes were local and corrected; the final build succeeded.
- The main GTA5 mismatch score remains unchanged. The focused fixture shows the remaining issue is likely callback selection, event ordering, or another full-run interaction rather than this isolated body/thunk operation.

#### Validation

- `build.bat analyzer --test --gtest_filter=SharedReturnCallsIntegrationTest.CreatesBackwardThunkTargetInsideExistingDisjointFunctionBody`: build succeeded; filtered test passed (246 ms). The initial wrapper compilation took about 98.5 seconds.
- `services\analyzers\shared_return_calls\tests\data\build.bat` from its fixture directory: succeeded in 3.0 seconds; produced the 4 KB PE fixture.
- Ghidra oracle command documented in [`tests/data/README.md`](../services/analyzers/shared_return_calls/tests/data/README.md): succeeded; 4 functions, 12 listing instructions, six requested analyzers, and the expected thunk at `0x140001000`.
- `build.bat analyzer --test --gtest_filter=SharedReturnCallsIntegrationTest.CreatesBackwardOwnedThunkFromPeFixture`: incremental build succeeded in 26.98 seconds; CTest reported 32/32 registered executable checks passed in 1.26 seconds. Direct invocation of `analyzer_shared_return_calls_tests.exe --gtest_filter=SharedReturnCallsIntegrationTest.CreatesBackwardOwnedThunkFromPeFixture` confirmed exactly one case ran and passed in 140 ms.
- `git diff --check -- <changed shared-return paths>`: passed with no output.
- No GTA5 run was performed because this fixture did not reveal a native failure to fix.

#### Performance and Process Reflection

- This checkpoint took about 9 minutes wall time (04:33-04:42 UTC). Roughly 3 minutes went to editing the test/fixture/docs, 2 minutes to source and oracle inspection, about 2 minutes to builds, and under 1 minute to the Ghidra oracle and direct tests; the remaining time was tool interaction and report updates. Exact command durations are listed above.
- The initial analyzer wrapper build was much broader than the one test because it compiled 135 analyzer-mode build steps and launched the selected CTest registrations. The incremental second build took 27 seconds. Future edits should keep using the preserved build, and direct filtered test execution can confirm the exact case after wrapper validation.
- Two fixture build attempts and one Ghidra trace attempt failed for environment/command reasons and cost about 22 seconds total; none were analyzer correctness failures. No worktree conflicts or parallel-agent duplication occurred.
- Most useful process change: establish the smallest binary fixture and run its oracle before editing production code. This quickly ruled out one overly broad hypothesis and avoided another full GTA5 pass.

#### Final Outcome

The concrete body-overlap/thunk pattern now has both a native PE regression and a matched small Ghidra result, and both produce the target thunk. No GTA5 mismatch count has fallen: the last successful full-profile result remains 157,185 Ghidra functions versus 148,726 native, 8,460 missing native entries, 19 body-range mismatches, one call-fixup mismatch, and 285 string-output mismatches. The callback-count disparity (7,160 Ghidra Shared Return Calls callbacks versus 38 native callbacks in the saved trace) remains an unproven lead; the next experiment must reproduce a different callback history rather than repeat this isolated shape.

#### Follow-up validation пїЅ 2026-10-25 04:42-04:43 UTC

- Ran the native CLI on the PE fixture with `shared_return_calls.json` and the generated six-analyzer Ghidra oracle. The command completed in 1.35 seconds, reported four native functions and four Ghidra oracle entries, and the differential index reports **zero function discrepancies**.
- The native trace confirms `Shared Return Calls` created `0x140001000` as a thunk targeting `0x140002000`, then removed that address from the owner's body. This matches Ghidra's final function inventory for the fixture.
- The filtered test build had already passed. No GTA5 rerun was warranted because the fixture did not expose a native defect. The GTA5 mismatch totals remain unchanged.
- This turns the result from a unit-only pass into an end-to-end, matched six-analyzer fixture comparison. The remaining lead is the full-run callback history/scheduling context, which this small case intentionally does not reproduce.

### 2026-10-25 04:43-04:48 UTC - refreshed the score and narrowed the missing-thunk runtime gap

#### Execution Timeline

- 04:43-04:44 UTC (estimated): re-read the latest completed GTA5 benchmark summary and confirmed its status, wall time, per-run analysis time, entity counts, and analyzer-output string mismatch categories.
- 04:44-04:46 UTC (measured): streamed the 268.7 MB Ghidra differential trace around sequence 99,490 and the 611.9 MB native trace for `0x140CD3CB5`, `0x140CD3D2A`, and owner `0x142F8D3F8`. The focused scans took about 5.3 and 6.1 seconds.
- 04:46-04:48 UTC (estimated): compared the target and owner dossiers with Ghidra `SharedReturnAnalysisCmd` / `SharedReturnJumpAnalyzer` and native `SharedReturnCallsAnalyzer` callback-scope handling. No code, fixture, or test changed in this checkpoint.

#### Implementation Details

- Latest completed GTA5 full-profile run: the full CLI cycle took `1,397,668 ms` (23:17); the analysis run itself took `1,291,234 ms` (21:31), with no timeout. It used `services/analyzers/tests/cli/gta5_default_without_aif.json`, disabled analyzer-phase cache, and ran with a 50-minute limit.
- Its score is unchanged: Ghidra `157,185` functions; native `148,726`; `8,460` missing native entries; `19` body-range mismatches; `1` call-fixup mismatch; `8,487` discrepant function rows in the differential index. String inventories were `24,972` Ghidra versus `24,919` native, with `285` analyzer-output mismatches: Reference `182`, ASCII Strings `78`, Data Reference `7`, unmatched event `18`. The summary reports `8,481` real-time oracle errors. These separately named counters are not additive.
- A later GTA5 attempt remains failed, not scored: the saved progress artifact reports `Shared Return Calls: bad allocation` after about 24 minutes. The successful 23:17 run is the most recent completed comparison; the failed attempt did not produce a replacement differential.
- The Ghidra trace shows `Shared Return Calls` entered at sequence `99,490`, the thunk mutation for `0x140CD3CB5` was observed at `99,491`, and the callback exited at `99,492`. The function is the expected thunk to `0x143ABCE66`. Native's final owner `0x142F8D3F8` still includes `[0x140CD3CB5-0x140CD3CB9]`, and its filtered trace has no candidate proposal at the thunk entry. Native does have the source jump at `0x140CD3D2A` in its final reference index.
- The previously added matched PE fixture covers the isolated backward jump, body overlap, and thunk destination and passes on both sides with zero function discrepancies. It therefore rules out that geometry alone as the GTA5 cause. The runtime evidence now points more narrowly to how the real analyzer callback selects/scans this source and how function boundaries are scheduled around that callback; this is still a hypothesis, not a proven implementation defect.
- The investigation paths are [`SharedReturnAnalysisCmd.java`](../ghidra/Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java) in the Ghidra source tree, [`SharedReturnJumpAnalyzer.java`](../ghidra/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnJumpAnalyzer.java), native [`shared_return_calls.cppm`](../services/analyzers/shared_return_calls/src/shared_return_calls.cppm), and the saved per-function dossiers under `build/gta5_default_profile_oracle_20261025_shared_return_callback/differential/functions/`.

#### Problems and Resolutions

- No parity fix has landed in these iterations. The first fixture reproduced only the shape of the mismatch, not its callback history, and did not reduce the GTA5 score. This was useful falsification but insufficient forward progress; do not repeat the same fixture or claim that it fixed Shared Return.
- The Ghidra event label `ghidra_scheduler_or_import` is an observation label and does not by itself prove which Java analyzer submitted the function-creation command. Its placement inside the Shared Return enter/exit window is temporal evidence only.
- A broad source search produced a truncated result in under one second; subsequent queries were narrowed to the two Java sources and one C++ implementation. No data or project files were changed.

#### Validation

- Parsed `build/gta5_default_profile_oracle_20261025_shared_return_callback/summary.json`: completed status, timestamps, durations, analyzer configuration, entity counts, and oracle counters.
- Parsed `progress.json` and the failed attempt's `native-progress.json`: confirmed the successful run's 36 Shared Return invocations and the later failed run's 38 completed invocations before its `bad allocation` failure.
- Streamed the saved Ghidra and native traces for the exact target; confirmed the Ghidra enter/mutation/exit ordering and absence of a native candidate event.
- No build or test was run because no code or fixture changed. The matched PE fixture and focused native test result remain as recorded in the preceding validation entry.

#### Performance and Process Reflection

- This checkpoint took about 5 minutes wall time (04:43-04:48 UTC): approximately 4 minutes of read-only evidence review and interpretation, less than 15 seconds in trace scans, and no editing, build, test, or external wait time.
- One full 100 MB oracle JSON was intentionally not loaded into memory. A line-streamed lookup located the thunk record and surrounding owner entries in under one second. Large trace files were also streamed rather than retained in memory.
- No full GTA5 rerun was justified: the matched fixture passed and did not expose a code defect, while the saved full comparison already gives the unchanged score. No agents, worktree conflicts, or duplicated implementation occurred.
- To avoid another loop, the next experiment must log or assert the exact set of function entries and scan intervals delivered to the native callback for the GTA5-shaped case, then reproduce the same sequence in a local fixture and compare it with Ghidra before changing scheduler or analyzer behavior.

#### Final Outcome

The latest completed metrics are now reconciled with the saved artifacts, and the repeated status question has an honest answer: the fixture work narrowed one hypothesis but has not improved GTA5 parity. The task remains active. The next required milestone is a local reproduction of the callback-selection/scope difference at `0x140CD3CB5`; only a failing matched fixture will justify a production change and another GTA5 run.

#### Follow-up validation пїЅ 2026-10-25 04:48-04:54 UTC

- Ran a broader local check on `test_shared_return_backward_owned_thunk.exe` using the GTA5 native profile `gta5_default_without_aif.json` (with cache disabled by the profile). Ghidra auto-analysis took `2.01 s`; the native CLI analysis took `2.02 s` and the entire native command took `3.4 s`.
- The native final inventory and Ghidra oracle each contain `4` functions; the differential report contains `0` discrepant function rows and the oracle checker reports `0` function errors. This confirms the same isolated case remains correct with the broader available analyzer set, but it still does not reproduce the GTA5 mismatch.
- The Ghidra fixture summary reports 22 enabled analyzers and one requested analyzer unavailable (`Constant Propagation`); therefore this run is broader than the earlier six-analyzer fixture, but is not a perfectly matched run of all 23 native-enabled analyzers. The final-function comparison is still useful for the thunk case. The GTA5 oracle summary for the prior run reports no unavailable requested analyzers, so the availability difference is fixture-specific or reflects analyzer-option registration and needs checking before this result is used to make claims about analyzer parity beyond function output.
- A follow-up summary-extraction one-liner exited with `AttributeError` after `1.2 s` because the run did not request a strings oracle and its per-run `strings_oracle` field is `null`. This was a diagnostic-script assumption, not a product failure; no string comparison was claimed.
- No production code or test changed, so no build or GoogleTest run was warranted. The commands and generated artifacts are under `build/shared_return_backward_owned_thunk_full_ghidra/` and `build/shared_return_backward_owned_thunk_full_native/`.
- This follow-up took about 6 minutes wall time (04:48-04:54 UTC): approximately 1 minute preparing the analyzer selection, 18 seconds in Ghidra, 4 seconds in the native CLI, and the remaining time checking the Ghidra analyzer-availability summary and recording the limitation. No external wait, agent, or worktree conflict occurred.

#### Follow-up validation вЂ” 2026-10-25 04:54-05:04 UTC

- Rechecked the active worktree and goal. The last completed GTA5 profile score is still unchanged: Ghidra has 157,185 functions and native has 148,726; the differential reports 8,460 missing native entries, 19 body-range mismatches, one call-fixup mismatch, and 285 string-output mismatches (24,972 Ghidra strings vs. 24,919 native). These are separately reported counters. A later GTA5 attempt still has no score because Shared Return Calls stopped with `bad allocation` after about 24 minutes.
- Re-read the saved GTA5 function reports from the oracle checkout. `0x140CD3D24` is an ordinary 8-byte function with `CALL 0x140FED6B0`, `NOP`, and terminal `JMP 0x140CD3CB5`; it is called by `0x143B9601B`. `0x140CD3CB5` is a one-instruction thunk to `0x143ABCE66`. This is more specific than the prior generic backward-jump hypothesis.
- Updated the diagnostic PE fixture so its source jump is exported and therefore already a function before Shared Return Calls. Rebuilt the fixture through `services/analyzers/shared_return_calls/tests/data/build.bat` (9.7 seconds). Ghidra completed the six-analyzer run in 19.2 seconds end-to-end (0.16 seconds analysis); the native CLI completed in 1.3 seconds. Both report 6 functions, and native reports 6/6 exact oracle functions, zero body mismatches, zero missing entries, and zero oracle errors.
- The fixture still does not reproduce GTA5. It confirms that a separately known source function plus a backward jump into code reachable from a multi-range owner is insufficient by itself. No production analyzer code was changed and no GTA5 score is claimed to have improved.
- Native trace on the fixture shows the source function already present before Shared Return Calls (`Disassemble Entry Points` mutations precede Shared Return entry). Earlier unexported fixture trace showed the source created only by Subroutine References after Shared Return, yet the target still matched. Thus the next fixture must reproduce the GTA5 source's CALL/NOP/JMP tail and, critically, compare the exact function-entry set and owner ranges at Shared Return callback time; further generic geometry-only variants are not useful.

#### Problems and Resolutions

- The first direct `rg` query had malformed PowerShell argument ordering and returned a command-line error; the query was corrected. A Ghidra output capture was initially reported truncated by the tool, but the generated `SUMMARY.md` and `functions.json` were present and were read directly.
- A read-only oracle-report lookup under the active worktree found no report files because the large GTA5 report set is in the main oracle checkout. It was read there only; no files were modified outside this worktree.
- The new exported-source fixture remains a negative result. It narrows the missing condition but does not explain why the native callback ignores the real GTA5 thunk range.

#### Validation

- `services\\analyzers\\shared_return_calls\\tests\\data\\build.bat`: succeeded; fixture target rebuilt.
- `scripts\\run_ghidra_python.bat tests\\ghidra_analysis_oracle\\data\\run_ghidra.py --input ...test_shared_return_backward_separate_source_owned_thunk.exe --analyzers "Create Address Tables,Disassemble Entry Points,Function Start Search,Reference,Subroutine References,Shared Return Calls" --create-thunks-early --functions-json --skip-function-reports`: succeeded; 6 local functions and 0.16-second analysis.
- `build\\analyzer_cli.exe --exe ... --config services\\analyzers\\tests\\cli\\shared_return_calls.json --oracle ...\\functions.json --differential-report ... --no-telemetry --no-dashboard`: succeeded; 6 expected, 6 exact, 0 missing, 0 body mismatches, 0 errors.
- No GoogleTest suite or full GTA5 rerun was run: no implementation fix was made, and this fixture did not show a differential failure.

#### Performance and Process Reflection

- This checkpoint took about 10 minutes wall time (04:54-05:04 UTC). Approximately 6 minutes went to inspecting the exact GTA5 dossier and trace; under 2 minutes to editing and rebuilding the fixture; about 21 seconds to Ghidra and native runs; the rest went to interpreting results and documenting them. Command durations are measured above; breakdown beyond those commands is estimated from the interaction timeline.
- The most wasteful part was the earlier sequence of fixture variants that repeated similar body geometry without matching the real source function's three-instruction tail and callback-time ownership. They provided negative evidence but no GTA5 score reduction. The next pass should start from the exact D24 instruction shape and verify Java/native event ordering before any more broad fixture work.
- The initial report query had a CLI syntax failure, and a report lookup in the worktree missed the separate oracle checkout; these cost less than one minute combined. No agent, merge, rebase, or worktree conflict occurred.

#### Final Outcome

The status is mixed: this turn produced a more specific description of the real GTA5 shape and confirmed another simple fixture case is already handled correctly, but it did not reduce the GTA5 mismatches. The analysis task remains active. The next concrete milestone is a matched trace of the D24-style CALL/NOP/JMP case that shows which analyzer creates the source function before or after Shared Return Calls and whether that callback scans the target range.

#### Follow-up validation вЂ” 2026-10-25 05:04-05:11 UTC

- Corrected the GTA5 runtime interpretation using the saved native trace. Native Shared Return Calls creates the destination function `0x143ABCE66` at trace sequence 415,735, then creates the ordinary source function `0x140CD3D24` at sequence 558,489. It still never creates the expected thunk `0x140CD3CB5`. Therefore the earlier shorthand that native lacked D24 was wrong; the unresolved object is specifically CB5.
- Confirmed `AnalysisContext::function_at()` is an exact-entry lookup (`services/analyzers/shared/src/analyzer_context.cppm` around line 5947). This rules out the speculative explanation that a containing owner is accidentally returned as an exact function. No implementation change was made from that false lead.
- Added a D24-shaped assembly fixture with `CALL; NOP; JMP`, an owner that reaches the embedded source/target block, and a known jump destination. Ghidra and native both completed with 6 functions, 6/6 exact, and zero body mismatches. An initial variant where a caller directly called the source also matched 7/7; the final variant removed that direct call so the owner body included both the source and target ranges before Shared Return.
- This is stronger negative evidence than the earlier generic fixtures: the machine-code shape and owner overlap alone still do not reproduce GTA5. The remaining distinction is the actual callback-time scan scope/sequence or surrounding GTA5 function topology. The latest GTA5 mismatch score remains unchanged.
- A request for `--differential-trace` on the local fixture failed after 7.0 seconds because the installed Ghidra runtime's `AnalyzerTelemetry` class has no `configureDifferentialTrace()` method. The same Ghidra run without that unsupported optional trace succeeded in 14.4 seconds. This is an environment/tooling failure, not an analyzer result.

#### Validation

- `services\\analyzers\\shared_return_calls\\tests\\data\\build.bat`: rebuilt the new fixture successfully (3.6 seconds for the first version; 7.7 seconds after the final source change).
- Six-analyzer Ghidra pass on the first D24-shaped variant: succeeded; 7 functions, 0.14-second analysis.
- Native CLI against that Ghidra `functions.json`: succeeded; 7 expected, 7 exact, 0 body mismatches, 0 missing, 0 oracle errors.
- Six-analyzer Ghidra pass on the final no-caller variant: succeeded; 6 functions, 0.13-second analysis.
- Native CLI against that final oracle: succeeded; 6 expected, 6 exact, 0 body mismatches, 0 missing, 0 oracle errors.
- No focused GoogleTest was added because neither fixture exposed a failing native result. No GTA5 rerun was performed because no fix was justified.

#### Performance and Process Reflection

- This checkpoint took about 7 minutes wall time (05:04-05:11 UTC). Roughly 3 minutes went to inspecting code and trace semantics, 1 minute to fixture edits, about 40 seconds to builds/Ghidra/native runs, and the remainder to interpretation and reporting. Individual command durations above are measured; other breakdowns are estimated.
- One Ghidra trace invocation was wasted by an API mismatch and cost 7 seconds; retrying without the unavailable trace feature produced the oracle. No agent, worktree, or merge conflict occurred.
- The key process improvement is now explicit: the fixture must preserve the *callback-time event sequence*, not only the final owner body and instruction bytes. The next investigation should extract the Shared Return invocation boundary and per-address candidate rejection for CB5 from the saved trace, or add a bounded native diagnostic at the candidate filters; avoid another broad full-run until that evidence says a code change can be tested locally.

#### Final Outcome

This turn corrected the factual account of native D24 handling and tested a more realistic CALL/NOP/JMP body with overlapping owner ranges. Neither local variant reproduced the missing CB5 thunk, and the GTA5 mismatch count did not improve. The default-profile correctness goal remains active; there is still no production fix or claim of parity.

## Continuation checkpoint вЂ” 2026-10-25 05:19 UTC

### Execution Timeline

- 2026-10-25 05:12вЂ“05:19 UTC вЂ” Responded to the user's progress check by revalidating the last completed GTA5 comparison, the later failed Shared Return run, and the saved address-level artifacts. No full run or code change was made during this checkpoint.
- 2026-10-25 05:17 UTC вЂ” Located the original `SharedReturnAnalysisCmd.java` through `git ls-files` after two guessed source paths failed. Compared its `checkAboveFunction`, `checkBelowFunction`, `createFunction`, and `checkIfCouldHaveFallThruTo` paths with the native implementation. Both implementations perform the same broad boundary/fallthrough stages; the unresolved question is whether native sees the D2A source in the same callback scope or rejects it earlier.
- 2026-10-25 05:19 UTC вЂ” Found that the failed native trace profile recorded only 11 configured addresses, none of which were the D2A jump source, CB5 target, or owning function. The corresponding Ghidra mutation trace proves that Ghidra created CB5, but the available native trace cannot say whether the jump was outside the scan set, filtered before candidate creation, or rejected during function materialization.

### Implementation Details

- No production code or test changed in this checkpoint. The main factual progress is a corrected diagnosis of the evidence gap: the most recent expensive native run did not trace the address involved in the Shared Return mismatch.
- The exact source comparison is between `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java` and [`shared_return_calls.cppm`](../services/analyzers/shared_return_calls/src/shared_return_calls.cppm). Java scans the callback's `jumpScanSet`, accepts only a single unconditional jump flow crossing a neighboring function boundary, applies the fallthrough guard, and queues `AutoAnalysisManager.createFunction`. Native has corresponding scan-range, flow, boundary-cache, fallthrough, and deferred-creation stages.
- The two D24-shaped small fixtures remain negative evidence: both Ghidra and native completed with exact function inventories and body ranges. They establish that `CALL; NOP; JMP` plus body overlap alone does not reproduce the GTA5 case.

### Problems and Resolutions

- The previous investigation was inefficient: it repeatedly tested final-state instruction/body shapes without capturing the callback-time scope for the specific GTA5 source address. That did not reduce GTA5 mismatches. This is acknowledged as lack of scoreboard progress, not a fix.
- The later full native attempt remains failed with `Shared Return Calls: bad allocation` after 1,439,595 ms. Its Shared Return row reports 38 invocations, 6,344,245 input addresses, 50,134 proposed functions, and 257,091 emitted events before failure. These figures do not establish final analyzer correctness.
- Ghidra's Java source and native candidate filters now have been compared at the relevant decision points. There is not yet enough runtime evidence to claim a specific behavioral divergence or justify changing production logic.
- Several initial source-file path guesses failed because the class is in `ghidra.app.cmd.analysis`, and `SharedReturnAnalyzer` is in `ghidra.app.plugin.core.function`; the canonical paths were recovered with `git ls-files`. These were tooling/path mistakes, not code failures.
- A Markdown patch utility could not read the long-running report because older content contains a non-UTF-8 byte. A byte-preserving edit was used instead; its first assertion expected one occurrence but found two, then both matching external-source links were replaced successfully.

### Validation

- Read-only inspection of `build/gta5_default_profile_oracle_20261025/summary.json`, the failed run's `native-progress.json`, `profile-trace.json`, native differential trace, the CB5 dossier, and the Ghidra Java sources.
- The most recent completed comparison still has the previously recorded metrics: Ghidra 157,185 functions; native 148,726; 8,460 missing entries; 19 body-range mismatches; one call-fixup mismatch; Ghidra/native strings 24,972/24,919 with 285 string discrepancies. The profile omits AIF while the oracle includes it, so the missing-function count is not an exactly matched-profile score.
- The later Shared Return attempt failed after about 24 minutes with `bad allocation`; it did not produce a new completed comparison score.
- No tests or builds were run because this checkpoint made no code change. The two already-built local fixtures remain 7/7 and 6/6 exact, respectively.
- Existing Ghidra application logs were searched for a runtime Shared Return trace of CB5/D2A; none was found. The Ghidra trace properties were not configured for those addresses in the available run.

### Performance and Process Reflection

- This checkpoint took about 8 minutes wall time (estimated from the prior 05:11 UTC checkpoint to 05:19 UTC). About 4 minutes went to reviewing saved artifacts and Java/native logic; the remainder went to correcting source paths and narrowing trace coverage. No long-running analysis was started.
- Three path/search attempts needed correction and each cost approximately 1вЂ“4 seconds. No tests/builds ran. No agents, worktree conflicts, or duplicated edits occurred.
- To avoid repeating the same loop, the next Shared Return experiment must capture the callback-time state for source `0x140CD3D2A`, target `0x140CD3CB5`, and owner `0x142F8D3F8` on both runtimes. The current native profile's 11 trace addresses do not cover them; the next run should be preceded by focused instrumentation/configuration that reports scan-set membership, visible-flow count, boundary decision, fallthrough rejection, and function-creation outcome for these addresses.

### Final Outcome

This checkpoint produced no code fix and no lower GTA5 mismatch count. It did identify why the last runtime trace could not answer the open Shared Return question. The default-profile parity goal remains active; current work is diagnosis, not completion.

## Continuation checkpoint вЂ” 2026-10-25 05:42вЂ“06:06 UTC

### Execution Timeline

- 05:42:10 UTC вЂ” Revalidated the latest completed full-profile GTA5 comparison and the subsequent incomplete run before answering the user's progress question. The completed score remains unchanged.
- 05:45 UTC вЂ” Started a no-oracle, six-analyzer GTA5 trace (`create_address_tables`, `disassemble_entry_points`, `function_start_search`, `reference`, `subroutine_references`, `shared_return_calls`) against the matching GTA5 SHA-256. The trace covered three addresses: `0x140CD3D2A`, `0x140CD3CB5`, and `0x142F8D3F8`.
- 05:49 UTC вЂ” The trace reached Shared Return Calls. It captured an instruction callback with zero selected functions and a later function-scope callback with 89,019 selected functions and 10 scan ranges.
- 05:51 UTC вЂ” Captured the exact native candidate rejection for `0x140CD3D2A -> 0x140CD3CB5`: `rejected_does_not_cross_function_boundary`, cached previous entry `0x140CD3545`, cached next entry `0x140CD3D35`; source body owner was `0x140CD3CFC`, while target body owner was `0x142F8D3F8`.
- 05:56 UTC вЂ” Stopped the diagnostic run after about 660 seconds. It had no final function or entity inventory. The run's bounded progress history had filled and discarded 4,448 entries; the specific decision was preserved separately in [`diagnostic-decisions.json`](../build/shared_return_gta5_trace/diagnostic-decisions.json).
- 05:57вЂ“06:00 UTC вЂ” Compared the decision predicate with Java `SharedReturnAnalysisCmd`; the backward-boundary comparison matches. The Ghidra differential trace records `0x140CD3CB5` added as a thunk at sequence 99,491, before `Subroutine References` observed a direct call from `0x140CD3D2A` at sequence 99,494. That trace does not attribute the creation to a specific analyzer.
- 06:00 UTC вЂ” Changed trace recording to deduplicate callback snapshots by observable state (excluding only the replay sequence), bound retained deduplication keys, and immediately persist important candidate/scope decisions. Added matching module and CLI documentation.
- 06:01 UTC вЂ” Built `analyzer_cli` successfully.
- 06:02 UTC вЂ” Ran the six-analyzer CLI profile against the small embedded-tailjump fixture. It completed in 1.012 seconds with 6 functions and 11 instructions; progress JSON held 55 history rows, 23 mutation trace events, and zero dropped history rows. The report retained the candidate decision and `materialize ... result=created`.
- 06:03 UTC вЂ” The broad analyzer test wrapper rebuilt multiple modules in parallel and hit `LNK1102 out of memory` while linking two unrelated test executables. The Shared Return test itself passed during that CTest invocation.
- 06:04 UTC вЂ” Reran the focused Shared Return test through its module wrapper with `CMAKE_BUILD_PARALLEL_LEVEL=1`; 1/1 CTest target passed.

### Implementation Details

- Added address-scoped callback, scan-scope, candidate-filter, and materialization diagnostics to Shared Return progress. Identical callback snapshots no longer flood the progress history or repeatedly emit the same OTel debug event.
- Updated [`analyzer_cli_progress.cppm`](../services/analyzers/tests/cli/analyzer_cli_progress.cppm) to keep deduplication state bounded at 5,000 entries and to reserve immediate writes for candidate/scope decisions and final snapshots.
- Updated [`shared_return_calls.cppm`](../services/analyzers/shared_return_calls/src/shared_return_calls.cppm) to log callback state only when it changes and to tag candidate diagnostics with function/instruction scope.
- Updated the CLI and Shared Return module READMEs to describe the deduplicated checkpoint behavior.
- Kept all GTA5 trace artifacts under the ignored `build/` tree; no analysis results were added to the normal runtime SQLite/event-log path.

### Problems and Resolutions

- The first instrumented GTA5 pass generated thousands of repeated callback snapshots. The 5,000-row history dropped 4,448 earlier records, including candidate messages. The useful candidate decision was captured before eviction, and callback states are now deduplicated; the small CLI smoke verifies the output stays bounded.
- The broad `build.bat analyzer --test --gtest_filter=SharedReturnCallsIntegrationTest.EmitsAddressScopedCallbackAndCandidateTrace` command failed during parallel linking with `LNK1102 out of memory` for `analyzer_reference_tests.exe` and `analyzer_embedded_media_tests.exe`. These were link-resource failures, not test assertion failures. The Shared Return test target passed, then the isolated module wrapper rerun passed with parallelism set to one.
- One initial PowerShell config edit assumed `trace_addresses` already existed and failed after 1.4 seconds. The config property was added explicitly with `Add-Member`; the corrected profile validated its three addresses.
- The GTA5 root cause is not yet established. The Java and native boundary comparisons match at the inspected branch; callback grouping/order and the earlier thunk-creation path remain to be reproduced on a small fixture. No analyzer behavior fix or lower mismatch score is claimed.

### Validation

- Passed: `.\build.bat analyzer_cli` вЂ” 54.7 seconds.
- Passed: `.\build\analyzer_cli.exe --exe services\analyzers\shared_return_calls\tests\data\test_shared_return_embedded_tailjump_thunk.exe --config build\shared_return_gta5_trace\fixture-config.json --no-oracle --no-dashboard --no-telemetry` вЂ” 1.328 seconds, status `completed`; 6 functions and 11 instructions.
- Passed: `.\services\analyzers\shared_return_calls\build.bat --test --gtest_filter=SharedReturnCallsIntegrationTest.EmitsAddressScopedCallbackAndCandidateTrace` with `CMAKE_BUILD_PARALLEL_LEVEL=1` вЂ” 3.27 seconds total; 1/1 CTest target passed (0.27 seconds test time).
- Partial failure: `.\build.bat analyzer --test --gtest_filter=SharedReturnCallsIntegrationTest.EmitsAddressScopedCallbackAndCandidateTrace` вЂ” about 64 seconds; CTest ran 30/32 targets successfully, the Shared Return test passed, and two unrelated test executables were not run because their links failed with `LNK1102`.
- Incomplete: no-oracle six-analyzer GTA5 trace вЂ” 660.3 seconds before manual cancellation, after the target candidate rejection was captured; no final entity inventory or differential score was produced.
- No full-project tests were run.

### Performance and Process Reflection

- This checkpoint lasted about 24 minutes 20 seconds (05:42:10вЂ“06:06:30 UTC). Approximately 11 minutes were spent waiting on the diagnostic GTA5 subset; source/trace investigation and the follow-up work occupied the remaining time. The CLI build took about 55 seconds, the broad analyzer build/test attempt about 64 seconds, the focused module build/test 3.27 seconds, and the CLI smoke 1.33 seconds.
- The long GTA5 run was useful for isolating a candidate decision but was not an efficient completed validation. Repeated diagnostic callbacks had made the trace path noisy; deduplication now keeps the small-profile progress output to tens of rows rather than thousands. The cancellation was deliberate because the requested evidence was already captured and the run was no longer yielding a final comparison.
- The broad test wrapper rebuilt the whole analyzer target graph after changing the shared context interface; parallel linking exhausted memory. Running the module wrapper with `CMAKE_BUILD_PARALLEL_LEVEL=1` avoided the issue and completed immediately because required objects were already built. Use focused module wrappers first for later analyzer edits.
- No parallel agents, worktree conflicts, rebases, or duplicated code changes occurred. The next faster experiment is to encode the observed boundary-cache sequence in a small fixture and compare Ghidra/native before another GTA5 pass.

### Final Outcome

The progress instrumentation is more specific and less noisy, the focused Shared Return test and small CLI trace pass, and the native GTA5 rejection is now known exactly. The oracle mismatch count has not decreased; the latest completed full-profile baseline remains 8,487 function-differential rows and 285 string-output mismatches. The active goal remains incomplete. Next: reproduce the `previous=0x140CD3545` / `next=0x140CD3D35` cache sequence with a small fixture, compare it against Ghidra, implement only a fixture-proven correction, then rerun the targeted GTA5 comparison.

## Continuation checkpoint вЂ” 2026-10-25 06:06вЂ“06:13 UTC

### Execution Timeline

- 06:06вЂ“06:09 UTC вЂ” Revalidated the partial Shared Return candidate evidence and read the GTA5 oracle dossiers for `0x140CD3CB5`, `0x140CD3D24`, and `0x142F8D3F8`.
- 06:09вЂ“06:11 UTC вЂ” Compared the exact flow chain in the oracle dossiers with the native differential trace. The native `Disassemble Entry Points` mutation creates `0x142F8D3F8` with seven body ranges, including the later CB5 thunk bytes and the D24 caller bytes. Ghidra's oracle keeps `0x142F8D3F8` to its 4-instruction body and represents CB5 and D24 as separate functions.
- 06:11 UTC вЂ” Added the previous/next boundary-cache update source to address-scoped Shared Return candidate traces and extended the focused integration test to assert the cache witness.
- 06:12 UTC вЂ” Rebuilt and ran the focused Shared Return test; it passed.
- 06:13 UTC вЂ” Identified plausible cache-priming jumps by scanning the neighboring GTA5 function dossiers. This is a lead for the next trace, not a confirmed behavioral cause.

### Implementation Details

- Extended the targeted `TRACE candidate` checkpoint in [`shared_return_calls.cppm`](../services/analyzers/shared_return_calls/src/shared_return_calls.cppm) with `previous-updated-by` and `next-updated-by`. This distinguishes a fresh boundary lookup from a stale-but-Ghidra-compatible cached boundary at the actual rejection.
- Extended [`shared_return_calls_tests.cppm`](../services/analyzers/shared_return_calls/tests/shared_return_calls_tests.cppm) so the focused synthetic callback test requires a cache-update source in the candidate trace.
- Read the original Java `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java` implementation. Its `fixDummyFunctionBodies` derives body-repair targets from placeholder functions, their callers, and fallthrough callers. No specific mismatch in that Java path has yet been proved.
- The native trace indicates that the owner-body divergence appears during `Disassemble Entry Points`, before the later Shared Return candidate rejection. This expands the investigation from the downstream missing thunk to the earlier body ownership / discovery order. The evidence does not yet show why the native flow walk reaches those extra blocks.

### Problems and Resolutions

- A first lookup used the worktree's nonexistent GTA5 dossier path; the dossier exists in the main checkout, which was read without modifying it.
- A first PowerShell dossier scan passed `FileInfo` objects to `Get-Content` without using `FullName`, producing path errors. The scan was corrected and completed; it found six possible earlier backward-jump sources and three possible forward-jump cache refreshers in the address neighborhood. This result is only a candidate list because it does not prove those instructions were in the callback's scan set.
- The last callback-state trace did not retain the cache-update source. The new progress field addresses that exact evidence gap; no production decision logic was changed.

### Validation

- Passed: `services\analyzers\shared_return_calls\build.bat --test --gtest_filter=SharedReturnCallsIntegrationTest.EmitsAddressScopedCallbackAndCandidateTrace`, with `CMAKE_BUILD_PARALLEL_LEVEL=1`; build and focused test command completed in about 30.2 seconds, CTest reports 1/1 target and 0.24 seconds total test time.
- Read-only cross-check: the GTA5 Ghidra report for CB5 is a one-instruction thunk (`JMP 0x143ABCE66`); D24 is `CALL 0x140FED6B0; NOP; JMP 0x140CD3CB5`; D24's direct caller is at `0x143B9601B`; Ghidra's 142F body is only `[0x142F8D3F8-0x142F8D40B]`.
- Read-only native trace cross-check: `Disassemble Entry Points` adds `0x142F8D3F8` with ranges `[0x140CD3CB5-0x140CD3CB9]`, `[0x140CD3D18-0x140CD3D1C]`, `[0x140CD3D24-0x140CD3D2B]`, `[0x142F8D3F8-0x142F8D40B]`, `[0x143ABCE66-0x143ABCE72]`, `[0x143B9601B-0x143B9602B]`, and `[0x1444B8B1D-0x1444B8B32]`.
- No GTA5 run was made in this checkpoint. The full-profile score remains unchanged: native 148,726 functions vs. Ghidra 157,185; 8,460 oracle-only function entries, 19 body-range mismatches, one call-fixup mismatch, six thunk-status mismatches, and 285 string-output discrepancies (24,919 native vs. 24,972 Ghidra). This full-profile score includes AIF in the oracle but excludes AIF in the native run, so it is not a perfectly matched function-count comparison.
- No full-project tests were run. The earlier analyzer-wide attempt is already documented above and failed at unrelated parallel links with `LNK1102`; the isolated Shared Return test passed.

### Performance and Process Reflection

- This checkpoint took about 7 minutes wall time (06:06вЂ“06:13 UTC). Approximately 4 minutes went to inspecting the three oracle dossiers and reconciling them with the native mutation trace; the focused build/test took about 30 seconds; the remainder went to source review and documentation. The non-command breakdown is estimated.
- One failed dossier scan cost under a second and was immediately corrected. No GTA5 process, Ghidra run, or broad analyzer build was started. No agent, worktree, merge, or rebase conflict occurred.
- The useful strategy change is to trace the exact cache-primer addresses and earlier body mutations, rather than rerunning a full-profile comparison without a candidate fix. The next GTA5 diagnostic is justified only after the trace fields are built and will stop once it captures the cache-update witnesses.

### Final Outcome

The work has narrowed the investigation to an earlier native body-ownership divergence plus a downstream Shared Return boundary rejection. The cache-update witness now has focused test coverage. No analyzer correctness fix has been confirmed, the GTA5 differential counts have not improved, and the active goal remains incomplete.

## 2026-10-25 Progress Check: Correcting the Comparison Baseline

### Task Statement

Continue eliminating entity-level mismatches between the native GTA5 default analyzer profile and Ghidra. Keep AIF and Decompiler Parameter ID disabled, compare every enabled analyzer's outputs, add focused fixture coverage before behavior fixes, and use a valid matched-profile comparison before claiming parity progress.

### Execution Timeline

- 2026-10-25 06:13-06:18 UTC: Reconciled the saved Ghidra analyzer inventory, the native profile JSON, the latest entity comparison, and this report's prior status entries.
- The saved Ghidra oracle has 22 enabled analyzers. The native `gta5_default_without_aif.json` has 23 enabled analyzers. The exact set difference is `Constant Propagation`: it is enabled in native and absent from the saved Ghidra inventory. Neither inventory enabled `Aggressive Instruction Finder` or `Decompiler Parameter ID`.
- Corrected interpretation: previously recorded entity deltas are raw results from non-matched analyzer sets. A prior note incorrectly said the oracle included AIF; the saved exact analyzer list shows it did not. The missing Ghidra analyzer is Constant Propagation.

### Implementation Details

- No analyzer behavior was changed in this checkpoint. The native profile remains at [gta5_default_without_aif.json](../services/analyzers/tests/cli/gta5_default_without_aif.json).
- The saved comparison is [entity-comparison.md](../build/gta5_default_profile_oracle_20261025/entity-comparison.md); the underlying Ghidra analyzer list and GTA5 inventory are in [entity-counts.json](../build/gta5_default_profile_oracle_20261024/ghidra/entity-counts.json) and [SUMMARY.md](../build/gta5_default_profile_oracle_20261024/ghidra/SUMMARY.md).
- The next correctness comparison must either regenerate the Ghidra oracle with Constant Propagation enabled, or explicitly run a native profile with Constant Propagation disabled against the saved 22-analyzer oracle. The full default-without-AIF goal requires the former when Ghidra exposes that analyzer.

### Problems and Resolutions

- Problem: prior status reports presented the function/string counts as a full matched-profile score, and one report line attributed the Ghidra/native analyzer-set difference to AIF. This was not supported by the saved analyzer inventory.
- Resolution: corrected the interpretation here. The actual set difference is one analyzer, Constant Propagation. No conclusion that the mismatches are caused by that analyzer is justified until a matched run is available.
- Process reflection: several Shared Return fixture variants passed in both implementations, so they did not validate the GTA5 divergence; the latest trace work added diagnostic evidence but did not produce a GTA5 fix. This is real investigative progress but no parity progress. Repeating more general variants would continue the loop.

### Validation

- Read-only profile comparison: saved Ghidra list = 22 analyzers; native JSON = 23 enabled analyzer toggles; set difference = `Constant Propagation` only. AIF and Decompiler Parameter ID are absent from both.
- Latest completed raw comparison remains: native 148,726 functions vs. Ghidra 157,185; 8,460 missing native entries, 19 body-range/instruction-count rows, six thunk-status rows, one call-fixup row, and one native-only row; native/Ghidra strings 24,919/24,972 with 285 analyzer-output mismatches. These are not a valid matched-profile score because the analyzer sets differ.
- The focused Shared Return trace test passed in the preceding checkpoint (1/1 CTest target, 0.24 seconds test time). No GTA5 run or build was performed in this checkpoint.

### Performance and Process Reflection

- This status reconciliation took about 5 minutes wall time (06:13-06:18 UTC), mostly reading and comparing saved artifacts; no test/build command was run. No expensive run was repeated.
- The overall investigation has spent too much time on fixture shapes that do not reproduce the full GTA5 mismatch, and the prior status loop repeated unchanged counts. The immediate efficiency improvement is to establish a genuinely matched full-profile baseline first, then choose one analyzer/entity class from that comparison and build a fixture that reproduces its first concrete mismatch.

### Final Outcome

- GTA5 mismatch counts have not decreased. The earlier comparison was not analyzer-set matched; its counts remain useful as raw inventories only.
- Confirmed a concrete experimental defect: the Ghidra oracle lacks Constant Propagation while native enables it. No correctness fix is claimed. Next work: determine whether Ghidra exposes Constant Propagation for GTA5, then create a matched oracle or use a documented exact common profile before interpreting differential counts.

## 2026-10-25 Correction: Ghidra Analyzer Name Mapping

### Task Statement

Continue the GTA5 differential investigation without treating a native module count as a Ghidra analyzer count. Verify original Java registrations and native port mappings before deciding whether the saved oracle is missing an analyzer or whether a new full analysis is needed.

### Execution Timeline

- 2026-10-25 06:20-06:25 UTC: Started a fresh GTA5 Ghidra run with a literal `Constant Propagation` option added to the 22-name saved profile; stopped it after source inspection established that this option name is not the x86 analyzer's actual registered name. The run lasted about 4.5 minutes and produced no completed oracle artifacts.
- 2026-10-25 06:24 UTC: Compared the Java analyzer constructor, native port documentation, and the original standalone x86 script to correct the profile mapping.

### Implementation Details

- Original `ConstantPropagationAnalyzer(String processorName)` registers as `processorName + " Constant Reference Analyzer"`; for x86 the Ghidra option is `x86 Constant Reference Analyzer`. The saved Ghidra oracle already enabled that analyzer.
- Native splits the corresponding behavior across `constant_propagation` and `x86_constant_reference`. The latter also documents its relationship to `PropagateX86ConstantReferences.java`; it is not evidence that the Ghidra oracle lacked the core constant-propagation analyzer.
- Original Java source: `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java`; native port evidence: [constant_propagation/GHIDRA_PORT.md](../services/analyzers/constant_propagation/GHIDRA_PORT.md), [x86_constant_reference/GHIDRA_PORT.md](../services/analyzers/x86_constant_reference/GHIDRA_PORT.md), and [the saved analyzer inventory](../build/gta5_default_profile_oracle_20261024/ghidra/entity-counts.json).
- This supersedes the previous checkpoint's incorrect claim that the saved Ghidra oracle omitted Constant Propagation and that its differential was invalid for that reason. The saved inventory's 22 entries include the original x86 analyzer under its actual name; native's 23 toggles split that behavior into two modules. The possible extra scope from the script-derived native paths still needs entity-level validation, but analyzer counts alone do not invalidate the saved comparison.

### Problems and Resolutions

- Problem: I compared analyzer names literally and incorrectly treated native `Constant Propagation` as a missing Ghidra option. This overlooked Ghidra's processor-specific registration name.
- Resolution: use a semantic mapping table (original Java class/option -> native module(s)) rather than comparing display names or counts. Do not rerun the full Ghidra pipeline merely to add the unavailable literal option.
- The redundant attempt was interrupted early. It did not reach analysis completion, write oracle artifacts, or affect the existing saved oracle.

### Validation

- Source inspection confirms the original Java constructor builds the analyzer name from the processor name plus `Constant Reference Analyzer`; its `getDefaultEnablement()` returns true.
- Native port documentation confirms `constant_propagation` ports `ConstantPropagationAnalyzer.java`, while `x86_constant_reference` covers the x86 LEA/reference slice and cites `PropagateX86ConstantReferences.java`.
- The aborted process exited after Ctrl+C. Peak observed PyGhidra private memory was about 1.8 GiB; available RAM remained about 9.5 GiB and C: had about 15.4 GiB free. No resource failure occurred.
- No GTA5 entity counts changed. The last completed comparison remains 148,726 native vs. 157,185 Ghidra functions; 8,460 missing native entries, 19 body-range/instruction-count rows, six thunk-status rows, one call-fixup row, one native-only row, and 285 string-output discrepancies (24,919 vs. 24,972). These are unchanged raw comparison counts; no mismatch fix is claimed.

### Performance and Process Reflection

- This correction took about 7 minutes wall time (06:18-06:25 UTC). It included one unnecessary Ghidra startup/early-import attempt lasting about 4.5 minutes, then source-level mapping checks. No build or test was run.
- This was another preventable loop caused by comparing names before checking the original Java registration. For subsequent analyzers, first record the Java analyzer class and actual `getName()`/registration option, then map one or more native modules to it. Use the saved oracle and existing native trace for the next focused hypothesis; avoid another full Ghidra pass unless that mapping requires new outputs.

### Final Outcome

The prior “oracle omitted Constant Propagation” diagnosis is retracted. No GTA5 mismatch was fixed in this checkpoint. The mismatch count remains unchanged, and the active task continues from the saved differential using semantic analyzer mappings.

### Follow-up Inspection (2026-10-25 06:25-06:29 UTC)

- Inspected three missing-entry dossiers instead of rerunning analyzers. They are not one pattern: `0x14000143B` has no native instruction at its entry and no incoming reference; `0x140001432` is decoded with one incoming JUMP and no CALL; `0x14001447E` is decoded for 69 instructions and has one incoming JUMP but no CALL. This supports bucketing the 8,460 missing entries before selecting a fix; it does not prove a root cause.
- Failed diagnostic commands: an inline PowerShell category aggregator had a syntax error and exited in under a second. A revised per-file PowerShell scan produced no result at the 10-second yield and was terminated. A Python per-file scan also had no result within its 30-second yield and was interrupted. No source or test changed, and no counts were produced from these attempts.
- Reflection: opening thousands of Markdown files one-by-one is a poor way to aggregate the bucket. Stop that approach; use compact structured inputs or improve the CLI's report index so later diagnosis is bounded and repeatable. No build or tests were run.

## Continuation checkpoint (2026-10-25 06:29-06:46 UTC)

### Task Statement

Continue the active GTA5 analyzer differential investigation. Report concrete mismatch counts, avoid repeating full runs without a testable hypothesis, and use the existing Ghidra/native traces plus original Java sources to identify a high-value next step.

### Execution Timeline

- 06:29-06:33 UTC: Reconfirmed the saved entity comparison and the exact distinction between function-count delta and differential-row count.
- 06:33-06:40 UTC: Inspected the three native dossiers in the observed jump chain and searched the Ghidra differential trace for the source/target addresses.
- 06:40-06:43 UTC: Aggregated function-candidate and function-mutation events from the existing 269 MB filtered Ghidra trace.
- 06:43-06:46 UTC: Compared Ghidra `FunctionAnalyzer.added()` with native `SubroutineReferencesAnalyzer` and `AnalysisContext::set_flow_override()`.

### Implementation Details

- No source, fixture, or analyzer behavior changed. The last complete GTA5 comparison remains the saved raw baseline: native/Ghidra functions `148,726/157,185`; `8,487` function differential rows (`8,460` Ghidra-only entries, `19` body-range/instruction-count rows, `6` thunk-status rows, `1` call-fixup row, `1` native-only entry); strings `24,919/24,972` with `285` analyzer-output discrepancies. No GTA5 mismatch has been proven fixed.
- Correction to the preceding trace interpretation: the `7,185` function-add mutation events labeled `Subroutine References` are **not** reliable creator attribution. `AnalyzerTelemetry.recordDifferentialEvent()` updated `CANDIDATE_PRODUCERS` for every `function_candidate` outcome, including `observed` and `rejected`; a later listener event could therefore inherit an analyzer that merely inspected an already-existing entry. In the filtered trace, `Subroutine References` has `15,761` observed candidate events over `7,743` addresses, but only `119` unique ordinary targets with an explicit `subroutine_call_target_queued_for_function_creation` decision (plus `23` unique `thunk_target_resolved` decisions). The `7,183` unique addresses from mutation events must not be counted as functions created by that analyzer.
- Original Ghidra `FunctionAnalyzer.added()` in `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/FunctionAnalyzer.java` checks `Instruction.getFlowType().isCall()` and then each flow reference's `isCall()` before queuing the destination. The native analyzer explicitly subscribes to `flow_changed`; `set_flow_override()` changes eligible jump reference kinds to call kinds and emits that event. Therefore the simple explanation “native never rechecks a JMP after CALL_RETURN” is not supported by source: the analogous path exists in the port. The remaining likely gap is timing/scope/order or another earlier function-creation difference, which still needs a fixture reproduction.
- The exact jump-chain dossiers remain concrete examples: `0x140001432`, `0x143149C60`, and `0x143B3D20D` are absent natively, decoded and unowned, and each has one incoming native JUMP but no CALL. Ghidra later traces those relations as `UNCONDITIONAL_CALL`. This supports investigating how the target functions become available before Shared Return converts the references; it does not establish that Shared Return alone is the cause.

### Problems and Resolutions

- One inline Python trace aggregation failed under PowerShell because shell quoting split the embedded script; it exited in under a second. Re-running the same aggregation as a PowerShell here-string piped to `python -` succeeded in 3.7 seconds.
- The Ghidra trace records repeated analyzer callbacks and deferred program-change events. Event counts cannot be equated directly with the number of unique functions or attributed as sole causation. The aggregation now reports both event and unique-address counts and retains this limitation.
- Source comparison found no simple missing `flow_changed` subscription in native. Do not implement a speculative broad change; first build a fixture that exercises the ordering where a jump-to-function becomes `CALL_RETURN` and a function is queued by Subroutine References.

### Validation

- Read-only aggregation of `build/gta5_default_profile_oracle_20261024/ghidra/gta5-missing-functions-trace-12_3.jsonl`: passed in 3.7 seconds; produced event and unique-address counts above.
- Read-only source comparison: Ghidra `FunctionAnalyzer.java`, native `services/analyzers/subroutine_references/src/subroutine_references.cppm`, and `services/analyzers/shared/src/analyzer_context.cppm` were inspected. Native currently turns jump relations into call-kind references and emits `flow_changed`.
- Failed command recorded: the first inline trace aggregation command had a quoting syntax error and failed in under one second; no files were modified by it.
- No build or tests were run because this checkpoint changed no code or fixtures. No full GTA5 or Ghidra run was repeated.

### Performance and Process Reflection

- This checkpoint occupied about 17 minutes wall time from the previous checkpoint through 06:46 UTC. Investigation and trace/source reading accounted for essentially all of it; editing, building, test execution, and long waits accounted for zero. Individual trace aggregation took 3.7 seconds; the rest was bounded file/source inspection and analysis.
- No tests were run and no expensive analyzer pass was repeated. This was a targeted evidence pass, but it still produced diagnosis rather than mismatch reduction. The useful improvement is that it narrows the next experiment to a specific callback-order interaction and prevents repeating the unsupported “missing flow-change trigger” hypothesis.
- No agents, worktree conflicts, rebases, or duplicated edits occurred.

### Final Outcome

The latest saved mismatch counts are unchanged: `8,487` function differential rows and `285` string-output discrepancies. The previous claim that the filtered Ghidra trace attributed `7,183` added functions to `Subroutine References` is retracted; this was stale candidate-map attribution, not proven creator provenance. Source inspection confirms the native port has the expected basic flow-change recheck path. No fix is claimed. Next: add a small executable fixture that reproduces the observed CALL_RETURN/function-creation ordering, verify it against the original Ghidra analyzer and native focused tests, and only then choose a GTA5 experiment.

## Continuation checkpoint (2026-10-25 06:46-06:55 UTC)

### Task Statement

Continue eliminating default-profile GTA5 entity mismatches. Correct misleading analyzer provenance in the Ghidra differential trace so subsequent fixture and GTA5 evidence can identify which analyzer actually scheduled function creation.

### Execution Timeline

- 06:46-06:49 UTC: Re-read the filtered trace's scheduled/rejected candidate decisions and the Java telemetry listener; confirmed that mutation attribution was derived from the last candidate observation, not necessarily a scheduled creation.
- 06:49-06:51 UTC: Updated Ghidra telemetry to capture only scheduled candidate producers and added explicit Shared Return candidate decisions before queued creation.
- 06:51 UTC: Attempted the small-fixture differential run using the configured Ghidra installation; it failed before analysis because the installed Ghidra 12.1.3 class lacks the source-tree `configureDifferentialTrace()` method.
- 06:52-06:54 UTC: Built the source Ghidra Base module and inspected the resulting bytecode. A temporary replacement of the installed Base.jar was rejected by execution policy before command execution; the installation was not changed.

### Implementation Details

- In `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalyzerTelemetry.java`, candidate producer state is now recorded only for `function_candidate` events with outcome `scheduled`, uses the first queued producer, and is consumed when the corresponding `FUNCTION_ADDED` event arrives. `FUNCTION_CHANGED` events without an active creator are labeled `ghidra_program_change_listener` instead of inheriting a stale candidate label.
- In `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java`, the contiguous-target creation path now emits `function_candidate` events for existing targets, fallthrough rejections, and accepted queued targets, including the source address. This gives Shared Return an explicit scheduling record for the mutation listener.
- These trace changes do not alter analyzer decisions or function output. The GTA5 function/string counts remain unchanged at `8,487` function differential rows and `285` string-output discrepancies; no correctness fix is claimed.

### Problems and Resolutions

- The previous checkpoint's `7,183`-address finding was overstated: it counted mutation rows whose `analyzer` field was populated from a map updated by every candidate outcome. Re-examining the Java source and candidate events showed that many of those Subroutine References observations were rejected as already-existing functions. The report now retracts that creator attribution and records explicit schedule counts instead.
- The installed Ghidra selected by `GHIDRA_INSTALL_DIR` is version `12.1.3_PUBLIC`; the source checkout is Ghidra `12.3 DEV`. The initial fixture command exited in 6.1 seconds with `AttributeError: ... AnalyzerTelemetry has no attribute configureDifferentialTrace` because the installed Base.jar predates the source instrumentation.
- A command to copy the newly built Base.jar into the installed Ghidra directory for a temporary fixture run was blocked by execution policy before it started. No installed file was changed. Runtime validation of the new trace behavior remains pending; do not treat the source build as a runtime test.

### Validation

- Passed: `gradlew.bat :Base:jar` in the Ghidra source checkout; Gradle reported `BUILD SUCCESSFUL in 46s` (35 tasks, 2 executed).
- Passed: `git diff --check` on the two touched Ghidra Java files.
- Passed: `javap` confirmed the rebuilt Base.jar contains the new Shared Return candidate reason constants and the public differential-trace APIs.
- Failed: `scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --input services\analyzers\shared_return_calls\tests\data\test_shared_return_calls.exe --analyzers "Disassemble Entry Points,Subroutine References,Shared Return Calls" --analysis-only --max-functions 0 --differential-trace build\shared_return_attribution_probe\before.jsonl`; failed in 6.1 seconds due to the installed/source Ghidra version mismatch described above.
- Blocked before execution: temporary replacement of installed `Ghidra\Features\Base\lib\Base.jar` with the source-built JAR, to run the fixture with the new telemetry. The execution policy rejected the command; no files were copied or removed.
- No native analyzer tests or GTA5 runs were performed in this checkpoint.

### Performance and Process Reflection

- This checkpoint took about 9 minutes wall time. Approximately 5 minutes went to trace/source inspection, 2 minutes to Java edits, under 1 minute to the failed fixture attempt and result checks, and 46 seconds to the Base build; there were no long analysis waits.
- The source build gave fast compile feedback, but the fixture run exposed a version mismatch only after launch. Before the next Ghidra fixture run, use a runtime whose Ghidra version matches the source checkout or obtain a permitted isolated runtime; do not repeatedly invoke the incompatible installation.
- No parallel agents, worktree conflicts, rebases, or duplicated edits occurred. No GTA5 analysis was repeated.

### Final Outcome

The saved full-profile mismatch score is unchanged and no analyzer output fix is claimed. The Ghidra source now records candidate scheduling without treating rejected observations as creators, and Shared Return emits explicit decisions for its contiguous-target creation path. These source changes compile, but their runtime trace behavior is not yet verified because the installed Ghidra is older and the temporary install replacement was policy-blocked. The next useful experiment is the small Shared Return fixture on a matching Ghidra runtime, followed by a native comparison of the same callback order.

## Progress checkpoint (2026-10-25 06:59-07:00 UTC)

### Execution Timeline

- 06:59 UTC: Re-read the persisted GTA5 entity-comparison report and raw differential dossiers to answer the user's progress question with current, not estimated, counts.
- 06:59-07:00 UTC: Checked the trace for the proposed backward tail-JMP chain. Native dossiers contain no address-scoped candidate/mutation events for its three missing targets. The old Ghidra trace reports `Subroutine References` observing `UNCONDITIONAL_CALL` references to targets and rejecting them as already-existing entries before delayed function-mutation listener rows; because that trace predates the producer-attribution correction, those rows do not identify which analyzer created the functions.
- 06:59 UTC: One trace lookup used `native-trace.jsonl` at the wrong directory level; it failed immediately. Corrected the path to `differential/native-trace.jsonl` and used the existing per-function dossier plus filtered trace lines. No analysis was re-run.

### Implementation Details

- No analyzer behavior changed and no GTA5 discrepancy has been eliminated in this checkpoint. The last complete run remains native/Ghidra functions `148,726/157,185`, with `8,487` function discrepancy rows (`8,460` missing native, `19` body/instruction-count, `6` thunk-status, `1` call-fixup, `1` native-only). Strings remain `24,919/24,972` with `285` analyzer-output discrepancies.
- The same saved report shows additional aggregate deltas: instructions `-74,256`, references `+1,268,619` on the native side (reference taxonomies are not row-normalized), defined data `-249,095`, stack variables `-44,992`, and analysis bookmarks `-4,007`. These are inventory differences, not all proven semantic mismatches.
- The inspected concrete chain remains a hypothesis only. Native final state has decoded, unowned targets with incoming JUMPs but no CALL references; the filtered Ghidra trace shows later `UNCONDITIONAL_CALL` observations but cannot establish creation provenance. Do not implement a fix based on the stale Ghidra analyzer labels.

### Problems and Resolutions

- The proposed chain initially looked like a direct Shared Return reproduction. The current trace evidence does not establish that: Ghidra's candidate events already see exact function entries, while subsequent function mutation notifications have ambiguous/stale analyzer labels. The resolution is to mark this chain as unproven and require a matched small-fixture callback trace with valid provenance before changing Shared Return.
- The persisted native differential trace is about 612 MB, so broad manual inspection is noisy. Filtered address queries and existing per-function dossiers were used instead; no extra copy or regenerated trace was created.

### Validation

- Passed: read-only report and dossier inspection from `build/gta5_default_profile_oracle_20261025/entity-comparison.md` and `build/gta5_default_profile_oracle_20261025/differential/functions/FUN_140001432.md`.
- Passed: filtered JSONL extraction of events for the four chain addresses from `build/gta5_default_profile_oracle_20261024/ghidra/gta5-missing-functions-trace-12_3.jsonl` (2.7 seconds).
- Failed: initial native trace lookup at `build/gta5_default_profile_oracle_20261025/native-trace.jsonl` (path was incorrect; under 1 second). Re-run against the actual `differential/native-trace.jsonl` succeeded in 3.2 seconds.
- No build, analyzer tests, Ghidra run, or GTA5 run was performed. This checkpoint is evidence triage only and does not validate or implement a behavior change.

### Performance and Process Reflection

- This status checkpoint took about 4 minutes wall time; almost all time was reading and cross-checking persisted reports/traces. No long-running analysis or build was started. One path mistake cost under a second; the corrected targeted trace query took 3.2 seconds.
- Recent investigation still has not reduced the oracle diff. The useful process correction is to stop treating delayed program-change rows as creator evidence and to stop promoting a concrete-looking chain into a code hypothesis until a matched fixture reproduces its scheduling sequence.
- No agents, worktree conflicts, rebases, or duplicated edits occurred.

### Final Outcome

The honest progress answer is that there is diagnostic refinement but no confirmed GTA5 correctness progress yet: discrepancy totals are unchanged. The next step remains a short, matched fixture that captures the Shared Return scheduling path using valid candidate-creation provenance; only a reproduced native/Ghidra difference should trigger a code fix or another GTA5 pass.


## Build and stale-run correction (2026-10-25 09:15-09:29 UTC)

### Execution Timeline

- 09:15-09:25 UTC: The eight-address GTA5 retry was still using the previously built `analyzer_cli.exe`. The binary did not contain the Reference candidate-trace strings or the latest Shared Return diagnostic changes. After confirming this, I stopped that run at about 10:40 elapsed; it had no final summary and is not a correctness result.
- 09:25-09:29 UTC: Ran `build.bat analyzer_cli` explicitly. The CLI target rebuilt successfully (66/66 build steps; about 3.5 minutes by process timestamps). `rg -a` confirmed the new binary contains `TRACE reference-candidate` and `incoming_read_or_write_reference`.
- 09:29 UTC: Checked runtime capacity before restarting GTA5: 12.3 GiB physical RAM was available, and no `analyzer_cli` process remained. The complete baseline oracle files are present under `build/gta5_default_profile_oracle_20261024/ghidra/`.

### Implementation Details

- No analysis behavior or discrepancy counts changed in this checkpoint. The previous complete full-profile comparison remains the only valid GTA5 result: 148,726 matched functions versus 157,185 Ghidra functions; 8,487 function discrepancy rows; 24,919 native versus 24,972 Ghidra strings; 285 string-output discrepancy rows. These are the baseline figures recorded in the saved entity comparison, not a claimed reduction.
- The `Reference` rejection diagnostics and Shared Return trace-cost changes are now linked into `build/analyzer_cli.exe`; earlier GTA5 attempts did not exercise them. The source changes remain diagnostic-only and have not yet demonstrated lower mismatch counts.

### Problems and Resolutions

- I incorrectly treated `build.bat analyzer --test` as rebuilding the CLI. That mode rebuilt analyzer libraries and test executables, but the executable used by the GTA5 runs was a stale CLI binary. This invalidated both recent trace attempts for checking the new diagnostics. The first stale run also reported `Shared Return Calls: bad allocation` after 29:36, but its cause is still unknown and must not be attributed to the newly edited diagnostic code because that code was absent from the running binary.
- The second stale run was stopped deliberately after the binary check; it produced progress data only and no final summary. Running `build.bat analyzer_cli` resolved the build-target error. Before spending another full GTA5 pass, the next run will use that freshly verified binary and unique output paths.

### Validation

- Passed: `build.bat analyzer_cli` (66 build steps, successful link; approximately 3.5 minutes).
- Passed: `rg -a -o 'TRACE reference-candidate|incoming_read_or_write_reference' build/analyzer_cli.exe` (both diagnostic strings found).
- Passed earlier in this checkpoint: focused Reference and Shared Return fixture tests; all 32 analyzer CTest executables passed (3.11 seconds test time; the wrapper command took 70.8 seconds overall).
- Incomplete, not a comparison: the eight-address stale-binary GTA5 run stopped after about 10:40; no summary was produced. The first 128-address stale-binary run had failed after 29:36 with `bad allocation`; its partial counts remain explicitly excluded from comparisons.

### Performance and Process Reflection

- This correction checkpoint took about 18 minutes wall time from 09:11 to 09:29 UTC. About 3.5 minutes went to the explicit CLI rebuild, under 2 minutes to focused test/build validation, and about 10:40 was spent in an invalid stale-binary retry; the earlier 29:36 failed pass belongs to the preceding effort but is included here because this checkpoint established it was also stale.
- The repeated GTA5 wait came from an incorrect assumption about build mode output, not from analysis work. The guard now is to verify the CLI timestamp and required diagnostic strings after every CLI-affecting change before launching GTA5. This avoids another long run against an old binary.
- A one-off command accidentally expanded a large progress JSON field into console output and took roughly 18 seconds; future inspection should project only scalar summary fields before formatting. Available physical RAM is 12.3 GiB; the previously observed CLI peak was about 12.5 GiB working set, so memory pressure must be watched during the fresh run.
- No parallel-agent or worktree conflicts occurred.

### Final Outcome

The analyzer mismatch goal is still unmet, and there is no verified reduction in any discrepancy count. The CLI build-target mistake is resolved. The next valid step is the eight-address diagnostic run using the newly built executable, with the existing GTA5 function and string oracle files and fresh output paths.


## Fresh-CLI GTA5 trace in progress (2026-10-25 09:30-09:54 UTC)

### Execution Timeline

- 09:30 UTC: Started `build/analyzer_cli.exe` with the explicit `analyzer_cli` build, the existing default-without-AIF profile, the saved GTA5 `functions.json` and `strings.json` oracle files, eight Ghidra-only `Found Code` target addresses, separate progress/summary/bookmark/differential output paths, and dashboard/telemetry disabled.
- 09:30-09:39 UTC: CLI prepared the executable and indexed the large function oracle. The progress file was not created during this setup interval. Peak observed private memory was about 14.3 GiB; available physical RAM stayed above 2.7 GiB.
- 09:39-09:54 UTC: Analyzer work proceeded. At the latest checkpoint (23.3 minutes elapsed), Disassemble Entry Points reported 6,187,555 instructions and 3,107 function candidates; Reference had run 12 times for 148.9 seconds and emitted 341,643 events; Stack had run twice for 65.3 seconds and emitted 1,095,802 events; Create Address Tables had run three times for 62.9 seconds; ASCII Strings had run twice for 20.6 seconds and emitted 8,798 events; Constant Propagation had run 19 times for 229.8 seconds; Decompiler Switch Analysis had run 13 times for 119 seconds. Condense Filler Bytes was active at 32,768/38,080 selected filler runs. The reported native function count was 148,726, unchanged from the prior complete run. The CLI remains active; no final summary is available yet.

### Implementation Details

- The current [progress file](../build/gta5_default_profile_oracle_20261025_reference_trace_fresh_cli/progress.json) exposes live analyzer states, invocation counts, elapsed microseconds, input-address/event counts, emitted-event counts, work phases, and address-scoped trace details. At the checkpoint, history had dropped zero events and the live oracle error list contained one entry.
- The one live oracle error is the pre-existing native-only function entry `0x14137d408` reported by Subroutine References. It matches the single native-only row in the prior completed comparison; it is not evidence of a new regression or a correction.
- Eight sampled Ghidra bookmarks were verified in [`bookmarks.json`](../build/gta5_default_profile_oracle_20261024/ghidra/bookmarks.json); all say `Found code from operand reference`. Native Reference emitted candidate decisions for seven of them: `0x1400013e4` rejected for pseudo-instruction overlap; `0x140a2c750`, `0x140a329d8`, `0x140c7f1bc`, `0x140c85e04`, and `0x140cd5c3c` rejected for overlap with an existing listing instruction; `0x14135f6e7` rejected because a jump targets its own fallthrough. No candidate decision has appeared for `0x144284141` yet. The trace also contains 29 selected-target reference snapshots, later 32, including incoming DATA references to `0x14135f6e7` from x86 Constant Reference and Constant Propagation.
- Source comparison: `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java` calls `PseudoDisassembler.isValidSubroutine(target, instr == null)`, and emits the bookmark only for instruction-originated candidates. `GHIDRA_SOURCE_DIR/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java` rejects conflicting pseudo instructions, offcut branch targets, and a jump to its own fallthrough. The corresponding checks in [`reference.cppm`](../services/analyzers/reference/src/reference.cppm) currently report these same rejection classes. A possible difference in Listing state or analyzer scheduling when Ghidra accepts the final bookmarks remains a hypothesis; no behavior change has been made from this evidence alone.

### Problems and Resolutions

- The correct CLI takes longer than the earlier untraced complete pass so far (23.3 minutes versus 17:19.982 CLI elapsed in the saved baseline). It is still running with available RAM and no dropped progress history. This run includes address traces and fresh differential generation, so its timing is diagnostic, not a comparable benchmark. The final runtime and exact mismatch totals remain pending.
- The eight-address trace distinguishes actual pseudo-code rejection reasons for seven targets from `0x144284141`, where no native candidate was recorded. That makes the next investigation narrower, but it does not yet establish why Ghidra's final listing contains the bookmark. No fixture fix or GTA5 mismatch reduction is claimed.

### Validation

- Passed: fresh CLI link and binary-string verification as recorded above.
- Passed earlier in this task: focused Reference and Shared Return fixture tests, plus 32/32 analyzer CTest executables.
- Running: full native GTA5 default-without-AIF analysis against the saved function and string oracles; current output directory is `../build/gta5_default_profile_oracle_20261025_reference_trace_fresh_cli/`.
- Not run in this interval: a Ghidra GTA5 rerun or new fixture. The matched small fixture remains the next step after the current full pass completes and memory is released.

### Performance and Process Reflection

- The fresh traced pass has consumed about 24 minutes wall time as of this update; it spent roughly the first 9 minutes preparing/indexing the oracle, then entered analyzer work. At the last sample the native process used about 13.6 GiB working set / 15.9 GiB private memory, with 4.4 GiB physical RAM available. These figures fluctuate and the analysis is still running.
- Compared to the earlier stale-binary attempts, this pass is now testing the intended build. The unnecessary stale retries cost about 10:40 and 29:36, respectively; the first also ended in `bad allocation`. The guard now requires both a successful `analyzer_cli` build and diagnostic-string verification before launching GTA5.
- No parallel agents, worktree conflicts, or duplicate edits occurred. No full backend tests were run or requested; analyzer-focused tests are the relevant validation for this work.

### Final Outcome

Interim only: GTA5 analysis is still running, the final function/string/body-range totals are pending, and no mismatches have yet been fixed. The fresh CLI has produced concrete per-address Reference evidence for seven sampled Ghidra `Found Code` bookmarks and has identified one sampled address with no native candidate event. The task remains active.


## Fresh-CLI run completed (2026-10-25 09:54-09:59 UTC)

### Execution Timeline

- 09:54-09:57 UTC: Analyzer work finished, followed by generation of the per-function and per-string differential dossiers and the final summary. The final CLI output arrived after differential generation, which explains why `summary.json` was not yet present while the progress file already showed analysis complete.
- 09:57 UTC: Retrieved the complete CLI summary and compared it with the saved full baseline report.

### Implementation Details

- Final output is under [`gta5_default_profile_oracle_20261025_reference_trace_fresh_cli`](../build/gta5_default_profile_oracle_20261025_reference_trace_fresh_cli/). The [function differential index](../build/gta5_default_profile_oracle_20261025_reference_trace_fresh_cli/differential/index.md) lists 8,487 function dossiers; the [string differential index](../build/gta5_default_profile_oracle_20261025_reference_trace_fresh_cli/strings-differential/index.md) reports 285 analyzer-output mismatches and 256 sampled mismatch dossiers.
- The native result exactly matches the previous complete baseline counts: 148,726 native functions versus 157,185 Ghidra functions; 8,487 function discrepancy rows (8,460 missing native, 19 body-range/instruction-count, 6 thunk-status, 1 call-fixup, and 1 native-only); live oracle errors 8,481. Strings are 24,919 native versus 24,972 Ghidra, with 285 analyzer-output mismatches. Instructions are 6,307,436 versus 6,381,692. Found Code bookmarks are 3,839 native versus 8,000 Ghidra (4,166 Ghidra-only bookmark rows). No function, body-range, string, or bookmark discrepancy count improved.
- The new [summary JSON](../build/gta5_default_profile_oracle_20261025_reference_trace_fresh_cli/summary.json) reports CLI elapsed `00:26:42.411` and analysis elapsed `00:24:24.641`, compared with the previous complete run's `00:17:19.982` CLI and `00:16:35.869` analysis elapsed. The traced run is therefore 9:22.429 longer end-to-end and 7:48.772 longer in analysis. It includes address tracing and fresh differential output; this is not a controlled performance comparison.
- The sampled Reference decisions and original Java comparison remain diagnostic evidence only. The seven observed candidate rejection categories match Ghidra's `PseudoDisassembler` validity gates; one sampled Ghidra bookmark still has no native candidate event. A difference in the Listing state or scheduling at callback time is plausible, but is not yet proven. No analyzer behavior was changed from this full pass.

### Problems and Resolutions

- The analysis progress reached its terminal state before the CLI finished emitting its output files. An early file check incorrectly suggested `summary.json` was missing; the process was still alive, generating 8,487 function dossiers and the string report. Polling the already-running command once more yielded the final console summary and exit code 0. No rerun was needed.
- One output-reading command expanded a nested 10 MB JSON object into the console and was truncated; later reads projected only the required scalar fields. A guessed `differential/entity-comparison.md` path was absent because the CLI writes `differential/index.md`; the correct report was read. An initial PseudoDisassembler path search and an unparameterized Tempo docs request also failed quickly; the exact source path and required `basic` documentation topic resolved those lookups. These were tooling/path errors, not analyzer failures.

### Validation

- Passed: `build.bat analyzer_cli`; linked binary contains the new Reference trace strings.
- Passed earlier in this checkpoint: focused Reference and Shared Return tests, and 32/32 analyzer CTest executables.
- Passed: complete native GTA5 run exited 0 with `completed_with_tolerated_errors`; analysis was complete and all configured outputs were generated.
- Passed: final count comparison against `build/gta5_default_profile_oracle_20261025/entity-comparison.md`; all major discrepancy counts are unchanged.
- Not run: a new Ghidra GTA5 analysis or a new fixture. No behavior fix has been proposed yet; a focused fixture must precede the next behavior experiment.

### Performance and Process Reflection

- The traced full pass took 26:42.411 wall time end-to-end and 24:24.641 in analysis. The prior baseline took 17:19.982 and 16:35.869, respectively. Analyzer-stage timings are not directly comparable because this pass included eight trace addresses and the current environment was not isolated. Key current aggregate analyzer times were Disassemble Entry Points 227.344 s, Shared Return Calls 170.190 s, Constant Propagation 226.563 s, Reference 132.946 s, and Create Address Tables 32.401 s.
- Analyzer build-and-test validation was run once for this checkpoint (70.8 seconds overall, with 3.11 seconds recorded test time). The explicit CLI build was run once (about 3.5 minutes). The full native run was started once on the correct binary and completed; the previous two attempts were stale-binary retries and are documented above.
- About 9 minutes of the valid run elapsed in executable/oracle preparation before the progress file appeared. The per-address progress file then exposed all analyzer states and instruction/reference counts without dropped history. Differential report generation added about 2:17 after analysis marked itself complete.
- The main process mistake was the earlier confusion between `analyzer` and `analyzer_cli` build modes. This is now guarded by explicit CLI binary string verification. Future large runs should avoid enabling native full-function differential generation unless its dossiers are needed; for address tracing, the final function count, bookmark export, and targeted progress trace may be enough to shorten turnaround.
- No parallel-agent, worktree, merge, or duplicated-edit conflicts occurred.

### Final Outcome

This run completed and gave a reliable no-change result: current function, body-range, string, and Found Code bookmark discrepancy totals equal the previous full baseline. Diagnostic progress is real but correctness progress is not: seven selected Ghidra `Found Code` targets have native rejection reasons, while one has no native candidate event. The next step is to build a small fixture around the first reproducible rejection/scheduling hypothesis, run it through native and Ghidra, and only then change analyzer behavior. The overall mismatch-elimination task remains active.


## Progress checkpoint (2026-10-25 09:11-09:15 UTC)

### Task Statement

Continue eliminating GTA5 oracle mismatches for all analyzers enabled by the default test profile, excluding AIF, Decompiler Parameter ID, and other explicitly disabled analyzers. Compare each analyzer's entity outputs, add focused fixtures before behavior fixes, and validate changes on GTA5. The previous run's function and string counts are the current complete baseline; this checkpoint adds address-filtered Reference diagnostics for Ghidra-only Found Code bookmarks and validates the diagnostic path before another GTA5 pass.

### Execution Timeline

- 09:11-09:12 UTC: Added first-failure reason codes to Reference's bounded pseudo-subroutine proof and address-filtered progress events for selected code targets. Added aggregate rejection fields to the Reference structured completion log.
- 09:12 UTC: Added fixture assertions for a valid instruction-derived code target and a read-access target rejected by Reference. Updated Reference port and module documentation.
- 09:12-09:13 UTC: Focused tests passed: the Reference test binary ran two selected cases in 0.29 seconds. A subsequent analyzer build with tests took 70.8 seconds and reported all 32 analyzer CTest entries passed in 3.11 seconds. Direct Shared Return and Reference test runs passed in 0.41 seconds and 0.43 seconds.
- 09:13 UTC: A first 128-address GTA5 trace run completed its CLI process with Shared Return Calls: bad allocation after 29:36 wall time. Its progress history reached the 5,000-event cap and dropped 9,536 events; the Reference trace rows were not retained.
- 09:13-09:14 UTC: Identified avoidable trace overhead in Shared Return: selected source membership used a linear scan over every jump candidate, and each unique scope forced a full progress JSON rewrite. Changed membership to binary search over the address-sorted candidates and kept scope checkpoints on the bounded write interval; candidate decisions remain immediate.
- 09:14 UTC: Rebuilt with build.bat analyzer --test --gtest_filter=SharedReturnCallsIntegrationTest.EmitsAddressScopedCallbackAndCandidateTrace:ReferenceAnalyzerTest.CreatesFoundCodeBookmarkForInstructionDerivedSubroutine:ReferenceAnalyzerTest.DoesNotDisassembleReadAccessTargetsAsCode; all 32 analyzer CTest entries passed. Direct selected Shared Return and Reference tests passed.
- 09:14 UTC: Started a second GTA5 default-profile pass with eight evenly spaced Ghidra-only Found Code addresses, the existing functions and strings oracles, cache disabled, and progress/summary/bookmark outputs under build/gta5_default_profile_oracle_20261025_reference_trace_8/. This run is still active at checkpoint time.

### Implementation Details

- Native Reference now returns a stable rejection_reason from its temporary pseudo-flow proof for decode failure, instruction overlap, branch target into an instruction interior, defined-data overlap, incoming references, fallthrough overflow, a one-instruction proof, and other first-failure gates. Selected destinations also report whether they were accepted, already owned/listed, excluded by a read/write relation, used for calculation, or not disassemblable. Address mappings are retained only for explicitly configured trace targets.
- Reference's existing completion log now emits proof-attempt/rejection, data-access/calculation/existing-code rejection, and instruction-proof totals already present as span attributes. The focused fixture captures accepted and rejected address decisions without changing analyzer output.
- Shared Return's diagnostic membership check now performs logarithmic lookup over the sorted candidate vector instead of a full scan per selected trace address. The CLI throttles unique scope trace file writes; the event history remains bounded at 5,000 items.
- The first diagnostic GTA5 pass was incomplete and is not a correctness comparison. Its saved summary reports 147,858 exact functions, 8,916 missing/pending functions, 411 body mismatches, 9,333 total oracle errors, and 285 string-output mismatches before Shared Return failed. This is worse than the prior complete baseline (148,726/157,185 functions, 8,487 function discrepancy rows, 285 string-output discrepancies) because analysis did not finish; no reduction or regression in final analyzer behavior is inferred.
- The failed run recorded 39 Shared Return invocations and about 1,032,478 ms aggregate analyzer time, versus 36 invocations and about 87,379 ms in the previous complete report. The wide trace and forced progress writes are likely contributors to the diagnostic slowdown; the exact bad allocation root cause is not established. The retry uses eight addresses and the optimized diagnostic path.

### Problems and Resolutions

- The first targeted GTA5 run did not reach a valid final comparison: Shared Return raised bad allocation, and the 5,000-entry progress history discarded the earlier Reference checkpoints. The run's partial counts are preserved as failure evidence, not presented as a full result.
- Inspection found an O(number of jump candidates × number of trace addresses) membership scan in diagnostic code and forced progress-file replacement for each scope transition. The code now uses binary search over ordered candidates and throttles scope writes. These changes affect only diagnostics; Shared Return candidate behavior is unchanged.
- One initial build command failed in under one second because PowerShell requires .\build.bat syntax. The command was rerun correctly and completed successfully.
- The current eight-address GTA5 run is not complete yet; no Reference decision trace or new final counts are claimed at this point.

### Validation

- Passed: build.bat analyzer --test --gtest_filter=... (70.8 seconds overall; 32/32 analyzer CTest entries passed, 3.11 seconds test time).
- Passed: analyzer_shared_return_calls_tests.exe --gtest_filter=SharedReturnCallsIntegrationTest.EmitsAddressScopedCallbackAndCandidateTrace (one test, 0.41 seconds).
- Passed: analyzer_reference_tests.exe --gtest_filter=ReferenceAnalyzerTest.CreatesFoundCodeBookmarkForInstructionDerivedSubroutine:ReferenceAnalyzerTest.DoesNotDisassembleReadAccessTargetsAsCode (two tests, 0.43 seconds).
- Failed, environment/resource outcome: first 128-address GTA5 diagnostic pass; CLI summary reports Shared Return Calls: bad allocation, wall time 29:36, incomplete oracle run. Progress history dropped 9,536 events after its 5,000-item cap. The saved summary and progress files are under build/gta5_default_profile_oracle_20261025_reference_trace/.
- Running: second eight-address GTA5 pass using the unchanged default test profile and existing GTA5 oracles. Output is under build/gta5_default_profile_oracle_20261025_reference_trace_8/.
- Passed: git diff --check for the touched Reference, Shared Return, CLI progress, and documentation paths.

### Performance and Process Reflection

- This checkpoint took about 4 minutes before the second GTA5 process started. Roughly 2 minutes went to code/documentation edits, 71 seconds to build plus registered analyzer tests, under one second per direct focused test process, and about 30 minutes to the failed full diagnostic run in the prior portion of this continuing task.
- The 128-address diagnostic was too broad: it activated Shared Return tracing for many selected addresses, increased the progress-history churn, and failed before producing retained Reference evidence. The corrective retry limits tracing to eight stratified targets and removes the identified diagnostic hot-path amplification.
- The analyzer build invoked the analyzer-mode test suite (32 executables) even though a GoogleTest filter was supplied; the two relevant cases were then run directly to make their result explicit. No full backend test suite or Ghidra pass was run.
- No parallel agents, worktree conflicts, rebases, or duplicated work occurred.

### Final Outcome

Reference now has bounded address-level rejection diagnostics and focused tests; Shared Return diagnostics avoid the identified wide-trace hot path and per-scope forced writes. No analyzer correctness fix or GTA5 mismatch reduction is claimed. The retry is in progress; after it completes, inspect retained Reference checkpoints and compare all final entity counts against the existing complete baseline before choosing a behavior hypothesis.

## Reference callback-state fixture checkpoint (2026-10-25 10:06-10:12 UTC)

### Execution Timeline

- 10:06 UTC: Verified the renamed jump-to-next fixture files exist and found stale old names in their contents and the C++ test.
- 10:07-10:09 UTC: Built the analyzer test targets and ran the analyzer CTest set. One Reference test failed because the renamed executable was still the old binary, whose export table retained the old symbol. The other 31 analyzer test executables passed.
- 10:09 UTC: Rebuilt the fixture executable with `cmd /c build_jump_to_next.bat`; the regenerated export now matches `reference_jump_to_next_entry`.
- 10:09 UTC: Ran the new C++ case directly; it passed. Ran the full Reference test executable directly; all 47 tests passed in 2.9 seconds wall time.
- 10:10 UTC: Re-ran the matched Ghidra fixture through the required wrapper. Ghidra completed successfully in 16.9 seconds and reported the expected bookmark/final-state combination.
- 10:11-10:12 UTC: Updated the Reference fixture README, module README, port evidence, and this report with the observation and its limits.

### Implementation Details

- Added `reference_jump_to_next.asm`, its deterministic PE builder, and a PyGhidra runner. The fixture's LEA exposes an otherwise-unlisted target whose first instruction is an unconditional jump to the next instruction. The matched Ghidra run accepts and records that target as `Found Code`, then a fresh final-state `PseudoDisassembler.isValidSubroutine(target, false)` call returns false after the target has been disassembled. This follows the Java ordering in `OperandReferenceAnalyzer`: it validates before scheduling the target, then writes the bookmark from the accepted set after scheduling.
- Added `ReferenceAnalyzerTest.RetainsFoundCodeBookmarkAfterAcceptedJumpTargetBecomesListed`, which seeds the same x86-derived DATA relation and verifies native Reference creates the target instruction and Found Code bookmark. Native and Ghidra both pass this fixture, so it is evidence about temporal state and a guard against inferring callback decisions from final Listing state; it is not a GTA5 mismatch fix.
- Updated [`reference/tests/data/README.md`](../services/analyzers/reference/tests/data/README.md), [`reference/README.md`](../services/analyzers/reference/README.md), and [`reference/GHIDRA_PORT.md`](../services/analyzers/reference/GHIDRA_PORT.md) to describe the fixture and the inference boundary.

### Problems and Resolutions

- The first CTest attempt failed the new case because renaming the generated executable did not rewrite the export name embedded inside that binary. `dumpbin /exports` showed the old export `reference_jump_fallthrough_entry`; rebuilding via the fixture's updated script corrected it. This was a stale-fixture artifact, not an analyzer rejection.
- An earlier version of the Ghidra script expected final-state pseudo-validation to remain true and failed after 25.1 seconds. The observed bookmark plus a false final-state check is the intended fixture result; the script was corrected, and the rerun passed. The renamed/current fixture also passed in 16.9 seconds.
- The fixture does not yet account for the unchanged GTA5 mismatch totals. The current evidence supports a narrow analysis-order fact only; the GTA5 address-level reason still needs a fixture that reproduces the same native rejection while matching Ghidra's actual acceptance.

### Validation

- Passed: `cmd /c build_jump_to_next.bat` (2.9 seconds).
- Build plus analyzer CTest ran once via `build.bat analyzer --test --gtest_filter=ReferenceAnalyzerTest.RetainsFoundCodeBookmarkAfterAcceptedJumpTargetBecomesListed` (about 84 seconds wall time). CTest launched all 32 analyzer entries; 31 passed and Reference failed on the stale embedded export noted above.
- Passed after rebuilding the PE: `build/services/analyzers/reference/analyzer_reference_tests.exe --gtest_filter=ReferenceAnalyzerTest.RetainsFoundCodeBookmarkAfterAcceptedJumpTargetBecomesListed` (about 1 second, one test).
- Passed: `build/services/analyzers/reference/analyzer_reference_tests.exe` (2.9 seconds wall time; all 47 tests).
- Passed: `scripts\\run_ghidra_python.bat services\\analyzers\\reference\\tests\\data\\run_ghidra_jump_to_next.py services\\analyzers\\reference\\tests\\data\\test_reference_jump_to_next.exe . build\\reference_jump_to_next_ghidra.json` (16.9 seconds); result: entry `0x140001000`, target `0x140001008`, final `JMP 0x14000100a`, `pseudo_subroutine_valid=false`, and the expected Found Code bookmark.
- Not run: another GTA5 analysis. The valid fresh full run already confirmed unchanged totals and a new 24-minute pass would not validate this fixture more strongly.

### Performance and Process Reflection

- This checkpoint took about 6 minutes. Approximately 84 seconds went to CMake regeneration/build plus the analyzer CTest launch, 2.9 seconds to fixture rebuilding, 2.9 seconds to the direct full Reference test binary, and 16.9 seconds to Ghidra fixture analysis. The initial Ghidra expectation failure took 25.1 seconds in the preceding fixture iteration.
- The CTest wrapper's `--gtest_filter` does not prevent the analyzer mode from starting every registered analyzer test executable. Running the feature test binary directly after the wrapper build was the faster focused validation and exposed the single failing case clearly.
- No analyzer behavior was changed and no mismatch count was reduced. No parallel-agent or worktree conflicts occurred.

### Final Outcome

The Reference fixture now reproduces and records Ghidra's callback-time acceptance followed by a false final-state pseudo-validity check, and the full Reference unit/integration executable passes. GTA5 remains at 8,487 function discrepancy rows and 285 string-output mismatches. The task is still active; this fixture narrows the investigation but does not yet justify a behavior change.

## CMOV instruction-flow mismatch checkpoint (2026-10-25 10:20-10:32 UTC)

### Task Statement

Continue reducing differences between the current native default analyzers and the saved GTA5 Ghidra oracle. Keep the existing analyzer set and GTA5 oracle workflow, inspect the original Ghidra Java implementation when native behavior differs, add a small native/Ghidra fixture before relying on a GTA5 hypothesis, and preserve focused validation. The immediate investigation follows up on a Ghidra-only `Found Code` candidate whose native pseudo-subroutine proof rejected a path containing `CMOVL`.

### Execution Timeline

- 10:20-10:23 UTC: Rechecked the saved differential totals and traced the selected Ghidra path to `CMOVL` at `0x143C088E1`. The native p-code had an internal `CBRANCH` whose resolved target equaled instruction fall-through; native flow extraction mislabeled it as an external conditional branch.
- 10:23 UTC: Added `SleighRuntime.DecodesConditionalMoveAsFallThrough` first. The initial focused Sleigh test failed as expected: native returned `conditional_branch`, not `none` (11 seconds including incremental build).
- 10:24 UTC: Implemented constructor-template destination inspection. A first wider probe also expected LOCK CMPXCHG to become fall-through; it failed after 5 seconds. Inspection of the original x86 semantics showed CMPXCHG has a different internal relative-label branch sequence, so the unsupported expectation was reverted and its existing conditional-flow assertion retained.
- 10:24 UTC: Focused Sleigh validation passed after that correction: `build.bat sleigh --test` completed in 7.1 seconds, including the full Sleigh runtime test executable.
- 10:25 UTC: Extended the Reference Found Code fixture so its target jumps over one NOP to `CMOVL; RET`; rebuilt the PE in 1.8 seconds. The required PyGhidra wrapper completed in 7.3 seconds and confirmed `CMOVL`, `FALL_THROUGH`, `cmov_is_fallthrough=true`, the expected Found Code bookmark, and no target function.
- 10:26 UTC: The focused analyzer build with `ReferenceAnalyzerTest.CreatesFoundCodeBookmarkForInstructionDerivedSubroutine` completed in 28.8 seconds and all 32 CTest entries returned success (the wrapper launches them even with a GoogleTest filter). Direct execution of the two relevant Reference cases passed in 0.6 seconds.
- 10:27-10:28 UTC: Found that the previously reported eight-address GTA5 retry ended without a summary: its console contains `Access is denied` while replacing the progress JSON, `progress.json.tmp` remains, and no analyzer CLI process is active. It is not a correctness result. Do not infer its partial counters.
- 10:28 UTC: Recorded the fresh, valid baseline: functions `148,726 / 157,185`, `8,487` function-differential rows (`8,460` Ghidra-only, `19` body-range/instruction-count, `6` thunk, `1` call-fixup, `1` native-only); strings `24,919 / 24,972`, `285` output mismatches; Found Code bookmarks `3,839 / 8,000`.

### Implementation Details

- [`services/sleigh/sleigh_runtime_adapter.cppm`](../services/sleigh/sleigh_runtime_adapter.cppm) now walks the selected Sleigh constructor tree through ordinary `BUILD` directives and retains each `CBRANCH` destination template kind. A branch to `JUMP_NEXT` contributes Ghidra's `BRANCH_TO_END`; a branch to `JUMP_START` remains internal. Flow mapping consumes these template facts while preserving raw emitted p-code. `CROSSBUILD` and delay-slot templates intentionally fall back to the old p-code-only classifier until their secondary parse trees are joined to this walk.
- [`services/sleigh/tests/sleigh_runtime_tests.cppm`](../services/sleigh/tests/sleigh_runtime_tests.cppm) adds a raw-byte CMOV regression and retains tests for genuine `JZ`, direct JMP/CALL, and CMPXCHG flows.
- [`services/analyzers/reference/tests/data/reference_found_code_bookmark.asm`](../services/analyzers/reference/tests/data/reference_found_code_bookmark.asm) now gives the discovered target a JMP path to CMOVL. The existing native analyzer test verifies the target is decoded, the CMOV flow is `none`, and the Found Code bookmark is added. The Ghidra script now records the CMOV flow and asserts it is fall-through.
- Updated Sleigh and Reference `README.md` / `GHIDRA_PORT.md` files with the constructor-flow contract, source evidence, test, and unsupported secondary-template limitation.
- Source comparison used `GHIDRA_SOURCE_DIR/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/plugin/processors/generic/ConstructorPcodeTemplate.java` (`adjustFlowFlags`), `ConstructorInfo.java` (`getFlowType`), and `GHIDRA_SOURCE_DIR/Ghidra/Processors/x86/data/languages/ia.sinc` (CMOV semantics).
- This fixture establishes one corrected flow classification, not a reduced GTA5 function or string count. The full GTA5 comparison after rebuilding the CLI is pending.

### Problems and Resolutions

- The first new CMOV test failed on the intended baseline and exposed the classifier bug. The correction reads template destination types instead of guessing from resolved p-code addresses.
- An exploratory expectation that CMPXCHG should be fall-through was incorrect for its distinct internal `goto <equal>` sequence. The original `ia.sinc` semantics were inspected and the test was restored to its prior conditional-flow expectation; no CMPXCHG behavior change is claimed.
- The prior eight-address GTA5 CLI run produced no final summary because its progress JSON atomic replacement failed with Windows `Access is denied`. Its leftover temporary progress file is evidence of an incomplete run, not analyzer failure or success. The next full run uses a fresh output directory and no address tracing to avoid this diagnostic write path.
- The full GTA5 discrepancy totals have not yet been remeasured after the flow fix. Current reported counts remain the last completed baseline.

### Validation

- Failed baseline reproduction: `build.bat sleigh --test --gtest_filter=SleighRuntime.DecodesConditionalMoveAsFallThrough:SleighRuntime.DecodesLockedCmpxchg:SleighRuntime.DecodesReferenceInstructionFamilies` (10.9 seconds; CMOV and the intentionally premature CMPXCHG expectation failed, existing reference vectors passed).
- Passed: `build.bat sleigh --test` (7.1 seconds; full Sleigh runtime executable passed after restoring CMPXCHG's existing expectation).
- Passed: `cmd /c services\analyzers\reference\tests\data\build_found_code_bookmark.bat` (1.8 seconds).
- Passed: `scripts\run_ghidra_python.bat services\analyzers\reference\tests\data\run_ghidra_found_code_bookmark.py services\analyzers\reference\tests\data\test_reference_found_code_bookmark.exe . build\reference_cmov_ghidra.json` (7.3 seconds; Ghidra CMOV flow was `FALL_THROUGH` and Found Code was present).
- Passed: `build.bat analyzer --test --gtest_filter=ReferenceAnalyzerTest.CreatesFoundCodeBookmarkForInstructionDerivedSubroutine` (28.8 seconds; all 32 analyzer CTest entries exited successfully; only the selected GoogleTest case ran in the Reference executable).
- Passed: `build\services\analyzers\reference\analyzer_reference_tests.exe --gtest_filter=ReferenceAnalyzerTest.CreatesFoundCodeBookmarkForInstructionDerivedSubroutine:ReferenceAnalyzerTest.RejectsConditionalJumpTargetEqualToFallthrough` (0.6 seconds; both cases passed).
- Failed/incomplete older run discovered during checkpoint: `build\gta5_default_profile_oracle_20261025_reference_trace_8\` has no summary and its console reports progress JSON replacement access denied. It is excluded from all counts.
- Not run yet: post-fix full GTA5 profile. It costs roughly 24-25 minutes and should run only after the updated `analyzer_cli.exe` is rebuilt.
- Not run: full backend tests, per the active focused-analyzer validation strategy.

### Performance and Process Reflection

- This checkpoint covered roughly 12 minutes wall-clock. Direct tests and fixture build/Ghidra analysis consumed under 20 seconds combined; the analyzer wrapper build/test took 28.8 seconds. Most remaining time was source investigation, reviewing Java flow flags, and maintaining reports/docs.
- Two short unsuccessful validations were useful: the red CMOV baseline isolated the defect, and the CMPXCHG expectation failure prevented an unsupported broad behavior change. Each took under 12 seconds.
- The analyzer build mode ran all 32 registered CTest executables despite a GoogleTest filter; direct test-binary execution remains the more precise follow-up. No full backend suite was run.
- No parallel agents, worktree conflicts, rebases, or duplicated edits occurred. The earlier CLI progress writer access-denied failure lost an unknown amount of compute; because no final summary was saved, elapsed analysis time and partial entity counts are not safely inferable.
- A similar diagnosis can be faster by starting from the exact mismatching address, inspecting original constructor metadata before touching analyzer gates, and keeping one portable fixture that proves both Ghidra and native behavior. After a local pass, one full GTA5 run is needed to measure aggregate impact.

### Final Outcome

One concrete native/Ghidra flow discrepancy is fixed and reproduced by both a Sleigh byte-level test and a Reference PE fixture. The saved GTA5 counts remain unchanged until a post-fix full run completes. The run must use a freshly rebuilt analyzer CLI, a fresh output directory, the current default-without-AIF profile and saved GTA5 oracles, with cache disabled and address tracing off. The overall mismatch-elimination goal remains active.


## 2026-10-25 Full GTA5 Checkpoint

### Task Statement

Continue eliminating native/Ghidra mismatches for the GTA5 default analyzer profile with AIF and Decompiler Parameter ID excluded. Validate proposed behavior changes on small matched native/Ghidra fixtures before running GTA5. Keep cache disabled and report numeric deltas honestly.

### Execution Timeline

- Rebuilt `analyzer_cli.exe` after the CMOV flow-classification change (`.\build.bat analyzer_cli`, 41.1 seconds).
- Ran the complete GTA5 profile with cache disabled, no address trace, and a fresh result directory. Analysis finished in 573.427 seconds; total CLI elapsed time was 600.927 seconds.
- Checked the specific GTA5 address `0x14135F6E7`; it remains absent from the native Found Code bookmark set.
- Re-ran focused native Sleigh and Reference regression tests; all seven selected cases passed.
- Ran `git diff --check`; exit code 0, with only existing LF-to-CRLF normalization warnings.

### Implementation Details

- The preceding checkpoint's CMOV change makes native constructor-template flow classification agree with Ghidra for conditional-move instructions. It has Sleigh-level and Reference analyzer fixture coverage.
- Current GTA5 function differential report: 8,379 rows, down from 8,487 in the preceding completed run. Categories: 8,346 missing native entries, 22 body-range differences, 7 thunk-status differences, 3 native-only entries, and 1 call-fixup difference. The live oracle error count is 8,372 because it does not count the 7 thunk-status-only rows.
- Current inventory: native 148,842 functions against 157,185 oracle functions; 24,919 native strings. The string differential report has 283 mismatch rows, two fewer than before. Native Found Code bookmarks increased from 3,839 to 3,990; the saved Ghidra comparison contains 8,000.
- These are run-to-run deltas, not a controlled attribution to the CMOV code change alone: the preceding saved baseline used different diagnostics/configuration. The targeted GTA5 address remains unresolved, so the aggregate improvement does not prove that the inspected address was fixed.

### Problems and Resolutions

- The specific hypothesized mismatch at `0x14135F6E7` did not resolve. The fixture establishes that CMOV flow classification is one real compatibility correction, but it is insufficient to explain that GTA5 case.
- The run completed and saved summary and differential reports. A memory sample during report finalization showed approximately 9.3 GB working set; this is an observed sample, not a verified peak.
- The remaining gap is large: 8,346 oracle functions are absent natively. Further address-level cause analysis is required; broad correctness is not established.

### Validation

- Passed: `build\services\sleigh\tests\sleigh_runtime_tests.exe --gtest_filter=SleighRuntime.DecodesConditionalMoveAsFallThrough:SleighRuntime.DecodesLockedCmpxchg:SleighRuntime.DecodesReferenceInstructionFamilies:SleighRuntime.DecodesDirectJump:SleighRuntime.DecodesDirectCall` (5 tests, about 0.12 seconds test time).
- Passed: `build\services\analyzers\reference\analyzer_reference_tests.exe --gtest_filter=ReferenceAnalyzerTest.CreatesFoundCodeBookmarkForInstructionDerivedSubroutine:ReferenceAnalyzerTest.RejectsConditionalJumpTargetEqualToFallthrough` (2 tests, about 0.12 seconds test time).
- Passed: `git diff --check` (exit code 0; line-ending warnings only).
- Passed full GTA5 differential command: `analyzer_cli.exe --exe <GTA5.exe> --config services\analyzers\tests\cli\gta5_default_without_aif.json --oracle build\gta5_default_profile_oracle_20261024\ghidra\functions.json --strings-oracle build\gta5_default_profile_oracle_20261024\ghidra\strings.json --differential-report build\gta5_default_cmov_flow_fix_20261025\differential --strings-differential-report build\gta5_default_cmov_flow_fix_20261025\strings-differential --progress-json build\gta5_default_cmov_flow_fix_20261025\progress.json --summary-json build\gta5_default_cmov_flow_fix_20261025\summary.json --native-bookmarks-json build\gta5_default_cmov_flow_fix_20261025\native-bookmarks.json --no-dashboard --no-telemetry`.
- Full backend tests were not run; validation remains analyzer-focused, and the mismatch goal has not reached a commit-ready milestone.

### Performance and Process Reflection

- This checkpoint's full GTA5 invocation took 10 minutes 0.9 seconds end to end, of which the progress report records 9 minutes 33.4 seconds of analysis. CLI rebuild took 41.1 seconds. The selected direct test cases took well under one second combined; no broad test suite was rerun.
- The full run is expensive relative to the 108-row net change. Further work should isolate a reproducible cause from reports and small fixtures before spending another full-run cycle.
- A prior progress-file replacement failure caused an incomplete run; the successful run used a fresh output directory and no address tracing. There was no parallel-agent or worktree conflict.

### Final Outcome

The CMOV fixture correction is validated and the latest GTA5 comparison improved by 108 differential rows run to run, with two fewer string mismatch rows. The remaining 8,346 missing oracle functions and unresolved `0x14135F6E7` mean the task is incomplete. Continue with address-specific evidence and fixture-first fixes; do not present the aggregate delta as a proven causal effect of the CMOV change.

#### Follow-up evidence collected on 2026-10-25

- Compared missing-entry address sets from the two completed native reports, rather than comparing only totals: previous missing `8,460`, current missing `8,346`, recovered addresses `114`, and newly missing addresses `0`.
- Streamed the current native differential trace for those 114 recovered addresses. `Shared Return Calls` emitted a `function_added` mutation for 92; `Subroutine References` emitted a `function_added` mutation for 22. This is runtime attribution from the trace, not a guess based on analyzer names.
- Focused tests passed: four `SharedReturnCallsIntegrationTest` cases covering cross-boundary discovery, body-change callbacks, fallthrough rejection, and reuse of earlier targets; two `SubroutineReferencesIntegrationTest` cases covering late-reference notifications and CALL_RETURN-overridden jumps.
- Investigated missing target `0x1442F7BFC`. Import-only Ghidra probe says it does not exist as a function before analyzers run. Raw Ghidra disassembly at incoming source `0x14135F6E7` is `JMP 0x1442F7BFC`, bytes `E9 10 85 F9 02`, with `UNCONDITIONAL_JUMP`; the current native final reference index agrees on `unconditional_jump`. The saved full-analysis Ghidra trace later reports this same source reference as `UNCONDITIONAL_CALL`, and records the target function mutation under `Subroutine References`. This points to a post-import analysis state/flow change, rather than a byte decoder disagreement. `SharedReturnAnalysisCmd.processFunctionJumpReferences` is a candidate because Java converts eligible jump references to `CALL_RETURN`; the exact ordering/eligibility for this address remains unproven and is the next diagnostic question.
- The Ghidra import-only probe took 22.52 seconds. Its first invocation outlived the command's initial 30-second yield and the response handle was not retained; a second synchronous invocation captured the result. This cost one redundant import, under a minute.
- The earlier broad attribution to the CMOV fix remains explicitly unproven. The 114 recovered functions are concretely associated with current Shared Return Calls/Subroutine References function-added trace events; CMOV was independently validated on its small fixture.

## Shared Return orphan-gap fixture and reduced GTA5 probe (2026-10-25 11:07-11:16 UTC)

### Task Statement

Continue investigating the remaining native/Ghidra GTA5 function mismatches. Validate the hypothesis that Ghidra discovers an orphan unconditional jump in a gap between selected functions, then converts it to `CALL_RETURN` when a queued function-added callback arrives. Reproduce the behavior with a small native/Ghidra fixture first, then use a GTA5 probe to determine whether the sampled mismatch follows the same path. Do not claim a GTA5 correction unless the address-specific evidence confirms it.

### Execution Timeline

- 11:07-11:12 UTC: Ran the reduced GTA5 profile with seven selected analyzers and address tracing for `0x14135F6D0`, `0x14135F6E7`, `0x14135F71E`, and `0x1442F7BFC`.
- 11:12-11:14 UTC: Inspected the progress file and native analyzer invocation metrics. This was one broad Disassemble Entry Points pass followed by event-triggered callbacks; it was not a full pipeline restart from scratch.
- 11:14-11:16 UTC: The CLI finished analysis, then generated its 8 MB summary. The exact sampled source/target remained outside the reduced Shared Return scan set, so this profile did not reproduce the full-profile discrepancy.
- 11:15 UTC: Located the original `SharedReturnAnalysisCmd.java` under `Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/` and compared its callback and scan-set behavior with the native port.

### Implementation Details

- Added [`services/analyzers/shared_return_calls/tests/data/shared_return_orphan_gap.asm`](../services/analyzers/shared_return_calls/tests/data/shared_return_orphan_gap.asm), its MASM build script, and a PyGhidra script. The fixture seeds functions on either side of a gap containing an orphan `JMP`; Ghidra's first callback discovers the target, and the queued function-added callback changes the source flow to `CALL_RETURN`.
- Added `SharedReturnCallsIntegrationTest.CreatesTargetFromOrphanJumpInGapBeforeSelectedFunction`. It checks both callback steps and the final flow override. The single-callback version initially failed because the native fixture had not simulated Ghidra's queued target-added callback; the test was corrected to model the second callback.
- The original Ghidra implementation builds `jumpScanSet` from gaps above/below selected function symbols, scans existing jump references in that set, and calls `processFunctionJumpReferences` after the target function exists. The native port has corresponding gap-scan and incoming-jump logic.
- The reduced GTA5 probe completed with 148,589 functions, 6,273,830 instructions, 2,714,691 references, 4,102 strings, 12,046 address tables, and 237,176 data items. Its seven enabled analyzers were Create Address Tables, Disassemble Entry Points, Function Start Search, Reference, Shared Return Calls, Subroutine References, and Data Reference. This probe used `--no-oracle`, so these inventory totals are not a new differential comparison.
- For the four traced addresses, Shared Return's reduced-profile callback reported the `0x14135F6E7` source as outside the callback's current scan set and not decoded in that scope. Therefore the probe does not explain why the full profile's later Ghidra trace sees an `UNCONDITIONAL_CALL` from that source to `0x1442F7BFC`.

### Problems and Resolutions

- The fixture's first MASM build failed with A2024 because the cross-segment jump needed an explicit near transfer. Changing it to `JMP NEAR PTR ...` fixed the fixture build.
- The first native integration test modeled only the boundary callback. It created the target but correctly left the source as an unconditional jump; adding the queued target-added callback made the final native behavior match the Ghidra fixture.
- The reduced GTA5 run does not preserve the relevant full-profile scan scope and cannot support a root-cause claim. The full-profile mismatch remains unresolved.
- The progress JSON showed `completed` before `summary.json` appeared. The CLI was still in finalization and wrote the 8 MB summary shortly afterward; this was not an analysis hang.

### Validation

- Passed: `cmd /c services\analyzers\shared_return_calls\tests\data\build_orphan_gap.bat` (fixture generated; exact build duration was not recorded).
- Passed: `scripts\run_ghidra_python.bat services\analyzers\shared_return_calls\tests\data\run_ghidra_orphan_gap.py services\analyzers\shared_return_calls\tests\data\test_shared_return_orphan_gap.exe`; Ghidra reported `CALL_RETURN` and created the target function.
- Passed: `services\analyzers\shared_return_calls\build.bat --test --gtest_filter=SharedReturnCallsIntegrationTest.CreatesTargetFromOrphanJumpInGapBeforeSelectedFunction`; one selected CTest target passed (exact duration was not recorded).
- Passed: reduced GTA5 native probe command: `build\analyzer_cli.exe --exe 'C:\Users\Fleynaro\Downloads\GTA5.exe' --config build\gta5_shared_return_orphan_gap_probe.json --no-oracle --no-time-limit --no-dashboard --no-telemetry --progress-json build\gta5_shared_return_orphan_gap_probe\progress.json --summary-json build\gta5_shared_return_orphan_gap_probe\summary.json`. Analysis took 434.797 seconds; the complete CLI session took 500.651 seconds. The probe completed without errors but did not reproduce the targeted callback scope.
- Not run: full GTA5 differential comparison, full backend tests, or another Ghidra GTA5 analysis during this checkpoint.

### Performance and Process Reflection

- This checkpoint consumed approximately 9 minutes of wall time from the reduced native run, plus fixture/source inspection. The 7-analyzer probe spent 184.0 seconds in Disassemble Entry Points; Shared Return Calls used 45.6 seconds across 12 invocations; Reference used 74.2 seconds across 7; Create Address Tables used 17.8 seconds across 2; Subroutine References used 6.6 seconds across 9. The repeated callbacks reflect queued mutations and deferred decoding, but the reduced profile did not produce the needed address-level evidence.
- The summary file was generated about a minute after progress reported the analysis complete. Early checking for its absence was premature and did not trigger a rerun.
- The reduced profile was an expensive detour because it failed to recreate the full analyzer state. A full-profile trace with the same four addresses is the next useful GTA5 experiment; no further reduced-profile repetition is planned.
- No parallel-agent, worktree, or merge conflicts occurred.

### Final Outcome

The orphan-gap case now has a small native/Ghidra fixture, and both implementations agree on its two-callback behavior. No GTA5 mismatch has been corrected or attributed by this checkpoint. The full-profile target at `0x1442F7BFC` remains unresolved; continue by tracing the same addresses in the full default-without-AIF profile and compare the exact Shared Return callback and Subroutine References inputs.

## Progress checkpoint: status audit and x86 analyzer mapping (2026-10-25 11:40-11:44 UTC)

### Task Statement

Continue the active objective of reducing default-profile native/Ghidra GTA5 analyzer mismatches. Answer the user's request for an honest, quantified progress update, avoid another ungrounded full-binary iteration, and continue narrowing a concrete mismatch hypothesis with fixture-first evidence.

### Execution Timeline

- 11:40 UTC: Started a diagnostic GTA5 run with the native `Constant Propagation` option disabled to estimate its contribution.
- 11:43 UTC: Source review confirmed Ghidra's `X86Analyzer` extends `ConstantPropagationAnalyzer` and overrides `flowConstants`; the no-CP profile therefore did not correspond to Ghidra's x86 analyzer behavior.
- 11:43 UTC: Stopped the diagnostic before it completed entry-point disassembly (150.4 seconds elapsed; 51,200 of 85,231 seeds processed; 5,152,173 flow addresses and 4,564,963 instructions recorded). No summary or differential result was produced; the run is excluded from parity counts.
- 11:44 UTC: Audited existing fixture coverage. Native tests exercise Constant Propagation and the x86 LEA module together on x64 computed-call fixtures, while the x86-only Ghidra fixture exercises Ghidra's x86 analyzer on a 32-bit PE. There is not yet an apples-to-apples native/Ghidra comparison of the same 32-bit fixture through the combined native modules.

### Implementation Details

- No production code was changed in this checkpoint.
- The current complete GTA5 result remains 8,379 function differential rows: 8,346 missing native functions, 22 body-range/instruction differences, 7 thunk-status differences, 3 native-only functions, and 1 call-fixup difference. There are 283 string differential rows. Counts are 148,842 native functions versus 157,185 Ghidra functions.
- A previous completed native run had 8,487 rows and 285 string rows. Set comparison showed 114 oracle function addresses present in the newer native run and zero newly missing addresses, but these are separate runs and this is not causal evidence of a code fix.
- The worktree Ghidra oracle explicitly lists 22 enabled analyzers; it has no separate `Constant Propagation` heading. Its `x86 Constant Reference Analyzer` is Ghidra `X86Analyzer`, whose source extends the base propagation analyzer. Native generic propagation plus the separate x86 LEA module may be the intended split mapping; it must be validated as a combined behavior rather than assumed to be duplicate or extra.
- The disabled-CP GTA5 probe was stopped because it would omit a base behavior inherited by Ghidra's x86 analyzer and could not serve as a matched comparison. Its stale progress JSON says `running`, but no `analyzer_cli.exe` process remains; it has no summary and must not be reported as a result.
- The existing 32-bit x86 fixture's Ghidra report demonstrates one LEA DATA reference added by `X86Analyzer` at `0x00401003` to `0x00403000`. Existing native `AddsLeaDataReference` is synthetic, so the next focused step is to execute the same 32-bit fixture through native decoding and both native propagation modules, then compare the resulting LEA reference with the Ghidra report before making any code change.

### Problems and Resolutions

- **Problem:** The proposed no-Constant-Propagation GTA5 control would have been described as comparable to a Ghidra oracle that enables the x86 analyzer.
- **Root cause:** Ghidra `X86Analyzer` inherits `ConstantPropagationAnalyzer`; its `flowConstants` specialization is part of that single registered analyzer. The native port splits generic facts and x86 LEA handling into separate modules.
- **Resolution:** Stopped the non-matched probe after 150.4 seconds, before it reached the expensive downstream stages. No conclusions were drawn from it. Next validation will use the same small x86 fixture for Ghidra and the combined native modules.
- **Remaining limitation:** The aggregate GTA5 gap is still large and no new GTA5 mismatch has been causally corrected in this checkpoint.

### Validation

- Re-read original Ghidra `X86Analyzer.java`; confirmed inheritance, x86 processor eligibility, and overridden context flow.
- Inspected the generated 32-bit x86 fixture report; Ghidra added one DATA operand reference for the LEA target.
- Inspected native test coverage. Existing combined tests cover x64 Constant Propagation with x86 reference scheduling but do not use the same x86 PE as the Ghidra LEA report.
- No tests or builds were run in this checkpoint. The GTA5 diagnostic was intentionally stopped and generated no result; no full project tests were run.

### Performance and Process Reflection

- This checkpoint lasted approximately four minutes wall-clock.
- Investigation and report update took approximately 1.5 minutes; the diagnostic consumed 150.4 seconds and was stopped; editing production code, builds, and tests took zero seconds.
- One expensive GTA5 command was started and stopped once. It was not repeated. The invalid comparison was caught early enough to avoid spending the remaining several minutes on an uninformative run.
- The prior process had already repeated full GTA5 comparisons before fixture-level causality was established. For the next iteration, use the existing compact 32-bit fixture and run only focused analyzer validation; do not launch another GTA5 run until a fixture proves a behavior change.
- No parallel-agent or worktree conflict occurred.

### Final Outcome

The honest status is partial diagnostic progress, not broad correctness progress: the latest full result remains 8,379 function rows and 283 string rows, and the prior 114-address run-to-run delta is not proven causal. A likely analyzer-mapping ambiguity was clarified: native generic propagation and x86 LEA handling need to be compared jointly against Ghidra's inherited x86 analyzer. The active goal remains incomplete. Next work is the same-fixture x86 comparison, followed by fixture-first fixes and only then a targeted GTA5 rerun.

## Progress checkpoint: switch-gap attribution audit (2026-10-25 12:00-12:04 UTC)

### Task Statement

Continue the active objective of reducing native/Ghidra GTA5 default-profile mismatches. Answer the user's progress question with measured counts, inspect whether the suspected switch-gap and JMP-to-call paths are represented by focused tests, and avoid another full GTA5 run until a small fixture can expose a behavior change.

### Execution Timeline

- 12:00 UTC: Resumed from the previously identified missing-target and switch-body evidence; checked for a still-running correlation script/process before doing more work.
- 12:01 UTC: Read the native Decompiler Switch Analysis candidate loop and its port limitations, then checked the corresponding tests.
- 12:02 UTC: Ran three focused Decompiler Switch Analysis fixtures, including successful switch recovery and incomplete-table rejection.
- 12:03 UTC: Ran one focused Subroutine References CALL_RETURN override test and three Shared Return Calls jump-discovery tests.
- 12:04 UTC: Recorded current progress metrics and updated this report. No production files were changed in this checkpoint.

### Implementation Details

- No analyzer implementation or fixture source changed. Existing switch tests cover recovery of multiple jump tables, restoration of fragmented integration-image bodies, and rejection of an incomplete GTA-shaped table. Existing Shared Return/Subroutine fixtures cover jump-flow overrides and queued function discovery.
- The representative GTA5 function `0x1415026D0` remains a concrete switch-gap case: Ghidra's body has 1,078 instructions, while native has 70 instructions across four ranges; the true call at `0x141502B9C` is in a native body gap after the indirect `FF E1` dispatch at `0x141502776`.
- The current complete differential remains 148,842 native functions versus 157,185 Ghidra functions, with 8,379 function rows: 8,346 missing native, 22 body-range/instruction differences, 7 thunk-status differences, 3 native-only functions, and 1 call-fixup difference. String mismatches: 283. The preceding complete run had 8,487 function rows and 285 string rows; the 108-row/2-string reduction is not attributed to a fix because the runs differ.
- For missing native functions that Ghidra traced through Subroutine References, 7,541 of 7,640 candidate sources have raw JMP opcodes (6,710 `E9`, 581 `FF /4`, 250 `EB`) but are exposed by Ghidra as call references after analysis; only 99 candidates use raw CALL opcodes. This is evidence for a broad control-flow/flow-override path, not proof that Shared Return alone explains every mismatch.
- The incomplete-table guard is documented as a heuristic because native does not expose Ghidra's `decompileCompleted()` result. The existing successful switch tests pass but do not reproduce the specific GTA5 switch gap above.

### Problems and Resolutions

- No active correlation script was left running. Process inspection found the user's GUI Ghidra and MCP bridge processes, but no analyzer CLI or correlation diagnostic; no process was stopped.
- The full mismatch counts have improved slightly between separate runs, but that difference is not causal evidence. The core mismatch remains unresolved.
- Current focused tests establish that existing simpler switch and CALL_RETURN fixtures pass. They do not yet model the large GTA5 dispatch/body-gap scenario, so no fix was attempted from those passing tests.

### Validation

- Passed in 5.31 seconds: `build\services\analyzers\decompiler_switch_analysis\analyzer_decompiler_switch_analysis_tests.exe --gtest_filter=DecompilerSwitchAnalysis.MatchesGhidraBodyRangesForIntegrationSwitchFunctions:DecompilerSwitchAnalysis.RecoversEveryMemsetCaseTableFromNativeJumpTables:DecompilerSwitchAnalysis.RejectsIncompleteGtaSwitchMapFixture` (3 tests; approximately 1.02 seconds test execution).
- Passed in 1.28 seconds: `build\services\analyzers\subroutine_references\analyzer_subroutine_references_tests.exe --gtest_filter=SubroutineReferencesIntegrationTest.CreatesFunctionForCallReturnOverriddenJump` and `build\services\analyzers\shared_return_calls\analyzer_shared_return_calls_tests.exe --gtest_filter=SharedReturnCallsIntegrationTest.CreatesContiguousTargetFromComputedJump:SharedReturnCallsIntegrationTest.CreatesBackwardTargetForStackIndirectJumpEpilogue:SharedReturnCallsIntegrationTest.CreatesTargetFromOrphanJumpInGapBeforeSelectedFunction` (4 tests; approximately 0.29 seconds total test execution).
- No build was run; these existing test executables were already present. No full GTA5 run or full backend test suite was run.

### Performance and Process Reflection

- This checkpoint took approximately four minutes wall-clock. Roughly three minutes went to source/fixture inspection and process/report review; about seven seconds went to the seven focused tests; no time was spent editing production code or building.
- Each selected test command was run once. Focused binaries were used to validate the suspected paths quickly; a full analyzer suite and GTA5 rerun were intentionally skipped because no candidate fix or newly reproducing fixture existed yet.
- One previous diagnostic output was truncated, so this checkpoint verified no leftover script/process rather than restarting the large trace scan.
- No parallel-agent, worktree, or merge conflicts occurred. A faster next step is to isolate the exact GTA5 indirect dispatch and case table into a compact PE fixture, then assert whether native recovers the call-containing case block and emits the corresponding function event before another full run.

### Final Outcome

The status is not “resolved”: full differential counts remain 8,379 function rows and 283 string rows. Progress is diagnostic and quantified: the majority of Ghidra-only function candidates originate from JMP bytes classified as calls during analysis, and one direct-call mismatch is demonstrably nested inside a large native switch-body gap. Existing focused tests pass but do not cover that specific gap. Continue with a minimal fixture for the `0x141502776` dispatch/case flow; do not claim the 108-row run-to-run difference as a correction.

## Follow-up: isolate the GTA5 switch dispatch bound (2026-10-25 12:06 UTC)

### Task Statement

Continue fixture-first diagnosis of the native/Ghidra GTA5 mismatch at 0x1415026D0 and its missing target 0x14150117C. Determine whether the native switch analyzer's bounded decompilation can see the recovered switch cases that Ghidra analyzes as part of the full function.

### Execution Timeline

- 12:05 UTC: Parsed the actual PE bytes around the dispatch, case table, and call-bearing case using a temporary Python/Capstone diagnostic in build/.
- 12:06 UTC: Compared native end_of_branch_interval behavior with Ghidra's DecompilerSwitchAnalysisCmd.analyzeFunction and its use of the completed full-function HighFunction.

### Implementation Details

- The GTA5 dispatch at 0x141502776 is jmp rcx after loading a signed relative offset from a table at 0x1415035BC. The table has 127 entries and 126 unique targets.
- Table case 44 starts at 0x141502B01; its reachable case code includes a direct call at 0x141502B9C to the missing function 0x14150117C.
- Native currently computes a function bound from only the body range containing the dispatch. For this GTA5 function that dispatch range ends at 0x141502777, so the exploratory decompilation's exclusive end is 0x141502778; the case start 0x141502B01 and its call are beyond that bound. Ghidra's Java command instead receives decompileResults for the whole function and processes hfunction.getJumpTables() after checking decompileCompleted().
- This is a concrete implementation divergence and a strong causal hypothesis for the observed missing body/call/function cascade. It is not yet a fix: the next step is a small fixture where the dispatch block is a short disjoint range and a valid table case outside that range contains a call, then compare Ghidra and native.

### Problems and Resolutions

- An initial search used the old features/decompiler path and returned a path error; the active module is under services/decompiler. No source change or result was lost.
- No GTA5 rerun was needed for this byte-level analysis. No analyzer behavior is claimed fixed.

### Validation

- Parsed PE section mappings and disassembled the relevant range with Python Capstone 5.0.7; confirmed table encoding, entry count, case 44 address, and direct call target.
- Source comparison: native services/analyzers/decompiler_switch_analysis/src/decompiler_switch_analysis.cppm bounds the pass to the branch's current body interval; Ghidra Ghidra/Features/Decompiler/src/main/java/ghidra/app/cmd/function/DecompilerSwitchAnalysisCmd.java consumes a completed full-function decompilation result.
- This diagnostic took under one second. No build/test or GTA5 full-analysis run was repeated after the previously passing seven focused tests.

### Performance and Process Reflection

- The follow-up investigation took approximately three minutes wall-clock including source inspection and reporting; the actual PE parse/disassembly was sub-second. No expensive command, build, or full-binary analysis was run.
- The prior seven focused tests were run once and passed. The completed full GTA5 counts remain 8,379 function rows and 283 string rows; no new count is reported.
- This investigation produced a more specific and testable source-level divergence than the previous aggregate hypotheses. A tiny fixture is now the fastest next step; another full run before that fixture would repeat the earlier low-feedback pattern.

### Final Outcome

A concrete switch-analysis bound mismatch is identified, but correctness remains unresolved and no production code was changed. The active objective remains to construct and validate a fixture with an out-of-interval case containing a call, then implement the narrow fix and rerun GTA5 only if that fixture passes.

## Progress checkpoint: post-switch-retry GTA5 measurement (2026-10-25 12:24-12:51 UTC)

### Execution Timeline

- 12:24 UTC: Resumed in the existing analyzer-oracle-min worktree. Verified there was no active GTA5 analyzer process and found that build/analyzer_cli.exe predated the changed Decompiler Switch Analysis source.
- 12:24-12:25 UTC: Ran cmd /c build.bat analyzer_cli. The incremental build and CMake regeneration completed successfully in about 55 seconds.
- 12:28:15 UTC: Started a cache-disabled full GTA5 run using services/analyzers/tests/cli/gta5_default_without_aif.json, the existing matched Ghidra functions.json and strings.json under build/gta5_default_profile_oracle_20261024/ghidra, and unique progress, summary, function differential, and string differential paths under build/gta5_default_switch_gap_retry_20261025. The default 50-minute watchdog was retained.
- 12:29-12:44 UTC: Observed live progress through Disassemble Entry Points, Decompiler Switch Analysis, Constant Propagation, reference analyzers, Function ID, Create Address Tables, Stack, and final x86 external-parameter handling. The run completed without timeout in about 16 minutes 33 seconds overall; analyzer time was 949,704 ms (about 15 minutes 50 seconds).
- 12:44-12:51 UTC: Parsed the final summary and both differential indexes, compared them with the prior completed full-profile runs, checked the two target function dossiers, and inspected the correlated Grafana Tempo trace.

### Implementation Details

- No implementation files changed during this checkpoint. The full-function-bound retry in services/analyzers/decompiler_switch_analysis/src/decompiler_switch_analysis.cppm was measured against the full GTA5 profile.
- The current final function differential remains 8,379 rows: 8,346 missing native entries, 22 body-range/instruction-count mismatches, 7 thunk-status mismatches, 3 native-only entries, and 1 call-fixup mismatch. The native inventory has 148,842 entries against 157,185 in the Ghidra oracle.
- The final string differential reports 283 analyzer-output mismatches: 272 missing or extent/value-mismatched expected strings and 11 native-only strings. The inventory contains 24,919 native-defined and 24,972 Ghidra-defined strings; 24,264 added/changed Ghidra rows matched exactly.
- Compared with the prior completed full run (8,487 function rows and 285 string rows), the measured net change is 108 fewer function discrepancy rows, 116 more native function entries, and 2 fewer string discrepancy rows. The category changes were mixed: missing native entries fell from 8,460 to 8,346, while body mismatches rose from 19 to 22, native-only entries from 1 to 3, and thunk-status mismatches from 6 to 7. The call-fixup mismatch remained 1.
- The new switch retry did not improve the aggregate or the specific GTA5 case. The differential still reports 70 native instructions versus 1,078 in Ghidra for 0x1415026D0, with the case-gap bytes unclaimed; function 0x14150117C remains missing natively. The new focused 8-case and 127-entry fixtures had passed before this checkpoint, but they did not model the scheduling/state difference that remains in the full run.
- The final analyzer summary shows 18 Decompiler Switch Analysis invocations and identical entity deltas to the prior run: 6,782 instructions, 2,389 references, and 18 symbols. Its elapsed time rose from 44.4 seconds in the prior run to 152.9 seconds in this run. This is evidence that the current retry is costly without a demonstrated GTA5 mismatch reduction; it is not yet proof that every retry was unproductive.
- The output is available in build/gta5_default_switch_gap_retry_20261025: differential/index.md, strings-differential/index.md, summary.json, progress.json, and 8,381 function differential files. Function dossiers occupy about 639 MB, and string dossiers about 1.5 MB; retained because they are the evidence for the next investigation.

### Problems and Resolutions

- The experiment falsified the current claim that retrying the decompiler with a larger function bound alone repairs the GTA5 case gap. The small fixtures passed, but the full scheduled run kept the exact same final function and string differential totals as the previous completed profile.
- The current differential dossier confirms the dispatch function still owns only 70 instructions and the case call at 0x141502B9C was not added to its body. The next fixture must reproduce the real scheduler and the observed four-range function state, rather than only calling the analyzer directly with a synthetic function-added event.
- The streaming oracle counter reports 8,372 errors, while the final differential index reports 8,379 rows. The seven-row difference equals the final thunk-status mismatch category; use the final index for parity totals and keep the online counter labeled separately.
- The CLI completed analysis but generated substantial telemetry noise. The local SDK handler counter reached 879,300 warnings/errors, and Grafana returned a trace with 7,402 spans, 7,349 of them named analyzer.shared_return_calls.contiguous_targets. This is recorded as an observability issue; no causal link to analyzer correctness or runtime is claimed.
- Several compact PowerShell extraction commands initially failed because a pipeline followed a foreach block directly; each failed in under one second and succeeded after assigning the rows before formatting. A Grafana TraceQL query using span.name was rejected with HTTP 400; the TraceQL reference was consulted and the query was corrected. An early post-run file check raced summary finalization, and the summary appeared shortly afterward. The user-specified Ghidra per-function Markdown path was not present in this worktree, so the generated native differential dossiers were used for the targeted check.

### Validation

- Passed: cmd /c build.bat analyzer_cli (55 seconds; production CLI rebuilt successfully).
- Passed earlier in this investigation: focused Decompiler Switch Analysis tests, including the 8-case call-gap fixture and the 127-entry call-gap fixture. The focused suite was not repeated during this status checkpoint.
- Passed: full default-without-AIF GTA5 CLI analysis against the same existing Ghidra functions and strings oracle, with cache disabled and no timeout. The result status was completed_with_tolerated_errors; the run itself did not time out.
- Passed: final function and string differential generation, with per-function Markdown dossiers and progress/summary JSON.
- Passed: Grafana Tempo lookup of the correlated analyzer_cli trace. The pass span reports 949,704 ms analysis time, 8,372 online oracle errors, and 283 string inventory mismatches.
- No full backend tests were run; the active task specifically limits validation to analyzer-focused tests and full GTA5 oracle comparisons. Ghidra analysis was not repeated because the matched oracle files were already available and unchanged.
- Failed tooling attempts were non-code issues: four PowerShell foreach/pipeline formatting attempts (about 0.1-0.6 seconds each), one malformed fixed-string/regex search (about 0.1 seconds), one missing per-function Ghidra Markdown path (under 0.3 seconds), one invalid TraceQL field scope (HTTP 400, under 0.3 seconds), and one summary-file read racing finalization (under 0.5 seconds). Corrected queries and compact field projections then succeeded.

### Performance and Process Reflection

- This checkpoint took about 27 minutes wall-clock, from approximately 12:24 to 12:51 UTC. The GTA5 run occupied 16 minutes 33 seconds overall, of which 15 minutes 50 seconds were analyzer time; the CLI build took about 55 seconds. Investigation, result inspection, Grafana checks, and report writing took roughly 9 minutes combined. Editing production code took zero time during this checkpoint.
- The full GTA5 comparison was run once after rebuilding the CLI. The earlier complete output was reused only as a comparison point; Ghidra was not rerun. The expensive run was necessary to establish whether the full-function-bound retry changed the final oracle result.
- Focused fixture tests were not rerun in this checkpoint because the existing focused suite had already passed after the code change; the full binary result was the missing validation. Full project tests were intentionally skipped under the task's analyzer-focused validation direction.
- The report-generation step created 639 MB of function dossiers; that cost was accepted to retain address-level evidence. Four malformed PowerShell formatting attempts and one invalid TraceQL query cost less than three seconds in aggregate, but simpler scripting would have avoided them. One full Tempo trace fetch returned a very large payload before a compact parser was used; the compact span summaries should be preferred next time.
- The next iteration should instrument bounded per-candidate switch retry outcomes and run a scheduler-level fixture that exactly preserves the GTA5 four-range body and unlisted case blocks before another full GTA5 run. Keep the existing oracle and output separation, and use final differential-index counts rather than the streaming error counter.

### Final Outcome

There is measurable net progress across completed runs: 8,487 to 8,379 function discrepancy rows and 285 to 283 string rows. The current switch-bound retry itself produced no aggregate improvement and left the identified GTA5 function/call unresolved. The overall goal of zero mismatches remains incomplete. Next work is to reproduce the scheduler-level discrepancy in a small fixture, identify why the successful direct fixture/probe does not translate to the full analysis context, and only then change the analyzer again.

## Progress checkpoint: manager-queue fixture and stalled DSA hypothesis (2026-10-25 12:51-12:57 UTC)

### Execution Timeline

- 12:51 UTC: Resumed after the full GTA5 retry comparison. The retry had not changed the target body mismatch or aggregate differential count.
- 12:52 UTC: Inspected `Decompiler Switch Analysis` direct-call fixtures and the `AutoAnalysisManager` queue. Found that all existing positive 8-entry and 127-entry switch-call tests bypassed the scheduler and invoked the analyzer directly.
- 12:53 UTC: Changed the 127-entry fixture regression to run through `AutoAnalysisManager`, asserting the manager executed Decompiler Switch Analysis and recovered the call-bearing case.
- 12:53-12:54 UTC: Ran `cmd /c build.bat analyzer --test --gtest_filter=DecompilerSwitchAnalysis.Recovers127EntrySwitchCaseCallThroughManagerQueue`. The analyzer-focused build spent about 68 seconds regenerating and compiling, then failed while linking the unrelated `call_convention_id_tests.exe` because the file was held open by another process. The changed Decompiler Switch Analysis test executable itself linked successfully.
- 12:55 UTC: Ran the freshly built executable directly with `--gtest_filter=DecompilerSwitchAnalysis.Recovers127EntrySwitchCaseCallThroughManagerQueue --gtest_brief=1`; the test passed in 196 ms.
- 12:57 UTC: Re-read the GTA5 target dossiers and summary counts to distinguish net full-run movement from the ineffective DSA retry.

### Implementation Details

- Updated `services/analyzers/decompiler_switch_analysis/tests/decompiler_switch_analysis_tests.cppm` so the 127-entry call-gap regression is delivered through the actual manager event queue rather than a synthetic direct analyzer callback.
- The manager-level fixture succeeds, so ordinary manager scheduling alone does not explain why the GTA5 function remains fragmented. The fixture still does not reproduce GTA5's exact four body ranges or control-flow graph; no GTA5 fix is claimed.
- The current GTA5 dossier for `0x1415026D0` still shows 70 native instructions against 1,078 in Ghidra and four native body ranges against Ghidra's single range. `0x14150117C` remains missing.
- The full-function-bound retry itself remains ineffective on that GTA5 target. DSA emitted the same deltas as the prior run (6,782 instructions, 2,389 references, 18 symbols), with 18 callbacks / 252,612 input addresses, while elapsed time rose from 44.4 s to 152.9 s.

### Problems and Resolutions

- The broad analyzer build failed for an environmental file-lock reason in the unrelated `call_convention_id_tests.exe` link step. Process inspection showed an external `cl`, `cmake`, and `ninja` process active, but did not establish which command held the file. The changed DSA test executable had been built before that failure and ran successfully.
- The successful manager-level fixture rules out only a basic queue-delivery failure. It does not isolate the differences in GTA5's four-range function state, earlier analyzer mutations, or native/Ghidra decompiler behavior. Next work should inspect the DSA candidate/decompilation outcome for the exact GTA5 branch and shape a fixture with that state before changing production behavior again.

### Validation

- Passed focused runtime: `build\\services\\analyzers\\decompiler_switch_analysis\\analyzer_decompiler_switch_analysis_tests.exe --gtest_filter=DecompilerSwitchAnalysis.Recovers127EntrySwitchCaseCallThroughManagerQueue --gtest_brief=1` (1 test, 196 ms).
- Build/test wrapper attempted: `cmd /c build.bat analyzer --test --gtest_filter=DecompilerSwitchAnalysis.Recovers127EntrySwitchCaseCallThroughManagerQueue` (about 68 s; failed at unrelated call-convention test executable link due file lock).
- No new GTA5 run was started. It would repeat the same no-change experiment before a fixture establishes a new hypothesis.

### Performance and Process Reflection

- This checkpoint took about 6 minutes wall-clock. Roughly 2 minutes went to reading queue/fixture code, 1 minute to the build attempt, and under 1 minute to the focused binary test and dossier inspection; the balance was reporting and tool output handling.
- One broad analyzer build command was unnecessarily wider than the single changed module and hit an unrelated file lock. The module's test executable was still usable, allowing the actual regression to run without retrying the full build. For the next check, use the module-local build wrapper if available, or build only the selected target through the documented wrapper options.
- No Ghidra or GTA5 full run was repeated in this checkpoint.

### Final Outcome

There is measurable net movement across the completed full runs (8,487 to 8,379 function differential rows, and 285 to 283 string rows), but the last DSA change did not improve the GTA5 case and added roughly 108 seconds to that analyzer. The manager-queue fixture now passes and narrows the diagnosis, but the aggregate objective remains far from complete. The immediate next step is to trace why GTA5's specific indirect branch is not recovered, using its four-range state and decompiler result as the test criterion; do not repeat the same full profile until that investigation produces a distinct testable hypothesis.
