# Cached Struct Field Rendering

## Task Statement

Fix cached High-Pcode re-decompilation so changing a parameter from an opaque pointer to CacheWidget* also renders accesses as item->value and item->mode. Continue using the cached intermediate representation without decoding provider P-Code or rerunning full native analysis. Update the complex integration test to compare both complete C sources and require the structure-member expressions in the cached result. Keep work in services/decompiler and leave runtime unchanged.

## Execution Timeline

- 2026-10-11 08:43:24 UTC — Started in the existing high-pcode-ir-cache worktree.
- 2026-10-11 08:44–08:47 UTC — Traced the cached path, full action sequence, and native parameter typing. Confirmed that the cached graph retained a locked input Varnode plus implied casts produced for the original opaque pointer type.
- 2026-10-11 08:47–08:50 UTC — Added focused native type recovery for cached graphs and instrumented its span. Temporary Varnode and operation dumps showed that pre-existing implied casts stopped the new structure type from reaching memory expressions; removed those diagnostic prints after identifying the cause.
- 2026-10-11 08:50–08:53 UTC — Updated the existing parameter Varnode, stripped only synthesized implied casts, then reran native `typerecovery` and `casts`. Expanded the fixture's structure offsets so both fields render as direct member expressions, and replaced both full-source goldens with the observed output.
- 2026-10-11 08:53–08:55 UTC — Updated API and module documentation, added field and telemetry assertions, and ran the final focused build/test.
- 2026-10-11 08:55–08:57 UTC — Reviewed the final code and report, checked staged and unstaged diffs for whitespace, and completed the execution report.

## Implementation Details

`Decompiler::redecompile_from_high_pcode` now updates both the parameter symbol and the existing locked input Varnode, then removes implied cast operations inserted for the previous render. It runs a dedicated action group containing native type recovery and cast insertion against the retained High-Pcode graph, restores the prior action selection on success or failure, and records the work in `decompiler.high_pcode.type_recovery`. Provider decoding, raw flow, and the full native action pipeline remain skipped. See [decompiler_impl.cppm](../services/decompiler/src/decompiler_impl.cppm#L3144) and the updated contract in [decompiler.cppm](../services/decompiler/src/decompiler.cppm#L1024).

The regression fixture still exercises globals, conditional control flow, a loop, a scripted direct callee, and stores. Its first prototype uses `void *`; its cached prototype uses `CacheWidget *`. The structure places `mode` and `value` at nonzero offsets so the complete second C source contains direct `item->mode`, `item->value`, and `item->value = accumulator;` expressions. Both complete C outputs are compared, field expressions are asserted separately, and provider-read, flow-span, full-action-span, and cached type-recovery telemetry are checked in [decompiler_integration_tests.cppm](../services/decompiler/tests/decompiler_integration_tests.cppm#L2169). The module overview now documents the retyping/cast path in [README.md](../services/decompiler/src/README.md#L32).

## Problems and Resolutions

- The first focused build failed with MSVC C2664 because a `constexpr const char*` group array did not match `ActionDatabase::setGroup(const char**)`. Changed it to a mutable array of pointers to constant strings; the next build compiled.
- Re-running only type inference initially left the memory operations as opaque casts. Updating the input Varnode alone did not solve it. Temporary native graph dumps showed implied `CAST` nodes from the original `void *` render feeding the loads and store. Removing those synthesized casts before type recovery, then rerunning cast insertion with the new structure type, produced the desired member expressions.
- The first successful field recovery emitted `&item->value` and a temporary pointer for the zero-offset member. Moved the fixture's accessed fields to nonzero structure offsets and updated the p-code accesses; the final output renders both direct member expressions and a direct member store.
- Eight focused test runs before the final pass failed for expected intermediate reasons: an initial compile error, then stale full-source goldens while the type path and fixture were being refined. Each failure exposed the next needed change; the final complete golden comparison passes.
- Two diagnostic search attempts failed immediately (<1 second, estimated): PowerShell did not provide the `tail` alias used in one command, and a later `rg` expression had invalid regex grouping. Repeated them with `Select-Object -Last` and a simpler search. One golden patch also failed context verification and was reapplied against the current lines. These tooling errors did not affect source behavior.

## Validation

- Final command: `.\build.bat decompiler --test --gtest_filter=DecompilerFrontend.RedecompilesFromCachedHighPcodeAfterParameterTypeChange`. Duration about 39.8 seconds including one continuation after the command runner's 30-second return. Build succeeded; all 6 CTest entries passed, including the filtered integration case. The focused GoogleTest filter was used because the change is confined to cached type recovery and its fixture; the feature wrapper also runs its supporting native test executables.
- The same focused command was run 9 times total. Durations and outcomes: 7.6 s — compile error C2664; about 35.4 s — compiled, failed old source golden; about 30.4 s — failed old golden after direct input-Varnode update; 24.0 s — failed old golden while printing a temporary Varnode tree; 21.2 s — failed old golden while printing a temporary operation dump; about 32.7 s — failed old golden after cast removal, with member-address output visible; 19.4 s — failed old golden after restructuring the fixture; 16.7 s — failed old golden after moving both fields off the structure base; about 39.6 s — final build and all 6 CTest entries passed.
- `git diff --check` passed. Four nonfatal MSVC C4834 warnings remain at unrelated ignored-result EXPECT_THROW sites in the integration test module.
- No full-project test suite, formatter, or static analysis was run. Runtime files were not modified.

## Performance and Process Reflection

Total wall-clock time was about 13 minutes 51 seconds (08:43:24–08:57:15 UTC). Build/test commands took about 3 minutes 47 seconds combined; investigation took about 4 minutes 30 seconds, edits about 2 minutes 50 seconds, and final review/report work about 2 minutes 44 seconds. The latter three figures are estimates from the turn timeline; command durations are measured from tool results. The 9 focused builds were necessary because source-type propagation, stale casts, and output shape each required a distinct correction. The final build recompiled dependent modules because the public method documentation and frontend module changed. Four commands exceeded the command runner's 30-second initial wait and each completed after one continuation; no repeated polling loop was used. No agents, worktree conflicts, rebases, blocked files, or duplicated edits occurred. A similar change would be faster by inspecting the post-render cast operations before the first implementation attempt, then updating the fixture and exact goldens only after type recovery is confirmed.

## Final Outcome

The cached re-decompilation test now changes the first parameter from `void *` to `CacheWidget *`, reuses the retained High-Pcode without provider decode or the full native pipeline, and asserts direct `item->value` and `item->mode` expressions in the complete second C source. Both full source strings are compared exactly. Focused validation passed. Work stayed within `services/decompiler`; runtime was left unchanged. No known follow-up remains for this request.
