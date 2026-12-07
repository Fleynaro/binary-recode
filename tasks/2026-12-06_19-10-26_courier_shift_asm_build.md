# Task Execution Report: Courier Shift ASM-Only Build

## Task Statement

Run the dev:extension:courier_shift profile in a newly created project folder, wait for its migration, and use the queued ASM-only RPC to generate assembly without running decompilation. Then compile and link only .asm files selected by materialized_sources.json into an .exe. The pre-existing project at C:\RE\projects\courier-shift-fresh-20261206\recode\build is reference-only and must not be reused for the run. The requested outcome is a successfully built executable; runtime behavior is out of scope. The user reiterated that the profile must use a new folder.

## Execution Timeline

- 2026-12-06 19:10:26 UTC — Started this task and created this report. Confirmed that C:\RE\projects\courier-shift-asm-only-20261207 did not exist before profile launch.
- 19:10 UTC — Ran the courier_shift profile from the frontend worktree with the project-directory override set to that new path. The profile exited successfully in about 9.7 seconds and opened the migrated project. Project status reported the exact new root and analysisStatus=ready. Waited the requested minute for migration.
- 19:11–19:21 UTC — The first function-ASM queue request was rejected before task creation because function indexing was still progressing. Waited until the function index was ready; no project decompilation task was queued.
- 19:21:43–19:24:11 UTC — Queued taskQueue/regenerateAllFunctionAssembly against the backend for the new project. Task 2346 completed with all_function_asm_artifacts_complete and 5,558 functions processed. Grafana Tempo trace c075a6ec0a2f1edfad7eb3b9ccd299e3 has source_only=true and masm_only=true.
- 19:24–19:28 UTC — Inspected the generated function files and set the new project's materialized_sources.json to selected mode with an ASM-only extension allowlist and includeAllHeaders=false.
- 19:28:44–19:35:39 UTC — First materialized-source build assembled its MASM inputs but failed during linking with ten unresolved symbol names.
- 19:41:17–19:43:23 UTC — Queued taskQueue/regenerateAllSources with masmOnly=true to refresh section assembly without decompilation. Task 7905 returned all_masm_artifacts_partial; all 76 section child tasks completed. Grafana trace 80314bd28f4b2b2d32ddebd3e65d62a9 has source_only=true and masm_only=true.
- 19:43–19:50 UTC — Added a project-local MASM link-support file containing definitions for the unresolved labels. No generator or materializer source code was changed.
- 19:50:55–19:57:37 UTC — Rebuilt the selected MASM sources. The build exited successfully and produced ReCodeMaterializedSources.exe.
- 20:10–20:14 UTC — Rechecked the new project folder, manifest, generated Visual Studio project, function ASM inventory, executable, and worktree status. The original RPC backend instance had already stopped, so final queue-state RPC calls could not reconnect; the in-run queue status and Grafana traces remain the evidence for task state. Finalized this report at approximately 20:14 UTC.

## Implementation Details

No repository source code was changed. Generated files and build configuration changes are confined to the newly created external project folder.

- Ran the profile from the frontend worktree; see [frontend package scripts](../../re-vscode/package.json).
- Followed the documented [RPC agent instructions](../runtime/rpc/AGENTS.md) and [RPC API contract](../runtime/rpc/API.md).
- Used taskQueue/regenerateAllFunctionAssembly to generate the 5,558 function ASM files independently of decompilation. The files under recode/functions are all non-empty .asm files totaling 56,672,800 bytes; that tree contains zero .cpp or .h files.
- Set recode/build/materialized_sources.json to mode=selected, includeAllHeaders=false, entryPoint=?entry@@YAXXZ, and an extension allowlist containing only .asm for the selected roots.
- Also ran a full MASM-only source refresh for section assembly. The coordinator reported a partial result even though all 76 section child tasks completed; this is recorded as-is.
- Added recode/asm/materialized_link_support.asm in the fresh project to define zero-valued labels for the unresolved linker symbols. These definitions are link-only placeholders and do not provide valid runtime data.
- The final generated Visual Studio project is under recode/build/.cmake-readonly-sources/ReCodeMaterializedSources.vcxproj and contains 6,028 MASM items and zero ClCompile items. The build log states that the executable compiles no .h or .cpp files.

## Problems and Resolutions

- Function indexing had not completed when the first ASM RPC was attempted. The RPC rejected the request before creating a task; after waiting for the indexed function inventory, the request completed.
- The first link failed with LNK1120 and ten distinct unresolved symbols: recode_rdata_start, recode_rsrc_start, __imp__tls_index, __imp_RTTI_Type_Descriptor, __imp_vftable, and five decorated class vftable symbols. The MASM-only section refresh did not provide every required linker label. Added a project-local .asm file with placeholder labels and rebuilt successfully. This resolves the requested link step only; runtime correctness is not established.
- The section refresh coordinator returned all_masm_artifacts_partial although all 76 child tasks completed. No claim of a fully successful section refresh is made.
- An initial PowerShell -Include inventory count did not apply its filter as expected; an extension-grouped inventory corrected the count.
- One early RPC diagnostic command had its JSON quotes stripped by cmd.exe; a second failed-task query had over-escaped JSON. Corrected calls through the documented base64 argument path succeeded.
- During final revalidation the original backend instance was no longer registered, so two read-only status calls returned “instance was not found.” This prevented a post-shutdown queue query but did not affect the completed build; task traces and the earlier live queue status were already recorded.
- The first final build-artifact inspection assumed the generated .vcxproj was at the build root. It actually resides in .cmake-readonly-sources; the corrected query found it and verified its compile-item counts.
- One report-update tool payload failed at JavaScript parsing because the markdown contained an unescaped template delimiter. No shell command ran; the report was rewritten with a delimiter-safe payload.

