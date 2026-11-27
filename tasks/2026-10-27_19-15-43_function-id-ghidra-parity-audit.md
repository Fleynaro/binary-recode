# Function ID Ghidra Parity Audit

## Task Statement

Perform a read-only, source-level audit of the `function_id` implementation in `C:\RE\wt\analyzer-oracle-min\re` only. Use the authoritative Ghidra 12.3 source tree at `C:\Users\Fleynaro\Desktop\GTA-5-Android\ghidra`. Compare all current C++ source and tests with Ghidra's `FidAnalyzer`, `ApplyFidEntriesCommand`, and the relevant FID search, hashing, library, candidate-filtering, and application helpers referenced by `GHIDRA_PORT.md`. Verify behavior from the Java implementation, ignore telemetry instrumentation, and cover branches, options/defaults, side effects, multiple matches, thresholds, signatures, names, source priorities, bookmarks, and cancellation. Report the original `FidAnalyzer` BYTE analyzer priority of 799 and separate a trigger mismatch from algorithmic differences. Recommend concrete fixes with source references and regression scenarios, classifying absent infrastructure honestly. Create a new module review at `services/analyzers/function_id/review/2026-10-27_18-41-41_ghidra-12.3-parity-audit.md`. Do not edit existing source, documentation, or tests; shared edits and builds belong to the main agent. Do not run builds, tests, or CLI commands. Also maintain this execution report under `tasks/`, using its actual UTC start timestamp.

## Execution Timeline

- 2026-10-27 19:15:43 UTC: Began by checking the target worktree layout and its local `AGENTS.md`; confirmed the Function ID analyzer is under `services/analyzers/function_id`, not a top-level `features` directory.
- 2026-10-27, after start: Read the analyzer and service port notes, every Function ID C++ source module and test source, the analyzer fixture report, related shared option/event/symbol records, and the narrow RPC option translation that affects the default instruction floor.
- 2026-10-27, after source inventory: Compared the real Ghidra 12.3 analyzer, apply command, hashing/extent/skipper, name-analysis, program-filter, query, relation, and candidate-scoring helpers. Confirmed priority 799 independently from the BYTE/one-time/full-set trigger contract.
- 2026-10-27, completion: Added the requested review with severity-ordered findings, ownership classification, Java/C++ source references, reproduction/regression scenarios, verified strengths, and validation limitations. Read both new reports to verify their contents and links.

## Implementation Details

- No implementation changes are authorized. This report tracks the source-only parity investigation and the new module review.
- Target module references: [`services/analyzers/function_id/GHIDRA_PORT.md`](../services/analyzers/function_id/GHIDRA_PORT.md), [`services/analyzers/function_id/src/function_id.cppm`](../services/analyzers/function_id/src/function_id.cppm), [`services/analyzers/function_id/tests/function_id_analyzer_tests.cppm`](../services/analyzers/function_id/tests/function_id_analyzer_tests.cppm), and [`services/function_id/src/function_id.cppm`](../services/function_id/src/function_id.cppm).
- Final audit report: [`services/analyzers/function_id/review/2026-10-27_18-41-41_ghidra-12.3-parity-audit.md`](../services/analyzers/function_id/review/2026-10-27_18-41-41_ghidra-12.3-parity-audit.md). Only this new review and its required execution report were created.

## Problems and Resolutions

- Initial filename discovery looked for a top-level `features/function_id` directory, which this worktree does not have. Repository search located the actual analyzer at `services/analyzers/function_id` and the FID implementation at `services/function_id`; the audit scope was adjusted accordingly without changing scope.
- Several requested behaviors have no shared representation in the current model (notably function plate comments and a BYTE/full-image one-time trigger). These are identified as shared infrastructure gaps instead of being presented as local implementation-only omissions.

## Validation

- Source/report inspection only. No builds, tests, CLI commands, or executable programs will be run, per the user's constraint.
- Read back both created reports and manually checked finding IDs/severity, report sections, and relative links against the inspected module layout.
- No build, test, CLI, formatting, or static-analysis command was attempted; this is an explicit scope restriction, not a skipped validation caused by an environment failure. No validation command failed.

## Performance and Process Reflection

- Start time: 2026-10-27 19:15:43 UTC. Total wall-clock duration was not independently timed; estimate 10-15 minutes from the turn's source-inspection and report-writing workload. Estimated investigation: 7-11 minutes; report editing: 3-4 minutes; builds, tests, CLI execution, and waiting: 0 minutes.
- Builds/tests/CLI validation commands: each run 0 times. No repeated expensive checks; full and focused checks were both omitted because the user explicitly prohibited them. Read-only source and report checks were used instead.
- No retry time, setup delay, parallel-agent/worktree conflict, rebase, blocked file, or duplicated implementation work occurred. One initial directory-discovery pass was unnecessary; searching `GHIDRA_PORT.md` first would have located the module immediately.
- The detailed, linked source comparison and focused regression suggestions are recorded in the review report; runtime findings remain unverified because execution checks were out of scope.

## Final Outcome

- Completed the source-level Ghidra 12.3 parity review and created the requested module review report. It records three high and five medium findings, plus verified parity areas and honest shared-infrastructure limitations.
- No existing implementation files, tests, or documentation were edited. Residual limitation: no builds/tests/runtime experiments were allowed, so findings are based on source contracts and current test coverage rather than observed execution.
