# Analyzer Port Audit Plan

**Audit date:** 2026-10-03 UTC
**Reviewer:** Codex
**Reviewed revision:** `70a8e71` (`docs(hyp-system): outline architecture and backend test strategy`) in the isolated `analyzer-audit` worktree
**Execution report:** [`tasks/2026-10-03_15-21-17_analyzer-port-audit.md`](../../../tasks/2026-10-03_15-21-17_analyzer-port-audit.md)

## Scope and assumptions

This read-only audit covers every analyzer instance registered by [`analyzer_builtin.cpp`](../analyzer_builtin.cpp), the feature modules in [`CMakeLists.txt`](../CMakeLists.txt), their `.cppm` implementations, original Ghidra Java sources resolved through `GHIDRA_SOURCE_DIR`, module `GHIDRA_PORT.md` files, native tests, fixtures, and test/build registration.

**Parity assumption:** Ghidra behavior is the comparison contract unless a difference is explicitly intentional. Documenting a partial implementation makes the boundary visible; it does not establish equivalence.

**Inventory:** 34 built-in analyzer registrations are implemented in 29 `.cppm` feature modules. Five Function Start analyzers share one module; two No-Return analyzers share another. Two extra No-Return directories are empty CMake stubs, not implementation modules.

**Severity:** Critical = defining algorithm absent or materially wrong analysis likely; High = major original behavior, lifecycle, or persistent output missing; Medium = important edge/scope/option/architecture/test coverage is unproven; Low = traceability, port evidence, or module organization.

## Per-analyzer inventory

| Analyzer | Native source / test | Original Ghidra source(s) | Finding |
|---|---|---|---|
| Aggressive Instruction Finder | [`source`](../aggressive_instruction_finder/src/aggressive_instruction_finder.cppm) / [`tests`](../aggressive_instruction_finder/tests/aggressive_instruction_finder_tests.cppm) | `Features/Base/.../AggressiveInstructionFinderAnalyzer.java`, `ArmAggressiveInstructionFinderAnalyzer.java` | AUD-HIGH-001 |
| Apply Data Archives | [`source`](../apply_data_archives/src/apply_data_archives.cppm) / [`tests`](../apply_data_archives/tests/apply_data_archives_tests.cppm) | `Features/Base/.../ApplyDataArchiveAnalyzer.java` | AUD-HIGH-002 |
| ASCII Strings | [`source`](../ascii_strings/src/ascii_strings.cppm) / [`tests`](../ascii_strings/tests/ascii_strings_tests.cppm) | `StringsAnalyzer.java`, `StringSearcher.java`, `AsciiCharSetRecognizer.java` | AUD-HIGH-003 |
| Call Convention ID | [`source`](../call_convention_id/src/call_convention_id.cppm) / [`tests`](../call_convention_id/tests/call_convention_id_tests.cppm) | `DecompilerCallConventionAnalyzer.java`, `DecompilerParallelConventionAnalysisCmd.java` | AUD-HIGH-004 |
| Call-Fixup Installer | [`source`](../call_fixup_installer/src/call_fixup_installer.cppm) / [`tests`](../call_fixup_installer/tests/call_fixup_installer_tests.cppm) | `CallFixupAnalyzer.java`, `CallFixupChangeAnalyzer.java`, `ClearFlowAndRepairCmd.java` | AUD-HIGH-005 |
| Condense Filler Bytes | [`source`](../condense_filler_bytes/src/condense_filler_bytes.cppm) / [`tests`](../condense_filler_bytes/tests/condense_filler_bytes_tests.cppm) | `CondenseFillerBytesAnalyzer.java`, `ProgramUtilities.java`, `AlignmentDataType.java` | AUD-HIGH-006 |
| Constant Propagation | [`source`](../constant_propagation/src/constant_propagation.cppm) / [`tests`](../constant_propagation/tests/constant_propagation_tests.cppm) | `ConstantPropagationAnalyzer.java`, `SymbolicPropogator.java` | AUD-HIGH-007; AUD-LOW-001 |
| Create Address Tables | [`source`](../create_address_tables/src/create_address_tables.cppm) / [`tests`](../create_address_tables/tests/create_address_tables_tests.cppm) | `AddressTableAnalyzer.java`, `AddressTable.java` | AUD-CRIT-002 |
| Data Reference | [`source`](../data_reference/src/data_reference.cppm) / [`tests`](../data_reference/tests/data_reference_tests.cppm) | `DataOperandReferenceAnalyzer.java` inherits `OperandReferenceAnalyzer.java` | AUD-HIGH-008; AUD-LOW-001 |
| Decompiler Parameter ID | [`source`](../decompiler_parameter_id/src/decompiler_parameter_id.cppm) / [`tests`](../decompiler_parameter_id/tests/decompiler_parameter_id_tests.cppm) | `DecompilerFunctionAnalyzer.java`, `DecompilerParameterIdCmd.java` | AUD-HIGH-009 |
| Decompiler Switch Analysis | [`source`](../decompiler_switch_analysis/src/decompiler_switch_analysis.cppm) / [`tests`](../decompiler_switch_analysis/tests/decompiler_switch_analysis_tests.cppm) | `DecompilerSwitchAnalyzer.java`, `DecompilerSwitchAnalysisCmd.java` | AUD-HIGH-010 |
| Microsoft Demangler | [`source`](../demangler_microsoft/src/demangler_microsoft.cppm) / [`tests`](../demangler_microsoft/tests/demangler_microsoft_tests.cppm) | `MicrosoftDemangler.java`, `AbstractDemanglerAnalyzer.java`, `mdemangler` package | AUD-CRIT-001 |
| Disassemble Entry Points | [`source`](../disassemble_entry_points/src/disassemble_entry_points.cppm) / [`tests`](../disassemble_entry_points/tests/disassemble_entry_points_tests.cppm) | `EntryPointAnalyzer.java` | AUD-MED-001 |
| Embedded Media | [`source`](../embedded_media/src/embedded_media.cppm) / [`tests`](../embedded_media/tests/embedded_media_tests.cppm) | `EmbeddedMediaAnalyzer.java`; GIF/PNG/JPEG/WAVE/MIDI/AU/AIFF datatypes | AUD-HIGH-011 |
| External Entry References | [`source`](../external_entry_references/src/external_entry_references.cppm) / [`tests`](../external_entry_references/tests/external_entry_references_tests.cppm) | `ExternalEntryFunctionAnalyzer.java` | AUD-HIGH-012 |
| Function ID | [`source`](../function_id/src/function_id.cppm) / [`tests`](../function_id/tests/function_id_analyzer_tests.cppm) | `FidAnalyzer.java`, `ApplyFidEntriesCommand.java`, `FidService.java` | AUD-HIGH-013 |
| Function Start Pre | `FunctionStartPreAnalyzer` in [`function_start_search.cppm`](../function_start_search/src/function_start_search.cppm) / shared [`tests`](../function_start_search/tests/function_start_search_tests.cppm) | `FunctionStartPreFuncAnalyzer.java` | AUD-MED-002 |
| Function Start | `FunctionStartAnalyzer` in [`function_start_search.cppm`](../function_start_search/src/function_start_search.cppm) / shared [`tests`](../function_start_search/tests/function_start_search_tests.cppm) | `FunctionStartAnalyzer.java` | AUD-MED-002 |
| Function Start Function | `FunctionStartFunctionAnalyzer` in [`function_start_search.cppm`](../function_start_search/src/function_start_search.cppm) / shared [`tests`](../function_start_search/tests/function_start_search_tests.cppm) | `FunctionStartFuncAnalyzer.java` | AUD-MED-002 |
| Function Start Post | `FunctionStartPostAnalyzer` in [`function_start_search.cppm`](../function_start_search/src/function_start_search.cppm) / shared [`tests`](../function_start_search/tests/function_start_search_tests.cppm) | `FunctionStartPostAnalyzer.java` | AUD-MED-002 |
| Function Start Data Post | `FunctionStartDataPostAnalyzer` in [`function_start_search.cppm`](../function_start_search/src/function_start_search.cppm) / shared [`tests`](../function_start_search/tests/function_start_search_tests.cppm) | `FunctionStartDataPostAnalyzer.java` | AUD-MED-002 |
| Known No-Return Functions | `KnownNoReturnFunctionsAnalyzer` in [`non_returning_functions_known.cppm`](../non_returning_functions_known/src/non_returning_functions_known.cppm) / [`tests`](../non_returning_functions_known/tests/non_returning_functions_known_tests.cppm) | `NoReturnFunctionAnalyzer.java` | AUD-MED-003; AUD-LOW-001 |
| Discovered No-Return Functions | `DiscoveredNoReturnFunctionsAnalyzer` in [`non_returning_functions_discovered.cppm`](../non_returning_functions_discovered/src/non_returning_functions_discovered.cppm) / [`tests`](../non_returning_functions_discovered/tests/non_returning_functions_discovered_tests.cppm) | `FindNoReturnFunctionsAnalyzer.java` | AUD-HIGH-014 |
| PDB MSDIA | [`source`](../pdb_msdia/src/pdb_msdia.cppm) / [`tests`](../pdb_msdia/tests/pdb_msdia_tests.cppm) | Ghidra has `PdbAnalyzer.java`/`PdbAnalyzerCommon.java`; no `PdbMsdiaAnalyzer.java` | AUD-HIGH-015; AUD-LOW-002 |
| PDB Universal | [`source`](../pdb_universal/src/pdb_universal.cppm) / [`tests`](../pdb_universal/tests/pdb_universal_tests.cppm) | `PdbUniversalAnalyzer.java`, `pdbreader/PdbParser.java` and record classes | AUD-HIGH-016 |
| Reference | [`source`](../reference/src/reference.cppm) / [`tests`](../reference/tests/reference_tests.cppm) | `OperandReferenceAnalyzer.java` | AUD-HIGH-017; AUD-LOW-001 |
| Scalar Operand References | [`source`](../scalar_operand_references/src/scalar_operand_references.cppm) / [`tests`](../scalar_operand_references/tests/scalar_operand_references_tests.cppm) | `ScalarOperandAnalyzer.java` | AUD-MED-004; AUD-LOW-001 |
| Shared Return Calls | [`source`](../shared_return_calls/src/shared_return_calls.cppm) / [`tests`](../shared_return_calls/tests/shared_return_calls_tests.cppm) | `SharedReturnAnalyzer.java`, `SharedReturnJumpAnalyzer.java`, `SharedReturnAnalysisCmd.java` | AUD-HIGH-018 |
| Stack | [`source`](../stack/src/stack.cppm) / [`tests`](../stack/tests/stack_tests.cppm) | `StackVariableAnalyzer.java`, `NewFunctionStackAnalysisCmd.java` | AUD-HIGH-019; AUD-LOW-001 |
| Subroutine References | [`source`](../subroutine_references/src/subroutine_references.cppm) / [`tests`](../subroutine_references/tests/subroutine_references_tests.cppm) | `FunctionAnalyzer.java`, `CreateFunctionCmd.java`, `FollowFlow.java` | AUD-MED-005 |
| Variadic Function Signature Override | [`v.cppm`](../variadic_function_signature_override/src/v.cppm) / [`tests`](../variadic_function_signature_override/tests/t.cppm) | `FormatStringAnalyzer.java`, `FormatStringParser.java` | AUD-HIGH-020 |
| Windows PE x86 External Parameters | [`params.cppm`](../windows_pe_x86_propagate_external_parameters/src/params.cppm) / [`tests`](../windows_pe_x86_propagate_external_parameters/tests/params_tests.cppm) | `PropagateExternalParametersAnalyzer.java` | AUD-HIGH-021 |
| Windows Resource Reference | [`source`](../windows_resource_reference/src/windows_resource_reference.cppm) / [`tests`](../windows_resource_reference/tests/windows_resource_reference_tests.cppm) | `WindowsResourceReferenceAnalyzer.java`, `WindowsResourceReference.java` script | AUD-HIGH-022 |
| x86 Constant Reference | [`source`](../x86_constant_reference/src/x86_constant_reference.cppm) / [`tests`](../x86_constant_reference/tests/x86_constant_reference_tests.cppm) | `ConstantPropagationAnalyzer.java`, `PropagateX86ConstantReferences.java`, `X86Analyzer.java` | AUD-HIGH-023 |

