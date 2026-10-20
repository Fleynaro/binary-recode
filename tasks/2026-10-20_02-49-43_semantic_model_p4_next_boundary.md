# Program Semantic Model: Next P4/G07 Memory-State Boundary

## Task Statement

Continue the user's authorized full implementation of the Program Semantic Model and Class Recovery service after checkpoint `636481af`. Review the P4/G07 requirements and completed continuations, choose the next unresolved memory-state boundary, and implement that bounded slice in the standalone Class Recovery service and any required Global DFG contracts or resolver behavior. Keep known evidence separate from MAY/unknown alternatives, preserve guards, byte/bit ranges, provenance, and explicit frontiers, and avoid claiming complete state without proof. Add focused tests and reviewed Markdown reports, retain required OpenTelemetry coverage and English comments, run the affected validation, make a local checkpoint commit, and continue toward the full design objective. The supplied stress fixture plan remains an acceptance basis.

## Execution Timeline

- 2026-10-20 02:49:43 UTC: Started after clean checkpoint `636481af`; beginning by reviewing P4/G07 status and prior continuation notes.
- 2026-10-20 03:02 UTC (approx.): Review confirmed that memory invocation routes preserve caller guards as text and call-argument relation indexes, but have no direct link to the typed caller CFG context containing predicate operands and edge identities. Selected callsite-context binding for each retained memory-route hop.
- During investigation: an initial attempt to infer context through `call_argument` relations failed on transit-only routes with no such relation. The implementation now builds contexts only for exact CALL occurrences referenced by retained memory routes.
- During validation: focused tests exposed and corrected an overly strong test assumption that an unconditional function has no guard-alternative row; its row can instead be a complete empty-predicate path.
- 2026-10-20 08:50 UTC: Focused memory-route tests, complete Class Recovery REWRITE, and complete Class Recovery VERIFY all passed.
- 2026-10-20 08:51 UTC: Reviewed the staged diff, confirmed `git diff --cached --check` passed, and committed the verified slice as `8f129854` (`Persist typed caller contexts on memory routes`).

## Implementation Details

