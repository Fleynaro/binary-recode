# Execution Report: Microsoft Demangler Local Parity Fixes

## Task Statement

Implementation is authorized by the original user. Work exclusively in `C:\RE\wt\analyzer-oracle-min\re`; own `services/analyzers/demangler_microsoft` source, tests, `README.md`, `GHIDRA_PORT.md`, review, and this task report. Compare the previously reported local findings `MSD-HIGH-001`, `MSD-HIGH-004`, `MSD-MED-005`, `MSD-MED-006`, and `MSD-MED-007` against the actual authoritative Ghidra Java helpers again, because prior audits had false positives. Implement concrete correct cases supported by current abstractions, not superficial heuristics or speculative rewrites. Add regression tests for each implemented fix with meaningful English comments/assertions. If an old expectation contradicts Ghidra, notify the main agent with source evidence before changing it. Public model/API gaps require precise requests; do not edit shared files unilaterally.

Use `apply_patch` for edits. Synchronize the README and `GHIDRA_PORT.md`, update the existing review and create/maintain this execution report with the required sections and actual UTC task-start timestamp. Do not edit shared sources, registrations/profiles/other analyzers, the Ghidra source-reference tree, or CMake. Do not run builds, tests, CLI, formatting, or tidy; the main agent owns builds. In the final response give precise diff/files, Java evidence, focused filters and remaining gaps. Mark review/task findings as implemented while clearly marking tests not run.

## Execution Timeline

- 2026-10-27 19:55:16 UTC: Began the authorized local-fix task in the requested analyzer-oracle worktree; captured a terminal UTC timestamp shortly afterward.
- 2026-10-27 19:56-20:02 UTC: Re-read the Ghidra 12.3 member-convention conversion, C-style context/grammar/option helpers, data-type/CV parsers, public type parser, and the corresponding native branches. Confirmed the x64 member test contradicted `MicrosoftDemanglerUtil.processFunction()`; notified main before changing it.
- 2026-10-27 20:02-20:10 UTC: Implemented convention normalization, bounded C-style context decoding/application, supported global-data CV consumption and strict-tail checks, parser-emitted `__int64` widths, and reuse of the supported type parser for the public type API; added focused regression source.
- 2026-10-27 20:10-20:14 UTC: Synchronized `README.md`, `GHIDRA_PORT.md`, and the existing review. Sent main exact shared configuration/API follow-ups; no shared files were modified.
- 2026-10-27 20:14 UTC: Main reported its own central build attempt failed in this module at the new local `cdecl` enum token (Windows macro collision, C2059) after 45.353 seconds. Renamed local enum values to `c_decl`, `std_call`, `fast_call`, and `vector_call`; preserved emitted strings. No build was run or rerun by this task.
- 2026-10-27 20:17:28 UTC: Re-read implementation/docs/review, checked focused `git status` and source grep for stale colliding enumerators, and finalized this report.

## Implementation Details

- Permitted edits are limited to the Microsoft demangler module's source, tests, README, GHIDRA_PORT, its existing review report, and this execution report.
- Shared analysis types/context/manager files already have concurrent uncommitted changes and are explicitly out of scope. They will remain untouched.
- Build, test, CLI, formatter, and static-analysis commands are prohibited for this task.
- Source edits: `src/demangler_microsoft.cppm` normalizes non-static member cdecl, adds an explicit context-driven C-style subset, validates a bounded global data CV suffix before strict-tail handling, maps parser-emitted 64-bit scalar names to eight bytes, and delegates supported type decoding through `parse_type()`. C-style convention-only application retains current return/parameter/provenance facts and leaves the shared setter to invalidate ABI-dependent parameter-analysis completion.
- Regression source added/updated in `tests/demangler_microsoft_tests.cppm` for the member convention, C-style context/modes/conventions and prototype-preserving application, strict/permissive data/type tails, and `_J`/`_K` data widths.
- The review marks `MSD-HIGH-001`, the core/default portion of `MSD-HIGH-004`, and the local supported portions of `MSD-MED-005`, `MSD-MED-006`, and `MSD-MED-007` implemented. It explicitly retains partial grammar, external-context, and configuration gaps.

## Problems and Resolutions