## Findings

### Critical

#### AUD-CRIT-001 — Microsoft demangler is a small substitute for the original parser

- **Evidence:** [`demangler_microsoft.cppm`](../demangler_microsoft/src/demangler_microsoft.cppm) implements a bounded parser and symbol record. Ghidra's `MicrosoftDemangler` delegates to the much larger `mdemangler` parser/object hierarchy with remaining-input, C-style, anonymous-namespace, and UDT-tag options. The native port now supports strict/permissive trailing-input handling for supported functions, Ghidra's encoded/generic anonymous-namespace and UDT-argument-tag output choices, source-priority filtering for default/global/external symbols, and imported/user signature protection. Full grammar, ABI object metadata, and architecture-specific application remain absent.
- **Expected / actual:** native now honors three supported Microsoft options and core `SourceType` precedence, but does not implement C-style interpretation, architecture-size behavior, full namespaces/templates, aggregate datatype layouts, ABI object metadata, alternate-symbol relationships, or complete architecture-specific application. The remaining-input option currently covers supported function productions. Operator decoding covers common codes and owner back-references, not cast operators or ABI-internal names.
- **Impact / reproduction:** decorated templates, aggregate data forms, and unsupported data encodings remain incomplete. [`demangler_microsoft_tests.cppm`](../demangler_microsoft/tests/demangler_microsoft_tests.cppm) now covers both output-option values, strict/permissive trailing-input behavior, and preservation of an imported signature, alongside exact scalar-data application and function creation, all convention codes, Java MFC, nested-template and anonymous-namespace vectors, overloaded operators, class/type back-references, constructors, data/vftable names, and malformed/unsupported inputs; this is not a broad original Java vector corpus.
- **Root cause:** a handwritten subset replaced parser/object/context/options behavior.
- **Plan:** [x] State clearly that the API is partial. [ ] Port complete grammar/object processing. [x] Port encoded/generic anonymous-namespace and UDT argument-tag output options and strict/permissive trailing-input handling for supported functions; [ ] port architecture size and C-style interpretation. [x] Process native local/export symbols, create a function from valid executable decorated code when absent, and apply known scalar/pointer data widths. [x] Model default/analysis/AI/imported/user source ranks, skip default/non-global local symbols, require an external library, and protect imported/user signatures on non-thunk functions; [ ] preserve exact Ghidra alternate-symbol and full apply-to relationships and aggregate layouts. [x] Import the original `QAEX` MFC vector and assert its convention, return type, and unsigned-short parameter. [x] Map the complete `MDCallingConvention` code table. [x] Import original `operator+` member vectors and verify return-type owner back-references; cover global `operator+`, compound assignment, and array allocation names. [x] Import primitive-template data/function vectors and verify exact supported spelling, const-pointer types, and complex-parameter backrefs. [x] Import the upstream nested UDT data vector `?Ti@@3V?$Tc@V?$Tb@H@@@@A` and reject its truncated form. [x] Import the upstream repeated complex template-argument reference `?Ti@@3V?$Tc@V?$Tb@H@@0@@A` and reject an out-of-range index. [x] Import the upstream encoded-anonymous-namespace vector and verify both output spellings. [x] Validate the simple and upstream anonymous-owner-backreference vftable suffixes and reject missing/unrelated tails. [ ] Import a broader Java vector corpus and assert exact parse/apply results across non-type/namespaced templates, data application, and object forms. [x] Replace the nonexistent `MicrosoftDemangledFunction.java` link with the actual parser source/package.
- **Regression risk / acceptance:** changes affect many labels/signatures; require vectors for functions, data, types, templates, operators, options, back-references, and malformed input.