- Added `caller_context_id` to [`SemanticMemoryInvocationRoute`](../core/contracts/class_recovery.cppm). It points to the caller function's typed local CFG path for that exact CALL, while the Global DFG invocation guard, STORE context, and later access context remain distinct.
- The builder now creates a callsite context only when a retained current-memory route references that call operation. This avoids adding unused context rows for all calls in large binaries. It resolves the context by durable occurrence identity rather than guard text, so transit-only memory routes work even without a `call_argument` relation.
- Guarded routes without a resolvable typed callsite context keep their resolver guard string and receive a `memory_state_invocation_caller_context_unavailable` frontier. Snapshot validation checks that the context belongs to the same function and exact CALL occurrence.
- Snapshot schema advanced to v37. The optional route handle is encoded, decoded, included in model identity only when present (preserving older model IDs), and validated. Schemas through v36 remain accepted without fabricating the new handle.
- Added bounded span/log counters for typed and unresolved guarded invocation contexts. Integration coverage checks distinct sibling-call contexts, caller/callee scope separation, snapshot round-trip, malformed-handle rejection, and aggregate telemetry.
- The semantic report's interprocedural current-memory table now shows the context handle and predicate string for each hop, with a note directing readers to the `Typed guard atoms` table for exact SSA operands and CFG edges. Reviewed/refreshed the 10 affected semantic reports and paired raw Global DFG reports.
- Updated snapshot documentation, schema assertions, migration helper, and the P4/G07 design continuation. See [`src/README.md`](../services/class-recovery/src/README.md), [`tests/README.md`](../services/class-recovery/tests/README.md), and [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- The first build invocation used `build.bat` without a PowerShell current-directory prefix and failed immediately because PowerShell did not resolve the local script. Re-running as `./build.bat` (`.\build.bat` in PowerShell) reached the project wrapper.
- First context binding via matching `call_argument` relation guards failed two focused assertions: the transit-only outer call had no argument-relation rows to bind. The route still had an exact CALL occurrence. Resolved by deriving a typed CFG context directly from that CALL operation, only for callsites present in memory routes.
- The next test run found that an unconditional relay can have a complete guard-alternative row with zero predicates. The test now checks the required invariant: no outer caller predicate leaks into the relay's function scope, by requiring every relay-local path row to contain no atoms.
- Snapshot mode changed from REWRITE to VERIFY and caused the expected CMake reconfigure and dependent test-module rebuild. The final complete VERIFY passed; cache is now back in VERIFY mode.

## Validation

- `build.bat ...` without `.`: failed in 0.18 s because PowerShell did not resolve the local wrapper; no build or test ran.
- Focused command `PowerShell: .\build.bat class_recovery --test --gtest_filter=ClassRecoveryMemoryStateIntegration.* --snapshot-mode=rewrite` ran six times while iterating: three code-level failures during early context-binding/test-assumption attempts and three passes after correction. Final pass took about 104 s including incremental module rebuild; the GoogleTest filter passed 3 tests and the Mermaid validator passed in 15.27 s. The two early failing runs each took about 126 s; the test-assumption run took about 126 s; the first corrected focused pass took 25.82 s; the schema/report refinement pass took about 87 s.
- `PowerShell: .\build.bat class_recovery --test --snapshot-mode=rewrite`: passed the full Class Recovery test binary and report generation in 27.88 s; GoogleTest took 10.60 s and Mermaid validation took 15.51 s.
- `PowerShell: .\build.bat class_recovery --test --snapshot-mode=verify`: passed the full Class Recovery test binary and report validation. Total command duration was about 128 s including the CMake reconfigure and module rebuild; GoogleTest took 13.33 s and Mermaid validation took 20.14 s. No snapshot differences remained.
- `git diff --check`: passed. Git printed only the repository's expected LF-to-CRLF normalization notices for edited files.
- No full-project build/test, formatter, or static-analysis command was run; the focused Class Recovery feature suite directly covers the changed contract, codec, service behavior, telemetry, and reports.

## Performance and Process Reflection

- Wall-clock duration from the task report's start timestamp to final review: approximately 6 h 00 min; most of this elapsed time predates the current focused implementation pass and includes the prior continuation gap. This is not the active hands-on duration.
- Active investigation and design: approximately 35 min, including review of P4/G07 notes, resolver/contract ownership, call binding availability, codec constraints, and report rendering.
- Active editing and report maintenance: approximately 45 min, including the callsite-context implementation, schema v37, regression checks, report rendering, docs, and execution report.
- Build/test waiting: approximately 11 min across focused/full wrapper runs; most compilation time came from C++ module dependents rebuilding after a contract or module-interface change. The full VERIFY also reconfigured because snapshot mode was switched back from REWRITE.
- Test/build command counts: one initial wrapper-resolution failure; six focused rewrite runs (three interim failures, three passing); one full rewrite pass; one full verify pass; one final diff check. The two full runs were warranted because the change adds a durable contract field and changes shared report output.
- Retry/setup cost: two failed context-matching approaches and one overstrict relay-path assertion added about 6 min of repeated focused build/test time. The failures changed the implementation: route contexts are now bound from exact CALL identities, not inferred from argument relations.
- No parallel agents, worktree conflicts, rebases, blocked files, or duplicated edits occurred. No formatting or static-analysis tool was used because it was not requested.
- A similar change would be faster if callsite CFG context were already a first-class part of Global DFG invocation records and if a test-only fast target could compile selected C++ module tests without relinking all dependents.

## Final Outcome

- Completed this bounded P4/G07 slice: every retained exact memory-route CALL hop can link to typed caller CFG predicates where available, that link is durable and validated, reports expose it, and the full Class Recovery VERIFY suite passes.
- Remaining P4/G07 work is substantial: caller-predicate substitution into callee-local facts, general byte/bit memory epochs, alias-driven strong/weak updates, activation-qualified stack regions, lifetime modeling, and broader volatile/atomic/opaque-call effect coverage. This checkpoint does not claim those requirements are complete.
- The verified slice is checkpointed at `8f129854`. The overall Program Semantic Model goal remains active and work is continuing in a new bounded P4/G07 slice.
