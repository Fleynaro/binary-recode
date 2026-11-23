# Listing Pointer Bytes and Destination Names

## Task Statement

Normalize inferred pointer byte formatting to use the same space-separated hexadecimal bytes as ordinary listing rows. Replace raw destination addresses in pointer-reference rows with the resolved destination entity name, whether the target is a function or global, while retaining navigation. Apply the same destination-name rendering to pointer fields nested inside arrays and structures. Implement and validate these changes in `C:\RE\wt\materialized-global-init-plan`.

The user attached a screenshot showing a pointer at `0x14000C338` with compact bytes (`c020004001000000`) and another pointer row showing a raw target address (`0x1400021C0`) alongside the target function name on the next row. The desired display is spaced bytes and a single meaningful target name in the pointer row. The user clarified that nested array and structure listing rows must also show resolved names instead of bare addresses.

## Execution Timeline

- 2026-11-22 16:14:31 UTC — Began investigation and created this report before implementation.
- Inspected inferred-pointer construction and root/nested listing renderers. Found nested field DTOs had no resolved target metadata, and inferred pointer bytes were formatted compactly on some paths.
- Updated backend pointer formatting and recursive nested pointer decoration. Destination lookups use batches of at most 64 unique addresses and affect only typed fields in the current bounded listing page.
- Added frontend DTO and clickable rendering for nested destinations, plus webview and backend regression coverage.
- Built contracts, typechecked webview, and ran the focused nested listing test.
- Ran `pnpm run dev:extension:migration`, then queried the target worktree's live RPC instance. Confirmed the migration project opened and listing rows carry spaced bytes and resolved function names.
- Added backend integration assertions for a known nested function pointer, reran the focused RPC test build/run, and relaunched the migration profile against final sources.

## Implementation Details

- [`runtime/rpc/service/listing.cppm`](../runtime/rpc/service/listing.cppm): inferred pointer rows display space-separated bytes. Inference no longer depends on the symbol display type being exactly `uint1`; it preserves symbol identity while assigning a pointer presentation only when the rest of the pointer-width slot is anonymous. Resolved function/global names are shown while `dataReferenceTarget` retains the navigation address.
- [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm): after building typed field children, recursively visits pointer fields, parses address-valued fields, resolves function prototypes and data/label symbols in batches of up to 64 addresses, then writes the destination name and navigation metadata to the nested field.
- [`runtime/rpc/tests/unit/function_listing_tests.cppm`](../runtime/rpc/tests/unit/function_listing_tests.cppm) and [`runtime/rpc/tests/integration/backend_service_project_tests.cppm`](../runtime/rpc/tests/integration/backend_service_project_tests.cppm): cover spaced pointer bytes, pointer-width continuation coverage, preservation of global identity, and nested function-pointer destination metadata.
- [`contracts/src/index.ts`](../../re-vscode/contracts/src/index.ts): added optional `dataReferenceTarget` metadata to `StructureFieldEntry`.
- [`webview/src/components/CodeDataListing.tsx`](../../re-vscode/webview/src/components/CodeDataListing.tsx): nested pointer fields with resolved targets render clickable names and navigate to their target address.
- [`webview/tests/codeDataListing.test.tsx`](../../re-vscode/webview/tests/codeDataListing.test.tsx): checks nested target display and click navigation via `listing/resolvePosition`.

## Problems and Resolutions

- The initial `rpc-agent.bat discover` call used the repository root instead of `runtime/rpc/rpc-agent.bat` and failed because the command was not found. Reran it using the documented path. Discovery showed both the target worktree and main checkout; subsequent RPC calls explicitly used the target worktree instance ID.
- Native RPC builds took longer than focused source checks because the migration profile and test build rebuilt overlapping C++ module dependencies. The builds completed successfully; repeated test runs were limited to meaningful backend changes.
- The migration webview build emits the existing warning that the main minified chunk exceeds 500 kB (about 999 kB). The build and launch succeeded; chunk splitting was outside this change.

## Validation

- `pnpm --filter @recode/contracts build` — passed.
- `pnpm --filter @recode/webview typecheck` — passed.
- `pnpm --filter @recode/webview exec vitest run tests/codeDataListing.test.tsx --coverage=false -t "renders typed data as an aligned, nested expandable listing row"` — passed; 18.93 s test duration, 22.266 s total command duration.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL='4'; .\build.bat rpc --test --gtest_filter=RuntimeRpcListing.MemoryReferencesRenderPointerAndCoverContinuationBytes` — passed; all 7 registered CTest targets, 0.37 s CTest time.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL='4'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GzfListingPointerTypeSurvivesDataDecoration` — passed; all 7 registered CTest targets, 12.83 s CTest time.
- After adding nested-target backend assertions, `$env:CMAKE_BUILD_PARALLEL_LEVEL='4'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationUsesCanonicalEntityAndListingProjections` — passed; all 7 registered CTest targets, 14.28 s CTest time.
- `pnpm run dev:extension:migration` — passed twice after code changes; each run built the webview, extension, and real backend and launched the migration Extension Development Host.
- Read-only RPC checks against the target worktree returned `project/status: state=open, analysisStatus=ready`. `listing/range` returned `0x14000C330` as `void_t *`, bytes `c0 21 00 40 01 00 00 00`, value `engine::Vehicle::update`, and a function `dataReferenceTarget` at `0x1400021C0`. Its neighboring pointer at `0x14000C338` returned spaced bytes and `engine::Vehicle::kind`.
- `git diff --check` in both backend and frontend worktrees — passed.
- No UI automation was used, per project instructions. Nested display/navigation was checked with a focused webview test; nested target resolution was checked with backend integration coverage.

## Performance and Process Reflection

- Work ran about two hours from report creation to final verification. Focused webview test duration was 22.266 s total; backend CTest phases took 0.37 s, 12.83 s, and 14.28 s, excluding compilation.
- Nested resolver work is constrained by the existing field-node budget (up to 128 fields for a root). It resolves distinct targets in groups of at most 64 and adds no lookups for fields without pointer types.
- Two migration-profile launches verified the initial and final code. Rebuilding overlapping native C++ modules dominated elapsed time. Keeping code in the existing modules avoided introducing extra module and build dependencies.
- No parallel worktree edits, conflicts, or duplicated work occurred. A focused reusable native build preset for RPC plus migration could reduce repeat compilation on similar frontend/backend tasks.

## Final Outcome

- Implemented spaced pointer-byte formatting and destination-name rendering for inferred pointer rows and nested structure/array pointer fields. Destination names remain clickable; original global identity and the destination address are retained.
- Focused frontend/backend tests, migration-profile builds, live RPC checks, and whitespace checks passed.
- Opaque or unresolved pointer values that have no corresponding project function, global, or label retain their original value because there is no destination entity name to display.
