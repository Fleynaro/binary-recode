# Decompiler Test Refactoring Plan

## Goal

Reduce boilerplate in the decompiler test modules while preserving the complete
test inventory, assertions, fixture bytes, expected C output, provider behavior,
and Google Test registration. This is a structural refactoring only; no test
scenario or semantic expectation will be removed or weakened.

## Current State

- `decompiler_integration_tests.cppm` contains frontend providers, architecture builders,
  eleven large end-to-end examples, and XML helper tests in one module.
- Several end-to-end examples repeat local implementations of
  `SymbolProvider`, `TypeProvider`, `PrototypeProvider`, and `VariableProvider`.
- `decompiler_datatests.cppm` contains reusable table providers, x86 fixture
  construction, metadata/type factories, decompilation wrappers, assertion
  helpers, and the datatest cases themselves.
- The shared CMake target already compiles both test modules, so a reusable test
  support module can be added without creating another test executable.

## Refactoring Steps

1. Add one exported `decompiler_test_support.cppm` module under this test
   directory. Keep all reusable test-only infrastructure there, with comments
   documenting its purpose and the original Ghidra contract where applicable.
2. Move the generic provider implementations into the support module:
   - deterministic p-code providers used by frontend and scripted datatests;
   - table-backed symbol, type, prototype, variable, flow, function, and
     injection providers;
   - a composable metadata provider/bundle for examples that need several
     provider interfaces and optional address-keyed records;
   - the shared test architectures, Sleigh context, metadata factories, and
     source-normalization helper.
3. Move the common datatest execution and assertion wrappers into the support
   module: embedded-byte/chunk decompilation, scripted p-code decompilation,
   hexadecimal fixture decoding, bounded fixture writes, jump-table fixture
   construction, aggregate type factories, and result-token assertions.
4. Replace local provider classes in `decompiler_integration_tests.cppm` with declarative
   support-module records/factories. Preserve each address, symbol name,
   type shape, ABI storage, local variable, mutable child-discovery behavior,
   and expected output exactly.
5. Replace duplicated provider construction in
   `decompiler_datatests.cppm` with the shared wrappers. Keep datatest-specific
   aggregate fixtures and manifest data local where that improves readability;
   only move code used by multiple scenarios or unrelated to a scenario's
   semantic setup.
6. Register the new module in `services/decompiler/tests/CMakeLists.txt` and
   update the test README with the support-module responsibility and navigation
   links. Keep `REFACTOR_PLAN.md` as the record of the requested plan and mark
   implementation/validation status there when complete.

## Preservation Rules

- Do not delete, rename, split, or rewrite any `TEST` case's behavior.
- Do not alter fixture bytes, function ranges, provider records, expected C
  strings, assertion tokens, manifest entries, or test suite names.
- Keep provider ownership and mutability semantics unchanged, especially the
  dynamic child-symbol map used by the bsearch example.
- Keep all existing test executables and CTest registration intact.

## Validation

- Compare the pre- and post-refactor Google Test lists and inspect the complete
  diff for accidental logic changes.
- Run the repository formatter and read-only clang-tidy check for the decompiler
  module through the prescribed wrappers.
- Run the focused decompiler build/tests, then the complete `build.bat all`
  workflow and report any environment/toolchain limitation explicitly.

## Execution Status

- [x] Added the shared `decompiler_test_support.cppm` module and registered it
  in the decompiler test target.
- [x] Replaced the repeated frontend/example provider classes and XML SAX
  recorder with shared adapters and compact metadata bricks; each example's
  metadata remains declared beside its `TEST` case.
- [x] Preserved all 91 `TEST(...)` declarations in the two refactored modules;
  focused execution reports 158 passing tests across the decompiler target.
- [x] Updated the test README and formatted the decompiler module.
- [x] Ran `tidy.bat decompiler --check`; the repository wrapper completed
  successfully, with the expected MSVC-module consumer skips.
- [x] Ran `build.bat decompiler`; all 7 registered focused CTest entries passed.
- [x] `build.bat all` completed successfully from a temporary `R:` subst drive
  to avoid the deep-worktree MSVC object-path limit; all 57 registered CTest
  entries passed. `build.bat` now detects the generated analyzer dependency
  path itself, so the same short-path delegation also works for a direct
  deep-worktree invocation.

## Follow-Up Correction

The first implementation centralized complete `example1_metadata()` through
`example11_metadata()` factories. That hides scenario facts in the support
module and is not the intended test shape. The corrected design keeps every
example's symbols, types, prototypes, and locals beside its `TEST` case while
the support module exports only compact metadata bricks and a builder:

- `storage`, `parameter`, and `variable` shorten repeated ABI/storage records;
- `legacy_type`, `integer_type`, `floating_type`, `pointer_type`, and
  `array_type` describe individual provider types;
- `MetadataBuilder` composes those records into the selected provider slots;
- callback hooks remain available for stateful child-symbol/prototype cases.

The complete example factories are removed from support and their data is
reconstructed in each test with the same provider behavior.
