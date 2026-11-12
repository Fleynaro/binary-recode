# Execution Report: Shared Invoke Adapter Header

## Task Statement

Move the repeated `function_pointer_traits` and `recode_materialized_call_detail::invoke` helper out of generated function `.cpp` files into one shared generated header. Preserve the existing call rewrite and generated-source behavior while ensuring the shared helper is included for generated functions. The user authorized implementation after an earlier investigation-only request.

## Execution Timeline

- 2026-11-12 21:55:02 UTC: Began implementation; checked the existing worktree and confirmed the adapter is emitted from the function artifact builder while `types/builtins.h` is included by generated function headers.
- 2026-11-12 21:56 UTC: Moved the adapter into generated `types/builtins.h`, removed the per-function source prefix insertion, and incremented the generated-header renderer version so cached headers are regenerated.
- 2026-11-12 21:57 UTC: Updated the source materialization module README and reviewed the diff and remaining adapter references. No test or build command was run.

## Implementation Details

- [text_builder.cppm](../services/source_materialization/src/text_builder.cppm) now emits `<utility>` and the unchanged calling-convention-aware adapter in the shared `types/builtins.h` prelude. Function declaration headers already include this prelude, and function implementation composition includes its own declaration header.
- [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm) still rewrites mismatched direct-call arities, but no longer builds or prepends adapter text or shifts source-map offsets for that removed prefix.
- [generated_header_manifest.cppm](../runtime/rpc/service/source/generated_header_manifest.cppm) now uses renderer version 14 so a cached generated-header inventory from version 13 is invalidated and regenerated.
- Updated [src/README.md](../services/source_materialization/src/README.md) to document the shared helper's ownership and use.

## Problems and Resolutions

- The helper is now always present in the one generated `types/builtins.h` per project, including projects with no adapted calls. This is a small fixed header cost; it removes approximately 1.8 KiB of duplicated source text from each affected function translation unit. It does not consolidate compiler template instantiations across translation units.
- This approach reuses the established prelude and function-header include chain, so no new generated file identity, include path, publication rule, or header-inventory traversal was introduced. The renderer version bump covers regeneration of preexisting development projects. It moves the roughly sixty-line helper block out of every affected `.cpp` into that one shared header.

## Validation

- `git diff --check`: passed (exit code 0). Git reported that `generated_header_manifest.cppm` will be normalized from LF to CRLF on a future Git write; no whitespace errors were reported.
- `rg` inspection confirmed `recovered_call_arity_adapter_source` is gone and the `function_pointer_traits` definition exists only in `text_builder.cppm`'s shared-header renderer. The rewrite call remains in the artifact builder.
- No builds or tests were run. The user requested implementation but did not request verification; generated-target compileability and focused runtime/compiler coverage therefore remain unverified in this task.
- No project data files or generated project artifacts were changed.

## Performance and Process Reflection

- Wall-clock duration: approximately 3 minutes 6 seconds (2026-11-12 21:55:02–21:58:08 UTC).
- Investigation and edits took about 2 minutes; validation consisted of a diff review, `git diff --check`, and targeted reference searches. No builds, tests, waits, or retries were used.
- The first `apply_patch` attempt to remove the old raw-string helper failed because its hunk was malformed; a corrected focused removal succeeded. One PowerShell inspection command also failed to parse because an inline backtick escaped a quote; it was replaced with simpler independent commands. Both interruptions took under 30 seconds combined.
- A focused build of `source_materialization` and runtime RPC code plus a generated translation-unit compile would provide the fastest meaningful verification if requested; no full-project build is justified for the edit itself.

## Final Outcome

- Completed: generated function implementations now refer to the adapter through their existing function header include chain, while the helper has one physical definition in generated `types/builtins.h`. Direct-call arity rewriting remains intact.
- Existing projects will regenerate generated headers because the manifest renderer version changed from 13 to 14. No data migration or compatibility reader is needed.
- No tests or builds were run, so compilation under the declared target configuration remains a follow-up validation item. The adapter's preexisting ABI-sensitive variadic function-pointer cast was moved without semantic changes.
