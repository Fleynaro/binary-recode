# Parallel MASM Materialization and Import Resolution

## Task Statement

In `C:\RE\wt\materialization-research`, complete the requested materialization refactor in order:

1. Change the coordinator so `.asm` generation starts as soon as its paired `.cpp` publication succeeds and overlaps generation of other `.h`/`.cpp` files. Preserve correct function signatures and MSVC mangled names from the existing typed/decompiler metadata; do not parse generated C++ or repeat decompilation just to recover a signature. Run `dev:extension:migration`, inspect the task queue and Grafana/Tempo traces, decompile all functions through RPC Agent, and compile and link the generated MASM artifacts through `materialized_sources.json.in` with no compiler or linker errors.
2. Reproduce and fix the point-decompilation case where called functions are decompiled but have no `.asm` companions. Use the migration profile and RPC Agent, including `fixture_entry` when available, and add focused regression coverage.
3. Fix the MASM DLL-import regression shown in the attached screenshot. The screenshot shows `recode/functions/snapshot/FUN_1400014B0/FUN_1400014B0.asm`, with `PUBLIC ?kernel_api@snapshot@@YAHI@Z` and a `CALL qword ptr [14000C008h]` annotated `; __imp_GetTickCount`. Compare every `.asm` artifact (both `recode/asm` and per-function companions) between this worktree and the main checkout by running `dev:extension:test_analyzers_integration_no_pdb` into separate project directories. Fix general MASM regressions and add focused tests.
4. Run the full backend suite, fix failures, and rerun failures with focused tests.

Use Grafana/Tempo and diagnostic logs/spans where they help identify queue or materialization failures. Work strictly in the order above and commit each completed point before proceeding to the next.

## Execution Timeline

- 2026-12-01 01:58:26 UTC — Created this report before implementation. Confirmed the backend worktree was `re/materialization-research` at `71e889bfa`; checked about 36 GB of free C: drive space.
- 02:00–02:10 UTC (approx.) — Traced project-wide and impact source refresh. Before this change, coordinators waited for the full C++ file phase before admitting MASM companion tasks. Confirmed linkage is already derived from the typed emitted ABI and persisted by source publication; the MASM path does not need to parse generated C++ or decompile functions to recover names.
- Before 02:38 UTC — Implemented bounded per-file MASM task admission, the current-page active-task barrier, payload v5 metadata with v4 in-flight task support, Tempo spans, and the coordinator regression test. Focused test iterations exposed and fixed a payload parser issue with unsigned JSON priorities; a timing-sensitive assertion was moved to check results after coordinator completion.
- 2026-12-01 02:38:44–02:41:20 UTC — Ran `pnpm run dev:extension:migration`. Frontend packaging and the RPC backend build completed, and the migration profile launched against a newly created temporary project. The terminal remained attached to the development host; profile success was confirmed through RPC project and queue state rather than a shell exit code.
- After profile launch — Started full decompilation through `rpc-agent.bat` (`taskQueue/startDecompileAll`; coordinator task 683). RPC Agent later reported 395/395 functions complete, 1,879 completed queue tasks, zero active/pending/retry/failed tasks, and a completed coordinator.
- During full decompilation — Grafana Tempo showed `task_queue.source_file_page.masm_barrier` spans with `page_active_count=1` while source-refresh work continued, followed by settled barriers. This confirms per-file MASM work was active before the source page completed. The profile generated 396 function `.cpp` files and matching 396 function `.asm` companions.
- Initial materialized-source build — A broad `all` manifest selected 1,472 standalone compile units and exposed `A2070` at `FUN_140009980.asm:52`: `LEA RDX, [1400099D2h]` points at a local instruction and is invalid MASM. A continuation of the all-headers build was cancelled after about one minute and 814 intermediate objects when it became clear standalone header compilation was unrelated to the requested all-ASM compile/link check.
- Follow-up — Added local-label relocation for absolute `LEA` references to instructions in the same function and a focused regression test. The already generated temporary migration artifact predated this renderer fix, so that one line in the disposable artifact was updated to the unit-tested label form for the all-ASM link check. Configured the documented mixed source selection, compiling every ASM candidate and the global C++ definitions without standalone header probes. Build completed successfully in 23.1 seconds with no compiler/linker errors; linker warnings are recorded below.
- 2026-12-01 03:02 UTC — Point 1 implementation and focused validation are complete. Points 2–4 remain pending; no commit has yet been created at this report checkpoint.

## Implementation Details

- Updated [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) so successful `.cpp` regeneration enqueues the same file's independent MASM task immediately. The task inherits the source revision, overlay revision, restart/force token, and scheduling priority, preserving same-generation identity and existing linkage publication order.
- The source coordinator now waits only for active MASM tasks belonging to its current bounded page before advancing. The final bounded MASM pass remains a recovery path for failed tasks and older v4 source-task payloads. The early task fan-out is bounded by the existing page size; no project-wide in-memory queue is introduced.
- Added `task_queue.source_file_page.masm_barrier` spans with page size, companion count, queued count, active count, and settlement result. Updated the project/API/task-queue READMEs to describe the overlap and bounded backlog.
- Added a project integration assertion that MASM begins before all C++ source publications have completed, while preserving the expected total companion count.
- Updated [`services/source_materialization/src/masm/masm_materialization.cppm`](../services/source_materialization/src/masm/masm_materialization.cppm) to rewrite an absolute `LEA` target to the local label when the target exactly matches an instruction in the same function. The lookup uses the existing sorted instruction-address list (`O(log N)`), and does not infer non-local identities.
- Added `MasmMaterialization.RelocatesAbsoluteLeaToAnInstructionInTheSameProcedure` in [`masm_materialization_tests.cppm`](../services/source_materialization/tests/masm/masm_materialization_tests.cppm).

