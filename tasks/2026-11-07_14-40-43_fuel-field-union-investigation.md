# Investigate Unexpected Union During Source Materialization

## Task Statement

Investigate why changing the `fuel` field in the materialized `Vehicle` structure from `uint4` to `uint8` causes source materialization to emit an anonymous `union`, even though the structure has trailing padding. Determine whether the union is warranted by the materialized layout and trace the relevant source-generation behavior. Do not implement a fix or modify implementation files.

The user attached two screenshots. The first shows `struct alignas(8) Vehicle` with three 8-byte padding fields at offsets 0, 8, and 16, `uint4 fuel` at offset 24, and a 4-byte synthetic trailing gap, for a total size of 32 bytes. The second shows `uint8 fuel` at offset 24 inside an anonymous union with a 4-byte synthetic padding array, followed by another 4-byte synthetic trailing gap. The user asks whether a union should exist in this case.

## Execution Timeline

- 2026-11-07 14:40:43 UTC — Began the read-only investigation and recorded the pre-existing worktree state. The working tree already contained unrelated GZF migrator changes and two untracked task reports; they were left untouched.
- 2026-11-07 14:41 UTC — Located the active materialized-type renderer and reviewed the previous union-overlay report for related behavior.
- 2026-11-07 14:42–14:44 UTC — Traced the field-size mismatch condition, the source type-mutation path, and the complete type-descriptor parser. Read the existing focused rendering tests.
- 2026-11-07 14:43 UTC — Tried live RPC discovery; no backend instance was available, so the persisted `Vehicle` descriptor could not be queried.
- 2026-11-07 14:45–14:46 UTC — Completed the static diagnosis, updated this report, and rechecked worktree status. No implementation files were changed.

## Implementation Details

- No implementation changes were made. This report is the only task-created file, as required by the repository's task-report instructions.
- In [`text_builder.cppm`](../services/source_materialization/src/text_builder.cppm#L692), the renderer resolves the natural emitted C++ object size. At lines 717–724 it emits an anonymous union when the natural size differs from `DataTypeField.length`; the union contains the typed field and a synthetic byte array spanning the saved field length. This is a storage-width overlay, not evidence that two real fields overlap.
- Structure overlap grouping uses `field.offset + field.length` at lines 826–832. For the screenshot's `fuel` at offset 24 with length 4, the component ends at 28. The trailing-gap logic at line 927 then emits the remaining four bytes through offset 31. The output's overlay array `[4]` plus trailing array `[4]` therefore matches a saved field length of 4 inside a 32-byte structure.
- The source mutation handler in [`mutations.cppm`](../runtime/rpc/service/source/mutations.cppm#L392) handles a field type edit by assigning `field->type_id = target` at line 415 and upserting the descriptor. It does not update `field->length`. If the `uint4` to `uint8` action used this path, the field retains its old four-byte allocation while its emitted declaration becomes one byte, which triggers the union shown.
- The complete descriptor path differs: [`types.cppm`](../runtime/rpc/service/types.cppm#L669) derives each field length from the referenced type's size when parsing a supplied `fields` array. The live session was unavailable, so it was not possible to establish which request path the user's exact edit used or query the resulting field descriptor directly.
- For the displayed layout, if `fuel` is intended to occupy one byte and there is no other field at offsets 25–27, a direct `uint8 fuel` followed by seven bytes of synthetic gap preserves offset 24 and total size 32. No overlap union is needed. The current union is generated because the field record still spans four bytes; the three bytes after `fuel` are hidden in the overlay's synthetic alternative, while the separate four-byte tail gap begins at offset 28.
- Existing coverage in [`type_rendering_tests.cppm`](../services/source_materialization/tests/type_rendering_tests.cppm#L2094) exercises mismatched field extent and expects overlay storage. It does not cover retyping a field to a smaller scalar when the unused bytes can merge into the structure's trailing gap.

## Problems and Resolutions

- No live backend RPC instance was discovered, so the exact current `Vehicle` field descriptor and the actual request path used for this edit could not be confirmed. Static renderer and mutation-path code plus the screenshot's byte arithmetic identify a matching likely cause.
- The first `scripts/show_project_paths.bat` attempt was invoked through `cmd` without a `.\` prefix and failed because the command was not resolved; retrying as `.\scripts\show_project_paths.bat` succeeded. No files were changed by either command.
- Two exploratory searches used the wrong frontend source root (`src` instead of `extension/src`) and a PowerShell-escaped `rg` expression failed to parse as intended. These were read-only command issues; the relevant backend paths were then searched directly. Frontend inspection was not needed for the renderer diagnosis.

## Validation

- No tests or builds were run, per the investigation-only scope; no implementation was changed.
- `runtime\rpc\rpc-agent.bat discover` — completed in about 0.58 seconds and reported that no ReCode runtime RPC instances were discovered.
- Read-only source inspection confirmed the union predicate at `text_builder.cppm:717`, synthetic alternative emission at `:721`, struct-end padding at `:927`, type mutation at `mutations.cppm:415`, and full-descriptor field-size derivation at `types.cppm:669`.
- Existing test inspection found `RendersOverlappingAndUnavailableFieldsAsCompilableStorage`, which covers field-extent mismatch, but no focused retype-plus-trailing-gap case.
- Final `git status --short` showed the same pre-existing GZF migrator modifications and prior task reports as at the start, plus this investigation report. No source or test files were changed.

## Performance and Process Reflection

- Total wall-clock duration was approximately 5 minutes 30 seconds, from 14:40:43 through final status verification at 14:46 UTC.
- About 4 minutes were spent inspecting source, tests, prior reports, and worktree state; about 1 minute was spent creating and updating this report. Code editing, building, testing, and waiting took 0 minutes.
- Individual read-only commands generally completed in 0.2–0.7 seconds. The RPC discovery took about 0.58 seconds. No expensive validation was run because the user requested investigation only and the static source path directly explains the output.
- Failed command attempts were limited to command invocation/search setup: the unprefixed batch-file command took about 0.1 seconds; the wrong-root frontend search and malformed PowerShell `rg` expression each took about 0.3–0.4 seconds. The source inspection proceeded after correcting the batch invocation and using focused backend searches.
- No agents, extra worktrees, rebases, or concurrent edits were used. The initial worktree was already dirty; those changes were preserved. For a future reproduction, an available migration RPC instance would allow reading `Vehicle.fields[].length` before and after the edit and confirming which mutation endpoint was used.

## Final Outcome

- The union is not required by a true field overlap in the shown `Vehicle` layout. It is a renderer-generated overlay caused by a mismatch between the one-byte `uint8` declaration and the field's retained four-byte extent. If retyping is meant to shrink the field to one byte, the remaining three bytes can join the visible four-byte tail gap, yielding seven bytes of trailing padding.
- No fix was made, as requested. The likely persistence point is the source field-type mutation path, which changes the type identity but leaves the stored length unchanged. Confirmation against the exact live `Vehicle` descriptor remains unavailable because no RPC backend was running.