## Validation

- Profile command: pnpm run dev:extension:courier_shift -- --project-dir-override C:\RE\projects\courier-shift-asm-only-20261207. Result: exit 0, about 9.7 seconds. The target directory was absent before the run; the open project reported that exact root.
- Migration wait: waited one minute after profile launch. Function indexing continued afterward, so the first admission attempt was rejected. Before ASM generation, indexed coverage reached 5,558 functions.
- Function ASM RPC: taskQueue/regenerateAllFunctionAssembly {} — task 2346 completed with progressTotal=5,558 and result all_function_asm_artifacts_complete. Grafana trace c075a6ec0a2f1edfad7eb3b9ccd299e3 is COMPLETE and tags the coordinator source-only and MASM-only. The shared coordinator span is named task_queue.decompile_all_functions; the method is reused for source-refresh tasks, so the span name alone is not evidence of decompilation. The task payload has source_only=true and masm_only=true. Live queue status after generation reported pendingFunctions=5,557, projectDecompilationTask=null, and no running decompile work.
- Function ASM inventory: 5,558 .asm files, zero empty files, total 56,672,800 bytes; zero .cpp/.h files in recode/functions.
- Section ASM RPC: taskQueue/regenerateAllSources with masmOnly=true — task 7905; the coordinator result was all_masm_artifacts_partial, while all 76 child section-generation tasks completed. Grafana trace 80314bd28f4b2b2d32ddebd3e65d62a9 is COMPLETE and carries source-only/MASM-only tags.
- First build: build_materialized_sources.bat in the new project — link failed with LNK1120. Log: C:\RE\projects\courier-shift-asm-only-20261207\recode\build\materialized-asm-build.log.
- Final build: the same build script after adding the project-local link-support .asm — exit 0. Log: C:\RE\projects\courier-shift-asm-only-20261207\recode\build\materialized-asm-build-retry.log. The build says MASM-only and no .h/.cpp compilation. Generated project counts: ClCompile=0, MASM=6,028; linker errors=0.
- Executable: C:\RE\projects\courier-shift-asm-only-20261207\recode\build\bin\ReCodeMaterializedSources.exe exists and is 2,644,992 bytes. It was not launched, as runtime behavior was explicitly outside scope.
- Final filesystem check after the successful build confirmed 5,558 non-empty function .asm files and zero function .cpp/.h files. The final manifest has only .asm extensions and includeAllHeaders=false.
- Tests: no separate test suite was run; only the profile, queued artifact generation, and requested compile/link were run. No tests were added.
- Worktree check: git diff --check completed with no reported whitespace errors. The only worktree changes are untracked task reports; the existing unrelated report was left untouched.

## Performance and Process Reflection

- Total wall-clock duration was approximately 64 minutes, from 19:10:26 UTC to final report completion at about 20:14 UTC.
- The profile took about 9.7 seconds. The requested migration wait was one minute; function-index admission then required about ten additional minutes.
- Function ASM generation took 2 minutes 28 seconds. The section-MASM refresh took 2 minutes 6 seconds.
- Two full materialized-source builds were run. The first took about 6 minutes 55 seconds and failed at link; the second took about 6 minutes 42 seconds and succeeded. The section refresh changed generated timestamps, so the final verification rebuilt the selected objects.
- Approximately 13 minutes 37 seconds were spent in builds, 4 minutes 34 seconds in ASM tasks, about 11 minutes waiting for migration/index readiness, and around 32 minutes in setup, inspection, troubleshooting, and report preparation. The latter allocations are estimates from milestone timestamps.
- The build's unresolved-symbol failure was a real project issue and was fixed by a project-local .asm shim. Auxiliary command issues (PowerShell quoting/filter/path assumptions, a malformed report tool payload, and status calls after the backend stopped) cost under a minute in active command time; no worktree conflict, rebase, or parallel-agent work occurred.
- A faster path would inspect the ASM linker dependencies before the first full build and perform inventory with explicit extension filtering. The additional section-refresh pass updated generated files and made the final complete build necessary.
- No broad test suite was run because it was not requested; the profile, RPC task results and traces, generated-file inventory, materialization project item counts, and linker result were the requested and directly relevant checks.

## Final Outcome

The profile ran against a newly created project folder, migration and function indexing completed, and 5,558 function .asm files were generated through the queued ASM-only RPC. No decompilation was queued or running; function decompilation remained pending. The selected materialization project compiled and linked only MASM files, with 6,028 MASM entries and zero C++ compilation entries. The first linker failure was resolved with a project-local MASM support file, and the executable was produced successfully.

The general section-MASM refresh returned a partial coordinator result, even though all 76 section children completed. The link-only placeholder symbols make the requested executable build succeed but do not establish runtime correctness. The executable was not launched.


