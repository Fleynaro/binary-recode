# Materialization and Source Mapping Investigation

## Task Statement

Create a new paired backend/frontend worktree using the repository's prescribed script. Investigate how code materialization is currently implemented in the materialization service, with particular attention to source mapping. Verify whether generated C++ files are parsed, including whether MASM materialization parses a C++ function signature to generate a mangled assembly symbol and what other parsing occurs. Explain the current data flow and assess whether reparsing generated C++ is necessary or avoidable. Deliver a clear, evidence-based explanation of current behavior and relevant design implications. No implementation change was requested.

## Execution Timeline

- 2026-11-27 23:53:11 UTC: Task started; read the prescribed worktree script and project instructions.
- 2026-11-27 23:53 UTC: Created paired worktrees with `scripts/create_agent_worktree.bat materialization-research`; backend branch is `re/materialization-research`, frontend branch is `re-vscode/materialization-research`.
- 2026-11-27 23:53 UTC: Created this report in the new backend worktree before beginning source investigation.
- 2026-11-27 23:54–23:56 UTC: Traced MASM declaration capture, signature recovery and MSVC mangling; traced function artifact/source-map generation and generated-file scanners. Reviewed service documentation and checked worktree state.
- 2026-11-27 23:56 UTC: Completed investigation. No source implementation changes were made.

## Implementation Details

Investigation-only task; the only added file is this execution report. The worktree pair is `C:/RE/wt/materialization-research/re` and `C:/RE/wt/materialization-research/re-vscode`.

Findings:

- The source-materialization service is an in-process C++23 renderer over bounded core-domain inputs. Runtime owns indexed project queries, artifact persistence/caches, file layout, publication, and MASM capture/orchestration. See [service overview](../services/source_materialization/README.md) and [source service adapter](../runtime/rpc/service/source/README.md).
- MASM generation does read already generated `.cpp` declarations. Runtime finds selected function members via stable `// <recode-function id="…">` markers, captures only the declaration through `{`, then calls `function_signature_for_source(..., prefer_source_signature=true)`. `FunctionSignatureRecovery` uses custom bounded text scanning (name lookup, parenthesis matching, parameter splitting, and indexed type-name resolution), not Clang or a C++ AST. It recovers C linkage and emitted return/parameter spellings into a `FunctionSignature`. The MASM path then calls `MsvcNameMangler::function`, which encodes that structured signature; it does not itself parse C++.
- The reason given in code is real: the analyzed/archive signature can differ from the emitted declaration after ABI/source reconstruction. The MASM caller and callee must use the same recovered signature or a reconstructed receiver (such as explicit `this`) can disappear and symbols fail to link. This explains why text became an input, but not why the generator fails to return that ABI metadata directly.
- There is a second MASM text parse for globals. `MsvcNameMangler::global` accepts the emitted declaration and extracts base type spelling, qualifiers, pointer depth, and array extents, while retaining canonical aggregate-kind metadata. This helps its manually implemented MSVC decoration match the C++ compiler's view of the generated declaration.
- Source mapping is mostly built during generation from decompiler markup, instruction/P-code provenance, and exact emitted bytes. The function artifact builder asks the service for markup, token, and member-access maps, then serializes editable entries and instruction/coverage ranges into the generated-function artifact. `SourceMapEntry` records stable identities, semantic roles, UTF-8 byte ranges, and file generation. This is mapping from source-generation inputs; it is not generated-code AST analysis.
- There is still source-text rescanning around mapping. The C++ source-map builders find marker blocks, declaration/token ranges, and line/column positions. `GeneratedSourceLayoutScanner` scans generated `.h/.cpp` marker blocks to recover member order, declaration presence, and offsets when composing or aligning a standalone artifact with a grouped physical file. It does not parse arbitrary C++ grammar.
- One notable avoidable case is `generated_function_source_map` for `.cpp`: it calls `function_signature_for_source(..., prefer_source_signature=true)` before falling back to the artifact/canonical signature, even when the artifact already holds a structured signature. If parsing succeeds, that source-recovered signature is then used to build declaration/type-token ranges. So the code intentionally trusts reparsed text over the stored value on this path; it is a duplicated source of truth, though not a result that gets discarded. Header mapping already prefers the stored artifact/canonical signature and reparses only as fallback.
- Other source-text processing includes `SourceTextRewriter`'s bounded lexical scans for identifiers, declarations, calls, and type spellings in decompiler output. These are targeted transformations and range finders, not a general C++ parser. Manifest/JSON parsing is ordinary persistence decoding and is not code parsing.

