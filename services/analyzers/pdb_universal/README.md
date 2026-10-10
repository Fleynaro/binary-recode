# PDB Universal Analyzer

This module provides the platform-independent raw Microsoft PDB reader and its
event-driven analyzer. It reads the PDB 7.0 MSF container, the PDB identity
stream, TPI records, DBI module streams, and CodeView procedure, data, public,
and COFF-group records. It does not shell out to `llvm-pdbutil`, DIA, or a fake
function-name list.

The reader resolves the CodeView `T_64PFVOID` primitive index (`0x0603`) to a
64-bit `void *` spelling. Other encoded primitive pointer widths remain
unsupported in the signature-to-project conversion until their storage width
can be represented independently from the target architecture.

The analyzer applies function and global variable names with `imported` source
priority and also imports the explicit CodeView `CV_PROCFLAGS.IsNoReturn` bit
from procedure records. For ordinary procedures, it also applies supported
`LF_PROCEDURE` return types, argument types, calling conventions, and variadic
state with `imported` signature priority. CodeView does not carry parameter
names or recovered machine storage in these records, so the analyzer supplies
stable `param_N` names and leaves storage to ABI recovery. Unsupported or
incomplete type spellings are skipped instead of replacing existing facts.
The `functionRvas` analysis
setting can restrict procedure creation to exact PE-relative entry addresses;
an empty setting retains the complete import behavior, and data symbols remain
available in either mode. Before applying any PDB records, it requires an exact
RSDS GUID/age or NB10 signature/age match against a valid CodeView reference in
the loaded PE. Missing, unsupported, or mismatched identity evidence fails the
analyzer without applying names, procedure attributes, or bookmarks. This lets
focused analysis and integration tests avoid disassembling every static-library
procedure in a large PDB. The raw
reader also exposes bounded `LF_PROCEDURE` and `LF_MFUNCTION` return, parameter,
and calling-convention evidence to same-image TTD snapshot ABI recovery. That
consumer adds the hidden Windows x64 receiver only for member records and
validates concrete positional storage for ordinary functions and methods. The
analyzer does not publish the general TPI aggregate graph, member-function
signatures, parameter names, or inferred global storage to the shared project
model. During project promotion, the legacy adapter carries supported ordinary
procedure signatures into the canonical function snapshot and creates stable
pointer descriptors for pointer arguments; unavailable pointee layouts remain
opaque. The DIA-backed analyzer does not expose the CodeView procedure flag and
therefore contributes no-return=false metadata; procedure ABI facts come from
the raw CodeView provider.

## Navigation

- [`src/pdb_universal.cppm`](src/pdb_universal.cppm) contains the declaration and implementation.
- [`tests/pdb_universal_tests.cppm`](tests/pdb_universal_tests.cppm) contains hardcoded parser and applicator tests.
- [`../../../runtime/project/analysis/legacy_analysis_adapter.cppm`](../../../runtime/project/analysis/legacy_analysis_adapter.cppm) converts imported PDB prototypes into canonical project signatures.
- [`../../../runtime/project/tests/project_tests.cppm`](../../../runtime/project/tests/project_tests.cppm) unit-tests canonical type conversion and unsupported-type handling.
- [`../../../runtime/rpc/backend_service.cppm`](../../../runtime/rpc/backend_service.cppm) consumes identity-matched PDB procedure and member signatures when analyzed function records are absent.
- [`../../../runtime/rpc/tests/backend_service_snapshot_tests.cppm`](../../../runtime/rpc/tests/backend_service_snapshot_tests.cppm) verifies PDB-only callback and virtual member targets retain checked explicit arguments and receiver values.
- [`tests/data/`](tests/data/) contains the PE/PDB fixture, source, and checked-in behavior report.
- [`CMakeLists.txt`](CMakeLists.txt) defines the `analyzer_pdb_universal` library and CTest target.
- [`build.bat`](build.bat) selects the focused build from `build.bat`.
- [`../README.md`](../README.md) documents the analyzer feature family.
- [`../../pe_loader/README.md`](../../pe_loader/README.md) documents the PE section/address dependency.
- [`../../decompiler/README.md`](../../decompiler/README.md) documents the frontend consumed by related analyzers.
- [`../../function_id/README.md`](../../function_id/README.md) documents adjacent Function ID infrastructure.

The target is included by the existing analyzer aggregate without changing
that aggregate file. Build it with `build.bat analyzer` or the focused
module wrapper when configured.
