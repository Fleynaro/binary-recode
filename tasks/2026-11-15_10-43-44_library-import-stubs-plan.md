# Execution Report: Typed Library Import Calls Plan

## Task Statement

Prepare a detailed, reasoned implementation plan in English Markdown for improving library-call materialization in ReCode's dev:extension:migration profile. The current generated C++ calls imports through dynamically typed placeholders such as ::recode_materialized_import_detail::function(__imp_WriteFile)(...), while Ghidra emits a direct typed call such as WriteFile(local_70, local_48, uVar11, local_c0, (LPOVERLAPPED)0x0). The desired result is readable, compilable recovered C++ with migrated prototypes.

Investigate how Ghidra stores library function signatures, whether GZF archives contain them and can be migrated, or whether a separate source is needed. Inspect the current ReCode migration and its existing WriteFile import through rpc-agent.bat to determine what is already migrated. Plan per-library headers under recode/types, with one header per DLL (for example kernel32.h), and prefer a suitable header or detailed type source supplied by Ghidra if one exists. Plan inline stubs that throw when no real implementation is available, while keeping a clear future path to the corresponding platform SDK headers such as WinAPI. Include headers where imported calls are emitted.

The user supplied three screenshots. The first two show ReCode's Global Search result for __imp_WriteFile, its materialized global declaration as a void pointer, and generated code that calls it through the generic recode_materialized_import_detail adapter. The third shows Ghidra resolving the call to KERNEL32.DLL::WriteFile and emitting a direct five-argument WriteFile call.

Constraints: use repository files, command-line tools, APIs, and dedicated integrations; do not use Computer Use or UI/browser automation. Ghidra MCP is permitted for read-only investigation. Do not implement the feature; deliver the plan document and this report.

## Execution Timeline

- 2026-11-15 10:43:44 UTC — Started the task and created this report before substantive investigation.
- 2026-11-15, approximately 10:45 UTC — Located the GZF migrator, RPC agent, local GZF fixture, and an existing report about generated migration headers. Read the RPC-agent instructions and API reference.
- 2026-11-15, approximately 10:47 UTC — Discovered two live RPC instances, selected the migration project by its workspace metadata, and queried its WriteFile import and function prototype. The user clarified that headers must be separate per library and that Ghidra-provided sources should be preferred when suitable.
- 2026-11-15, approximately 10:52 UTC — Queried the open Ghidra program, import list, external locations, function signature metadata, and decompilation; inspected GZF serialization and the source materialization rewrite path.
- 2026-11-15 11:00:34 UTC — Wrote the English implementation plan.
- 2026-11-15 11:03:55 UTC — Reviewed the plan as UTF-8, checked all repository links, and confirmed only the plan and report are untracked.

## Implementation Details

- Created [typed-library-import-calls-plan.md](2026-11-15_10-43-44_typed-library-import-calls-plan.md) with Ghidra/GZF findings, current ReCode RPC evidence, the identity-linking gap, per-library header and stub design, incremental generation guidance, and compile/navigation acceptance criteria.
- Confirmed the source call rewrite currently lives in [source_text_rewriter.cppm](../services/source_materialization/src/source_text_rewriter.cppm), its shared generic helper is emitted by [text_builder.cppm](../services/source_materialization/src/text_builder.cppm), and the focused rewrite test currently asserts generic function-pointer output in [source_text_rewriter_tests.cppm](../services/source_materialization/tests/source_text_rewriter_tests.cppm).
- Confirmed the GZF extractor already normalizes Function Data, Function Parameters, type definitions, and calling conventions in [gzf_entity_extractor.cppm](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm). The current native decompiler also has a limited WriteFile prototype fallback in [decompiler_service.cppm](../services/decompiler/decompiler_service.cppm).
- No product source code, tests, or generated project files were changed.

## Problems and Resolutions

