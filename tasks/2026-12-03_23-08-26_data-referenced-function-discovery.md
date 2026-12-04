# Data Referenced Function Discovery

## Task Statement

Implement one additional undefined-function analyzer that promotes likely function entries from existing data references whose source is in mapped non-executable memory and whose target is executable memory. This is separate from residual `Undefined Function Coverage`. Reuse the shared analyzer context's function-creation workflow for instruction validation, CFG/body construction, overlap policy, and mutation events; do not build a parallel CFG implementation. Create every accepted function with the undefined classification and stable provenance, and preserve that classification through recursive or placeholder creation. Make the analyzer available in initial and repeat analyzer runs without duplicating existing entities. Study the relevant Ghidra sources and run `dev:extension:test_analyzers_integration_no_pdb` in a fresh project directory; the fixture must produce exactly four undefined functions after both the first and repeated analyzer pass.

The requested clarification about shared code reached by `JMP` is recorded as a scope limit: this analyzer discovers entries from non-executable data references. It does not independently search every executable `JMP` target. When a data reference does provide an entry, the shared function-creation path handles its reachable body and existing overlap rules.

## Execution Timeline

- 2026-12-03 23:08 UTC: Began source and architecture investigation; created this report before implementation.
- 2026-12-03 23:20 UTC (approx.): Confirmed the Ghidra reference analyzers intentionally do not create functions solely from pointed-to code; selected a ReCode-specific reference-driven analyzer that reuses `AnalysisContext::create_function`.
- 2026-12-03 23:40 UTC (approx.): Added analyzer registration, repeat-run settings dispatch, bounded candidate processing, provenance, and focused tests.
- 2026-12-03 23:50 UTC (approx.): First migration profile run created the four expected entries; a second analyzer pass was idempotent.
- 2026-12-04 00:05 UTC (approx.): Replaced whole-run candidate accumulation with a fixed 512-target working batch; recovered from a CMake/MSVC parallel BMI failure by limiting focused build concurrency.
- 2026-12-04 00:10 UTC (approx.): Code review found that `create_function`'s rare placeholder fallback did not preserve the undefined flag. Added propagation and a focused regression test.
- 2026-12-04 00:16 UTC (approx.): Focused tests and the production backend build passed. Launched a final migration profile in a new project directory and repeated the analyzer twice.
- 2026-12-04 00:24 UTC: Verified the final projection, task queue results, Ghidra source comments, diff whitespace, and completed this report.

## Implementation Details

