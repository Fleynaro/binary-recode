# Dev No-PDB MASM Validation

## Task Statement

Run the `dev:extension:test_analyzers_integration_no_pdb` profile in a new project folder and inspect the generated MASM section artifacts to verify the current section-`EXTERN` change. A continuation `.inc` is included in the root section file's assembler chain. Same-section labels defined by any part in that chain must not be declared `EXTERN` in a part; labels owned by other PE sections must remain external declarations. Check the generated part boundaries and task results, and report any remaining errors rather than treating a launched profile as fully successful.

## Execution Timeline

- 2026-12-03 00:40:45 UTC — Started validation; checked available space (about 24 GiB free).
- Investigated the first profile output. Passing sibling globals as ordinary `Symbol` objects made part-local extent checks fail with `MASM chunk range splits a global data object`.
- Reworked the boundary: introduced sibling link names as metadata on `data_sections::Input`; the renderer uses them only to classify whether a relocation target is owned by this section. The runtime adapter adds actual symbols only for the captured part and sibling names for symbols owned by the same section but captured elsewhere.
- Ran the focused chunk-chain test once; it passed (27.5 seconds including configure/build).
- A subsequent profile attempt failed after 7.3 seconds because backend PID 69088 from the prior development host held the build executable and DLLs. Confirmed its executable path was this worktree's backend, stopped that process, and retried.
- Final profile build and launch succeeded in 116.41 seconds, creating the fresh project `re-real-migration-YHGNRK` and isolated VS Code data directory `recode-real-vscode-Kzxe5z`.
- Inspected the generated `.rdata` chain and SQLite task queue. The chain contains seven files with contiguous byte ranges and no same-chain `EXTERN`/definition collisions. The queue also records unresolved-reference renderer failures described below.
- 2026-12-03 01:03:40 UTC — Completed artifact inspection and report.

## Implementation Details

- [`data_section_materialization.cppm`](../services/source_materialization/src/masm/data_section_materialization.cppm) now tracks `Input::sibling_part_symbol_link_names` separately from `Input::symbols`. The latter continues to drive local labels, layout, and extent validation; the sibling names only join the section-owned linker-name set used when collecting `EXTERN` declarations.
- [`backend_source_rpc_masm_data_sections.cppm`](../runtime/rpc/backend_source_rpc_masm_data_sections.cppm) adds a global's full `Symbol` only when it falls within the current capture range. A same-section global owned by another part contributes only its assembler link name to the metadata list. This prevents a sibling's size from being validated against the current part while still suppressing a false external declaration.
- [`data_section_materialization_tests.cppm`](../services/source_materialization/tests/masm/data_section_materialization_tests.cppm) models a per-part capture with a sibling-owned `g_other_part`; it verifies that the sibling is not emitted as `EXTERN`, while a cross-section `outside_global` remains external. Existing assertions also check the section anchor and chained part byte coverage.

## Problems and Resolutions

- **Sibling symbols broke local chunk validation.** The first attempted runtime adaptation passed sibling globals as normal symbols. Their extents crossed the current part, so part regeneration failed with `MASM chunk range splits a global data object`. Resolved by passing only sibling link-name metadata and keeping layout symbols part-local.
- **A profile build was blocked by a previous profile's backend.** The build reported `Access is denied` for this worktree's backend executable and `abseil_dll.dll`. Confirmed the lock-holder's executable path and stopped only that backend process; the next profile build completed.
- **The profile is not fully green.** In the fresh project's SQLite queue, 8 MASM tasks ended failed after five attempts with `MASM data-section renderer did not produce a compile-ready artifact` (including `rdata.asm`, `rdata_part_2.inc` through `rdata_part_6.inc`, `pdata.asm`, and `Headers.asm`). The generated `.rdata` contains 12 `.ERR <Unresolved MASM reference ...>` directives. This is the existing unresolved-reference behavior left after the earlier resolver change was canceled; it is separate from the `EXTERN` collision fix. Do not treat the profile's successful launcher exit as proof these generation tasks completed cleanly.

## Validation

- `.\build.bat source_materialization --test --gtest_filter=MasmDataSectionChunking.RendersIndependentChainPartsWithExactByteCoverage` — passed, 1/1 test; command wall time 27.5 seconds.
- `pnpm dev:extension:test_analyzers_integration_no_pdb` — final attempt exited 0 after 116.41 seconds; frontend and backend builds succeeded and the isolated real-extension migration host launched. Earlier attempts included an `Access is denied` build failure (7.3 seconds) and an earlier profile run on the interim implementation; see timeline. Generated project: `%LOCALAPPDATA%\Temp\re-real-migration-YHGNRK`.
- Parsed `recode/asm/rdata.asm` and all `rdata_part_*.inc` headers and include directives: 7 declared/available parts; ranges are contiguous from `0x14000C000` to `0x140016400`, covering 41,984 bytes exactly, with no gaps or overlaps. The chain links parts 1–7 in order and terminates at part 7.
- Cross-file text check across the `.rdata` chain: zero intersections between `EXTERN` names and `PUBLIC`/`LABEL` definitions. The root and part 2 have no section-anchor external; part 3 still declares `EXTERN recode_data_virtual_start:BYTE` and part 4 still declares `EXTERN recode_data_start:BYTE`, confirming declarations for other sections remain.
- SQLite `runtime_tasks` inspection: 117 `regenerate_masm_data_section_part` tasks completed and 8 failed for the unresolved-reference compile-readiness reason above. The inspected profile therefore validates the new sibling classification and byte boundaries, but reports outstanding unrelated MASM unresolved-reference failures.
- `git diff --check` — pending final check.

## Performance and Process Reflection

- Total wall-clock duration was about 23 minutes (from 00:40:45 to 01:03:40 UTC), including investigation of the first invalid adapter, a backend-lock retry, full profile rebuild, and generated-file/SQLite inspection.
- The focused C++ validation ran once and took 27.5 seconds end to end; it was chosen for fast feedback on part-chain rendering. The final integration profile ran once after the fix and took 116.41 seconds. One immediate profile attempt failed in 7.3 seconds due to a locked backend; stopping the identified stale backend avoided repeating that failure.
- The profile command rebuilt the backend substantially because runtime RPC code changed; this was necessary for the requested end-to-end validation. Frontend build reported its existing large-chunk advisory, with no build failure.
- No parallel agents or worktree conflicts were involved. The main avoidable delay was the previous profile host retaining the backend DLLs. A future profile launcher could close/wait for only an old host using the same build directory before rebuilding.

## Final Outcome

Same-section sibling globals are now metadata-only for `EXTERN` classification, and the focused test plus fresh profile artifacts confirm that same-section labels are not declared external while other-section declarations remain. The generated `.rdata` chain has exact contiguous byte coverage. The profile still has 8 failed MASM generation tasks and 12 unresolved-reference `.ERR` directives, so the overall profile is not fully clean; those failures are outside this `EXTERN` change and need a separate resolver follow-up. The isolated development host and project are left available for inspection.
