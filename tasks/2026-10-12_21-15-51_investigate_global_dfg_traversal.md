# Investigate Fast Global DFG Traversal

## Task Statement

Determine whether the Global DFG service can support interactive, fast forward and backward graph traversal from a value or operation in a named function, including operation inputs and outputs and interprocedural movement into callees and back through their entry and return values. Explain what the current implementation already supports, what prevents fast traversal, and what API or indexing work would be needed.

## Execution Timeline

- 2026-10-12 21:15:51 UTC — Started repository inspection and created this execution report.
- 2026-10-12 21:15:51–21:16:40 UTC — Inspected traversal contracts, local SSA/use indexes, call-boundary expansion, and call-context return matching.
- 2026-10-12 21:16:40–21:17:01 UTC — Checked call/return, stack/global input, and memory-slice tests; recorded current support and the distinction between transitive slices and one-hop stepping.

## Implementation Details

- No implementation was changed. The public API already provides bounded [`backward_slice`](../core/contracts/global_dfg.cppm#L911) and [`forward_slice`](../core/contracts/global_dfg.cppm#L918), starting from a function-qualified operation or value reference ([origin contract](../core/contracts/global_dfg.cppm#L590)).
- Local traversal is supported by ordered operation inputs/outputs and a reverse use list on each value ([value and use records](../core/contracts/global_dfg.cppm#L218), [operation records](../core/contracts/global_dfg.cppm#L262)). Stable IDs are local to an immutable function revision, so cross-function identity includes the function and graph version.
- The slice engine is a bounded worklist. It follows inputs/definitions backward, uses/outputs forward, PHI edge identities, local memory relations, and indexed call links; it retains typed edge kinds, guards, certainty, and incomplete reasons ([slice engine](../services/global_dfg/src/global_dfg_service.cppm#L4060)).
- Interprocedural register/storage entry reads are resolved at each call site using `resolve_call_input_locked`. Caller context is retained so a callee entry can map back to the matching caller, and callee exit storage can map to the corresponding caller `call_effect` value ([entry binding](../services/global_dfg/src/global_dfg_service.cppm#L4253), [return mapping](../services/global_dfg/src/global_dfg_service.cppm#L4535)). The reverse caller index is maintained by the service ([index rebuild](../services/global_dfg/src/global_dfg_service.cppm#L1988)).
- Existing tests cover caller-to-callee input traversal, multiple caller contexts, and callee-output-to-caller-continuation traversal ([tests](../services/global_dfg/tests/global_dfg_tests.cppm#L1511), [context test](../services/global_dfg/tests/global_dfg_tests.cppm#L1558), [return test](../services/global_dfg/tests/global_dfg_tests.cppm#L1621)).
- Stack/global memory inputs have a separate demand-driven `resolve_call_input` path with focused tests ([stack query](../services/global_dfg/tests/global_dfg_tests.cppm#L2582), [global query](../services/global_dfg/tests/global_dfg_tests.cppm#L2663)). The slice's call-entry expansion is driven by `local_input_reads`, which are collected from sparse machine-storage SSA origins ([builder](../services/global_dfg/src/global_dfg_builder.cppm#L1225)); raw LOAD contents are represented through a distinct memory resolver. Therefore a consumer should not assume that a caller STORE to a stack/global address is already a typed cross-function slice edge into a callee LOAD.
- `forward_slice`/`backward_slice` return a complete bounded transitive result, not a resumable one-hop cursor. An interactive “next edge” UI can traverse the returned typed edges locally; truly lazy one-hop expansion would need a step API or opaque continuation token that preserves graph/target revisions, call context, guards, and budgets.

## Problems and Resolutions

- One source-search command named `global_dfg_graph_builder.cppm`, which does not exist; `rg --files services/global_dfg/src` identified the actual file as `global_dfg_builder.cppm`, and the focused inspection then succeeded. This was an investigation-path typo, not a repository or build failure.
- The term “traversal” can mean either a transitive slice or a one-neighbor UI step. The implementation supports the former today; this report distinguishes it from the latter and also separates storage entry bindings from raw memory-content bindings.

## Validation

- Read-only inspection of the contracts, service traversal implementation, graph builder, and focused unit tests completed with `rg` and PowerShell `Get-Content`.
- Confirmed tests exercise caller-to-callee storage inputs, multi-caller context retention, matched call-effect returns, local memory STORE-to-LOAD traversal, stack call-input resolution, and global-memory call-input resolution.
- No build or tests were run because this was an explanation/investigation task and no code changed. Existing tests were inspected, not rerun.
- No diff validation was applicable to source files; only this task report was created for the investigation.

## Performance and Process Reflection

- Start timestamp: 2026-10-12 21:15:51 UTC; final report timestamp: 2026-10-12 21:17:01 UTC; total elapsed wall time: about 70 seconds.
- Investigation took about 49 seconds; report writing took about 21 seconds. No code editing, build, test, formatting, or static-analysis time was needed.
- Each successful source-inspection command batch completed in under one second and was run once. One under-one-second search used a guessed filename and was corrected after listing the module files. There were no setup delays, waits, parallel-worktree conflicts, or duplicated edits.
- A focused source/test inspection was appropriate; a build would not validate a behavioral change because none was made. If implementing one-hop traversal later, add a focused test that checks one returned frontier and its opaque continuation state, alongside the existing transitive-slice tests.

## Final Outcome

- Confirmed that the service already supports bounded forward and backward interprocedural slices through machine-storage call inputs and matching call-effect return states.
- Confirmed the current APIs compute transitive slices rather than exposing resumable one-hop navigation. Also identified that raw stack/global LOAD contents are currently queried across a call boundary through `resolve_call_input`, but are not proven to be automatically wired as cross-function `memory_content` edges in the slice API.
- No behavior changed. Remaining design work, if requested, is to decide whether to add a one-hop continuation API and whether the slice should synthesize explicit cross-function memory-content argument edges.

