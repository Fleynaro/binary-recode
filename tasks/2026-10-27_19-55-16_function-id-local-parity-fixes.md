# Function ID Local Parity Fixes

## Task Statement

Implement the authorized local Function ID parity fixes exclusively under `C:\RE\wt\analyzer-oracle-min\re`. Re-verify the prior audit's confirmed local HIGH-002 (name normalization/multiple-match application/conflicts), MEDIUM-003 (cancellation), and MEDIUM-004 (source-language cache invalidation) against the Ghidra 12.3 Java helpers before editing. Implement the smallest faithful fixes and regression tests, following complete helper behavior rather than shortcuts or invented heuristics. Before changing an old expectation, establish the Java-backed cause and notify the main agent. Own only `services/analyzers/function_id` source/tests/README/GHIDRA_PORT/review plus this new task report; do not edit shared modules, RPC, registrations/profiles, or other modules. Do not run builds, tests, CMake, Ninja, project CLIs, formatting, or tidy. Apply manual edits with `apply_patch`, document purpose/parameters meaningfully, synchronize owned documentation and the existing review/task status, and distinguish implementation completion from pending validation. Return changed files, exact Java evidence, relevant tests, and remaining shared requests.

## Execution Timeline

- 2026-10-27 19:55:16 UTC: Began from the authorized implementation request; checked the shared board for main-agent coordination and created this report before source edits.
- 2026-10-27, before source edits: Re-read `ApplyFidEntriesCommand`, the complete `MatchNameAnalysis` and `NameVersions` paths, `FidProgramSeeker` candidate/relation loops, and the native `AnalysisContext` mutation APIs. Sent main Java-backed evidence and preserved the existing 25.4-score test without weakening it.
- 2026-10-27: Implemented local exact/underscore candidate-name resolution, unresolved multi-name application behavior, analyzer-owned cancellation checkpoints, and source-language cache invalidation. Added three focused regression cases without changing existing expectations.
- 2026-10-27: Updated the owned Function ID `README.md`, `GHIDRA_PORT.md`, and original audit report with exact local completion and remaining demangler/shared mutation/database-cancellation limits.

## Implementation Details

- Scope is limited to the local Function ID analyzer and its owned tests/port documentation/review. Shared scheduler, program identity, AnalysisOptions, RPC mapping, and other analyzers remain untouched.
- Intended audit report to update: [`services/analyzers/function_id/review/2026-10-27_18-41-41_ghidra-12.3-parity-audit.md`](../services/analyzers/function_id/review/2026-10-27_18-41-41_ghidra-12.3-parity-audit.md).
- Java sources to re-verify include `ApplyFidEntriesCommand`, `MatchNameAnalysis`, `NameVersions`, `FidProgramSeeker`, `HashFamily`, `FidService`, `FidProgramID`, and `FidFilter` under Ghidra 12.3.
- [`src/function_id.cppm`](../services/analyzers/function_id/src/function_id.cppm): Exposes and implements Ghidra's exact raw/underscore name stages without guessing demangled forms; only unique normalized names replace the function name or primary symbol. Cancellation now polls during body/reference traversal and before/after each identify call, discarding interrupted body/query output.
- [`tests/function_id_analyzer_tests.cppm`](../services/analyzers/function_id/tests/function_id_analyzer_tests.cppm): Adds raw/underscore convergence and unresolved-name cases, source-language-change full-rescan coverage, and cancelled-database-load/no-markup followed by successful retry coverage. The prior ambiguous 25.4 fixture expectation remains unchanged.
- [`README.md`](../services/analyzers/function_id/README.md) and [`GHIDRA_PORT.md`](../services/analyzers/function_id/GHIDRA_PORT.md): Document implemented behavior and limitations.

## Problems and Resolutions

- Java confirms exact/underscore name selection (`MatchNameAnalysis.java:100-132,159-199`), ambiguity thresholding and non-arbitrary application (`ApplyFidEntriesCommand.java:120-153`), plus duplicate/conflict state and cleanup (`:325-344,354-379,385-489`). The 25.4 suppression expectation is correct (`:120-125`) and was retained. The native demangler module is not linked by the authorized analyzer target, so demangled name stages were not duplicated or approximated.
- Java polls cancellation inside relation/candidate loops (`FidProgramSeeker.java:338-357,388-390`), whereas the lower native `Database::identify` module has no stop API. The local analyzer now polls its own loops and detects cancellation on return from identify, but the in-progress identify/hash/parser remains uninterruptible; main was notified and owns that cross-module request.
- The shared context lacks symbol/bookmark removal and typed global-symbol lookup, so exact Java conflict-owner cleanup remains a shared infrastructure request. No synthetic removal behavior was added.
- Several `apply_patch` context attempts (the initial broad source patch and a few report/documentation ranges) did not match and changed nothing; each was retried using freshly read exact ranges. No source conflicts or unrelated modifications were overwritten.

## Validation

- Source inspection, added-regression-source inspection, read-back of the modified source/docs/review/task reports, and manual relative-link/scope review only. No Git CLI diff was run.
- Builds, tests, CMake, Ninja, CLIs, formatting, and static analysis are expressly prohibited for this task. Record exact applicable commands as not run and leave implementation status distinct from validation status.
- `analyzer_function_id_tests`, full or focused: not run (0 times).
- Build/CMake/Ninja/CLI/format/tidy/static-analysis commands: not run (0 times).
- Test cases are added but runtime/build validation is pending; report does not claim they pass.

## Performance and Process Reflection

- Start time: 2026-10-27 19:55:16 UTC. End time was not independently measured; estimated wall-clock duration is approximately 15 minutes, based on the 20:08 UTC coordination timestamp and the final report/edit pass. Estimated investigation 6 minutes; implementation/docs/test-source editing 8 minutes; patch-context retries under 2 minutes; build/test time and waiting 0 minutes.
- Test/build/CLI commands were each run 0 times because explicitly prohibited. No long validation was repeated or skipped due to environment. Patch-context retry time is estimated below two minutes; no other retry/setup time occurred.
- Other agents were active on shared/other analyzer audit tasks; this local source task encountered no conflicting owned-file edits and used no worktree switch. Main was notified before behavior/test changes with Java evidence and known shared API limits; its response confirmed those shared cleanup/cancellation requests remain coordinated elsewhere.
- A similar task can proceed faster by inspecting module API boundaries and linked targets before designing a full Ghidra helper port; this prevented an unauthorized duplicate demangler implementation and avoided claiming conflict cleanup parity without removal APIs.

## Final Outcome

- Local implementation and regression source are complete for raw/underscore name resolution, source-language invalidation, and analyzer-owned cancellation checkpoints. HIGH-002 and MEDIUM-003 are explicitly partial because demangler/cross-function conflict APIs and service-level cancellation are outside this authorization. MEDIUM-004 is implemented.
- Remaining shared requests: link/expose Java-equivalent program demangler facts and shared symbol/bookmark lookup/removal for full HIGH-002; add a cooperative stop token/predicate to the Function ID database candidate/relation/hash path for full MEDIUM-003. Main owns those modules and all builds/tests.
- Runtime/build/test validation remains pending; no existing shared, RPC, registration, profile, or other-module files were edited.
