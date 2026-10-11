# Ghidra Port Evidence

## Scope

The implementation follows `Ghidra/Features/PDB/src/main/java/ghidra/app/plugin/core/analysis/PdbUniversalAnalyzer.java`,
`PdbAnalyzer.java`, `PdbAnalyzerCommon.java`, the symbol appliers, and the raw reader classes under
`Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb2/pdbreader/`.
The checked-in behavior is exercised by
[`tests/pdb_universal_tests.cppm`](tests/pdb_universal_tests.cppm) against
[`tests/data/test_pdb_universal.pdb`](tests/data/test_pdb_universal.pdb).

The implementation is in [`src/pdb_universal.cppm`](src/pdb_universal.cppm),
is built by [`CMakeLists.txt`](CMakeLists.txt) and [`build.bat`](build.bat),
and is included in the [analyzer service collection](../README.md). The RPC
default-profile integration is covered by
[`runtime/rpc/tests/backend_service_integration_tests.cppm`](../../../runtime/rpc/tests/backend_service_integration_tests.cppm)
and its fixture copy rules in
[`runtime/rpc/tests/CMakeLists.txt`](../../../runtime/rpc/tests/CMakeLists.txt).
Snapshot ABI boundary coverage is in
[`runtime/rpc/tests/backend_service_snapshot_tests.cppm`](../../../runtime/rpc/tests/backend_service_snapshot_tests.cppm).

## Status

- **Complete:** MSF 7.0 superblock and stream-directory validation.
- **Complete:** PDB identity (version, signature, age, GUID) parsing.
- **Complete:** Before mutation, the native PDB Universal path requires one exact loaded-PE CodeView match: RSDS compares raw GUID bytes and age; NB10 compares its timestamp signature and age. Missing, malformed, unsupported, and mismatched identity cases fail closed. The RSDS fixture pair, mismatched executable/PDB pair, and synthetic NB10 values have focused tests.
- **Complete:** TPI structures, unions, enums, field lists, pointers, arrays, procedures, and argument lists used by the fixture.
- **Partial primitive-pointer mapping:** CodeView `T_64PFVOID` (`0x0603`) is recognized as `void *`, matching Ghidra's `PrimitiveMsType` plus `PrimitiveTypeApplier` path for a 64-bit pointer to void. Other encoded primitive pointer widths remain unsupported by the canonical prototype adapter because it currently uses the target architecture's pointer width.
- **Partial:** `LF_PROCEDURE` return/explicit parameter spellings, source calling convention, and variadic sentinel are exposed through `PdbFile::procedure_abi_signature`; `LF_MFUNCTION` additionally exposes class identity and `this` adjustment through `PdbFile::member_function_signature`. The TTD consumer accepts only RSDS identity-matched, executable same-image functions whose scalar or one-level pointer shapes are supported by its Windows x64 validator. End-to-end validation of callbacks and virtual member targets is pending; aggregates by value, nested/function pointers, variadics, adjusted `this`, and non-RSDS identity formats remain unsupported.
- **Complete:** DBI module symbol streams and the DBI global/public symbol stream for procedure, data, public, and COFF-group records.
- **Complete within the supported symbol scope:** Native application of PDB procedure names, global data names, the identity bookmark, supported ordinary `LF_PROCEDURE` signatures, and the positive `CV_PROCFLAGS.IsNoReturn` procedure attribute. Procedure bodies are disassembled only when needed to represent a named procedure.
- **Complete:** PDB procedure names use imported source priority when promoted to the primary function label. A readable CodeView procedure spelling therefore replaces a decorated primary label from the same imported source while preserving the decorated spelling as a secondary symbol, matching `FunctionSymbolApplier` and `DefaultPdbApplicator`.
- **Complete within the fixture's supported name syntax:** Qualified CodeView procedure labels are divided into a function basename and namespace path using the template-aware rules of `SymbolPathParser`; PDB local scopes and invalid whitespace are normalized before applying the primary name. The project snapshot retains both fields independently, so decompiler scopes survive project promotion and replay. The parser intentionally does not attempt Ghidra's complete Microsoft demangler grammar or Unicode symbol-character classification.
- **Complete:** Procedure `IsNoReturn` is read from the CodeView procedure-record flag byte (bit 3) and retained while duplicate public/procedure records are coalesced. This mirrors `FunctionSymbolApplier.isNonReturning()` and `LabelSymbolApplier.isNonReturning()` in the original PDB applicator.
- **Partial scheduling adaptation:** The PDB analyzer stores the explicit function attribute; the event-driven no-return analyzer consumes the resulting PDB-symbol event to apply `CALL_RETURN` overrides and rebuild caller bodies. The native split makes those call-flow side effects explicit rather than relying on a direct PDB-to-listing mutation.
- **Partial provider coverage:** The raw universal PDB parser exposes the procedure flag. The DIA projection currently does not expose that CodeView bit and records it as false, so explicit PDB no-return evidence depends on the raw provider being selected.
- **Intentionally different:** The RPC profile exposes an optional `functionRvas` setting to limit procedure creation during focused analysis; the original Ghidra analyzer imports its full selected PDB procedure set. An empty filter preserves the full native import behavior, and the filter does not change data-name import or PDB parsing.
- **Complete within the supported prototype scope:** Identity-matched ordinary `LF_PROCEDURE` and eligible `LF_MFUNCTION` records are published as imported function prototypes. Member signatures restore the hidden receiver before explicit arguments, map receiver-bearing records to `__thiscall`, and use the receiver pointer as the return type for CodeView-marked constructors. PDB parameter names are unavailable, so the receiver is named `this` and explicit parameters use stable `param_N` names; storage locations remain the responsibility of ABI analysis. Unsupported or incomplete type spellings and nonzero receiver adjustments are skipped. General structure, union, enum, and inferred global-storage application remain deferred.
- **Partial snapshot ABI adaptation:** Runtime snapshot creation uses the exact PDB class extent for a root or resolved direct member call so its explicit `this` parameter can pass the bounded pointer validator. Dynamically dispatched member candidates retain a one-byte synthetic receiver bound because the runtime object's derived size may exceed the candidate's static class. This is TTD-only; canonical report prototypes still retain the richer receiver type, and no aggregate layout is imported into project state.
- **Partial canonical projection:** [`runtime/project/analysis/legacy_analysis_adapter.cppm`](../../../runtime/project/analysis/legacy_analysis_adapter.cppm) carries supported imported prototypes into canonical function snapshots and retains `this_call` for member ABI consumers. Existing primitive aliases are reused, pointer descriptors are stable, unknown named pointees are opaque, unsupported by-value spellings reject the whole prototype, and an existing user-authored signature wins. The conversion is unit-tested in [`runtime/project/tests/project_tests.cppm`](../../../runtime/project/tests/project_tests.cppm); member metadata is checked after real analyzer application and report generation in [`tests/analyzer_global_integration_tests.cppm`](../tests/analyzer_global_integration_tests.cppm) and [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../../../runtime/rpc/tests/backend_service_integration_tests.cppm). Aggregate layout import and recovered storage remain pending.
- **Partial:** Type records not listed above are rejected or omitted rather than guessed. Line tables, FPO data, locals, source files, and edit-and-continue records are not yet represented by the current native model.

