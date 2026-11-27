# Ghidra PDB Universal Port Notes

## Status

The PDB reader and identity gate are ported. The TPI parser now preserves a structured type graph, and project promotion publishes supported aggregate layouts, enumerators, aliases, wrapper types, and function prototypes into the canonical type model. The analyzer also applies supported fixed-size PDB data types to non-overlapping native Listing data objects. Namespaces reach generated C++ declarations and decompiler spellings. This is a substantial but **partial** port of Ghidra's PDB application behavior; unsupported CodeView leaves and ABI-specific layouts remain explicit limitations.

## Original Ghidra Sources

- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/pdb/pdbapplicator/DataSymbolApplier.java` — data-type application, Listing data creation, and symbol creation for PDB data records.

Resolve these paths relative to `GHIDRA_SOURCE_DIR`:

- `Ghidra/Features/PDB/src/main/java/ghidra/app/plugin/core/analysis/PdbUniversalAnalyzer.java` — analyzer lifecycle, PDB identity checks, and the call to apply data types before main symbols.
- `Ghidra/Features/PDB/src/main/java/ghidra/app/plugin/core/analysis/PdbAnalyzerCommon.java` — shared PDB analyzer configuration and identity behavior.
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/pdb/pdbapplicator/DefaultPdbApplicator.java` — application of data types, symbols, function signatures, and program metadata.
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/pdb/pdbapplicator/FunctionSymbolApplier.java` — normal procedure-symbol processing and one-byte function creation.
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb/PdbParser.java` — PDB parsing and stream access.
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb2/pdbreader/PdbParser.java` — raw PDB2/MSF and CodeView record parsing used by the Universal provider.

Ghidra's applicator first establishes data types and then applies main symbols. This port follows the same dependency order: retain the TPI graph in the analyzer context, promote canonical type descriptors, then resolve procedure signatures and names against that graph.

The data-unit path was checked against `Ghidra/Features/PDB/src/main/java/ghidra/app/util/pdb/pdbapplicator/DataSymbolApplier.java`, which resolves the completed PDB type, creates a Listing data unit when possible, and then creates the symbol even if data creation fails.

The older XML/manual helper `Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb/ApplyFunctions.java` disassembles a PDB procedure before applying metadata. It is not the normal `PdbUniversalAnalyzer` path: `FunctionSymbolApplier.processSymbol()` calls `DefaultPdbApplicator.getExistingOrCreateOneByteFunction()`, which uses `CreateFunctionCmd` with a one-byte address set and does not disassemble.

## Ported Behavior

- `LF_MFUNCTION` records with a zero `this` type index are applied as static member functions: retain their declared CodeView calling convention and explicit parameters, and do not synthesize `this`. The production analyzer fixture's `__FrameHandler3::GetRangeOfTrysToCheck` is such a case; its aggregate result allows decompilation to emit the automatic first return-storage ABI parameter. Ghidra's corresponding signature application is in `AbstractFunctionTypeApplier.java` under `Ghidra/Features/PDB/src/main/java/ghidra/app/util/pdb/pdbapplicator/`.
- The native PE loader seeds unwind-table entries as one-byte provider placeholders before analyzer dispatch. After a PDB procedure makes code available at an existing provider entry, the native pass rebuilds that bounded body; `PdbUniversal.RebuildsProviderSeededFunctionBodies` covers this adapter step.
- Normal PDB application creates a one-byte function placeholder when no function already exists, matching `FunctionSymbolApplier` and `DefaultPdbApplicator.getExistingOrCreateOneByteFunction()`. It does not disassemble or expand an existing PE unwind placeholder; ordinary analyzers own later code discovery. `AnalysisContext::create_function_placeholder()` and the focused no-disassembly tests cover this contract.
- For PDB data records, the analyzer resolves supported fixed storage sizes from the CodeView type graph and creates a typed `DataObject` when the PE address is mapped and the range does not conflict with existing Listing contents. This follows `DataSymbolApplier.createData()` for primitive, modifier, typedef, pointer, array, enum, and sized aggregate types. Unknown-size records are skipped; Ghidra has richer conflict replacement rules. A per-pass cache retains at most 16,384 referenced type-index resolutions and caps type-chain recursion at 64 levels.
- The analyzer runs at format-analysis priority before block disassembly, matching `PdbUniversalAnalyzer`'s `AnalysisPriority.FORMAT_ANALYSIS.after()` placement. The later entry-point analyzer can therefore find PDB-created one-byte functions inside the full memory-block range.
- The raw PDB parser validates MSF/PDB identity against the loaded PE's RSDS GUID/age or NB10 signature/age before applying records.
- Ghidra's `PdbUniversalAnalyzer` is enabled by default and delegates matching-file discovery to `PdbAnalyzerCommon.findPdb`. The native option now uses the same enablement default and safely searches the PE directory by CodeView basename, then executable basename; symbol-server lookup and arbitrary embedded paths remain unsupported.
- CodeView aggregate, union, class, enumeration, typedef, modifier, pointer, array, bit-field, and procedure records retain TPI indices and graph edges. Field-list continuation records, base-class offsets, enumerators, and namespace-qualified names are represented explicitly.
- Project promotion converts named aggregate declarations and reachable anonymous wrappers into canonical type descriptors. Structures and unions receive fields and byte offsets; enums receive their underlying type and values; typedefs retain their target; function types retain result, parameters, variadic state, and calling convention.
- Nested CodeView aggregate nodes referenced by a parent field are promoted as source-safe helper types when their original template spelling cannot be declared as a standalone C++ identifier. Separate helper headers preserve the parent's named member and nested field layout for decompilation.
- Valid global CodeView identifiers are emitted with standalone headers even when their names begin with underscores. This preserves source navigation for CRT and ABI declarations such as `_iobuf` and `_s_ESTypeList`; the explicit exclusions for `std`, `stdext`, and `__crt` namespaces remain.
- Existing canonical primitives are reused, preserving project spellings such as `int4` and `uint8`.
- Namespace paths are persisted with the canonical type, returned from type RPCs, fingerprinted, used by decompiler source-name resolution, and emitted as namespace blocks in generated headers. Each source-safe named PDB declaration has its own `types/pdb/` header; function headers include only declarations used by their signatures, preserving source-map navigation without coupling a function to unrelated PDB records.
- PDB function and global names, ordinary procedure prototypes, member receiver parameters, calling conventions, variadic state, and no-return procedure flags continue to be applied subject to the existing identity and ABI checks.
- Qualified PDB data-symbol names are split into a basename and namespace path before the canonical source symbol is created. The analyzer record retains the original PDB spelling alongside its normalized basename so project materialization does not flatten the scope into the identifier. This preserves names such as `engine::Asset::`vftable'` as scoped globals for generated C++ and header resolution, following Ghidra's `DataSymbolApplier` call into `DefaultPdbApplicator.createSymbol` and `SymbolPath` parsing.