#### AUD-CRIT-002 — Address table detection does not implement the `AddressTable` algorithm

- **Evidence:** [`create_address_tables.cppm`](../create_address_tables/src/create_address_tables.cppm) scans pointer-like runs and now detects/stores the original small byte-index form. Nonempty memory/code/data events now bound candidate searches, with block-start memory events scanning their mapped block. Original `AddressTable.java` is about 1,500 lines and handles shifted pointers, secondary indexes, dynamic thresholds, collision/relocation rules, offcuts, splitting, processor mode bits, labels, and incremental search. Native now applies an explicitly supplied processor shift to 32-bit values, but does not discover that value from the active data organization or consume the index during switch recovery.
- **Expected / actual:** validate table candidates under original rules and emit exact entries/labels; native recognizes a narrow run and its byte index, bounds candidate starts to delivered memory/code/data events, supports shifted values only when an adapter supplies the shift, and omits major address-table and switch-recovery behavior.
- **Impact / reproduction:** an unreported processor shift, switch-case materialization, or other unsupported Ghidra forms can be missed or misidentified, affecting data and control-flow analyses.
- **Root cause:** a run scanner replaced the independent `AddressTable` algorithm, and `AnalysisContext` still does not expose the active compiler data organization.
- **Plan:** [ ] Port the full candidate/validation algorithm. [x] Add the default probability threshold, absolute mapped-pointer check, per-entry pointer data objects, resolved pointer values, per-cell DATA references, and focused regression cases. [x] Apply the configured 32-bit data-organization pointer shift and test its width-specific behavior. [x] Detect and retain Ghidra's short secondary byte index with valid, too-short, out-of-range, zero-filled, and large-table tests. [x] Truncate candidates when an incoming reference targets a cell after the first two entries, and verify a candidate beginning one entry later follows the same two-entry guard. [x] Apply the existing fall-from and shared-function target collision rules with negative and positive tests. [x] Match the all-target code gate before table-driven disassembly: executable region, no defined-data or instruction-interior target, and successful native instruction decode; test mixed data/code destinations and valid fixture disassembly. [x] Port `checkTable()`'s possible UTF-16 string rejection threshold and first/fourth-byte overlap rule with positive and negative boundary tests. [x] Honor nonempty memory/code/data event addresses, scan an entire region only for a memory-added block-start event, and test scoped positive/negative searches. [ ] Connect retained indexes to switch-case labels, references, and body repairs. [x] Match `autoLabelTable`'s table/index labels, leave element labels disabled, and preserve stronger imported/user primary names. [x] Preserve the default-on per-analyzer bookmark option and verify table materialization still occurs when bookmarks are disabled. [x] Skip candidate starts with an existing `Address Table` bookmark and test that duplicate guard. [ ] Preserve remaining enablement, offcut, and full AddressSet range behavior. [ ] Add adversarial Java-derived cases for relocation, processor mode bits, and remaining collision cases. [ ] Derive pointer shift automatically from the active compiler specification.
- **Regression risk / acceptance:** thresholds can cause false tables; require exact positive/negative per-entry data/reference/label comparisons. Tests now cover threshold/VA rules, 32-bit shifted pointer resolution, secondary-index shape and fixture retention, reference splitting, fall-through rejection, the shared-routine exception, the all-target code gate, UTF-16 filtering, and event-scope boundaries; switch materialization, relocation, processor-mode bits, processor-context decode, and remaining collision cases still need Java-derived comparisons.

### High

#### AUD-HIGH-001 — Aggressive Instruction Finder omits ARM and residual-set scheduling

- **Evidence:** [`aggressive_instruction_finder.cppm`](../aggressive_instruction_finder/src/aggressive_instruction_finder.cppm) implements the generic path; original also has `ArmAggressiveInstructionFinderAnalyzer`. Native scans executable bytes rather than Java's residual set and keys signatures by mnemonic/length rather than Sleigh masked bytes/context.
- **Expected / actual:** architecture-specific candidate recognition, one-time residual-set scheduling, masked matching, and bookmark/threshold rules should match; native has a generic-only broad pass.
- **Impact / reproduction:** ARM and repeated/overlapping analysis may differ; tests cover a positive and threshold but not ARM, invalid candidates, bookmarks, or reruns.
- **Root cause:** processor-specific behavior and scheduler contract are absent.
- **Plan:** [ ] Port ARM. [ ] Preserve residual set/one-time lifecycle. [ ] Use Sleigh masked-byte/context keys. [ ] Add ARM, threshold boundaries, invalid candidates, bookmarks, cancellation, and reanalysis tests.
- **Risk / acceptance:** broader matching creates false functions; compare candidate and negative sets against Java.

#### AUD-HIGH-002 — Apply Data Archives records selection but never applies an archive

- **Evidence:** [`apply_data_archives.cppm`](../apply_data_archives/src/apply_data_archives.cppm) returns an unavailable datatype-manager error after path validation. Original `ApplyDataArchiveAnalyzer.java` opens built-in/user/project archives and applies datatypes/signatures. Native defaults the option off and only triggers on memory-added.
- **Expected / actual:** normal non-Go analysis should select and apply an archive; native only records evidence and cannot change a signature/datatype.
- **Impact / reproduction:** even valid archives cannot produce the analyzer's primary effect. [`apply_data_archives_tests.cppm`](../apply_data_archives/tests/apply_data_archives_tests.cppm) asserts selection records/default-off, not application.
- **Root cause:** no datatype manager, archive opener, selection policy, or apply transaction.
- **Plan:** [ ] Implement opening and source-language discovery. [ ] Apply signatures/types/bookmarks. [ ] Match enablement, Go exclusion, priority, and one-time lifecycle. [ ] Test valid/invalid/user/project archives and type conflicts.
- **Risk / acceptance:** datatype writes affect downstream decompilation; assert exact application and preservation/rollback.

#### AUD-HIGH-003 — ASCII Strings omits model-based acceptance and wider matchers

- **Evidence:** [`ascii_strings.cppm`](../ascii_strings/src/ascii_strings.cppm) accepts candidates containing an alphanumeric and stores width 1. Ghidra `StringsAnalyzer` uses `NGramUtils` scoring and `StringSearcher` supports UTF-8/16/32, endian/alignment matchers.
- **Expected / actual:** model reload, normalization, score thresholds, width/alignment, termination, and conflict rules should determine acceptance; native skips the model and scans one-byte ASCII.
- **Impact / reproduction:** false/missed strings; [`ascii_strings_tests.cppm`](../ascii_strings/tests/ascii_strings_tests.cppm) covers two records/defaults, not model rejection or Unicode widths.
- **Root cause:** scoring and matcher abstraction are absent.
- **Plan:** [ ] Port model/session/scoring or explicitly scope to ASCII. [ ] Add width/alignment, negative-model, minimum length, conflicts, cancellation, and rerun parity tests.
- **Risk / acceptance:** thresholds affect many strings; compare exact ranges and terminators with Java.

#### AUD-HIGH-004 — Convention identification still lacks Ghidra's full model selection and eligibility flow

