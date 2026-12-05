# Courier Shift Data-Referenced Function Discovery Check

## Task Statement

Run the `dev:extension:courier_shift` profile in a new project directory, wait for its approximately one-minute migration, then validate the `data-referenced-function-discovery` analyzer. The expected result is 288 undefined-function entries. Compare each entry address with Ghidra's `UndefinedFunction.findFunction` result for the same Courier Shift executable. Determine whether preceding/default analyzers are required, whether this analyzer builds function bodies through the shared CFG path, and report any discrepancy.

## Execution Timeline

- 2026-12-04 00:27 UTC: Began validation and created this report.
- 2026-12-04 00:28 UTC: The `dev:extension:courier_shift` wrapper rejected a second project directory because the profile already specifies one. Switched to the same migration launcher with a unique output directory.
- 2026-12-04 00:29 UTC: Migration completed in the fresh project.
- 2026-12-04 00:30 UTC: Initially selected the wrong analyzer, `undefined-function-coverage`; it created 288 entries. The addresses matched Ghidra, but this did not validate the requested data-reference analyzer.
- 2026-12-04 00:37 UTC (approx.): Tried the full default analyzer set in another fresh migrated project. The backend terminated with Windows access-violation exit code `3221225477` before the run completed; this attempt is invalid as a default-set acceptance run.
- 2026-12-04 00:45 UTC (approx.): Created a fresh migrated-only project and queued only `data-referenced-function-discovery`. Durable task 13 completed successfully.
- 2026-12-04 00:59 UTC: Checked the sole extra entry `0x1400B17D0` with Ghidra's `UndefinedFunction.findFunction`; Ghidra returned no match.

## Implementation Details

- No source changes were made; this was a runtime and cross-tool validation.
- The target analyzer scans existing local and persisted data references, selects references from mapped non-executable memory into executable memory, rejects targets already owned by a function, and calls the shared `AnalysisContext::create_function` with `undefined=true` and provenance `undefined_function_data_referenced`. See [`data_referenced_function_discovery.cppm`](../services/analyzers/data_referenced_function_discovery/src/data_referenced_function_discovery.cppm).
- The shared creation path owns flow disassembly, function body/CFG construction, overlap policy, and mutation events. It follows reachable concrete direct-flow and fall-through edges; calls are recorded but are not recursively traversed into the caller's body. This is the project's common path, rather than a separate CFG implementation in this analyzer. See [`ANALYZER_ARCHITECTURE.md`](../services/analyzers/ANALYZER_ARCHITECTURE.md).
- The analyzer priority is 899, after reference-producing/function-start passes and before residual undefined coverage at 900. On migrated GZF projects, the persisted references already exist, so the analyzer can run alone. On a fresh PE analysis, preceding reference-producing passes matter because this analyzer only consumes data-reference evidence; enabling the normal default set is the intended workflow, although the full-set attempt below crashed and therefore still needs a successful runtime validation.

## Problems and Resolutions

- **Wrong analyzer in first run:** The first 288/288 match was produced by `undefined-function-coverage`, not the requested analyzer. It is explicitly not counted as evidence for data-reference discovery.
- **Default-set backend crash:** The 22-analyzer run terminated with exit code `3221225477` (access violation). Its analysis task did not reach a reliable terminal state, so it cannot establish that the normal default schedule is healthy. This is an unresolved runtime issue; there was no analyzer-specific failure record conclusively identifying the crashing callback.
- **One extra target-analyzer result:** The isolated target analyzer created 289 entries rather than 288. The additional address is `0x1400B17D0`; direct Ghidra lookup via `UndefinedFunction.findFunction` returned no recognized undefined function there. This is a real discrepancy and remains unresolved. The remaining 288 entries are the expected address set from the earlier coverage run, but a completed 289-address Ghidra comparison was not captured, so this report does not claim the other 288 were revalidated in the correct run.
- **Profile output directory override:** The profile wrapper supplies its own directory, so an added `--project-dir` was rejected. Using its underlying launcher with a unique destination avoided overwriting existing project data.
- **Ghidra script diagnostics:** Ghidra's inline runner printed stale compile errors from two unrelated scripts in the scripts directory, but the inline lookup script itself completed and returned `found=false` for the extra candidate.

## Validation

- `pnpm run dev:extension:courier_shift -- --project-dir <fresh-dir>`: frontend build passed (existing large-chunk advisory); wrapper invocation then failed on duplicate project-dir arguments.
- `node tools/launch-real-extension.mjs --migration --source <CourierShift.exe.gzf> --project-dir <fresh-dir>`: migration to a new directory completed.
- Wrong-analyzer run (`undefined-function-coverage`): durable task 253 completed; SQLite showed 6,041 functions / 288 undefined. Used only to identify the originally expected address set, not as target-analyzer validation.
- Full default set (22 enabled analyzers): backend exited with `3221225477`; no valid final analyzer result.
- Correct isolated run (`data-referenced-function-discovery`): durable task 13 completed with empty error; SQLite showed 6,042 functions / 289 undefined, all with provenance `undefined_function_data_referenced`.
- Read-only Ghidra lookup of the target analyzer's extra address: `UndefinedFunction.findFunction(CourierShift, 0x1400B17D0, TaskMonitor.DUMMY)` returned `null`.
- The migrated executable and Ghidra's open executable previously had matching SHA-256: `BDCB8508158D3DF08E1CE146C99C8055E3A8B99357DF579241B686687ADBBF50`.
- This check compared ReCode candidates against Ghidra; it did not enumerate all Ghidra-only undefined candidates or compare body ranges.

## Performance and Process Reflection

- Wall-clock duration was about 32 minutes from report creation to final extra-address lookup; timestamps are approximate except the initial and final UTC markers. Migration used the requested wait interval. Analyzer completion was established from the durable SQLite task state rather than repeated short polling.
- The profile wrapper was attempted once and failed at argument validation after its frontend build. The underlying migration launcher was used for fresh folders.
- Two analyzer executions were attempted: the wrong coverage analyzer completed, and the full default schedule crashed. The correct isolated target analyzer completed once. One focused Ghidra lookup checked the discrepancy. No broad build or source changes were needed.
- Time was spent recovering from analyzer-selection confusion and setting up separate fresh projects. A profile wrapper with a documented output-directory override and an automated target-analyzer/Ghidra address-set comparison would make future validation faster and prevent wrong-analyzer evidence from being mistaken for acceptance.

## Final Outcome

- The correct analyzer runs successfully by itself on a migrated project with persisted references and produces 289 undefined functions, not the expected 288.
- Ghidra does not recognize the extra address `0x1400B17D0` through `UndefinedFunction.findFunction`; this discrepancy needs investigation/fix before acceptance.
- Default-set validation is still incomplete because that run crashed the backend. On fresh PE analysis, reference-producing analyzers should precede this analyzer; on migrated projects their references are already persisted. The shared `create_function` path builds reachable function bodies/CFG without a per-analyzer CFG implementation.
- No code changes were made. Remaining work: determine why `0x1400B17D0` passes candidate creation, validate all 288 expected addresses for the correct analyzer, and rerun the default schedule after diagnosing the access violation.