## Deliberate Differences and Incomplete Areas

- **Partial — PDB Listing data.** Native data creation currently handles fixed-size types whose byte extent is represented by the supported TPI graph and preserves existing overlaps rather than applying Ghidra's full clear/replace policy. It does not yet emit data-derived references as part of PDB application, and the integration trace still has unmatched data addresses compared with Ghidra.

- **Partial — CodeView coverage.** The parser retains supported type leaves but does not yet model every CodeView record, template instantiation, method overload list, exact nested-type ownership, or all ABI-specific class metadata. Reachable nested aggregates can be represented under synthetic source-safe names, but their original C++ template spelling and owner scope are not reconstructed. Unsupported nodes can be skipped while other valid records are imported.
- **Partial — field layout.** Ordinary data members, bit-fields, and non-virtual base subobjects are represented. Static members are metadata-only because they have no in-object offset. Virtual-base relationships are retained by the parser but omitted from the flattened canonical field list because their runtime offsets require ABI/vtable evaluation. Some nested anonymous aggregates and unusual CodeView storage overlays still require explicit ownership/layout modeling before their generated standalone declarations are guaranteed to compile.
- **Partial — system declarations.** PDB types under `std`/implementation namespaces and other names colliding with standard library declarations are not emitted into the generated header. They may remain parser metadata or be omitted from the project source surface.
- **Different — source-safe names.** Declarations with names that cannot be expressed as C++ identifiers are not rendered in generated headers. Existing compiler primitive aliases remain canonical project types rather than being renamed to match a PDB's machine-width spelling.
- **Complete for the exercised source surface — dependency isolation.** The fixture's `snapshot_damage` function compiles with a header for `engine::Ped` and only its declared field dependencies. An unrelated unsupported PDB declaration no longer prevents this function from compiling. This does not prove that every independently generated declaration from a wider PDB is valid C++.
- **Pending — total import diagnostics.** The adapter counts unsupported/skipped nodes, but does not yet provide a complete per-TPI reason report or prove that every named declaration from an arbitrary PDB has a canonical counterpart.
- PDB type records do not supply reliable parameter names or machine storage locations. Stable `param_N` names and ABI-derived locations remain the current behavior.

