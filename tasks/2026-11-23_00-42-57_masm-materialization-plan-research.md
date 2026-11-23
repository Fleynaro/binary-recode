# MASM Materialization Planning Research

## Task Statement

Investigate how to integrate MASM materialization alongside the existing C++ materialization of decompiled code, then write a detailed implementation plan in English Markdown. The plan must explain how to generate one non-editable, independently compilable `.asm` companion for each generated `.cpp` file, defaulting on for `.cpp` outputs and off for `.h` outputs. The assembly should cover the original machine instructions for every function using its function body ranges, emit relevant initialized global definitions, resolve function/global/jump references through the existing database, replace addresses with project symbol names and local labels, and use C++-compatible name mangling without `extern "C"`. MASM output must avoid `INCLUDE`, declare external dependencies with `EXTERN`, and remain synchronized whenever its paired `.cpp` is regenerated, including after renames. The plan must account for the existing `services/source_materialization/src/cpp` service, a proposed `services/source_materialization/src/masm` service, reusable contracts/domain logic, a MASM-specific reference resolver, omission of type materialization for now, compilation into a working `.exe`, database/request performance limits, required documentation/testing, and material risks or open design decisions. The user's main objective is to compile recovered artifacts into a behaviorally useful executable by falling back to original machine code when decompiled C++ is incomplete, uncompilable, or behaviorally inaccurate.

## Execution Timeline

- 2026-11-23 00:42:57 UTC — Created this report before investigation and scanned repository guidance and candidate source-materialization, listing, reference, contract, and planning files.
- 2026-11-23 00:43–00:51 UTC — Read the source-materialization service, C++ contracts/domain values, function/instruction/reference models, SQLite listing/reference queries, runtime source refresh/publication, and the read-only generated-source build files. Confirmed the current service modules are directly under `src/`, current per-file C++ materialization limits are 64 MiB, and listing range pages are bounded to 512 instructions.
- 2026-11-23 00:51–00:54 UTC — Checked Microsoft Learn references for MASM x64, decorated C++ names, `EXTERN`, `ALIAS`, and x64 `PROC FRAME`/unwind metadata. Used those to frame the toolchain and ABI proof gate.
- 2026-11-23 00:54–00:58 UTC — Wrote [`todo/masm-materialization-plan.md`](../todo/masm-materialization-plan.md), including service boundaries, instruction/reference lowering, globals, settings/freshness, build fallback, scale/resource budgets, phased implementation, tests, and risks. Refined the build policy to default to C++ and retry MASM only for a confirmed compile failure in that exact `.cpp`; inaccurate but compilable C++ requires explicit selection or behavior evidence.
- 2026-11-23 01:01:20 UTC — Checked all local Markdown link occurrences and trailing whitespace. Both requested deliverables are present in the current worktree.

## Implementation Details

- Created [`todo/masm-materialization-plan.md`](../todo/masm-materialization-plan.md), a 259-line English implementation plan grounded in existing ReCode contracts and build paths.
- The plan separates assembly generation from build selection, proposes `generate_masm=true` for `.cpp` and `false` for `.h`, and makes each `.asm` a read-only, same-file companion.
- It recommends a database-free MASM service under `services/source_materialization/src/masm`, moving current renderer modules under `src/cpp`, reusing typed instruction/reference/global-byte values, and keeping symbol resolution MASM-specific.
- It specifies a per-file `auto` build policy: compile C++ first, use the current MASM companion only after a failure attributable to that exact `.cpp`, and allow explicit MASM selection when C++ compiles but is behaviorally inaccurate.
- It identifies the ABI/mangling, relocations, x64 unwind metadata, full `.exe` link/runtime, header failures, and generated disk footprint as proof gates or limitations rather than assuming MASM text implies a working executable.
- No production source, project schema, or test code was changed.

## Problems and Resolutions

