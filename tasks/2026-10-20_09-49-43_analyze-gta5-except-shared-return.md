# GTA5 Analysis with the New Analyzer Port

## Task Statement

Run the dedicated `services/analyzers_new` CLI in the intended analyzer worktree against the user-supplied GTA5 executable. Enable every analyzer registration supported by that port except Shared Return Calls, run the analysis to completion, and report the number of recognized strings and functions. Retain the native analysis artifacts and use the CLI's OpenTelemetry output for progress and error evidence.

## Execution Timeline

- 2026-10-20 09:49:43 UTC - Task began. An initial attempt mistakenly used another checkout and the legacy analyzer CLI. It was interrupted after the user corrected the worktree; its partial output is discarded.
- 2026-10-20 09:56 UTC - Switched to the intended analyzer worktree, confirmed the `analyzers_new` CLI contract, input presence, and configured x86-64 SLA.
- 2026-10-20 09:58 UTC - First `build.bat analyzers_new` failed because `FunctionManager.cppm` contained duplicate declarations for `getExternalFunctions` and `createExternalFunction`. Removed only the redundant signatures; the next build passed.
- 2026-10-20 10:00 UTC - First native CLI attempt remained in `InMemoryProgram::seedPeLoaderReferences` before writing initial inventory. A read-only debugger stack showed repeated whole-table symbol scans. The run was stopped after more than ten minutes without output artifacts.
- 2026-10-20 10:15 UTC - Added an insertion-ordered address index to `InMemorySymbolTable` so address-local symbol lookups and dynamic-symbol replacement do not scan every program symbol. This preserves the global insertion-order list for range queries.
- 2026-10-20 10:16 UTC - Focused rebuild passed. A fresh CLI run reached the analysis phase in about 13 seconds and began `Disassemble Entry Points`.
- 2026-10-20 10:20 UTC - Run remained active. Telemetry confirmed 170,631 PE loader references, 170,548 associated symbols, and no loader reference failures.
- 2026-10-20 10:26 UTC - The full run completed several analyzer callbacks, then crashed with Windows code `0xC0000409` during x86 constant propagation. The minidump stack ends in `BigInteger::allocate`/OpenSSL `BN_new` while `VarnodeContext::getValue` is called by `X86Analyzer::flowConstants`; memory exhaustion is the likely cause. Retry with one constant-propagation worker is pending.

## Implementation Details

- This is primarily a run task. The only source change is the address-local symbol index in [`InMemoryFunctions.cppm`](../services/analyzers_new/shared/runtime/InMemoryFunctions.cppm), needed to make GTA5 loader seeding tractable. The global symbol vector remains the stable source for address-range/type iteration.
- The CLI and run/export behavior are documented in [`tests/cli/README.md`](../services/analyzers_new/tests/cli/README.md) and implemented in [`analyzer_cli.cpp`](../services/analyzers_new/tests/cli/analyzer_cli.cpp).
- The run configuration enables all supported profile keys with `shared_return_calls` explicitly disabled. The x86 constant-reference analyzer uses the port's `x86_constant_reference` registration key.
- Native output is written under the ignored `build/analyzers_new/` tree. Telemetry uses service identity `recode-analyzers-new-gta5` and bounded fixture/profile/implementation resource attributes.

## Problems and Resolutions

- The first attempt used the wrong checkout and legacy CLI; it was stopped and its partial result discarded.
- Initial build exposed duplicate `FunctionManager` declarations. Removed the second identical declaration of each API while preserving one declaration and its implementation.
- The first correct CLI attempt exposed a startup cost: each of roughly 170,000 loader references queried primary symbols by scanning the entire symbol vector. The stack sampled in `InMemoryProgram::seedPeLoaderReferences` and `InMemorySymbolTable::getSymbols`. Added a per-address bucket index while preserving insertion order and primary-symbol behavior. The initial attempt was stopped without usable output.
- The second run reached analysis and completed several callbacks, including `Disassemble Entry Points`, `Subroutine References`, `Call-Fixup Installer`, and `Function Start Search`. It then crashed during x86 constant propagation with `0xC0000409`. The saved minidump shows `BN_new` allocation inside symbolic propagation; memory exhaustion is the likely cause, not a proven diagnosis. The CLI did not write a final inventory.
- The CLI emitted one OpenTelemetry SDK error warning, while correlated PE loader logs and spans were successfully visible in Grafana. The source of that warning remains unverified.

## Validation

- `build.bat analyzers_new` - first run failed in about 30 seconds on duplicate declarations.
- `build.bat analyzers_new` - second run passed after the duplicate declaration cleanup; approximately 60 seconds including the command wait.
- `build.bat analyzers_new` - third incremental run passed after the symbol index change in 28.7 seconds.
- CLI configuration parsed successfully and selected all supported analyzer keys except `shared_return_calls`. The progress record also lists Shared Return Calls as disabled.
- First correct CLI attempt was stopped before initial inventory; it produced no usable entity counts.
- Second correct CLI attempt ran for about nine minutes before crashing in x86 constant propagation. Grafana Loki records callbacks through at least the ninth `Subroutine References` invocation; the crash dump places the fault in constant propagation. No final manifest was produced.
- Final retry with all nine supported keys selected, `shared_return_calls` disabled, and `constant_threads=1`: pending.

## Performance and Process Reflection

- Elapsed wall-clock time from the original task start: approximately 30 minutes as of this report update.
- Investigation and setup included verifying the worktree, CLI schema, SLA, output contract, and telemetry. Editing consisted of removing two duplicate declarations and adding the address index. Two build failures/successes are recorded above; the successful post-index build took 28.7 seconds.
- The first CLI attempt spent more than ten minutes in quadratic symbol lookups before being stopped. The debugger stack pinpointed the path, avoiding speculative analyzer changes. The indexed retry reached analysis in about 13 seconds.
- The second GTA5 analysis reached a peak working set near 21.5 GiB before memory fell; the minidump stack shows allocation failure during constant propagation. The retry uses one propagation worker to reduce peak scratch-state memory while keeping the analyzer selected and the task queue uncapped.
- A faster repeat would add periodic per-task progress writes to the CLI, retain the address index from the start, and profile peak memory before beginning a full-size image run.

## Final Outcome

- Pending completion of the native GTA5 analysis and verification of final function and string counts from the exported manifest and data inventory.
- Shared Return Calls is disabled as requested. No claim of Java-oracle equivalence is made by this run.