- Added [`services/analyzers/data_referenced_function_discovery/src/data_referenced_function_discovery.cppm`](../services/analyzers/data_referenced_function_discovery/src/data_referenced_function_discovery.cppm). It overlays current-run data references with streamed persisted project references, filters to mapped non-executable sources and executable RAM targets, checks local and persisted function ownership, and passes unowned candidates to `AnalysisContext::create_function`. It runs late at priority 899, before residual coverage, and listens for memory, code, and reference changes.
- Candidate target memory is bounded to 512 addresses per batch. Each batch queries persisted owners and is cleared/reused before the project-reference stream continues. This avoids a project-sized in-memory target set. The persistent scan is linear in references; candidate CFG decoding is delegated to the shared creation path.
- Added the `data_referenced_function_discovery` analysis option, analyzer-manager settings dispatch, RPC catalog entry (default enabled), full-profile selection, and builtin registration in [`analyzer_types.cppm`](../services/analyzers/shared/src/analyzer_types.cppm), [`analyzer_manager.cppm`](../services/analyzers/shared/src/analyzer_manager.cppm), [`analysis.cppm`](../runtime/rpc/service/analysis.cppm), [`legacy_analysis_adapter.cppm`](../runtime/project/analysis/legacy_analysis_adapter.cppm), and [`analyzer_builtin.cpp`](../services/analyzers/analyzer_builtin.cpp).
- Extended [`analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm) so `create_function` carries an optional undefined flag through normal function creation, recursive thunk-target creation, and the one-byte placeholder fallback. The adapter classifies persisted records as undefined from the function flag and recognizes the new `undefined_function_data_referenced` provenance.
- Added focused coverage in [`data_referenced_function_discovery_tests.cppm`](../services/analyzers/data_referenced_function_discovery/tests/data_referenced_function_discovery_tests.cppm) for undefined flag/provenance, idempotency, executable-source rejection, preserving an existing ordinary function, descriptor ordering, and undefined placeholder classification.
- Added module documentation at [`README.md`](../services/analyzers/data_referenced_function_discovery/README.md), [`src/README.md`](../services/analyzers/data_referenced_function_discovery/src/README.md), and [`tests/README.md`](../services/analyzers/data_referenced_function_discovery/tests/README.md). Added the focused build mode to [`build.bat`](../build.bat).
- Reviewed `${GHIDRA_SOURCE_DIR}/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java` (`createFunctions`) and `.../core/disassembler/AddressTableAnalyzer.java`. Both contain explicit comments disabling function creation merely from pointed-to code/address tables. This implementation is therefore an intentional ReCode extension, not a claim of exact Ghidra behavior.

## Problems and Resolutions

- An initial CTest assertion expected the analyzer to leave the entire context function count unchanged even when unrelated qualifying references existed. The test was corrected to assert idempotency for the candidate function and preservation of the existing function object.
- A direct CMake build initially lacked the Visual Studio developer include environment. The repository build script (`build.bat`) supplied the proper compiler setup. A later focused parallel build hit MSVC C3474 missing BMI outputs; a serial focused build succeeded. Subsequent four-job builds completed successfully.
- The first final-profile attempt could not replace the backend because the earlier isolated VS Code development host still held the executable. That exact isolated host and its child backend were closed; project data was preserved. The final validation used a newly created project directory.
- The profile's GZF migration completed with `analysisComplete=true` and did not auto-run the analyzer; the analyzer was therefore started explicitly through `analysis/start`, as required for a one-analyzer repeat pass.
- Review caught a real classification hole in the shared one-byte placeholder fallback. The undefined flag is now passed into that path and is covered by a regression test.
- Tempo search for `analyzer.data_referenced_function_discovery` returned no matching spans in the configured datasource. The analyzer span is instrumented, but the final acceptance check therefore relied on the durable task queue and SQLite projection rather than claiming Tempo evidence.

## Validation

- `cmake --build build --target analyzer_data_referenced_function_discovery_tests recode-backend` failed once in approximately 9 seconds because the direct shell lacked MSVC system include variables. This was an environment failure, not a source diagnostic.
- `cmd /c build.bat data_referenced_function_discovery --test` passed after using the repository build environment. The final post-fix run rebuilt the affected graph in approximately 105 seconds; CTest reported `1/1` passed in `1.04` seconds (test body `0.28` seconds). A successful focused run was also completed before the final placeholder-flag refinement.
- A production backend build with `CMAKE_BUILD_PARALLEL_LEVEL=4` completed successfully after the final change in approximately 156 seconds. Earlier production/profile builds also completed; one serial production attempt was cancelled at approximately 53/373 steps after proving too slow, then retried with four jobs.
- Launched the final no-PDB migration profile with `node tools/package-extension.mjs --prepare-only --real-backend` and `node tools/launch-real-extension.mjs --migration --include-analyzer-trace --source <test_analyzers_integration_no_pdb GZF> --project-dir <fresh project directory>`. Migration completed successfully.
- Started only `data-referenced-function-discovery` twice using RPC method `analysis/start`. Durable tasks 79 and 80 both reached `completed` with an empty error. Read-only SQLite verification after each run returned `405` functions and exactly `4` undefined functions. Both runs had the same entries, each with `undefined=1` and provenance `undefined_function_data_referenced`:
  - `0x140002090`
  - `0x1400020A0`
  - `0x1400020B0`
  - `0x1400020C0`
- `git diff --check` completed without whitespace errors; Git emitted only a line-ending normalization warning for the newly edited test module.
- A separate 200,000-function / 10-million-instruction / 500,000-reference benchmark was not run. The analyzer's reference scan is O(R), candidate working memory is capped at 512 addresses plus a fixed-size hash set, and function creation cost depends on each candidate's reachable body. Runtime at that planning scale remains unmeasured.

## Performance and Process Reflection

- Total wall-clock duration was approximately 76 minutes, from 23:08:26 UTC on 2026-12-03 to 00:24 UTC on 2026-12-04. Estimates: about 12 minutes source investigation, 15 minutes editing/review, 45 minutes builds and profile execution/waiting, and 4 minutes report/final verification; these categories overlap slightly because durations were reconstructed from tool calls.
- The focused CTest target was run several times during development: one early assertion failure (2/4 cases) was fixed; the focused suite then passed, including the final post-fix run (`1.04` seconds test command, about 105 seconds including reconfigure/build). No unrelated test suite was run.
- The final production backend rebuild took approximately 156 seconds with four jobs. An earlier production configuration rebuild took roughly four minutes. These broad rebuilds were necessary because the C++ module API change invalidated downstream module consumers; the focused target alone cannot validate the runtime RPC profile.
- The first profile launcher rebuilt frontend/backend components and launched successfully. A later incremental build was delayed by an open isolated host; closing only that task-owned host resolved the executable lock. Another serial backend build was stopped at 53/373 steps and restarted with four jobs. No parallel agents or worktree conflicts occurred.
- Tempo query returned no matching span, so tracing could not corroborate the run. The existing durable task rows, direct SQL projection query, and focused analyzer span instrumentation were used instead.
- A similar task would be faster if the profile runner reused the already-built backend without reconfiguring test/production CMake modes, and if build scripts supported compiling the focused runtime dependency graph without toggling global test configuration.

## Final Outcome

Implemented and registered the separate data-reference-driven undefined-function analyzer. It delegates body/CFG construction and overlap handling to `AnalysisContext::create_function`, marks all created paths undefined, streams project references with bounded candidate memory, and is repeatable. The final migrated fixture produced exactly four undefined functions on both the first and second explicit analyzer runs. Ghidra's corresponding pointer/address-table analyzers intentionally do not create functions from pointers, so this is a ReCode-specific capability. Data references to a shared `JMP` target can nominate that target, after which common body discovery and overlap rules apply; this analyzer does not find every `JMP` target on its own or guarantee shared-body ownership semantics.