Relevant files: [signature recovery](../services/source_materialization/src/cpp/function_signature_recovery.cppm), [MASM name mangler](../services/source_materialization/src/masm/msvc_name_mangler.cppm), [MASM runtime capture/publication](../runtime/rpc/backend_source_rpc_masm.cppm), [function artifact builder](../runtime/rpc/service/source/function_artifact_builder.cppm), [source-map builder](../services/source_materialization/src/cpp/function_source_map_builder.cppm), [declaration mapper](../services/source_materialization/src/cpp/source_map_builder.cppm), and [generated-layout scanner](../services/source_materialization/src/cpp/generated_source_layout_scanner.cppm).

## Problems and Resolutions

- Initial repository-wide `rg` search was too broad and produced truncated, noisy output. Resolved by narrowing searches to the materialization modules and their runtime call sites.
- One exploratory `rg` invocation named a nonexistent `runtime/rpc/backend_source_rpc.cppm`; the repository's composition declaration is under `runtime/rpc/service/backend_source_rpc.cppm`. Follow-up searches located the relevant methods in the actual source files. No code or environment problem remains.

## Validation

- `& .\scripts\create_agent_worktree.bat materialization-research` — completed successfully; script created both checkout branches and worktrees.
- `git branch --show-current` in the backend worktree — `re/materialization-research`.
- `git status --short` — only this untracked task report is present.
- Reviewed implementations with focused `rg -n` searches and numbered source excerpts, including the source parser, MASM collector/mangler, generated source-map builder, and generated-layout scanner.
- No build or tests were run: this task requested source investigation and explanation, and changed no implementation. There are no test results to claim.
- `Get-PSDrive -Name C` after worktree creation showed approximately 57.67 GB free.

## Performance and Process Reflection

- Total wall-clock duration: approximately 3 minutes 18 seconds (23:53:11–23:56:29 UTC), measured from task start and the final investigation check.
- Worktree creation took approximately 6.5 seconds. Source searches/reads took under 20 seconds of command wall time in total; the remaining time was analysis and report writing. These breakdowns are estimates from command timings and task timestamps.
- Editing: approximately 30 seconds (creating and finalizing this report). Investigation and reasoning: approximately 2 minutes 40 seconds. Build/test time: 0 seconds. Waiting/tool setup: approximately 7 seconds, primarily the worktree checkout.
- Validation commands/tests: the worktree script was run once; no build or test command was run because no code changed and validation was not requested.
- One broad search created unnecessary output; subsequent searches were scoped. One invalid path in an exploratory search was corrected immediately. No parallel agents, worktree conflicts, rebases, or duplicated implementation work occurred.
- A similar investigation would be faster by starting with `runtime/rpc/service/source/README.md`, the source-materialization README, and then tracing only the specific public call sites, avoiding a repository-wide keyword search.

## Final Outcome

The requested paired worktree exists and the current materialization/source-mapping flow has been traced. Yes, current MASM generation reparses the generated C++ declaration to recover exact ABI signature data, and the global mangler also inspects emitted global declarations. These are narrow custom scanners rather than a real C++ parser. Some generated-source scanning is justified for reconciling grouped-file layout and fallback navigation, but using reparsed declarations as ABI/source-map authority is an avoidable source-of-truth round trip: the final C++ declaration renderer should emit or retain structured ABI metadata (and preferably the linker identity) beside the text. Mapping ranges should likewise be retained from the generation pass and translated through explicit composition offsets, rather than rediscovered from text where generation already knows them. The main cost is bounded per selected output/member, not a project-wide scan; the stronger concern is duplicate logic, drift risk, and silent failure on syntax outside the hand-written parser's subset. No follow-up work remains within this investigation task.

