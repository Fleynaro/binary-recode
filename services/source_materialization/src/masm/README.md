# MASM Materialization Modules

This C++23 module tree produces independent MSVC MASM artifacts. Runtime captures bounded facts from the indexed project query, while the renderers remain database-free and deterministic. The function companion is tied to one `.cpp`; data-section artifacts reproduce one original initialized section at its original offsets. Neither renderer claims runtime equivalence.

## Files and navigation

- [`masm_materialization.cppm`](masm_materialization.cppm) renders decoded function instructions, local branch labels, symbol substitutions, and bounded private read-only data copies. Runtime provides the function bodies and indexed references. C++ global definitions remain in C++ files.
- [`data_section_materialization.cppm`](data_section_materialization.cppm) streams original section bytes and overlays decorated global labels, evidence-backed pointer/`IMAGEREL` fields, import annotations, and typed Listing roots. Named globals retain `PUBLIC`/`LABEL`; anonymous `DataObject` roots add only comments and layout boundaries, never invented labels. Structures, unions, arrays, nested aggregates, and arrays of structures use tab-indented field/element comments. Selected C and Unicode string DataObjects get escaped value comments and their own byte extents; their original storage bytes remain unchanged. This also applies to PE `Headers` when it is an initialized, file-backed, readable, non-executable region.
- [`msvc_name_mangler.cppm`](msvc_name_mangler.cppm) derives supported MSVC x64 function and external-global names from the emitted C++ spelling and canonical type descriptors.
- Parent C++ renderer: [`../cpp/README.md`](../cpp/README.md).
- Parent implementation tree: [`../README.md`](../README.md).
- Service target and unit-test registration: [`../../CMakeLists.txt`](../../CMakeLists.txt).
- MASM unit tests: [`../../tests/masm/README.md`](../../tests/masm/README.md).
- Shared query contract and DataObject model: [`../../../../core/contracts/project_query.cppm`](../../../../core/contracts/project_query.cppm) and [`../../../../core/domain/data_object.cppm`](../../../../core/domain/data_object.cppm).
- Indexed DataObject range paging: [`../../../../runtime/storage/sqlite_entity_query.cppm`](../../../../runtime/storage/sqlite_entity_query.cppm) and [`../../../../runtime/projections/software_model_projection.cppm`](../../../../runtime/projections/software_model_projection.cppm).
- Runtime capture, type closure, task scheduling, and publication: [`../../../../runtime/rpc/backend_source_rpc_masm_data_sections.cppm`](../../../../runtime/rpc/backend_source_rpc_masm_data_sections.cppm) and [`../../../../runtime/project/project_session.cppm`](../../../../runtime/project/project_session.cppm).

## Section layout and compileability

The renderer keeps the original section byte stream authoritative. Symbolic relocations are emitted only when the reference target agrees with the encoded 8-byte VA or 4-byte image-relative value; all other bytes remain raw. This preserves independent 32-bit fields such as `IMAGE_DATA_DIRECTORY.VirtualAddress` and `Size`. Every storage statement has a trailing original-address comment. A local `CHECK_OFFSET` macro validates named-global extents, typed anonymous-object extents, symbolic relocation ends, and final section size. Raw bytes are split at object boundaries for readable blocks, but comments never add, remove, widen, or reorder storage.

Anonymous roots are selected from `DataObject` records through address-ordered keyset pages backed by the SQLite selected-start index. The runtime hydrates each bounded page with the same exact-root query used by Listing, then captures only reachable type descriptors. It does not enumerate all project DataObjects or materialize the complete project into memory. The in-memory query fallback is retained only for deterministic small tests.

Typed comments use descriptor source names with their current namespace path; anonymous roots prefer this canonical qualified type over Listing's shorter display spelling. Generated `ghidra_type_*` pointer and typedef wrapper names are omitted in favor of a target-derived spelling where possible. Arrays recursively annotate elements, and if Ghidra omits an element or array size, the renderer infers an element stride only when the known containing extent divides exactly by the element count. These are comments and do not alter emitted bytes or layout.

Capture limits are 64 MiB per input section, 131,072 symbols, 131,072 selected DataObjects, 262,144 references, and 16,384 reachable type descriptors. Each query page is at most 512 DataObjects. Per-object string comments are capped at 512 UTF-8-safe bytes and other display comments at 192 bytes, bounding captured comment payloads to 88 MiB at the maximum DataObject count; vector/index metadata is additional and remains bounded by the same count. The renderer uses one reusable 64 KiB byte window and a buffered text sink, with a 256 MiB output cap. Layout annotations are capped at 2,048 per root, 131,072 per section, 128 array elements per array, and 16 nested levels. Repeated byte runs use MASM `DUP`. Runtime owns cancellation, stale-revision fencing, scheduling, and atomic publication.

Function companions use actual MASM instructions, not instruction-byte `DB` fallbacks. Unsupported decoded mnemonics are surfaced as diagnostics with an assemblable placeholder instruction; this is explicitly non-equivalent. Files do not use `INCLUDE`. Successful assembly is compileability evidence only and does not establish runtime equivalence.

## Dependencies and build

The renderer depends on shared core addresses, DataObject and datatype contracts, and diagnostics. It has no direct database, RPC, filesystem, or project-lifecycle dependency. Runtime modules own indexed reads and output publication. Run focused tests from the repository root with `build.bat source_materialization --test`; runtime query and scheduler integration tests are part of `build.bat project --test` and `build.bat rpc --test`.