- **Evidence:** [`call_convention_id.cppm`](../call_convention_id/src/call_convention_id.cppm) no longer searches C text. It consumes the structured native `FuncProto` model, maps the Windows x64 default model to `__fastcall`, and preserves the rest of the signature during its transaction. The provider bootstrap now has distinct default, `__fastcall`, and `__thiscall` models with positional GP/XMM ABI slots.
- **Expected / actual:** supported Windows x64 functions now expose the expected explicit or implicit convention, including token-free C output for the default model. Ghidra also evaluates model candidates and excludes custom-storage, inline, and other ineligible functions; native still lacks all of those inputs and supports only its synthetic Windows x64 model.
- **Impact / reproduction:** the core `__fastcall` regression is fixed and covered by analyzer and decompiler tests. Other architecture/compiler-spec models and exact Ghidra candidate/restore/warning behavior can still differ.
- **Root cause:** the analyzer context does not provide a general compiler-spec/model-candidate API or every Ghidra eligibility field.
- **Plan:** [x] Expose the final native model name and architecture-declared default ABI. [x] Recover Windows x64 implicit and explicit `__fastcall`; test integer R8, floating XMM slots, explicit token rendering, and known convention aliases. [x] Remove declaration-text parsing. [x] Preserve the full existing signature when no supported model is recovered. [ ] Port multiple-model evaluation and custom-storage/inline/external-glue eligibility plus failure restoration.
- **Risk / acceptance:** a convention changes all later decompilations; extend tests before enabling additional architecture models.

#### AUD-HIGH-005 — Call-Fixup Installer does not install payloads or full flow repair

- **Evidence:** [`call_fixup_installer.cppm`](../call_fixup_installer/src/call_fixup_installer.cppm) stores symbol/evidence records; builtin registration supplies an empty rule vector. Original resolves compiler-spec injection payloads and writes `Function.callFixup`; `CallFixupChangeAnalyzer` has a separate lifecycle. `ClearFlowAndRepairCmd` clears/re-disassembles/repairs, while native rebuilds known CFG blocks.
- **Expected / actual:** functions should receive matching injected p-code/fall-through semantics and stale state should be repaired; native installs no payload and cannot clear/re-disassemble.
- **Impact / reproduction:** normal built-in analysis installs nothing. Current tests verify rule matching to symbols, not decompiler payload or repaired flow.
- **Root cause:** missing compiler-spec payload and clear/repair transaction APIs; two lifecycle identities were merged.
- **Plan:** [ ] Add function fixup/payload state. [ ] Separate initial/change lifecycle. [ ] Port protected-set, clear, redisassemble, bookmark, and body repair. [ ] Test stale flow, external return, reapply, and rollback.
- **Risk / acceptance:** repair can remove/recreate functions; assert complete listing/CFG state.

#### AUD-HIGH-006 — Condense Filler Bytes uses raw bytes instead of undefined code-unit semantics

- **Evidence:** [`condense_filler_bytes.cppm`](../condense_filler_bytes/src/condense_filler_bytes.cppm) scans unowned boundary bytes and now has an isolated majority selector exercised with three distinct values. Original groups undefined code-unit representations and uses `AlignmentDataType`, program replacement utilities, and configured filler selection.
- **Expected / actual:** only eligible undefined code units should become alignment data; raw-byte matching does not preserve listing/conflict/replacement rules.
- **Impact / reproduction:** defined data can be mislabeled and padding missed; tests now cover a distinct-byte majority and a fixture boundary, but not variable-length undefined units.
- **Root cause:** listing-level undefined/alignment semantics were approximated from PE bytes.
- **Plan:** [ ] Match Java's variable-length undefined code-unit representation and replacement behavior. [x] Preserve any existing data at the function/filler boundary and test the no-overwrite rule. [x] Test explicit matching filler selection, minimum-run boundaries, and idempotent reruns on the compiled fixture. [x] Verify Auto-mode's greatest-count rule across multiple distinct filler samples; tie selection is deterministic in native and unspecified in Java.
- **Risk / acceptance:** data replacement can shadow objects; compare exact ranges/types and no-overwrite cases.

#### AUD-HIGH-007 — Constant Propagation is not the `SymbolicPropogator` contract

- **Evidence:** [`constant_propagation.cppm`](../constant_propagation/src/constant_propagation.cppm) evaluates a selected p-code opcode set into facts. Original configures `SymbolicPropogator` with path, memory, parameter/return, stored-reference, writable-memory, speculative-flow, and data-creation semantics. Native ignores event addresses and rescans every function.
- **Expected / actual:** changed functions should be symbolically evaluated with original options and listing/reference effects; native has a narrower fact map and different scheduling.
- **Impact / reproduction:** joins, memory/switch propagation, references, and downstream events can diverge; tests use straight-line synthetic p-code, not fixture loops/switches.
- **Root cause:** opcode switch/facts substitute for symbolic execution and affected-address input.
- **Plan:** [ ] Port an equivalent path-aware evaluator. [ ] Preserve event scope/options/effects/cancellation. [ ] Test branch joins, memory/stack/relocation, switches, invalidation, and decoded fixture. [ ] Add `GHIDRA_PORT.md`.
- **Risk / acceptance:** facts feed other analyzers; assert deterministic rerun and cross-analyzer output.

#### AUD-HIGH-008 — Data Reference implements only relocation-backed pointer cells

- **Evidence:** [`data_reference.cppm`](../data_reference/src/data_reference.cppm) scans PE relocations and native `DataObject`s. Original `DataOperandReferenceAnalyzer` inherits broad `OperandReferenceAnalyzer` behavior and only overrides `createFunctions()` to prevent data pointers becoming functions.
- **Expected / actual:** inherited operand-reference families should remain, suppressing only function creation; native handles a narrow PE relocation/pointer subset.
- **Impact / reproduction:** initialized pointers without supported relocation chains and other inherited reference cases are missed; [`data_reference_tests.cppm`](../data_reference/tests/data_reference_tests.cppm) checks two pointers.
- **Root cause:** subclass was ported as standalone relocation scan.
- **Plan:** [ ] Port inherited scan with `createFunctions` disabled. [ ] Match event scope/pointer-width/relocation behavior. [ ] Test non-relocated, offcut, conflicts, mapped/unmapped targets. [ ] Add `GHIDRA_PORT.md`.
- **Risk / acceptance:** references cascade into function/table discovery; compare exact refs/data.

#### AUD-HIGH-009 — Parameter ID remains partial beyond structured Windows x64 input commits

- **Evidence:** [`decompiler_parameter_id.cppm`](../decompiler_parameter_id/src/decompiler_parameter_id.cppm) now consumes the final structured prototype and native `ParamIDAnalysis(fd, false)` input measurements, supplies committed callee prototypes, and atomically stores parameters plus completion state. It preserves existing types/storage when measurements are only `undefined`. The matching native measure interface originates in `services/decompiler/src/paramid.cppm`.
- **Expected / actual:** Ghidra commits high-function parameters/return facts after consistency validation and a dependency-ordered call-graph pass. Native now commits measured Windows x64 input types and representable storage and records the recovered model, but does not expose the full high-function output path or the Java validation/options/lifecycle contract.
- **Impact / reproduction:** useful measured inputs and fastcall state now persist; a PE-only fixture without helper type metadata correctly preserves its prior signature facts instead of replacing them with width-only placeholders. Split/join storage, return selection, inconsistent-result rejection, call-graph order, and timeout/options remain open.
- **Root cause:** the provider API returns native prototype and input measurements but not complete `HighFunction`/database commit state or all Ghidra command controls.
- **Plan:** [x] Export structured prototype facts and ParamID input measurements. [x] Commit measured types/storage and completion atomically while retaining prior types/storage when measurements are undefined. [x] Preserve stronger user/imported signatures and test replay/completion behavior. [x] Report Windows x64 default as `__fastcall`. [ ] Port high-local consistency validation, dependency-graph ordering, full return/split-storage commit behavior, configurable source/void options, and frontend timeout cancellation. [ ] Generalize the analyzer architecture beyond Windows x64.
- **Risk / acceptance:** incorrect parameter storage changes downstream decompilation; retain exact source, type, storage, and completion assertions for both usable and width-only measurements.

#### AUD-HIGH-010 — Switch Analysis infers cases from C text and nearby returns