## Design Decisions

The parser preserves section/offset/type-index provenance so applications can
match records to the loaded PE image. Bounds checks reject corrupt stream
lengths and page references. Ordinary procedure parameters keep their PDB types
and receive synthesized stable names. Member-function types also retain their
separate receiver pointer and constructor attributes. For a receiver-bearing
method, application prepends a `this` parameter and selects `__thiscall`; for a
constructor, it follows `AbstractFunctionTypeApplier.setReturnType` and uses
the receiver pointer as the result type, matching Ghidra's conversion of a raw
CodeView `void` constructor result. Storage is intentionally left empty because
CodeView TPI signatures describe types, not the decompiler's recovered storage
locations; storage must come from ABI analysis.
For a same-image TTD call boundary, the consumer first verifies the PE's RSDS
GUID and age against a sibling PDB selected by the embedded PDB basename. An
LF_PROCEDURE record describes explicit parameters for an ordinary function;
LF_MFUNCTION additionally proves the hidden receiver and any `this` adjustment.
The Windows x64 validator assigns positional registers from this bounded type
evidence and checks the concrete callsite storage. It accepts scalar and
supported bounded pointer shapes; unsupported aggregates, variadic calls,
nonzero `this` adjustments, absent PDBs, and mismatched CodeView identities
remain fail-closed. The sibling-only lookup avoids treating an untrusted PE
debug path as permission to read an arbitrary local file.

`AnalysisContext` exposes the loaded PE's parsed debug entries, so PDB
application now checks the same immutable image identity used by the analyzer.
The native automatic/selected path always fails closed for a missing or
mismatched identity because it has no interactive override dialog. This is
stricter than Ghidra's interactive legacy `PdbParser.verifyPdbSignature`, which
can prompt a user to continue after a mismatch; Ghidra headless mode rejects
that warning. The separate TTD snapshot consumer also checks the loaded PE's
RSDS GUID and age before using a sibling PDB for call-boundary ABI evidence.

