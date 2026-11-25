# C++ Source Materialization Modules

This directory contains the existing pure C++ source-materialization implementation. The service accepts bounded, revision-pinned values prepared by runtime and returns generated source text, source maps, dependencies, and diagnostics. It does not query SQLite, access project lifecycle state, or publish files.

## Parent and sibling modules

- Parent: [`../README.md`](../README.md) describes the source-materialization implementation tree.
- Sibling: [`../masm/README.md`](../masm/README.md) describes the MASM companion renderer and its compileability-first limitations.
- Service: [`../../README.md`](../../README.md) documents the service boundary and build target.
- Core contracts: [`../../../../core/contracts/source_materialization.cppm`](../../../../core/contracts/source_materialization.cppm) and its input/output domain values define the pure renderer boundary.

## Modules

- [`source_materialization.cppm`](source_materialization.cppm) is the public aggregate module and re-exports the C++ materialization contract.
- [`materialization_service.cppm`](materialization_service.cppm) implements mixed and homogeneous source-file composition and function translation-unit composition. Imported library header composition wraps all DLL declarations in one C-linkage block.
- [`text_builder.cppm`](text_builder.cppm), [`type_rendering.cppm`](type_rendering.cppm), and [`source_text_rewriter.cppm`](source_text_rewriter.cppm) own declarations, type spellings, include planning, and bounded source rewrites. `text_builder.cppm` renders zero-length flexible-array fields as typed offset accessors so generated C++ preserves the Ghidra layout without depending on illegal zero-sized member arrays.
- [`function_signature_recovery.cppm`](function_signature_recovery.cppm), [`function_source_map_builder.cppm`](function_source_map_builder.cppm), and [`source_map_builder.cppm`](source_map_builder.cppm) recover supported signatures and produce typed source mappings. Signature recovery can identify a unique bounded definition when its C-linkage identifier differs from the stable project identity, strips C language-linkage syntax from return types, and canonicalizes native pointer-to-array declarators plus generated `re::array<T, N>*` wrappers with bounded extents.
- [`generated_source_layout_scanner.cppm`](generated_source_layout_scanner.cppm) scans one bounded generated file for member order and source ranges.
- [`generated_global_symbol.cppm`](generated_global_symbol.cppm), [`global_initializer_planner.cppm`](global_initializer_planner.cppm), [`global_shard_ownership.cppm`](global_shard_ownership.cppm), [`global_shard_planner.cppm`](global_shard_planner.cppm), [`global_source_map_builder.cppm`](global_source_map_builder.cppm), [`global_symbol_merger.cppm`](global_symbol_merger.cppm), [`global_symbol_policy.cppm`](global_symbol_policy.cppm), and [`global_symbol_resolver.cppm`](global_symbol_resolver.cppm) own shared global-symbol and global-file algorithms.
- [`high_pcode_projector.cppm`](high_pcode_projector.cppm), [`structure_method_planner.cppm`](structure_method_planner.cppm), [`type_dependency_closure.cppm`](type_dependency_closure.cppm), and [`type_rendering.cppm`](type_rendering.cppm) implement bounded projections, ownership planning, dependency closure, and C++ type rendering.
- [`import_definition_files.cppm`](import_definition_files.cppm) is a pure formatter that groups database-provided DLL/export names into deterministic adjacent `.def` files. Runtime owns database access and writes the formatted results under `recode/libs/`. Its grouping, normalization, and unsafe-name rejection are covered by [`import_definition_files_tests.cppm`](../../tests/import_definition_files_tests.cppm).

## Configuration, dependencies, and tests

The parent [`CMakeLists.txt`](../../CMakeLists.txt) registers every module in the `recode_source_materialization` target. The target depends on `ReCode::Core`, uses C++23 modules, and has no runtime, RPC, filesystem-publication, or SQLite dependency. Focused GTest coverage is registered in the same CMake file and lives in [`../../tests`](../../tests/README.md); run `build.bat source_materialization --test` from the repository root.

The renderer has bounded inputs and no retained project-wide data. Runtime provides selected file members and relevant function, type, global, and decompilation snapshots.