- **Evidence:** [`decompiler_switch_analysis.cppm`](../decompiler_switch_analysis/src/decompiler_switch_analysis.cppm) looks for `switch`/`case` text then scans return-shaped blocks. Ghidra consumes structured jump tables and handles defaults, ownership, load tables, labels, refs, disassembly, and body repair.
- **Expected / actual:** only recovered table cases become edges/labels; native can select unrelated returns and omits table artifacts.
- **Impact / reproduction:** false edges alter CFGs; tests assert positive reference count, not labels/default/negative fixture.
- **Root cause:** no structured jump-table frontend result.
- **Plan:** [ ] Expose jump-table ownership/values/default/load tables. [ ] Port event candidate/restart semantics. [ ] Use program architecture. [ ] Test indirect/sparse/default/malformed/negative and exact body/label state.
- **Risk / acceptance:** wrong edges alter function bodies; compare exact CFG and labels.

#### AUD-HIGH-011 — Embedded Media parsers differ from Ghidra datatypes

- **Evidence:** [`embedded_media.cppm`](../embedded_media/src/embedded_media.cppm) now reads AIFF/AIFC `FORM` lengths with the PE program's little-endian order, matching `AIFFDataType.java`'s `MemBuffer.getInt()` call. MIDI counts declared `MTrk` chunks while traversing bounded intervening chunks, matching `MIDIDataType.getLength()`. PNG enforces `PngResource.MAX_CHUNK_SIZE` at 10 MiB and rejects bad-CRC and truncated chunks. The original-analyzer fixture accepts both AIFF form tags, rejects endian/range-invalid AIFF and malformed PNG candidates, yields a 48-byte two-track MIDI object across a `JUNK` chunk, and rejects pre-track and truncated MIDI cases.
- **Expected / actual:** AIFF byte order/range, valid multi-track MIDI traversal/search boundaries, and PNG chunk-size, CRC-failure, and truncation behavior are checked against Ghidra. Other uncommon media parser cases remain unverified.
- **Impact / reproduction:** uncommon or malformed media can still create a different range; the ten exact positive rows include both AIFF tags and the interleaved MIDI case, while negative candidates are rejected.
- **Root cause:** shared native parser replaces individual Java datatype behavior.
- **Plan:** [x] Compare the AIFF length getter with original source. [x] Test AIFF, AIFC, endian/range-negative headers against both Ghidra and native behavior. [x] Compare MIDI track-count traversal and test an intervening chunk, initial-pattern rejection, and truncated track count against both implementations. [x] Match and boundary-test the 10 MiB PNG chunk limit from `PngResource`. [x] Test PNG CRC mismatch and missing chunk bytes against both Ghidra and native behavior. [x] Test that overlapping defined data prevents media application. [ ] Extend additional uncommon format/parser vectors. [x] Mark verified AIFF/MIDI/PNG behavior and remaining parser scope in `GHIDRA_PORT.md`.
- **Risk / acceptance:** a wrong length consumes neighboring data; native and PyGhidra assertions require the exact ten supported rows, the 48-byte MIDI case, and rejection of both negative candidates.

#### AUD-HIGH-012 — External Entry References derives entries from PE exports

- **Evidence:** [`external_entry_references.cppm`](../external_entry_references/src/external_entry_references.cppm) now consumes `AnalysisContext::external_entries()`, honors exact code events and initial memory-block seeds, requires an existing instruction, and applies the original fall-through/existing-function guards without disassembling or synthesizing the PE entry point. Those seeds are still populated from PE exports rather than a general symbol-table external-entry provider.
- **Expected / actual:** create functions only for external-entry addresses inside the added scope that already have instruction starts and are not fall-through/function entries; native now matches those lifecycle and mutation guards for its PE-export seed set.
- **Impact / reproduction:** non-PE/user-created external entries and complete range-based event sets remain unavailable. Tests cover no-op undecoded entries, exact code-event scope, a data-only seed, preservation of a user-named existing function, existing decoded exports, and a fall-through negative; the fixture contains no forwarded export.
- **Root cause:** the loader exposes PE external-entry seeds, while the native scheduler carries addresses rather than full added `AddressSetView` ranges.
- **Plan:** [x] Consume shared external-entry seeds and respect event-address scope for PE block starts and exact code events. [x] Port `isGoodFunctionStart()` instruction, fall-through, and existing-function guards without disassembling. [x] Test undecoded no-op, event-scope isolation, decoded creation, data-only rejection, preexisting-function preservation, and fall-through rejection. [x] Test that a caller-added non-export external-entry seed creates a function. [ ] Integrate automatic providers for non-PE formats/imported symbol tables and support range-based scheduler events. [ ] Add a forwarded-export fixture and compare forwarded, data-only, and preexisting-function entries against Java fixtures.
- **Risk / acceptance:** external-entry events change downstream analysis; rejected entries must remain unchanged.

#### AUD-HIGH-013 — Function ID omits Ghidra gating, matching, and markup

- **Evidence:** [`function_id.cppm`](../function_id/src/function_id.cppm) runs on function events with limited context. Original gates on full executable/`FidService.canProcess`, uses call parents/children and compiler/source filters, resolves multi-name conflicts/thresholds, protects imported/user symbols, and applies comments/bookmarks/conflict state. Native now preserves imported/user function-name and primary-symbol priority through the shared `SymbolSource` model and skips thunk functions as `ApplyFidEntriesCommand` does. Real-database regressions cover both imported-name retention and thunk exclusion; partial functions, relation scores, and rerun behavior remain different.
- **Expected / actual:** same full-set match/filter and markup policy; native protects trusted function names and excludes thunks, but still lacks the full executable/canProcess gates, partial-function eligibility, relation scores, and one-time lifecycle.
- **Impact / reproduction:** false labels/negatives and stale downstream analysis; focused tests cover a real match, imported-name retention, thunk exclusion, and disabled behavior, but not the full eligibility/markup matrix.
- **Root cause:** missing one-time lifecycle, query context, and typed Function ID options.
- **Plan:** [ ] Add full-set/canProcess/partial/post-modifier rules. [ ] Supply call-neighborhood/compiler/source context. [ ] Port score/trusted-label/comment/conflict options. [x] Preserve imported/user function-name and primary-symbol priority and test both with a real match. [x] Skip thunk functions and verify a real match is not applied to a thunk. [ ] Test multi-match, relation, filter, partial, and comment/conflict behavior.
- **Risk / acceptance:** names/comments are user-visible; compare exact state for every option.

#### AUD-HIGH-014 — Discovered No-Return omits callfixup metadata and post-call reference indicators

- **Evidence:** `FindNoReturnFunctionsAnalyzer.checkNonReturningIndicators()` recognizes incoming call references and read/write references from the same preceding function (or any such reference when the call is unowned). Native now classifies p-code LOAD/STORE relations, honors supplied fall-through-callfixup metadata, has no 256-instruction cutoff, and walks reachable `Function.simple_blocks` for target-only propagation.
- **Expected / actual:** native checks incoming call references and read/write-classified same-function/unowned data references, ignores data relations with unknown access direction, protects targets with explicitly returning fixups, follows a cycle-protected fall-through walk, and ignores return instructions in unreachable blocks. Exact `SimpleBlockModel` flow/destination behavior remains partial.
- **Impact / reproduction:** a post-call instruction with a relevant call/data reference is now recognized, while unrelated-function data references do not create false evidence. A disconnected `RET` no longer blocks target-only inference, while connecting that block does; tests also cover the original fixup and long-walk cases.
- **Root cause:** the analyzer input previously omitted the callfixup flow contract, and evidence collection used a fixed instruction limit.
- **Plan:** [x] Store supplied callfixup fall-through metadata and honor it in discovery. [x] Replace the arbitrary 256-instruction cutoff with a cycle-protected listing traversal. [x] Add a real-fixture callfixup exclusion test and a synthetic indicator after 300 instructions. [x] Port available incoming call/data reference indicators and test same-function/unowned positives plus an unrelated-function negative case. [x] Walk reachable simple blocks for `targetOnlyCallsNoReturn()` and test a disconnected versus reachable `RET`. [x] Distinguish p-code read/write access and test that unspecified data relations do not qualify. [ ] Derive metadata automatically from the active compiler-spec payload. [ ] Match full Java `CodeBlock` flow classification, remaining listing indicators, and destination iteration.
- **Risk / acceptance:** false classification changes downstream control-flow analysis. The focused regression set covers the updated paths; adapter correctness remains dependent on supplying a fall-through value equivalent to `InjectPayload.isFallThru()`.