The current model also has no PDB-loaded property or source/line table API.
Those records are parsed only where they can be represented faithfully and are
documented as pending rather than discarded as if parity existed.

PDB-created function and global names carry imported source priority in the
shared native model, so later analysis names cannot silently replace them. The
same priority is used when a PDB procedure spelling is promoted over an
already imported decorated label: the readable procedure name becomes the
primary label and the decorated spelling remains available as an alternate.
Ghidra's `FunctionSymbolApplier.processSymbol` creates that function label
through `DefaultPdbApplicator` with `SourceType.IMPORTED`; the native regression
test seeds the decorated label first and verifies this reconciliation.
Qualified function spellings follow `FunctionSymbolApplier.getReconciledSymbolPath`,
`SymbolPathParser`, `DefaultPdbApplicator.createSymbol`, and
`MDMangUtils.standarizeSymbolPathUnderscores`: the native path stores the final
component as the function name and preceding components as its namespace, while
normalizing the fixture's local-scope and whitespace spellings. The reusable
project function snapshot already models namespaces separately, so this change
preserves that distinction through canonical promotion and native decompilation.
The explicit no-return attribute is monotonic across duplicate providers: a
names-only record cannot clear a positive procedure flag. This preserves the
CodeView fact when DBI module and global/public streams contain aliases for the
same address and spelling. Ghidra applies procedure flags from its PDB symbol
appliers; the separate native no-return analyzer then repairs callers after the
event-driven PDB phase. General PDB aggregate-layout import, original database
persistence, source-line records, and every other PDB markup family remain
outside the current port. Ordinary procedure signatures are applied only for
supported spellings and are preserved in the canonical project snapshot
through the adapter above.

## Original References

Original Ghidra source paths are relative to `$GHIDRA_SOURCE_DIR`; repository paths remain relative Markdown links.

- `Ghidra/Features/PDB/src/main/java/ghidra/app/plugin/core/analysis/PdbUniversalAnalyzer.java`
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb/PdbParser.java` (legacy signature verification)
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb2/pdbreader/PdbParser.java`
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb2/pdbreader/PdbNewDebugInfo.java`
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb2/pdbreader/SymbolRecords.java`
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb2/pdbreader/symbol/ProcedureFlags.java`
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb2/pdbreader/symbol/AbstractProcedureStartMsSymbol.java`
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/pdb/pdbapplicator/FunctionSymbolApplier.java`
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/pdb/pdbapplicator/DefaultPdbApplicator.java`
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/SymbolPathParser.java`
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SymbolUtilities.java`
- `Ghidra/Features/MicrosoftDmang/src/main/java/mdemangler/MDMangUtils.java`
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/pdb/pdbapplicator/AbstractFunctionTypeApplier.java`
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/pdb/pdbapplicator/MemberFunctionTypeApplier.java`
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/pdb/pdbapplicator/LabelSymbolApplier.java`
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb2/pdbreader/type/MemberFunctionMsType.java`
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb2/pdbreader/type/AbstractMemberFunctionMsType.java`
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb2/pdbreader/type/FunctionMsAttributes.java`
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb2/pdbreader/type/ProcedureMsType.java`
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb2/pdbreader/type/AbstractProcedureMsType.java`
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb2/pdbreader/type/PrimitiveMsType.java`
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/pdb/pdbapplicator/PrimitiveTypeApplier.java`
- [`src/pdb_universal.cppm`](src/pdb_universal.cppm)
- [`tests/pdb_universal_tests.cppm`](tests/pdb_universal_tests.cppm)
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/pdb/pdbapplicator/FunctionSymbolApplier.java` (procedure-label promotion)
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/pdb/pdbapplicator/DefaultPdbApplicator.java` (imported label source)
- [`analyzer_context.cppm` PDB-symbol storage and metadata upgrades](../shared/src/analyzer_context.cppm)
- [`analyzer_types.cppm` PDB symbol model](../shared/src/analyzer_types.cppm)
- [`non_returning_functions.cppm` call-flow repair for imported PDB flags](../non_returning_functions/src/non_returning_functions.cppm)
- [`analyzer_global_integration_tests.cppm` real-fixture validation](../tests/analyzer_global_integration_tests.cppm)
- [`backend_service_integration_tests.cppm` RPC report assertions](../../../runtime/rpc/tests/backend_service_integration_tests.cppm)
- [`pe_loader.cppm` CodeView directory values](../../pe_loader/src/pe_loader.cppm)
- [`CMakeLists.txt`](CMakeLists.txt)
- [`README.md`](README.md)
