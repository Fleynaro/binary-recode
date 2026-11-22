# Missing Listing Destination Names

## Task Statement

Investigate why pointer/reference rows at addresses including `0x14000C360` and `0x14000C260`, and similar rows, still show raw destination addresses when the destination entity should have a name. Diagnose the issue against the already-open migration instance, fix the shared resolver so named destinations render consistently, and validate the result in this worktree.

The user attached screenshots showing `0x14000C360` with destination address `0x140002190` despite the surrounding vtable entries resolving to function names, and `0x14000C260` with destination `0x14000B270` despite a related function name visible nearby.

## Execution Timeline

- 2026-11-22 18:36:04 UTC — Started investigation and created this report before implementation.
- 2026-11-22 — Queried the already-open migration instance. The destination functions existed in the project, but listing rows at `0x14000C360` and `0x14000C260` returned only raw address text.
- 2026-11-22 — Added a shared bounded destination resolver and extended listing decoration to cover typed root pointer rows as well as nested pointer fields. Added focused integration assertions for both reported addresses.
- 2026-11-22 — The first focused test run exposed that typed root pointers still lacked `dataReferenceTarget`; expanded decoration to the whole bounded listing page, then reran successfully.
- 2026-11-22 — Grouped exact function prototype lookup by address space, rebuilt and reran the backend test target, then restarted the migration profile and checked both rows through its live RPC endpoint.

## Implementation Details

The listing had two destination-resolution paths. Inferred reference rows used a resolver, while typed pointer rows created from data symbols bypassed it. Those pointer rows therefore retained their hexadecimal value even when an exact function entry existed in the project. The previous function lookup also relied on exact prototypes, which can omit functions that are present only in the function body-range index.

`runtime/rpc/backend_service.cppm` now has one shared, page-bounded resolver for exact function entries, exact data/label symbols, and function owners containing unresolved addresses. It groups exact-entry lookups by address space and limits each prototype batch to 64; the full address batch is capped at the listing page limit. Typed root pointers and recursively nested pointer fields are collected from the current page and resolved together. When a destination is known, the displayed value becomes its function/global name and `dataReferenceTarget` retains the destination address, kind, and name for navigation. Existing symbol names and the 8-byte spaced byte display are preserved.

`runtime/rpc/tests/integration/backend_service_project_tests.cppm` now asserts the destination names and metadata for the Player vtable pointer at `0x14000C360` and the console terminator pointer at `0x14000C260`, alongside the existing Ped vtable check.

## Problems and Resolutions

The first focused integration run failed because the vtable row was a typed root pointer, not a nested pointer or inferred reference. Its function destination was present in the image, but the listing decorator never submitted that row to the resolver. The fix now scans typed data roots and children in one bounded page pass.

The first live RPC verification attempt supplied the project ID where the listing API requires the loaded image ID; the server returned `Unknown image ID`. Read the image ID from `workspace/load` and reran both listing queries successfully. No backend failure remained.

## Validation

- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GzfListingPointerTypeSurvivesDataDecoration` — passed after the fix; all 7 registered CTest targets passed (CTest-reported 13.69 seconds). The build included the final resolver change that groups prototype lookups by address space. The earlier pre-fix run failed at the new C360 destination assertion and served as a regression check.
- `pnpm run dev:extension:migration` in the paired frontend worktree — passed; rebuilt the frontend and target backend, then launched the migration Extension Development Host. The Vite bundle emitted its existing large-chunk advisory.
- Live `rpc-agent.bat` calls to `project/status`, `workspace/load`, `listing/resolvePosition`, and `listing/range` against the instance whose worktree is this task worktree — project status was `ready`; `0x14000C360` displayed `engine::Player::update` with target `0x140002190`, and `0x14000C260` displayed `__dcrt_terminate_console_output` with target `0x14000B270`. Both rows retained their source symbol names and formatted eight bytes with spaces.
- `git diff --check` — passed.

## Performance and Process Reflection

Elapsed wall time from report creation to final validation was about 35 minutes (18:36–19:11 UTC). Investigation and RPC diagnosis took about 5 minutes; implementation and report work about 10 minutes; the focused backend build/test and migration-profile rebuild/launch accounted for most of the remaining time. The focused command took about 14 seconds for its CTest phase; the migration profile took about 3 minutes for the backend rebuild and launch. The focused test command was run twice: once before root-pointer coverage (failed at the new assertion) and once after the fix (passed). The migration profile was run once after the final backend edit. Several bounded RPC calls took under 4 seconds combined for the final two addresses. One initial image-ID mistake cost one short retry. No frontend source was changed, so no frontend test suite was needed; the required migration profile was still run to validate the integrated instance.

The resolver processes only addresses encountered in the existing listing page and nested-field budget; it adds no project-wide in-memory index. Exact function queries are batched by address space, symbols are queried in a bounded address set, and body containment is requested only for unresolved destinations.

## Final Outcome

Completed. Named destination entities now appear for the reported typed pointer rows and for other typed root/nested pointers handled by the shared listing resolver. The live migration instance, focused backend test, backend build, profile launch, and whitespace check all passed. No known follow-up remains for this task.