#### AUD-HIGH-015 — PDB MSDIA is not Ghidra's PDB analyzer

- **Evidence:** [`pdb_msdia.cppm`](../pdb_msdia/src/pdb_msdia.cppm) uses COM/DIA to enumerate global functions/data. Original `PdbAnalyzer`/`PdbAnalyzerCommon` locate and validate identity, parse legacy records, coordinate Universal, open datatype archives, and apply through `PdbParser`. No `PdbMsdiaAnalyzer.java` exists.
- **Expected / actual:** implement original semantics or name/document a different DIA provider; current module suggests parity but omits type graph, line/source, identity, and conflict rules.
- **Impact / reproduction:** mismatched or already-loaded PDBs can add misleading names. Tests can pass with no analyzer mutation when COM is unavailable.
- **Root cause:** direct DIA enumeration was mapped to a nonexistent Java class.
- **Plan:** [ ] Decide exact port vs new feature. [ ] For parity add identity/full-set/loaded/conflict and parser/application phases. [ ] Test native type/symbol application and separate provider-unavailable path.
- **Risk / acceptance:** wrong PDB corrupts symbol/type state; test GUID/age mismatch.

#### AUD-HIGH-016 — PDB Universal is a fixture subset, not the complete reader/applicator

- **Evidence:** [`pdb_universal.cppm`](../pdb_universal/src/pdb_universal.cppm) models selected MSF/TPI/DBI records. Ghidra has hundreds of reader files and appliers for full type graphs, locals/scopes, lines, FPO, thunks, and deferred application. Native does not compare image CodeView identity, track loaded state, or mutually exclude providers.
- **Expected / actual:** implement or explicitly reject each record/applicator phase and enforce identity/one-time rules; native omits common records and accepts any configured PDB.
- **Impact / reproduction:** unrelated PDBs and unsupported records yield incomplete or wrong analysis; tests cover selected records and one compact fixture.
- **Root cause:** a fixture-focused parser/sidecar replaced the full reader/application pipeline.
- **Plan:** [ ] Match GUID/signature/age and loaded state. [ ] Port record/applier phases with per-record status. [ ] Preserve type graph, storage, varargs, and source priority. [ ] Test mismatched PDB, unsupported records, malformed streams, and real artifact deltas.
- **Risk / acceptance:** type resolution affects all analyzers; require exact signature/type output.

#### AUD-HIGH-017 — Reference covers only selected concrete memory operands

- **Evidence:** [`reference.cppm`](../reference/src/reference.cppm) derives memory refs from concrete p-code `LOAD`/`STORE`, RAM `COPY` inputs/outputs, and selected typed operands. It now observes exact `code_added` addresses while invalidation from constants/externals refreshes broadly. Original `OperandReferenceAnalyzer` also handles relocations, strings, pointers, tables/switches, subroutine/function creation, offcuts/conflicts, and option families.
- **Expected / actual:** enabled Java reference families over affected code and inherited data-operand behavior; native now preserves read/write direction and scheduler scope for its covered p-code subset, but remains substantially narrower than the Java analyzer.
- **Impact / reproduction:** address/string/table/subroutine references and inherited operand families are absent or different. The focused fixture checks seven exact read/write rows; separate tests verify code-event scope, duplicate preservation, and idempotence.
- **Root cause:** typed operand/listing services and options were replaced with a narrow instruction record.
- **Plan:** [ ] Port each remaining Java option family and relocation/offcut semantics. [x] Bound code scans to exact `code_added` addresses; [ ] add reverse dependency indexes for constant/external invalidation. [x] Test read/write access, event scope, duplicate/provenance preservation, and idempotent reanalysis; [ ] test string/pointer/table/switch/subroutine/external/conflict/cancel cases. [x] Add [`GHIDRA_PORT.md`](../reference/GHIDRA_PORT.md) documenting transferred behavior and omissions.
- **Risk / acceptance:** references cascade to functions/tables; assert kind/index/flow and exact created artifacts.

#### AUD-HIGH-018 — Shared Return combines two analyzers and omits Java guards/repair

- **Evidence:** [`shared_return_calls.cppm`](../shared_return_calls/src/shared_return_calls.cppm) uses one descriptor for `SharedReturnAnalyzer` and `SharedReturnJumpAnalyzer`. Originals have different types/lifecycles, Go/language defaults, contiguous-function guards, conditional options, and clear/body repair.
- **Expected / actual:** preserve separate scheduling/enablement and exact shared-return repair; native merges registrations and supports a subset.
- **Impact / reproduction:** wrong/repeated flow overrides alter bodies; tests are synthetic, not the tail-call fixture.
- **Root cause:** no distinct analyzer identity or full flow-repair transaction.
- **Plan:** [ ] Model separate descriptors/options. [ ] Port Go/contiguous guards and conditional behavior. [ ] Verify body repair. [ ] Test tail-call, Go, gap, conditional, replay.
- **Risk / acceptance:** interactions with call/no-return passes require exact CFG and event-order assertions.

#### AUD-HIGH-019 — Stack analyzer parses x86 assembly instead of stack semantics

- **Evidence:** [`stack.cppm`](../stack/src/stack.cppm) recognizes textual `rsp/esp/rbp/ebp`, `sub/add`, `push/pop`, then assigns synthetic names. Ghidra `NewFunctionStackAnalysisCmd` uses compiler stack-pointer metadata, `VarnodeContext`, stack-space offsets, and variable/type/reference rules.
- **Expected / actual:** architecture-aware stack dataflow and original options; native assumes x86 syntax, approximates frame sizes, and rescans every function.
- **Impact / reproduction:** other languages, dynamic stack adjustments, aliases, frame-pointer changes, and parameters are missed/misnamed; one x64 fixture asserts four locals.
- **Root cause:** p-code stack analysis and compiler-spec stack metadata are unavailable.
- **Plan:** [ ] Use architecture stack register/dataflow. [ ] Port selection, local/parameter options, types, cancellation. [ ] Test non-x86/dynamic frames/aliases/params/reanalysis. [ ] Add `GHIDRA_PORT.md`.
- **Risk / acceptance:** incorrect offsets mislead decompilation; compare exact offsets/sizes/storage/names/references.

#### AUD-HIGH-020 — Variadic Override records a bookmark instead of a call-site override

- **Evidence:** [`v.cppm`](../variadic_function_signature_override/src/v.cppm) creates a summary bookmark, with no override table. Ghidra builds a `FunctionSignature` and calls `HighFunctionDBUtil.writeOverride`, reading the exact format parameter and supporting positional, wide, typedef-backed, and `*` arguments.
- **Expected / actual:** persist inferred types at caller/call address without changing callee; native only records a bookmark and may select any prior constant string.
- **Impact / reproduction:** decompiler calls receive no inferred signature; parser tests cover a few forms and fixture output is Java-only.
- **Root cause:** no call-site override model or structured decompiler arguments.
- **Plan:** [ ] Add persistent override state. [ ] Resolve exact format slot/offcuts/hidden strings. [ ] Complete positional/wide/typedef/width grammar. [ ] Assert override and callee preservation with Java vectors.
- **Risk / acceptance:** overrides alter call rendering; compare exact full signature/address.

#### AUD-HIGH-021 — Windows x86 External Parameters records evidence instead of listing mutations

