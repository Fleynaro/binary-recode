# Ghidra Port Evidence

## Scope

The implementation follows `Ghidra/Features/PDB/src/main/java/ghidra/app/plugin/core/analysis/PdbUniversalAnalyzer.java`,
`PdbAnalyzer.java`, `PdbAnalyzerCommon.java`, and the raw reader classes under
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
- **Partial:** `LF_PROCEDURE` return/explicit parameter spellings, source calling convention, and variadic sentinel are exposed through `PdbFile::procedure_abi_signature`; `LF_MFUNCTION` additionally exposes class identity and `this` adjustment through `PdbFile::member_function_signature`. The TTD consumer accepts only RSDS identity-matched, executable same-image functions whose scalar or one-level pointer shapes are supported by its Windows x64 validator. End-to-end validation of callbacks and virtual member targets is pending; aggregates by value, nested/function pointers, variadics, adjusted `this`, and non-RSDS identity formats remain unsupported.
- **Complete:** DBI module symbol streams and the DBI global/public symbol stream for procedure, data, public, and COFF-group records.
- **Partial:** Native application of PDB procedure names, global data names, and the identity bookmark. PDB-created function bodies are disassembled only when needed to represent a named procedure.
- **Intentionally different:** The RPC profile exposes an optional `functionRvas` setting to limit procedure creation during focused analysis; the original Ghidra analyzer imports its full selected PDB procedure set. An empty filter preserves the full native import behavior, and the filter does not change data-name import or PDB parsing.
- **Intentionally different:** TPI records and procedure signatures remain read-only parser metadata and are not published into the project model. The TTD snapshot consumer uses identity-matched ordinary or member signatures only to form bounded call ABI candidates; the PDB analyzer still restores function and global names only. Parameter names, general signatures, structures, unions, enums, and inferred global storage remain deferred.
- **Partial:** Type records not listed above are rejected or omitted rather than guessed. Line tables, FPO data, locals, source files, and edit-and-continue records are not yet represented by the current native model.

## Design Decisions

The parser preserves section/offset/type-index provenance so applications can
match records to the loaded PE image. Bounds checks reject corrupt stream
lengths and page references. Procedure parameter storage is intentionally left
empty because CodeView TPI signatures describe types, not the decompiler's
recovered storage locations; storage must come from the decompiler frontend.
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
shared native model, so later analysis names cannot silently replace them. This
mirrors Ghidra's `SourceType.IMPORTED` precedence. Type/signature application,
original database persistence, source-line records, and every other PDB markup
family remain outside the current port.

## Original References

- [`PdbUniversalAnalyzer.java`](../../../../Ghidra/Features/PDB/src/main/java/ghidra/app/plugin/core/analysis/PdbUniversalAnalyzer.java)
- [`PdbParser.java` legacy signature verification](../../../../Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb/PdbParser.java)
- [`PdbParser.java`](../../../../Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb2/pdbreader/PdbParser.java)
- [`PdbNewDebugInfo.java`](../../../../Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb2/pdbreader/PdbNewDebugInfo.java)
- [`SymbolRecords.java`](../../../../Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb2/pdbreader/SymbolRecords.java)
- [`MemberFunctionMsType.java`](../../../../Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb2/pdbreader/type/MemberFunctionMsType.java)
- [`AbstractMemberFunctionMsType.java`](../../../../Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb2/pdbreader/type/AbstractMemberFunctionMsType.java)
- [`ProcedureMsType.java`](../../../../Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb2/pdbreader/type/ProcedureMsType.java)
- [`AbstractProcedureMsType.java`](../../../../Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb2/pdbreader/type/AbstractProcedureMsType.java)
- [`src/pdb_universal.cppm`](src/pdb_universal.cppm)
- [`tests/pdb_universal_tests.cppm`](tests/pdb_universal_tests.cppm)
- [`pe_loader.cppm` CodeView directory values](../../pe_loader/src/pe_loader.cppm)
- [`CMakeLists.txt`](CMakeLists.txt)
- [`README.md`](README.md)