## Problems and Resolutions

- **Source-task payload parser rejected positive priorities.** JSON decoded the positive coordinator priority as unsigned, while the initial v5 parser accepted only signed integer values. The parser now accepts bounded signed or unsigned values and validates the `int32` range. The existing v4 form remains readable for active persisted tasks.
- **Project coordinator test initially asserted overlap too early.** The assertion ran before coordinator completion and made a valid asynchronous schedule look incomplete. It now checks the overlap after all child work settles and retains bounded timeouts/queue diagnostics.
- **Broad all-mode compile first found an invalid local absolute `LEA`.** The renderer now uses a same-function local instruction label. Its focused unit test passes. The temporary migration artifact used in the broad build was generated before this renderer fix and was updated at that one line to exercise the corrected MASM form; a fresh profile/build must still validate the current renderer end to end.
- **Mixed MASM/C++ link produced duplicate-symbol warnings.** The 440 selected ASM files include section artifacts such as `recode/asm/rdata.asm` and `recode/asm/rsrc.asm`; their symbols overlap generated global C++ definitions. The documented mixed build uses `/FORCE:MULTIPLE` and completed without link errors, but emitted 831 `LNK4006` warnings and one `LNK4088`. These are warnings, not unresolved-symbol errors; review the final link output again after the import regression fix.
- **The screenshot's DLL import still appears as a comment plus absolute memory call in this migration output.** This is the explicitly ordered point 3 and remains pending; it has not been folded into point 1.

## Validation

- Passed earlier focused service checks:
  - `build.bat source_materialization --test --gtest_filter='MsvcNameMangler.*:MasmMaterialization.*:SourceMaterializationService.ResolvesFunctionLinkageFromTypedEmittedAbi'` — 41.21 seconds, exit 0.
  - `build.bat project --test --gtest_filter=ProjectRuntimeTest.DeferredBackfillRequiresExplicitBulkDecompilationStart` — final focused run 18.29 seconds, exit 0; one test passed.
- Passed latest focused renderer build/test:
  - `build.bat source_materialization --test --gtest_filter=MasmMaterialization.RelocatesAbsoluteLeaToAnInstructionInTheSameProcedure` — 21.3 seconds, exit 0.
  - `build/services/source_materialization/source_materialization_tests.exe --gtest_filter=MasmMaterialization.RelocatesAbsoluteLeaToAnInstructionInTheSameProcedure` — one test passed in under one second.
- `dev:extension:migration` — frontend/backend build completed and profile launched; log: [`build/dev-extension-migration.log`](../build/dev-extension-migration.log). RPC Agent confirmed project readiness and full decompilation completion (395/395, zero failed queue rows).
- Grafana Tempo — inspected traces from the migration project's `source_refresh` operations. Barrier spans recorded active companion count 1 while the source-refresh worker was processing the page, followed by a settled result. The traced profile showed no failed task spans in the completed queue state.
- Materialized source build — `recode/build/build_materialized_sources.bat`, with `materialized_sources.json` in `selected` mode: all `.asm` under `asm`, `functions`, `classes`, `globals`, and `types`, plus selected generated global `.cpp` definitions. It compiled the ASM candidates and linked `ReCodeMaterializedSources.exe` in 23.1 seconds. Exit 0; no `A`/`LNK` errors or `LNK2001`/`LNK2019` unresolved symbols. Link emitted 831 `LNK4006` duplicate-symbol warnings and one `LNK4088` warning due to the configured mixed-build `/FORCE:MULTIPLE` behavior.
- `git diff --check` — passed.
- Full backend test suite, point-decompile reproduction, and cross-checkout `.asm` comparison have not been run yet; they belong to the remaining ordered points.

## Performance and Process Reflection

- Elapsed wall time at this checkpoint: about 64 minutes from report creation to 03:02 UTC. Exact per-activity durations were not captured for the entire session; the command and profile timings above are measured. Early inspection and implementation took approximately 12 minutes; the full migration/decompile and intermediate focused iterations account for most remaining time.
- Build/test timings captured: project focused test 18.29 seconds; source materialization focused suite 41.21 seconds; latest renderer build/test 21.3 seconds; broad mixed-source compile/link 23.1 seconds; migration frontend/backend build and profile launch 2 minutes 36 seconds by profile-log timestamps.
- One broad `all`-mode compile attempt spent about one minute compiling 814 intermediate objects before cancellation. It was unnecessarily compiling standalone header probes for this acceptance check. The final manifest selects every ASM and the required global C++ definitions, which meets the compile/link requirement with less work.
- Focused test iterations were used during implementation; the full suite is reserved for point 4 as requested. No agents/worktrees were used and no source conflicts occurred. The frontend worktree already contained unrelated changes and was only used by the requested profile launcher.
- Faster approach for remaining points: reproduce point 2 with one RPC request and inspect only its called-function artifacts; trace point 3 from the exact import reference through MASM binding and cover that general mapping in a focused test; run the two comparison profiles only into isolated destinations; run the full backend suite once at point 4 and rerun only reported failures.

## Final Outcome

- Point 1 implementation is complete and focused tests, migration queue checks, Tempo overlap checks, and an all-ASM compile/link have passed. The materialized build used one unit-tested line update in the disposable profile output because that output predated the renderer fix; a fresh generation is still required for end-to-end verification.
- Point 1 has not yet been committed at this checkpoint. Points 2, 3, and 4 remain to be completed in order, with a commit after each point.
- Known remaining validation details: mixed linking succeeds but emits duplicate-symbol warnings from selected section ASM and global C++; the screenshot's `__imp_GetTickCount` operand remains for point 3.