- The target worktree contains concurrent unrelated changes in other analyzers and the shared analyzer model. The demangler source/tests were not listed as modified at task start. These other changes are being preserved without inspection or modification beyond status awareness.
- The audit report's findings are treated as hypotheses until each behavior is re-verified against Java; no correction will be made based solely on the prior review text.
- No builds or tests will be run, per explicit instruction.
- Seven `apply_patch` attempts initially failed context verification while targeting mismatched hunks. Each failed patch applied no change; the work was split into smaller hunks. Estimated retry/tooling cost was about two minutes.
- Main independently reported one central build failure (45.353 seconds; command was not supplied to this task): compiler C2059 at `demangler_microsoft.cppm:878` because `cdecl` collided with a Windows macro. Renaming the local enumerators resolved the reported source issue; no follow-up build result is available and none was requested from this task.
- Main's shared configuration/setter follow-up is pending. Requests were sent for persisted `demangler_c_style_interpretation`, `demangler_only_known_patterns`, and independent `demangler_apply_calling_convention` fields, plus external-function lookup if external C-style analysis is required. No shared source was edited.

## Validation

- Completed source-only validation: inspected the focused source/test/docs diff; `git status --short` restricted to the six task-owned paths showed only the four modified module files plus this new review and task report; reviewed updated review statuses and links; `grep` found no remaining `CConvention::cdecl/stdcall/fastcall/vectorcall` identifiers.
- Tests/builds/CLI/format/tidy were not run by this task, per instruction. Focused suggested GTest filters are `MicrosoftDemanglerTest.ParsesMemberAndStaticFunctions`, `MicrosoftDemanglerTest.RejectsCStyleFunctionsWithoutRequiredContext`, `MicrosoftDemanglerTest.ParsesGhidraCStyleFunctionsWithProgramContext`, `MicrosoftDemanglerTest.HonorsCStyleInterpretationPolicy`, `MicrosoftDemanglerTest.HonorsRemainingCharacterOptionForData`, `MicrosoftDemanglerTest.ParsesGhidraTaggedTypeVector`, `MicrosoftDemanglerTest.HonorsRemainingCharacterOptionForTypes`, `MicrosoftDemanglerAnalyzerTest.CreatesDecoratedFunctionsAndAppliesFixtureSignatures`, `MicrosoftDemanglerAnalyzerTest.DemanglesKnownLocalDataSymbols`, `MicrosoftDemanglerAnalyzerTest.AppliesKnownMicrosoftInt64DataWidths`, and `MicrosoftDemanglerAnalyzerTest.AppliesCStyleCallingConventionWithoutReplacingPrototype`.

## Performance and Process Reflection

- Actual UTC start timestamp used for the report filename: 2026-10-27 19:55:16 UTC (the user-message timestamp; shell timestamp probe completed at 19:55:23 UTC). Total elapsed wall time through final source-only validation was about 22 minutes 12 seconds (to 20:17:28 UTC).
- Estimated active allocation: about 7 minutes on Java/native source investigation, 9 minutes on implementation and regression source, 4 minutes on synchronized docs/review, and 1.5 minutes on final diff/status/link review. The estimate is based on the interaction timeline, not a profiler. Build/test/CLI/format/tidy counts and durations for this task are zero.
- The main-owned independent build attempt lasted 45.353 seconds and failed at the local `cdecl` token; it was not executed by this task. The identifier was corrected, but no rerun was requested or observed.
- No agents or worktrees were started by this task. Concurrent shared-file work remained outside scope and caused no direct file conflict or duplicate edit.
- Concrete time-saving change: confirm target worktree before report creation and inspect upstream parsing context before designing C-style coverage. Patch-hunk retries would have been avoided by applying narrow changes after reading exact current anchors.

## Final Outcome

- Implemented the local, Java-supported cases in the five targeted findings and added source-level regression coverage; synchronized README/port evidence and marked statuses in the existing review. Tests remain unrun. Remaining gaps include persisted option mapping, external C-style function lookup, ASCII-only C-style fragments, whole-signature/calling-convention option separation, full type/data grammar, and the other open findings in the parity review. No shared files, source-reference files, registrations, CMake files, or unrelated analyzer files were changed. This is not a full parity claim.
