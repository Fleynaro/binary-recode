# Execution Report: Use PDB Names in RPC Snapshot Tests

## Task Statement

Begin migrating tests that depend on raw offsets and addresses to use stable names from PDB symbols so the tests do not break when the fixture binary is recompiled. Start with `runtime/rpc/tests/backend_service_snapshot_tests.cppm`, which contains generated names such as `FUN_140001390` and address-based values such as `"module_global", 0, fixture_module, 12288`. Determine the corresponding PDB names, create short reusable wrappers in a separate test file for use by this and future test modules, and convert the relevant snapshot test cases.

## Execution Timeline

- 2026-10-07 21:38:18 UTC - Started the task and created this report before investigation.
- 2026-10-07 21:39-21:42 UTC - Inspected the snapshot tests, fixture PDB records, PE section mapping, parser API, and RPC target dependencies. Confirmed symbol names and section offsets with `llvm-pdbutil`.
- 2026-10-07 21:42-21:46 UTC - Added a reusable PDB resolver and migrated function/global identity checks in the snapshot tests.
- 2026-10-07 21:46-21:49 UTC - Fixed module dependency and symbol-classification issues found by the focused build/test runs; added demangling and public-record support.
- 2026-10-07 21:49-21:53 UTC - Ran focused RPC and PDB parser validation, expanded the resolver test to cover every migrated PDB name, and reviewed the final diff.

## Implementation Details

- Added [`runtime/rpc/tests/pdb_symbol_resolver.cppm`](../runtime/rpc/tests/pdb_symbol_resolver.cppm). `PdbSymbolResolver` loads a paired PE/PDB and exposes concise `function_rva(name)` and `global_rva(name)` lookups. It maps PDB section-relative locations to RVAs for the current fixture build, accepts demangled qualified function names, and retains the raw PDB spelling as an alias.
- Updated [`services/analyzers/pdb_universal/src/pdb_universal.cppm`](../services/analyzers/pdb_universal/src/pdb_universal.cppm) to preserve the existing `PdbSymbol::global` distinction for `S_GDATA32` versus `S_LDATA32`. Added the parser assertion in [`services/analyzers/pdb_universal/tests/pdb_universal_tests.cppm`](../services/analyzers/pdb_universal/tests/pdb_universal_tests.cppm).
- Registered the resolver module and its PDB parser and demangler dependencies in [`runtime/rpc/tests/CMakeLists.txt`](../runtime/rpc/tests/CMakeLists.txt). The PE loader is already available transitively through the PDB parser dependency.
- Reworked [`runtime/rpc/tests/backend_service_snapshot_tests.cppm`](../runtime/rpc/tests/backend_service_snapshot_tests.cppm) to identify functions such as `update_entity`, `abort_path_two`, `mutual_alpha`, `engine::Asset::size`, and `engine::Entity::update` by PDB name. Module-global roots and the snapshot reimplementation resolve `engine_selector` and `engine_state` by name. The focused resolver test checks every migrated function and global name, including qualified C++ methods.
- Snapshot RPC still requires its generated `FUN_<ENTRY>` editable-test folder convention. Tests compute that folder name from the current PDB-resolved entry, so the old fixed layout constants are not retained.

## Problems and Resolutions

- The PDB parser previously left `PdbSymbol::global` unset for `S_GDATA32`, while local and global data shared the same `data` kind. The parser now preserves their distinction; the resolver excludes local data from its global index.
- Some exported functions appeared only as PDB public records. The resolver uses the paired PE section's execute flag to classify public code and data when no procedure or global-data record is available.
- C++ PDB records can contain decorated Microsoft names. The resolver uses the existing `MicrosoftDemangler` to expose qualified source names and retains raw spellings as aliases.
- The first focused RPC build found a namespace mismatch for `MicrosoftDemangler` and duplicate PE-loader module locations from a redundant direct link. Both were fixed by importing the class from its exported namespace and relying on the existing transitive PE-loader target.
- The next focused test found that `update_entity` was represented by a public symbol rather than a procedure record. Public-record classification fixed the missing lookup; the expanded resolver test now checks every name used by the migrated snapshot scenarios.

## Validation

- `llvm-pdbutil dump --symbols services/analyzers/tests/data/test_analyzers_integration.pdb` - confirmed the relevant procedures, qualified engine methods, and globals. Completed in under one second.
- `build.bat rpc --test --gtest_filter=PdbSymbolResolver.*` - run four times. The first build failed after about 66.4 seconds on the namespace and module-location issues. The second compiled but the focused test failed after about 53.2 seconds because `update_entity` was represented only by a public symbol. The third passed after about 54.2 seconds. The fourth, after expanding coverage to all migrated names, passed after about 67.6 seconds. Each successful RPC run reported all three selected CTest entries passing; the RPC executable used the requested GoogleTest filter.
- `build.bat pdb_universal --test --gtest_filter=PdbUniversal.ParsesSupportedMsfCodeViewRecords` - passed, one registered CTest entry, in about 29.6 seconds.
- `git diff --check` - passed in the final review.
- No full-project build or full test suite was run.

## Performance and Process Reflection

- Total wall-clock duration: approximately 14 minutes 49 seconds, from 21:38:18 to 21:53:07 UTC.
- Investigation, editing, and review used approximately 10 minutes 18 seconds. Build and validation commands used approximately 4 minutes 31 seconds in total; waiting was dominated by C++ module scanning and RPC dependency builds rather than test execution.
- The RPC build command ran four times: two attempts exposed and resolved compile/test defects, then two focused runs passed. The PDB Universal command ran once and passed. The RPC GoogleTest case itself completed in about 0.08 seconds; the PDB parser test completed in about 0.46 seconds. No full suite was run.
- No parallel agents, worktree conflicts, rebases, or infrastructure failures occurred. The two failed runs were implementation issues and were resolved.
- A faster process would be to verify whether target names appear as procedure, global-data, or public PDB records before wiring the helper into the RPC target; that distinction drove the second test iteration.

## Final Outcome

- The first snapshot-test module now resolves migrated function and global identities by PDB names and current PE section RVAs. Reusable wrappers live in their own module for future test migrations.
- Only the requested initial snapshot-test module was migrated. Parameter, structure, and other type recovery was not added.
- The canonical editable-test folder remains formatted as `FUN_<ENTRY>` because that is still the RPC repository contract; the entry is now computed from a PDB symbol name at runtime.
- Focused RPC and PDB parser checks passed. No remaining known blockers for this initial migration.