- **Evidence:** [`params.cppm`](../windows_pe_x86_propagate_external_parameters/src/params.cppm) emits symbol/bookmark records. Original follows direct calls/thunks, skips nested calls/branches, and writes labels, comments, typed data, and references. Native takes the last N pushes; shared fixture loader uses x86-64 even for this x86 binary.
- **Expected / actual:** attach correct API parameter facts to exact push/data sites; native may associate unrelated pushes and produces none of the original user-visible artifacts.
- **Impact / reproduction:** wrong comments/types or no visible result; native test is synthetic evidence, not decoded x86 output.
- **Root cause:** missing comment/data/reference APIs, simplified push matching, architecture-blind fixture support.
- **Plan:** [ ] Port direct/thunk/nested-call/branch matching. [ ] Add comments/labels/data/references and no-overwrite rules. [ ] Add x86 loader profile and exact fixture assertions.
- **Risk / acceptance:** incorrect parameter labeling misleads users; compare ABI order/addresses and negative calls.

#### AUD-HIGH-022 — Windows Resource Reference lacks full argument data-flow and loader parity

- **Evidence:** [`windows_resource_reference.cppm`](../windows_resource_reference/src/windows_resource_reference.cppm) maps original APIs to exact argument indexes and now follows bounded straight-line Windows x64 immediate, register-copy, and immediate `add`/`sub` definitions. String-table slot selection and entry addresses match the Ghidra fixture; arbitrary earlier constants remain excluded. Branch/control-flow barriers reject ambiguous chains. Merged, other computed, interprocedural, stack, and non-x64 arguments and original loader symbol naming remain unsupported.
- **Expected / actual:** Ghidra follows decompiler `HighFunction` definitions for supported P-code languages and resolves loader-created data/symbols; native supports direct immediates and a tested straight-line register-copy/arithmetic subset for Windows x64.
- **Impact / reproduction:** computed or merged definitions and other Windows ABIs are skipped; resource references may be missing even when Ghidra follows the value.
- **Root cause:** the analysis context has no Ghidra-style decompiler argument-flow or persistent loader-symbol interface for this analyzer.
- **Plan:** [x] Map exact routine/argument indexes for the original script's API list. [x] Assert exact source/target pairs and ignore an unrelated valid constant fact. [x] Follow bounded immediate/register-copy chains and add branch-barrier coverage. [x] Evaluate straight-line immediate add/sub transfer while verifying branch barriers still reject ambiguous values. [ ] Expose or implement HighFunction-equivalent computed/joined/interprocedural argument flow. [ ] Support and test x86/other PE calling conventions, stack arguments, and loader-symbol naming/locale behavior.
- **Risk / acceptance:** target addresses affect navigation; compare source/target/kind/duplicates.

#### AUD-HIGH-023 — x86 Constant Reference is an LEA pass, not x86 propagation/recovery

- **Evidence:** [`x86_constant_reference.cppm`](../x86_constant_reference/src/x86_constant_reference.cppm) adds a limited LEA ref. Original `X86Analyzer` extends symbolic propagation; `PropagateX86ConstantReferences.java` handles stores/loads, computed flows, address-table recovery, case labels, and body repair. Native accepts amd64 and can reinterpret values as RVAs; test is synthetic and shared fixture support loads x86-64.
- **Expected / actual:** x86-only gate, path-specific values, original address interpretation, and computed branch/table behavior; native is one LEA pass with cross-path facts possible.
- **Impact / reproduction:** missing/false switch targets and unsupported x64/RVA references.
- **Root cause:** no path-aware evaluator or x86 fixture profile.
- **Plan:** [ ] Port x86 hooks/table algorithm. [ ] Use original processor/address rules. [ ] Decode actual x86 fixture. [ ] Test joins, stores/loads, relocation, computed branches, malformed targets.
- **Risk / acceptance:** refs can create functions and alter CFG; require positive and negative table fixtures.

### Medium

#### AUD-MED-001 — Entry Point analyzer advertises external-entry events but ignores them

- **Evidence:** [`disassemble_entry_points.cppm`](../disassemble_entry_points/src/disassemble_entry_points.cppm) subscribes to `memory_added` and `external_added` but collects only `memory_added`. Java also has execute-flag and delayed-disassembly behavior; tests cover memory seeds/imports only.
- **Expected / actual:** consume each subscribed event under the original execute/delay options; native silently drops external-only seeds.
- **Impact / reproduction:** newly added external entries can remain undisassembled.
- **Root cause:** descriptor event kind has no corresponding consumer path.
- **Plan:** [ ] Define and consume external-entry seeds. [ ] Match execute-flag/delayed behavior. [ ] Test external-only, non-executable, cancellation, and rerun.
- **Risk / acceptance:** disassembly changes code; assert only eligible seeds change.

#### AUD-MED-002 — Five Function Start variants lack a lifecycle/pattern test matrix and port document

- **Evidence:** native `FunctionStartPreAnalyzer`, `FunctionStartAnalyzer`, `FunctionStartFunctionAnalyzer`, `FunctionStartPostAnalyzer`, and `FunctionStartDataPostAnalyzer` map to five Java classes in [`function_start_search.cppm`](../function_start_search/src/function_start_search.cppm). One positive-pattern test does not cover phases, full XML corpus, overlaps, or other architectures; no `GHIDRA_PORT.md` exists.
- **Expected / actual:** each phase should preserve Java patterns/prerequisites/overlap/options/order; current test proves only one candidate.
- **Impact / reproduction:** missed/spurious functions and phase-order errors can stay green.
- **Root cause:** five analyzer contracts share one scanner and one test.
- **Plan:** [ ] Document each phase's priority/events/options. [ ] Test pre-property handoff, function intersection, post-instruction/data rules, overlaps, section boundaries, false positives, alternate architectures, and rerun. [ ] Add `GHIDRA_PORT.md`.
- **Risk / acceptance:** broader pattern matching creates false starts; compare complete positive/negative corpus.

#### AUD-MED-003 — Known No-Return scans a different symbol set and ignores Java guards

- **Evidence:** `KnownNoReturnFunctionsAnalyzer` in [`non_returning_functions_known.cppm`](../non_returning_functions_known/src/non_returning_functions_known.cppm) scans PE exports/COFF/external symbols on each event. Java scans primary symbols in the supplied set, rejects disallowed namespaces, checks function-creation validity, and gates on data files.
- **Expected / actual:** mark eligible newly added symbols only; native may mark/create same-name exports outside Java event/namespace rules.
- **Impact / reproduction:** erroneous early flags alter caller flow. Shared tests cover positive known names but not namespace/event/invalid-parent cases.
- **Root cause:** PE symbols replace Java symbol-table iterator.
- **Plan:** [ ] Expose primary symbols/event range/namespace. [ ] Port `canAnalyze`, external placeholder, and creation guards. [ ] Test exact/wildcard, nested namespace, external, invalid start, and out-of-event cases.
- **Risk / acceptance:** false flags prune flow; assert exact marked set before disassembly.

#### AUD-MED-004 — Scalar Operand References lacks event/address parity evidence

- **Evidence:** [`scalar_operand_references.cppm`](../scalar_operand_references/src/scalar_operand_references.cppm) scans all instructions despite event span and accepts VA/RVA fallbacks. Original processes the added instruction set and applies relocation-width, mapped/offcut/jump-table rules. No module `GHIDRA_PORT.md`; tests cover two scenarios.
- **Expected / actual:** preserve event scope and Ghidra address interpretation/rejection rules; native performs a global scan with PE-specific fallback.
- **Impact / reproduction:** stale candidates may be reconsidered and RVA-like values may be accepted differently.
- **Root cause:** no event-bounded scan or documented PE address decision.
- **Plan:** [ ] Compare address conversion and relocation checks line by line. [ ] Test relocation widths, offcuts, jump tables, low scalars, duplicates, cancellation, rerun. [ ] Add `GHIDRA_PORT.md`.
- **Risk / acceptance:** filtering can drop valid refs; compare x86/x64 exact sets.

