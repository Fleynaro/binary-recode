# Migration Global Name Resolution

## Task Statement

Investigate and fix the difference between the `dev:extension:analysis` and `dev:extension:migration` profiles where a named global such as `function_pointers` is rendered correctly in analysis output but as an address-derived `DAT_<address>` identifier in migration output. Focus on `function_pointers` and similar named globals, determine whether their data is lost during migration or later in symbol resolution, add regression coverage, and validate the fix with focused tests.

## Execution Timeline

- 2026-11-16 17:08 UTC: Started comparing analysis and migration global-reference inputs and materialization paths.
- 2026-11-16 17:10 UTC: Traced access-scoped symbol resolution. Found typed symbols were excluded from the exact-start data-object lookup.
- 2026-11-16 17:11 UTC: Changed the bounded lookup to load exact data-object extents for every selected named data symbol and preserve the wider extent.
- 2026-11-16 17:12 UTC: Added a regression for a typed pointer symbol backed by a 256-byte array data object.
- 2026-11-16 17:12–17:13 UTC: Ran the focused decompiler build/test command, then reran the related provider tests after build completion.

## Implementation Details

- Updated `services/decompiler/decompiler_service.cppm`: access-scoped symbol resolution now requests exact-start `DataObject` extents for typed and untyped named data symbols. Symbol descriptions retain the canonical symbol type while using the larger exact data-object extent for address-to-name matching. This addresses migrated tables whose symbol carries one pointer type but whose object spans the full pointer array.
- Added `PreservesTypedImportedArrayGlobalExtent` in `services/decompiler/tests/decompiler_service_provider_tests.cppm`. It verifies that a typed `function_pointers` symbol with an 8-byte element type and a 256-byte data object remains named and has a 256-byte lookup span.
- The analysis and migration data formats were not changed; the defect was in access-scoped symbol description preparation, after migration data had been loaded.

## Problems and Resolutions

- Initially, enlarging the description from a matching data object appeared sufficient. Inspection showed the query path only fetched data objects for symbols without a type, so typed migration symbols never reached that logic. The query address collection now includes all selected data symbols. The lookup remains bounded to symbols returned for current access ranges and uses existing paged `data_objects_starting_at` queries (512 addresses per page).
- A native full-project migration regeneration was not performed in this task; validation covers the bounded provider logic and its focused test suite.

## Validation

- `cmd /c .\build.bat decompiler --test --gtest_filter=DecompilerServiceSymbolProvider.PreservesTypedImportedArrayGlobalExtent` — passed; the decompiler target rebuilt and all six CTest targets selected by the wrapper passed (the GoogleTest binary applied the requested case filter). First run took about 47 seconds including CMake reconfigure and compilation.
- `cmd /c .\build.bat decompiler --test --gtest_filter=DecompilerServiceSymbolProvider.PreservesPrimaryNamedProjectDataSymbols:DecompilerServiceSymbolProvider.PreservesTypedImportedArrayGlobalExtent:DecompilerServiceSymbolProvider.ScopesProjectGlobalsToOverlappingPcodeAccesses` — passed; all six selected CTest targets passed, with the main test binary applying these three provider cases. Rerun took about 2 seconds.
- `git diff --check` — passed with no whitespace errors.

## Performance and Process Reflection

- Elapsed task time at report update: approximately 9 minutes from the recorded 17:08 UTC start to 17:17 UTC. Investigation and code changes took about 5 minutes; the first build/test took about 47 seconds; the incremental focused rerun took about 2 seconds. Remaining time was source and test-path inspection plus report preparation.
- The first validation command performed the necessary decompiler rebuild and was run once. The second command reused that build and checked the neighboring provider regressions; it was run once. No full backend suite was run because the change is isolated to decompiler global-symbol lookup.
- No parallel agents, worktrees, or conflicting edits were used. No retries were needed.
- A full migration-project regeneration would provide additional end-to-end confirmation and is the next useful validation if the migration fixture can be replayed with the rebuilt backend.

## Final Outcome

The migration lookup now retrieves full data-object extents for typed named globals, which allows interior accesses to resolve through their array's named symbol instead of an address-derived `DAT_<address>` label. Focused provider coverage and the decompiler build/tests pass. Full regeneration of the migration fixture and confirmation against its generated `FUN_140003C94` output remain follow-up validation.