- One combined PowerShell inspection command was rejected before execution because its nested quoting was malformed for the command runner. It took effectively 0 seconds. Split the reads into simpler independent commands; no data was changed.
- The Ghidra name-pattern function search did not return the external WriteFile entry. Read-only external/import listing APIs exposed the import instead. An initial get_external_location call paired an external-space address with a DLL argument and returned “not found”; list_external_locations supplied the corresponding RAM address/library pair, while get_function_signature on EXTERNAL:00000035 confirmed five parameters and Ghidra decompilation showed the direct call.
- function/get and global/get both reject the import search identity Symbols:3565. This is a useful finding rather than an unresolved investigation failure: the migration RPC exposes the import symbol separately from the callable function record. function/get on FUN_5000000000000035 returned the full WriteFile prototype, while global/get on the IAT slot Symbols:1621 returned a pointer-to-void type. The plan identifies this binding as the central implementation gap.

## Validation

- Ran cmd /c runtime\rpc\rpc-agent.bat discover once. It took 10 seconds to return two live backend instances; one follow-up session read completed immediately. workspace/load was called once against each candidate (about 0.7 seconds per call) and identified the migration project.
- Queried search/global for WriteFile and __imp_WriteFile, function/get for the migrated WriteFile function, global/get for the IAT slot, and type/get for its type. RPC calls took approximately 0.6–0.8 seconds each. The imported function has BOOL return, five named typed parameters, and __stdcall; the IAT slot is a void pointer.
- Used Ghidra MCP read-only calls to list the open program, list imports and external locations, inspect the external function signature, and decompile the sample function. The decompiler output contains direct WriteFile calls; the external-location list associates WriteFile with KERNEL32.DLL.
- Inspected Ghidra source relative to GHIDRA_SOURCE_DIR, including GzfExporter.java, FunctionDB.java, FunctionAdapter.java, ExternalLocationDB.java, and ExternalManagerDB.java. Listed the installed Win32 typeinfo files: windows_vs12_32.gdt and windows_vs12_64.gdt were present, and no winapi.h was present in that directory. The internal FunctionDefinition coverage of those archives was not exhaustively inspected and is recorded as an open verification step in the plan.
- Searched the relevant ReCode GZF, source-materialization, and decompiler code paths and reviewed the final files and git status. The final status contains only the new plan and execution report.
- No tests or builds were run. This task delivers an investigation and plan only; no implementation was requested. The frontend migration profile was not launched because no frontend code changed.

## Performance and Process Reflection

- Total wall-clock duration: about 20 minutes, from 10:43:44 UTC through the final validation at 11:03:55 UTC.
- Estimated time distribution: about 14 minutes investigating repository, RPC, and Ghidra evidence; about 6 minutes writing and reviewing the plan and report; 0 minutes building or testing. Estimates are based on recorded milestones and command durations, not instrumentation of individual reasoning/editing intervals.
- Validation commands were run once per distinct inspection. Most local searches and file reads completed in under 1 second. RPC discovery was the only deliberate wait, taking 10 seconds; subsequent RPC queries completed in under 1 second each. The rejected command took 0 seconds and was replaced with simpler calls.
- No agents, parallel worktrees, rebases, or file conflicts were involved. Independent repository/Ghidra/RPC reads were batched where practical.
- A similar investigation could be faster if the RPC API exposed a bounded import-detail query that returned library, IAT symbol, external function ID, and canonical prototype together. For this task, the split queries still provided the needed evidence without changing project state.

## Final Outcome

- Delivered a detailed English plan at [typed-library-import-calls-plan.md](2026-11-15_10-43-44_typed-library-import-calls-plan.md).
- The plan addresses the user's per-library header requirement, the Ghidra/GZF sources, the already-migrated WriteFile prototype, the missing link to the generic IAT call rewrite, throwing compile-time stubs, future SDK selection, and compile/source-navigation validation.
- Intentionally omitted implementation, test changes, and frontend launch because the requested deliverable was the plan. Remaining investigation for implementation: verify the imported library association in the GZF external-manager records and inventory whether Ghidra's Windows GDT contains a broader function-definition catalog.
