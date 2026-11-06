# Task Report: Type Declaration Guards

## Task Statement

Investigate whether per-type `RECODE_TYPE_DECL_*` `#ifndef`/`#define` guards in materialized source files are needed when generated headers already contain `#pragma once`. Determine when the guards were introduced, whether removing them would be safe or could affect behavior, and whether they apply only to PDB imports or to all materialized types. Do not change code.

## Execution Timeline

- 2026-11-05 20:25:12 UTC — Started repository inspection and created this report before investigating implementation history.
- 2026-11-05 20:25 UTC — Located the generic type renderer, its per-type guard helper, header-level `#pragma once`, tests, mixed-header composition, and duplicate-membership handling.
- 2026-11-05 20:26 UTC — `git log -S` and the original feature diff identified the first introduction in commit `a55a39fb236d315f91fd3d02acd10f40cfd43f21` on 2026-11-01 21:07:25 +05:00 (16:07:25 UTC). The 2026-11-03 commit `1dea47aa5` extracted the renderer into the current service; it was not the original introduction.
- 2026-11-05 20:27 UTC — Compared the guard's original documented purpose with the current cycle-breaking algorithm and the materializer's explicit support for legacy/migrated duplicate type-to-header memberships.
- 2026-11-05 20:28:06 UTC — Finished the source/history review. No product code was changed; no build or test was run.

## Implementation Details

- This was investigation only. No source, test, build, or configuration files were modified.
- The per-type guard is emitted by [`text_builder.cppm`](../services/source_materialization/src/text_builder.cppm#L571) around each emitted C++ type declaration and closed after the type marker at line 965. Each generated type header separately begins with `#pragma once` at line 486.
- [`type_rendering.cppm`](../services/source_materialization/src/type_rendering.cppm#L770) derives the macro suffix from the stable type identity. Its comment describes the purpose as sharing the guard across duplicate cyclic-header bundles.
- The guard was introduced by commit `a55a39fb2` on 2026-11-01, alongside the first compilability/navigation work. It has since been carried through the 2026-11-03 materialization-service extraction (`1dea47aa5`).
- The cycle implementation has since changed: [`text_builder.cppm`](../services/source_materialization/src/text_builder.cppm#L226) now cuts selected include edges, and [`type_rendering_tests.cppm`](../services/source_materialization/tests/type_rendering_tests.cppm#L1128) verifies a cycle is handled without copying every component into each header. Thus the original cycle-bundling rationale no longer describes the normal current cycle path.
- There is still a separate supported duplicate case. [`materialization_service.cppm`](../services/source_materialization/src/materialization_service.cppm#L674) explicitly says legacy and migrated projects can contain duplicate type-to-header memberships and keeps those memberships. The renderer takes declarations from each file's members, so one stable type identity can be materialized into distinct headers. `#pragma once` only prevents repeat inclusion of the same header; it cannot suppress a duplicate declaration coming from a different header in the same translation unit. The per-type macro can suppress that second declaration.
- The scope is generic, not PDB-only. The type renderer emits the guard based on `type.id` without checking a PDB/source-origin property; it is used for primitive, Ghidra, PDB, and other materialized type headers. Pointer/array wrapper records and types omitted as intrinsic C++ spellings do not emit a C++ declaration block and therefore do not get this guard.
- The screenshot also shows `RECODE_VALIDATE_IMPORTED_TYPE_LAYOUT`, which is a separate opt-in switch around recovered size/alignment/offset `static_assert`s. It is not the per-type duplicate-declaration guard.

## Problems and Resolutions

- The initial broad repository search also matched thousands of generated integration-report snapshots and truncated its output. Narrowed subsequent searches to the renderer, materializer, relevant unit tests, and commit history.
- The source confirms duplicate memberships are supported, but this read-only review did not inspect a live materialized project's database to determine how often such duplicates occur in a particular project. The conclusion is therefore about supported behavior and removal risk, not the frequency in the user's current project.

## Validation

- `rg -n "RECODE_TYPE_DECL_|#pragma once" ...` — located the generator, macro helper, composition logic, tests, and header preamble. The first broad run was noisy/truncated; targeted follow-up searches completed.
- `git log --all --format=... -S"RECODE_TYPE_DECL_" -- .` — found the first source introduction in `a55a39fb2`; later matches include a generated-report snapshot and the service extraction.
- `git show --format= a55a39fb2 -- runtime/rpc/service/source/text_builder.cppm runtime/rpc/service/source/type_rendering.cppm ...` — confirmed the original guard emission and its documented cyclic-header-bundle purpose.
- `git show -s --date=iso-strict --format="%H%n%ad%n%s" a55a39fb2` — confirmed commit timestamp `2026-11-01T21:07:25+05:00`.
- Read the current cycle regression test and the materializer's duplicate-membership comment. No tests/builds were run because the user requested investigation only and no implementation changed.
- Final `git status --short` showed only this new report and a pre-existing unrelated untracked report; no product code was modified.

## Performance and Process Reflection

- Total wall-clock duration: 2 minutes 54 seconds (20:25:12–20:28:06 UTC).
- Estimated time allocation: about 2 minutes 35 seconds for source/history inspection and synthesis; under 5 seconds for creating and updating this report; the remainder was command execution and response preparation. Individual tool batches reported roughly 0.4–5.3 seconds; no long-running command or wait was needed.
- Builds: 0. Tests: 0. The narrowest useful check was source/history inspection because implementation changes were explicitly out of scope.
- Validation commands were run once per targeted batch. One initial broad `rg` search was noisy and truncated; follow-up filters resolved it without retries to builds or tests.
- Setup time, external waits, parallel-agent/worktree conflicts, and duplicated work: 0.
- For a similar investigation, exclude generated report snapshots from the first search; that would avoid the initial noisy result.

## Final Outcome

- The `RECODE_TYPE_DECL_*` guards are not the same thing as a file-level include guard. `#pragma once` prevents processing one header twice; the per-type guard can prevent the same stable type definition from being processed through two distinct generated headers.
- The guards are generic across materialized types, not PDB-specific.
- The ordinary one-owner case may not need the extra guard after the newer cycle-edge logic, but unconditional removal is not established as safe while duplicate memberships in legacy/migrated projects remain supported. To remove them safely, first prove those memberships cannot lead to two headers defining the same type in one translation unit, or change/canonicalize that ownership behavior and validate generated compilation.
- No code fix was made, as requested.