#### AUD-MED-005 — Subroutine References documents limits but needs additional parity tests

- **Evidence:** [`subroutine_references.cppm`](../subroutine_references/src/subroutine_references.cppm) consumes call refs, checks fall-through, repairs placeholders, and handles thunk-only mode. `GHIDRA_PORT.md` notes p-code side-effect, namespace, and delayed-slot limits; current tests already cover direct/computed/thunk/idempotence cases.
- **Expected / actual:** match `FunctionAnalyzer`/`CreateFunctionCmd` for architecture-specific side effects and full namespaces; those limits are documented but untested.
- **Impact / reproduction:** side-effect-heavy or delayed-slot thunks may differ while x86 direct-call tests pass.
- **Root cause:** instruction/reference model lacks full p-code and namespace facts.
- **Plan:** [ ] Add cancellation, invalid target, other-architecture call, namespace, delayed-slot, and body-repair tests. [ ] Keep status partial until modeled.
- **Risk / acceptance:** creation overlaps other passes; preserve bodies and idempotence.

#### AUD-MED-006 — Java fixture reports are disconnected from native parity tests

- **Evidence:** `tests/data/run_ghidra.py` scripts generate Java reports; analyzer CMake registers GoogleTest and does not call the scripts. [`tests/GHIDRA_PORT.md`](../tests/GHIDRA_PORT.md) says the aggregate C++ test does not parse its report. The Java and native evidence streams can disagree without failing CTest.
- **Expected / actual:** parity claims need native expected-state assertions and explicit comparison; currently reports are reference-only.
- **Impact / reproduction:** a checked-in Ghidra delta can disagree with passing native tests, including the resource-address mismatch above.
- **Root cause:** oracle generation and native CTest are separate.
- **Plan:** [ ] Label each report Java-only or register a deterministic comparison. [ ] Keep PyGhidra launch through `scripts/run_ghidra_python.bat`. [ ] Assert native positive/negative artifacts and replay.
- **Risk / acceptance:** unavailable Ghidra environments must not count as a parity pass.

### Low

#### AUD-LOW-001 — Eight analyzer modules lack required `GHIDRA_PORT.md`

- **Evidence:** missing in `constant_propagation`, `data_reference`, `disassemble_entry_points`, `function_start_search`, `non_returning_functions`, `reference`, `scalar_operand_references`, and `stack`.
- **Expected / actual:** each Java port needs original behavior, transferred/omitted behavior, deviations, risks, tests, dependencies, and status; these module-local documents are absent.
- **Impact / reproduction:** maintainers cannot tell whether an omission is deliberate or unreviewed.
- **Root cause:** source/tests were added without port evidence.
- **Plan:** [ ] Add linked module-local documents and mark each area complete/partial/pending; do not claim equivalence for partial code.
- **Risk / acceptance:** maintain with code changes and validate each source link.

#### AUD-LOW-002 — Several Java references are stale or point to nonexistent classes

- **Evidence:** `MicrosoftDemangledFunction.java` and `PdbMsdiaAnalyzer.java` do not exist. Shared source references also use wrong paths for `AbstractAnalyzer.java`, `TaskMonitor.java`, and `AutoAnalysisManager.java`; actual files are under `Features/Base`, `Framework/Utility`, and `Features/Base`.
- **Expected / actual:** each source claim must resolve to the compared Java file; current links fail or mislead.
- **Impact / reproduction:** maintainers cannot follow those port claims.
- **Root cause:** guessed/outdated package paths.
- **Plan:** [ ] Replace with verified paths. [ ] For MSDIA document the true legacy source and intentional difference if it remains a new provider.
- **Risk / acceptance:** path-only change; validate all `.java` references using `GHIDRA_SOURCE_DIR`.

#### AUD-LOW-003 — Empty No-Return CMake stubs imply nonexistent modules

- **Evidence:** `non_returning_functions_known/CMakeLists.txt` and `non_returning_functions_discovered/CMakeLists.txt` contain only a placeholder; classes/tests are in `non_returning_functions` while top-level CMake adds the empty dirs.
- **Expected / actual:** build structure should expose the real shared owner; stubs define no target, tests, README, or port doc.
- **Impact / reproduction:** focused builds of either directory silently have no analyzer target.
- **Root cause:** split directories were scaffolded without targets or source ownership.
- **Plan:** [ ] Remove unused entries or make documented targets/tests that point to the shared source. [ ] Keep each analyzer separately covered by its owning tests.
- **Risk / acceptance:** target graph edits need a focused CMake refresh/build.

## Cross-cutting prerequisites

The shared-model audit at [`shared/review/2026-10-01_report.md`](../shared/review/2026-10-01_report.md) identifies missing listing transactions/reanalysis, structured decompiler signatures, reference provenance, and applied datatype state. These boundaries block faithful Archive, Call Fixup, Parameter ID, Switch, Variadic, PDB, Windows-parameter/resource, and rerun behavior. Add those contracts before marking dependent analyzers complete.

## Verified strengths

- [x] Cross-checked CMake inventory against built-in registrations; all 34 instances appear above.
- [x] Most implementation files cite original Java sources near the behavior; most active modules have fixture-backed C++ tests.
- [x] Both No-Return analyzers have shared focused tests, although their tests are not in the empty per-analyzer stub directories.
- [x] Existing docs often call out partial boundaries rather than fabricating unavailable model state.
- [x] Subroutine References has comparatively broad direct/computed/thunk/idempotence coverage.

## Areas with no confirmed issue in this pass

- [x] No standalone functional defect was confirmed in Subroutine References for its covered x86 call/reference scenarios; remaining architecture limits and tests are AUD-MED-005.
- [x] No claim is made that analyzers without a Critical/High finding are fully equivalent; their open scope is recorded above.

## Validation performed

- [x] Enumerated analyzer files; compared `ANALYZER_NAMES` and `analyzer_builtin.cpp` registrations.
- [x] Inspected mapped Java analyzer declarations, eligibility, priorities, event methods, and relevant commands/helpers through `GHIDRA_SOURCE_DIR`.
- [x] Inspected native modules, available port docs, CMake, focused tests, fixtures, Java reports, and existing test reviews.
- [x] Path check found eight missing module-local `GHIDRA_PORT.md` files and five stale/mislocated Java paths.
- [x] Search of analyzer CMake files found no `run_ghidra.py` registration.
- [ ] No build, CTest, or PyGhidra script was run: this task requested a source/test-coverage audit and produced no implementation changes.

## Areas not inspected

- The audit did not build the C++ targets or execute CTest/PyGhidra fixtures; test quality was assessed by reading assertions, fixture construction, registration, and Java output provenance.
- Transitive Ghidra framework behavior outside the cited analyzer, command, parser, and datatype paths was not exhaustively audited as a separate port.
- Non-x86 runtime behavior was not executed; architecture-related gaps are reported from source and fixture configuration.
## Unresolved questions and residual risks

- [ ] Decide strict parity vs intentionally narrower native analyzers for every partial boundary.
- [ ] Decide whether PDB MSDIA is a new DIA provider or a port of Ghidra `PdbAnalyzer`; no same-named Java source exists.
- [ ] Runtime parity remains unverified because tests and PyGhidra oracles were inspected but not executed.
- [ ] Existing test-review reports dated 2026-10-01 were used as navigation/evidence, not as proof of current test results.

## Recommended follow-up order

1. [ ] Close the two Critical algorithm gaps: Microsoft demangler and AddressTable.
2. [ ] Define shared model contracts for decompiler outputs, callfixups, listing mutations, datatypes, comments, and transactional reanalysis.
3. [ ] Resolve the High analyzer gaps, including exact lifecycle/options and user-visible state.
4. [ ] Add native positive/negative parity assertions; classify Java reports as reference-only unless comparison is registered.
5. [ ] Add missing `GHIDRA_PORT.md` files and correct Java references before declaring any port complete.
