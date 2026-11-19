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
priority, allowing readable PDB procedure names to replace same-priority
decorated labels while retaining those labels as secondary symbols. This
matches Ghidra's PDB symbol appliers. Qualified CodeView function and global
spellings are split into a basename and namespace path with template-aware
scope parsing; whitespace and local-scope labels follow Ghidra's PDB symbol
normalization so reports, generated global declarations, and decompiler
declarations retain scoped identities. It also imports the explicit
CodeView `CV_PROCFLAGS.IsNoReturn` bit from procedure records. For ordinary
procedures, it applies supported
`LF_PROCEDURE` return types, argument types, calling conventions, and variadic
state with `imported` signature priority. For `LF_MFUNCTION` instance methods,
it adds the hidden receiver from the CodeView `this` pointer type before
explicit arguments and uses `__thiscall`; for constructors it follows Ghidra
by using that receiver pointer as the result type even when CodeView stores
raw `void`. A zero `this` type index denotes a static member function, so its
CodeView calling convention and explicit arguments are applied without
inventing a receiver. This supports static CRT methods such as
`__FrameHandler3::GetRangeOfTrysToCheck`; the decompiler can then add the
aggregate return's automatic ABI return-storage pointer.
CodeView does not carry parameter names or recovered machine storage in these
records, so the analyzer names the receiver `this`, supplies stable `param_N`
names for explicit arguments, and leaves storage to ABI recovery. Unsupported,
incomplete, or receiver-adjusted member signatures are skipped instead of
replacing existing facts.

PE exception metadata is seeded before analyzer scheduling as a one-byte
function boundary with a provider end address. When a matching PDB procedure
later makes code available at that entry, this analyzer rebuilds the existing
provider function body so the placeholder does not survive in the final
analysis. The `provider_function_body_rebuilt_count` metric records those
expansions; the provider end continues to bound the body.
The `functionRvas` analysis
setting can restrict procedure creation to exact PE-relative entry addresses;
an empty setting retains the complete import behavior, and data symbols remain
available in either mode. Before applying any PDB records, it requires an exact
RSDS GUID/age or NB10 signature/age match against a valid CodeView reference in
the loaded PE. Missing, unsupported, or mismatched identity evidence fails the
analyzer without applying names, procedure attributes, or bookmarks. This lets
focused analysis and integration tests avoid disassembling every static-library
procedure in a large PDB. The raw reader also exposes bounded `LF_PROCEDURE`
and `LF_MFUNCTION` return, parameter, and calling-convention evidence to
same-image TTD snapshot ABI recovery. That consumer validates concrete
positional storage for ordinary functions and methods. For an exact root or
resolved direct method call it uses the identity-matched PDB class extent for
the explicit receiver; virtual candidates retain a minimal receiver extent so
a derived runtime object is not rejected by its static base-class size. The
analyzer publishes the identity-matched TPI declaration graph to the shared
project model, including aggregate fields, enums, typedef targets, nested
namespaces, pointer/array wrappers, bit-fields, and referenced function
prototypes. The project adapter reuses canonical primitive types (including the
project's established `int4` and `uint8` spellings) and gives each source-safe
named PDB declaration its own generated header under `types/pdb/`. Function
headers include only the declaration headers required by their signatures, so
an unrelated unsupported PDB record cannot prevent a valid function patch from
compiling. Namespace-qualified names flow into signatures and generated C++
bodies, while each type header remains mapped to its declaration for editor
navigation. Static members and virtual-base layouts are retained in the parser
graph but omitted from the current ordinary-field model; system-library
declarations that would collide with standard headers are not emitted as
project-owned definitions. The analyzer does not infer global storage from type
records. The DIA-backed analyzer does not expose the CodeView procedure flag
and therefore contributes no-return=false metadata; procedure ABI facts come
from the raw CodeView provider.

The canonical graph can describe more CodeView nodes than the generated header
currently renders. Anonymous wrappers are imported when reachable from named
declarations or applied function signatures; unsupported primitive encodings,
templates, virtual inheritance, system declarations, and declarations with
invalid C++ identifiers may remain metadata-only or be skipped. These gaps
should be closed before claiming universal PDB type coverage.

## Navigation

- [`src/pdb_universal.cppm`](src/pdb_universal.cppm) contains the declaration and implementation.
- [`tests/pdb_universal_tests.cppm`](tests/pdb_universal_tests.cppm) contains parser, applicator, and provider-body lifecycle tests.
- [`../../../runtime/project/analysis/legacy_analysis_adapter.cppm`](../../../runtime/project/analysis/legacy_analysis_adapter.cppm) converts imported PDB prototypes into canonical project signatures.
- [`../../../runtime/rpc/service/source/type_rendering.cppm`](../../../runtime/rpc/service/source/type_rendering.cppm) and [`../../../runtime/rpc/service/source/text_builder.cppm`](../../../runtime/rpc/service/source/text_builder.cppm) render qualified declarations into generated C++ headers.
- [`GHIDRA_PORT.md`](GHIDRA_PORT.md) records the ported Ghidra behavior, deliberate differences, and current compatibility limits.
- [`../../../runtime/project/tests/project_tests.cppm`](../../../runtime/project/tests/project_tests.cppm) unit-tests canonical type conversion and unsupported-type handling.
- [`../../../runtime/rpc/backend_service.cppm`](../../../runtime/rpc/backend_service.cppm) consumes identity-matched PDB procedure and member signatures when analyzed function records are absent.
- [`../../test_snapshots/tests/integration/backend_service_snapshot_tests.cppm`](../../test_snapshots/tests/integration/backend_service_snapshot_tests.cppm) verifies PDB-only callback and virtual member targets retain checked explicit arguments and receiver values.
- [`tests/data/`](tests/data/) contains the PE/PDB fixture, source, and checked-in behavior report.
- [`../../../runtime/rpc/tests/integration/backend_service_report_tests.cppm`](../../../runtime/rpc/tests/integration/backend_service_report_tests.cppm) verifies qualified PDB data-symbol names resolve to generated global declarations and scoped C++ names.
- [`../../../runtime/project/analysis/legacy_analysis_adapter.cppm`](../../../runtime/project/analysis/legacy_analysis_adapter.cppm) materializes a qualified PDB data symbol as its normalized basename plus namespace while retaining the original spelling in the analyzer record.
- [`CMakeLists.txt`](CMakeLists.txt) defines the `analyzer_pdb_universal` library and CTest target.
- [`build.bat`](build.bat) selects the focused build from `build.bat`.
- [`../README.md`](../README.md) documents the analyzer feature family.
- [`../../pe_loader/README.md`](../../pe_loader/README.md) documents the PE section/address dependency.
- [`../../decompiler/README.md`](../../decompiler/README.md) documents the frontend consumed by related analyzers.
- [`../../function_id/README.md`](../../function_id/README.md) documents adjacent Function ID infrastructure.

The target is included by the existing analyzer aggregate without changing
that aggregate file. Build it with `build.bat analyzer` or the focused
module wrapper when configured.
