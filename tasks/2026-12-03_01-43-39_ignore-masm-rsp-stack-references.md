# Ignore MASM Stack References

## Task Statement

Remove unresolved-reference `.ERR` directives caused by references in the `RSP` stack segment in generated MASM companion files. Stack-relative operands require no project-symbol resolution and should be ignored by the reference resolver. Preserve normal resolution and diagnostics for references from other address spaces and segments.

The user attached a screenshot of `recode/functions/snapshot/FUN_140001BF0/FUN_140001BF0.asm`. It shows repeated `.ERR <Unresolved MASM reference ...>` directives immediately before operands including `MOV EAX, dword ptr [RSP + 88h]` and `MOV dword ptr [RSP + 38h], EAX`; unresolved target values begin with `0x400000000000...`. The request is to skip resolving stack-segment references.

## Execution Timeline

- 2026-12-03 01:43:39 UTC - Started the goal and report in the `masm-data-sections-20261202` worktree.
- Found that the MASM runtime already skipped references marked `location_kind=stack`, but it did not skip native analyzer references marked `ReferenceKind::stack` while retaining the default `location_kind=memory`. This allowed stack targets to enter the bounded symbol/address resolution path and later appear unresolved to the renderer.
- Added one shared runtime predicate for stack/register references and applied it before target IDs/addresses are collected. Kept defensive checks in the RPC adapter and the data-section path; added the same semantic-kind exclusion to copied-memory relocation/read classification.
- Ran focused service-materialization and runtime policy tests; both passed.
- Ran `dev:extension:test_analyzers_integration_no_pdb` twice in separate fresh migration folders. The final run rebuilt the changes and launched the isolated migration host successfully.
- Inspected the final run's generated MASM files and task queue. The fixture generated no function `.asm` companions, so it did not reproduce the screenshot's `RSP` operand. Its `.rdata` still contains unrelated unresolved-field `.ERR`s and eight part tasks fail the existing compile-readiness check.
- 2026-12-03 01:59:13 UTC - Completed validation and report.

## Implementation Details

- [`providers.cppm`](../runtime/source_materialization/providers.cppm) now exports `is_stack_or_register_masm_reference`. `capture_masm_references` uses it before incrementing its admitted-reference count, storing the row, or adding its target entity ID. Stack targets therefore never enter the later symbol/region lookup sets.
- [`backend_source_rpc_masm.cppm`](../runtime/rpc/backend_source_rpc_masm.cppm) uses the same predicate as a defensive guard before building function reference bindings.
- [`backend_source_rpc_masm_data_sections.cppm`](../runtime/rpc/backend_source_rpc_masm_data_sections.cppm) uses the predicate to exclude stack/register relations from PE section reference candidates.
- [`masm_materialization.cppm`](../services/source_materialization/src/masm/masm_materialization.cppm) and [`reference_resolver.cppm`](../services/source_materialization/src/masm/reference_resolver.cppm) also reject `ReferenceKind::stack` during read-only capture and copied-memory relocation planning. This covers stack references whose location subtype was not populated consistently.
- [`decompilation_index_runtime_tests.cppm`](../runtime/tests/decompilation_index_runtime_tests.cppm) verifies that semantic stack kind, stack location kind, and register location are excluded, while ordinary memory references remain eligible.
- [`masm_materialization_tests.cppm`](../services/source_materialization/tests/masm/masm_materialization_tests.cppm) verifies stack-kind and stack-location references produce no copied-memory relocations or target addresses, and are not classified as read-only data reads.

## Problems and Resolutions

- **Stack markers are inconsistent across producers.** The function RPC path already filtered `location_kind=stack`, but native stack-analysis rows can have `kind=stack` with the default memory location subtype. The new shared predicate checks both fields, plus register locations, and runs before symbol/address resolution.
- **The requested integration fixture does not contain the screenshot's function.** The final profile generated 26 `.asm` files, but no `recode/functions/**/*.asm` file, so an end-to-end assertion against the exact `FUN_140001BF0` body was unavailable. The filtering policy and copied-memory paths are covered by focused native tests.
- **The profile still reports unrelated MASM issues.** Eight `regenerate_masm_data_section_part` rows failed with `MASM data-section renderer did not produce a compile-ready artifact`; the final generated `asm/rdata.asm` contains 12 unresolved-reference `.ERR` fields. These targets are not stack targets (`0x400000000000...`); this is the existing data-section unresolved-reference behavior, separate from this change. The profile also logged a non-fatal runtime-patch fixture warning that `CMakePresets.json` already existed (`EEXIST`).

## Validation

- `.\build.bat source_materialization --test --gtest_filter=MasmMaterializationService.PlansBoundedMemoryCopyRelocationsAndConservativelyMergesFields:MasmCapturePolicy.CopiesOnlyTypedReadsFromInitializedReadOnlyData` - passed, 1/1 registered test executable; command wall time about 49 seconds. The selected gtest cases cover both stack representations and preserve normal memory relocation behavior.
- `.\build.bat runtime --test --gtest_filter=SourceMaterializationRuntimeProvider.IdentifiesStackAndRegisterReferencesAsNonMemoryTargets` - passed, 1/1 registered test executable; command wall time about 63 seconds.
- `pnpm dev:extension:test_analyzers_integration_no_pdb` - final run exited 0 after 104.04 seconds; frontend/backend build and migration-host launch succeeded. The command ran twice in this task: an initial isolated run took 118.81 seconds; the final run used the fresh destination `%LOCALAPPDATA%\Temp\re-real-migration-BAGo7S`.
- Final profile inspection: no function `.asm` files were produced, no `RSP` operands were present in its generated `.asm` set, and no unresolved target matched `0x400000000000...`. Queue: 191 MASM part tasks completed and 8 failed for the unrelated compile-readiness error above; no MASM task remained pending/running at inspection time.
- `git diff --check HEAD` - passed.

## Performance and Process Reflection

- Total elapsed wall time was about 15 minutes 34 seconds (01:43:39 to 01:59:13 UTC).
- Investigation took about 4 minutes, code and tests about 4 minutes, focused builds/tests about 1 minute 52 seconds total, and the two profile builds/launches about 3 minutes 43 seconds total. These phase estimates are approximate; exact command timings are recorded above.
- Each focused test command ran once. The integration profile ran twice, each time in a unique temporary destination; the second run validated the final centralized predicate and RPC callers. The backend rebuild took most of each profile duration because runtime RPC modules were affected.
- The final profile's fixture does not include a function MASM companion, limiting direct artifact-level verification of the screenshot case. A fixture containing a decompiled stack-heavy function would make that acceptance check direct.
- No parallel agents or worktree conflicts occurred. The earlier profile host held the backend executable; only its worktree-specific backend process was closed before rebuilding.

## Final Outcome

Stack and register references are now filtered before MASM symbol/address resolution, even when producers encode the stack marker in `ReferenceKind` instead of `location_kind`. Stack references are excluded from copied-data relocation/read classification too. Focused tests and the final profile build passed. The profile fixture did not produce the screenshot's function companion, and it retains separate unresolved PE-section `.ERR` fields; those remain follow-up work outside this stack-reference fix.