These differences are intentional limits of the current port, not evidence that unsupported layouts match Ghidra. The implementation should not claim complete compatibility until the pending areas are addressed and validated against broader PDB fixtures.

## ReCode Implementation References

- [`src/pdb_universal.cppm`](src/pdb_universal.cppm) parses CodeView TPI records and applies identity-matched analyzer output.
- [`../../../services/analyzers/shared/src/analyzer_types.cppm`](../shared/src/analyzer_types.cppm) defines the structured PDB type records shared with project promotion.
- [`../../../services/analyzers/shared/src/analyzer_context.cppm`](../shared/src/analyzer_context.cppm) owns the PDB type graph in the analyzer context.
- [`../../../runtime/project/analysis/legacy_analysis_adapter.cppm`](../../../runtime/project/analysis/legacy_analysis_adapter.cppm) promotes TPI records into canonical project types and binds separate `types/pdb/` headers.
- [`../../../runtime/project/analysis/legacy_analysis_adapter.cppm`](../../../runtime/project/analysis/legacy_analysis_adapter.cppm) also promotes qualified PDB data labels from their normalized basename and namespace while retaining the original qualified spelling in the transient analyzer record.
- [`../../../core/domain/data_type.cppm`](../../../core/domain/data_type.cppm), [`../../../core/events/type_events.cppm`](../../../core/events/type_events.cppm), [`../../../runtime/projections/software_model_projection.cppm`](../../../runtime/projections/software_model_projection.cppm), and [`../../../runtime/projections/software_model/model_fingerprint.cppm`](../../../runtime/projections/software_model/model_fingerprint.cppm) persist and fingerprint namespace metadata.
- [`../../../runtime/rpc/service/types.cppm`](../../../runtime/rpc/service/types.cppm), [`../../../runtime/rpc/service/source/type_rendering.cppm`](../../../runtime/rpc/service/source/type_rendering.cppm), [`../../../runtime/rpc/service/source/text_builder.cppm`](../../../runtime/rpc/service/source/text_builder.cppm), and [`../../../services/decompiler/decompiler_service.cppm`](../../../services/decompiler/decompiler_service.cppm) expose qualified declarations and generate C++ source/header text.
- [`tests/pdb_universal_tests.cppm`](tests/pdb_universal_tests.cppm), [`../../../runtime/rpc/tests/unit/rpc_tests.cppm`](../../../runtime/rpc/tests/unit/rpc_tests.cppm), [`../../../runtime/rpc/tests/integration/backend_service_report_tests.cppm`](../../../runtime/rpc/tests/integration/backend_service_report_tests.cppm), and [`../../../runtime/rpc/tests/integration/backend_service_integration_tests.cppm`](../../../runtime/rpc/tests/integration/backend_service_integration_tests.cppm) cover parser records, namespace rendering, qualified PDB data-symbol use in function reports, fixture type persistence, and `snapshot_damage` field use.
- Original symbol-application references: `Ghidra/Features/PDB/src/main/java/ghidra/app/util/pdb/pdbapplicator/DataSymbolApplier.java`, `Ghidra/Features/PDB/src/main/java/ghidra/app/util/pdb/pdbapplicator/DefaultPdbApplicator.java`, and `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/SymbolPathParser.java` under `GHIDRA_SOURCE_DIR`.
- [`CMakeLists.txt`](CMakeLists.txt), [`build.bat`](build.bat), [`../../../runtime/rpc/CMakeLists.txt`](../../../runtime/rpc/CMakeLists.txt), and [`../../../build.bat`](../../../build.bat) define the focused test/build paths.
- [`README.md`](README.md) documents the module's current behavior and compatibility boundaries.

## Validation Required Before Calling the Port Complete

- Run the focused PDB parser tests and focused runtime RPC integration test against the checked-in fixture.
- Inspect the generated `types/pdb/engine/Ped_*.h` and regenerated `snapshot_damage` report; verify `engine::Ped` fields replace raw offset dereferences and generated source includes remain navigable.
- Compile the edited `snapshot_damage` function as a runtime patch DLL using the generated `recode/build` CMake project; do not invoke the replacement function during this validation.
- Run the requested full backend test suite after focused tests pass.
