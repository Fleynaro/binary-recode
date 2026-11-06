# Source Materialization Tests

This directory owns isolated tests for source-generation algorithms whose behavior is independent of RPC transport and project lifecycle.

## Test modules

- [function_source_composer_tests.cppm](function_source_composer_tests.cppm) verifies include ordering and deduplication, safe relative paths, namespace and member-function handling, documentation-comment placement, and composition budgets for complete function translation units.
- [type_rendering_tests.cppm](type_rendering_tests.cppm) contains the migrated renderer suite for declarators, identifiers, recursive and namespaced layouts, target-pointer-aware pointer/array sizing, target-compiler wchar_t sizing, genuine overlaps and unavailable-type fallbacks, emitted-name collision lookup for GZF scalar aliases, includes, globals, generated function declarations, and shared-prefix transitions between adjacent nested global namespaces.
- [source_text_rewriter_tests.cppm](source_text_rewriter_tests.cppm) covers local declaration lookup, statement/use-site rejection, multidimensional arrays, pointer-to-array declarators, type-range extraction, initializer-preserving type replacement, literal/comment-safe renames, namespace-aware function names/calls, ordered decompiled-source edits, scoped MSVC-name normalization, and rejection of excessive rewrite work/output growth.
- [source_map_builder_tests.cppm](source_map_builder_tests.cppm) exercises typed type/field/enum/global mappings, including cursor selection on a collision-suffixed GZF field-type token; cursor selection by narrowest half-open range and edit-facet priority; function prototypes, parameter names, signature type uses, local/parameter token occurrences, local declaration and declarator-type spans, direct-call token recovery, prelocated markup-field ranges, parent-to-varnode field-owner resolution, typed member accesses through pointer/typedef/array chains, and comment-edit ranges; generation identity; UTF-8 byte coordinates; composed-member line remapping; duplicate field names; literal/comment and function-name-substring filtering; missing-owner behavior; and explicit map-size limits.
- [high_pcode_projector_tests.cppm](high_pcode_projector_tests.cppm) covers stable value/operation identities, address and register labels, value kinds, repeated reverse-use edges, operation categories and display text, missing-value fallback IDs, output/input limits, duplicate varnode identity rejection, and cooperative cancellation.
- [materialization_service_tests.cppm](materialization_service_tests.cppm) exercises homogeneous and mixed-file requests, target pointer and wchar width propagation into imported type layouts, raw function inputs and prepared generated-function artifacts, grouped implementation composition (including preserving a project-resolved namespace across artifact publication), namespace and member ordering, include identities, typed maps pinned to a file generation, fallback namespaced global declarations, deterministic SHA-256 fingerprints, native-refresh results, cancellation, and input budgets.
- [../src](../src/README.md) documents the production modules exercised by these tests.

RPC integration behavior remains covered by [runtime/rpc/tests/integration](../../../runtime/rpc/tests/integration/README.md); those scenarios construct the backend and verify its adapter, queue, filesystem, and project contracts rather than testing the pure renderer.

## Build and dependencies

The test target is registered in [../CMakeLists.txt](../CMakeLists.txt), uses the project GTest package, imports the service and core modules, and runs through CTest. From the repository root use build.bat source_materialization --test. Test-generated artifacts belong in the build tree.
