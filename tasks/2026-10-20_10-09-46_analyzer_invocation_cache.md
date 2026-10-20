# Persistent Analyzer Invocation Cache

## Task Statement

Implement an opt-in analyzer phase cache in the current worktree. When disabled, analysis must keep the existing scheduler behavior. When enabled, cache-selected analyzer callback invocations must run first until their queue drains; the manager must then make a one-way transition to ordinary analyzer callbacks. Events for cache-selected analyzers that arise after this transition must run normally. Serialize the completed preferred phase and its deferred queue with a fast format, and use the requested `glaze:x64-windows` vcpkg package if suitable.

Validate the cache on `C:\Users\Fleynaro\Downloads\GTA5.exe` without changing the analyzed entity results. Run the exact analyzer profile `ascii_strings`, `call_fixup_installer`, `create_address_tables`, `disassemble_entry_points`, `function_start_search`, `reference`, `subroutine_references`, and `aggressive_instruction_finder`; do not enable Decompiler Parameter ID or other analyzers. First cache Disassemble Entry Points, Subroutine References, and Function Start Search, then compare uncached, cold-cache, and warm-cache runs. Next cache all seven requested analyzers except Aggressive Instruction Finder and repeat the comparison. Record functions, strings, instructions, references, data, timing, and cache activity. Add focused tests for cache scheduling and state restoration, and update the analyzer environment-variable and module documentation.

## Execution Timeline

- 2026-10-20 10:09:46 UTC — Started the cache implementation task and created this report.
- 2026-10-20 10:10–10:58 UTC — Installed/verified Glaze through vcpkg and implemented opt-in cache scheduling, checkpoint serialization, profile identity, and progress/summary fields. Exact sub-step timestamps were not retained by the command history.
- 2026-10-20 10:58 UTC — Added a focused preferred/ordinary phase regression fixture and an explicit GTA5 profile containing the eight requested analyzers.
- 2026-10-20 11:01 UTC — Reviewed the profile and documentation, corrected PowerShell path quoting, and restored the analyzer shared target's public Observability link alongside the private Glaze dependency.
- 2026-10-20 11:01 UTC — Identified that the concurrent compiler job is in the separate `global-isolated-dfg` worktree. Earlier analyzer builds failed with MSVC C3474 on varying `.bmi` outputs; will validate from an isolated build directory to avoid sharing compiler artifacts.

## Implementation Details

- `services/analyzers/shared/src/analyzer_manager.cppm` opts into a cache-priority callback queue only when `RECODE_ANALYZER_PHASE_CACHE` is enabled. The configured analyzer labels are validated; selected callbacks run before ordinary callbacks, and the transition is one-way.
- `services/analyzers/shared/src/analyzer_context.cppm` defines the portable checkpoint snapshot and move-based state transfer. `services/analyzers/shared/src/analyzer_context_cache.cpp` owns the Glaze BEVE context codec, and `services/analyzers/shared/src/analyzer_manager_cache.cpp` owns the scheduler continuation codec. Keeping the Glaze implementation out of exported module interfaces avoids exposing its stream headers to downstream MSVC module compilation.
- `services/analyzers/shared/src/analyzer_types.cppm` carries cache result measurements, and `services/analyzers/tests/cli/analyzer_cli_config.cppm` binds a canonical profile digest into cache identity.
- `services/analyzers/shared/tests/function_body_tests.cppm` includes an end-to-end manager test for disabled ordering, cold preferred-phase scheduling, late events, warm restore, and entity equality.
- `services/analyzers/tests/cli/gta5_phase_cache.json` selects exactly the eight requested analyzers, including AIF, with AIF excluded only by the cache selection. The profile keeps detailed analyzer settings and writes progress and summary JSON under `build/analyzer_cache/`.
- `AGENTS.md`, `services/analyzers/shared/README.md`, and `services/analyzers/tests/cli/README.md` document the environment variables, cache boundary, codec, and repeatable GTA5 commands.
- `services/analyzers/shared/CMakeLists.txt` links Glaze privately and preserves the shared analyzer's public Observability dependency.

## Problems and Resolutions

- Including Glaze in an exported C++ module interface caused downstream MSVC standard-library module import failures (`std::basic_istream::sentry` incomplete). Moved Glaze serializers into implementation units and kept only method declarations in the exported modules.
- Moving a full GTA5 context into a serializer temporarily invalidated pointer-based indexes. The checkpoint snapshot moves canonical state and value-based indexes together, then avoids rebuilding those indexes on the same-process write round trip; a disk restore rebuilds indexes whose node ownership changed.
- Three focused CLI build attempts failed with MSVC C3474, “could not open output file,” on different core `.bmi` files. Durations were approximately 57.4 seconds for the clean attempt, 24 seconds for a lower-parallelism attempt, and 29 seconds for another retry. The failure is not yet attributed to source code. A separate worktree build was active, and `clangd` was also present; an isolated build directory is the next diagnostic step.
- Windows PowerShell 5.1 does not support `ConvertFrom-Json -AsHashtable`; profile generation emitted property-assignment diagnostics for keys absent from that profile. The resulting profile was inspected and contains the intended eight analyzers and detailed settings; it will also be parsed during validation.

## Validation

- Dependency: Glaze 8.3.0 is available from the vcpkg installation; the project manifest includes `glaze`. The user-requested package was `glaze:x64-windows`.
- Build attempts: three `build.bat analyzer_cli` builds failed with MSVC C3474 on BMI output files (approximately 57.4 s, 24 s, and 29 s). No passing compile has been recorded yet.
- Focused manager/cache test: pending.
- GTA5 uncached, three-analyzer cache, and seven-analyzer cache runs: pending. The profile disables oracle comparison because this task checks cache parity against the same native configuration; the compared outputs will include functions and strings.
- Full project tests are intentionally not part of this task; focused validation is sufficient for this scheduler and checkpoint change.

## Performance and Process Reflection

- Elapsed task time at the 2026-10-20 11:01 UTC checkpoint was about 51 minutes. Time was spent implementing the state checkpoint and scheduler, isolating the serializer from exported modules, documenting the workflow, and retrying builds.
- Three analyzer CLI build attempts consumed about 110 seconds total waiting time. The first was a clean build; later retries used reduced parallelism. They were repeated because the first C3474 might have been transient, but the output-file failure persisted on different BMI paths.
- No tests or GTA5 analyses have completed yet. Their durations and repetition counts will be recorded after validation.
- The current worktree is independent of a concurrently building `global-isolated-dfg` worktree; no shared source edits or worktree conflicts were found. The other build may still affect machine resource availability, so the next build uses a dedicated build directory.
- For a similar task, compile the smallest shared target as soon as the codec interface is drafted, keep Glaze headers in implementation units from the outset, and run the focused manager test before attempting a large GTA5 checkpoint.

## Final Outcome

Pending validation. Remaining acceptance items are a passing focused build/test and GTA5 equality checks for the uncached, three-analyzer preferred phase, and seven-analyzer preferred phase. Cache serialization size, write time, restore time, and any material memory limitation will be recorded in this section before completion.