- The initial combined PowerShell scan returned exit code 1 despite printing matching files (about 0.7 seconds). The likely cause was early pipeline termination at `Select-Object -First 200`; the exact shell cause was not established. Follow-up targeted reads succeeded.
- One filename-filter search returned exit code 1 with no output because its path filter did not match the Windows-formatted `rg --files` results. Explicit file paths and narrower symbol searches established the needed locations; no source files were affected.
- A broad symbol search produced excessive output and was truncated. Replaced it with reads of the specific service, contract, and storage modules; this kept the findings grounded without another broad scan.
- One `apply_patch` edit failed because its long context did not match the plan text. Read the exact section, narrowed the patch context, and applied the intended build-policy updates. No partial edit resulted from the failed attempt.

## Validation

- Initial repository scan: `Get-Location; rg --files -g "AGENTS.md" -g "*materializ*" -g "*listing*" -g "*reference*" -g "*source*" -g "*.md" | Select-Object -First 200` — matching files printed; exit code 1 in 0.7 seconds. See the issue above.
- Final documentation check: PowerShell parsed the plan's Markdown links, checked all 40 local link occurrences with `Test-Path`, and scanned every line for trailing spaces/tabs — 259 lines, 0 missing local targets, 0 trailing-whitespace lines, exit code 0 (the final two check invocations took about 1 second combined).
- Toolchain research: Microsoft Learn pages for [decorated names](https://learn.microsoft.com/en-us/cpp/build/reference/decorated-names?view=msvc-170), [MASM x64](https://learn.microsoft.com/en-us/cpp/assembler/masm/masm-for-x64-ml64-exe?view=msvc-170), [`EXTERN`](https://learn.microsoft.com/en-us/cpp/assembler/masm/extern-masm?view=msvc-170), [`ALIAS`](https://learn.microsoft.com/en-us/cpp/assembler/masm/alias-masm?view=msvc-170), and [`PROC`](https://learn.microsoft.com/en-us/cpp/assembler/masm/proc?view=vs-2019) were consulted. The exact MASM syntax for arbitrary decorated symbols remains a proposed Phase 0 proof, not an implementation claim.
- Builds/tests: none run. This request produced a plan only; the report records the focused validation required for implementation instead of running unrelated project tests.

## Performance and Process Reflection

- Total wall-clock duration: approximately 18 minutes 23 seconds, from 00:42:57 to 01:01:20 UTC.
- Time breakdown (estimates based on the milestone timestamps): about 10 minutes 30 seconds investigating repository structure/contracts and Microsoft toolchain docs, about 6 minutes 49 seconds drafting and revising the plan/report, and about 1 minute 4 seconds checking local references and whitespace. Tool-output wait time was only a few seconds in aggregate; no long-running command or polling loop was used.
- Builds/tests: 0 builds and 0 tests, each run 0 times; no test/build duration applies. This was intentionally documentation-only.
- Focused validation: one final 259-line whitespace scan and one check across 40 local Markdown link occurrences; no broad test or build was appropriate.
- Retries/tooling overhead: one initial scan with a nonzero pipeline exit despite useful output (0.7 seconds), one unmatched path-filter search (under 1 second), one broad search truncated and narrowed, and one failed patch-context attempt (under 1 second, estimated). Total elapsed time lost to these retries/setup is estimated under 1 minute.
- Parallel agents/worktrees/conflicts: none. All files were created in the current worktree; no existing file was overwritten.
- A similar investigation would be faster by starting with the small set of named materialization/query/runtime files, then checking only Microsoft ABI and MASM boundary documentation. The broad initial `rg` search was wider than needed.

## Final Outcome

- Completed. The detailed English plan is available at [`todo/masm-materialization-plan.md`](../todo/masm-materialization-plan.md). It includes repository-specific extension points, a staged ABI/toolchain proof, incremental generation and invalidation, per-file compile-error fallback, working-`.exe` validation gates, and explicit limitations. No code implementation or build/test execution was requested or performed. The most important remaining design gate is proving that the configured MASM toolchain can publish/reference the exact current C++ decorated symbols and required relocations/unwind metadata for the first supported target profile.
