# Function Start Search Parity Fixes

## Task Statement

Implement confirmed local parsing, action, and search-semantics fixes in `services/analyzers/function_start_search` by comparing the analyzer with the retained audit context and the actual Ghidra `FunctionStart*` and byte-pattern helper sources. Address verified gaps in threshold, alignment, mask, boundary, pre/post pairing, and context-action decisions, adding regression tests and avoiding binary-specific heuristics. Do not rewrite the whole engine or change other analyzers, descriptors/scheduling, global configuration, dependencies, or shared files. Preserve assertions. If the verified Java behavior conflicts with an expected outcome, notify the coordinator. If a shared pseudo-disassembly/context-setting API is required, send a precise request rather than editing shared code. Synchronize the analyzer README, `GHIDRA_PORT.md`, and its existing review report, correcting any false-positive claim if needed. Validate against actual source rather than relying on existing port claims. Do not run C++ builds, tests, CMake, formatting, or tidy; the main agent owns centralized validation. Apply manual edits with `apply_patch`. Return changed files, precise algorithmic fixes, relevant filters, and remaining gaps.

## Execution Timeline

- 2026-10-27 23:48:01 UTC: Began work in the designated `C:\RE\wt\analyzer-oracle-min\re` worktree; inspected status and located analyzer files. The worktree already contains broad unrelated staged and unstaged changes, which will be preserved.
- 2026-10-27 23:49 UTC (approx.): Read the retained analyzer audit and actual Ghidra `FunctionStartAnalyzer`, `FunctionStartPreFuncAnalyzer`, `FunctionStartPostAnalyzer`, `FunctionStartFuncAnalyzer`, `DittedBitSequence`, `PatternPairSet`, `Pattern`, `AlignRule`, `MemoryBytePatternSearcher`, and `ProgramMemorySearcher` sources.
- 2026-10-27 23:50–23:56 UTC (approx.): Corrected local pair/action extraction, fixed-bit thresholds, complete token/mask/comment parsing, standalone marks, paired alignment and XML order; clipped raw-start search windows to callback effective addresses and PE memory-region bounds; added focused synthetic-corpus tests.
- 2026-10-27 23:53–23:57 UTC (approx.): Updated module README, port evidence, and the existing audit report to distinguish completed local fixes from remaining shared-action/context limitations. Sent the coordinator precise API requests for ordered action retention, context overlays/protected code/deferred disassembly, and processor instruction alignment.
- 2026-10-27 23:58 UTC: Reviewed the owned diff, confirmed only assigned module/report paths changed, and ran final whitespace validation. No builds or tests were run, per instruction.

## Implementation Details

Changed [`function_start_search.cppm`](../services/analyzers/function_start_search/src/function_start_search.cppm) to reject incomplete hex-byte tokens, honor comments and mask fixed bits, enforce pair `postbits`/`totalbits`, attach paired actions and alignment from the correct `<postpatterns>`, preserve XML order and Java post/pre pair ordering, use standalone XML `mark` unless data has `*`, and apply Java prefix matching for `after`. The searcher now derives bounded raw-start ranges from memory callback points/ranges based on the effective mark, reads only those selected windows with bounded lookahead, respects cancellation and PE memory-region boundaries, and applies XML alignment to raw start plus its declared mark before retaining a candidate. Valid-code numeric parsing now requires complete attribute consumption, handles textual case normalization, and does not treat a maximum alone as a validation constraint when Java's minimum is disabled.

Added a temporary-corpus owner and two regression tests in [`function_start_search_tests.cppm`](../services/analyzers/function_start_search/tests/function_start_search_tests.cppm). They cover paired exact fixed-bit thresholds, a nibble mask, inline comments, raw-start alignment, effective-mark callback clipping with an identical out-of-range match, and standalone pattern-level marks. Updated [`README.md`](../services/analyzers/function_start_search/README.md), [`GHIDRA_PORT.md`](../services/analyzers/function_start_search/GHIDRA_PORT.md), and the existing [Ghidra 12.3 parity audit](../services/analyzers/function_start_search/review/2026-10-27_18-41-41_ghidra-12.3-parity-audit.md) with implementation status and remaining differences.

## Problems and Resolutions

- The worktree is already substantially dirty with changes in other analyzers and shared analyzer infrastructure. These are outside this task and will not be altered.
- The original combined documentation-review patch did not match the review file's exact wording, and an initial README patch had an invalid context hunk; both attempts made no changes and were resolved with smaller targeted patches.
- Ghidra executes multiple ordered actions per match and can apply `setcontext`/`codeboundary` side effects, but the native shared candidate/context APIs do not expose equivalent contracts. Per user instruction, no shared source was edited; precise requirements were sent to the coordinator. This remains an implementation limitation rather than a locally hidden approximation.

## Validation

- `git status --short --branch` in the designated worktree: confirmed the requested branch and pre-existing unrelated changes.
- Read actual Ghidra byte-pattern and Function Start Java sources from the configured source tree; recorded the precise relative references in `GHIDRA_PORT.md`.
- `git diff --check -- services/analyzers/function_start_search/src/function_start_search.cppm services/analyzers/function_start_search/tests/function_start_search_tests.cppm services/analyzers/function_start_search/README.md services/analyzers/function_start_search/GHIDRA_PORT.md services/analyzers/function_start_search/review/2026-10-27_18-41-41_ghidra-12.3-parity-audit.md tasks/2026-10-27_23-48-01_function-start-search-parity-fixes.md`: run four times; all returned success with only Git's LF-to-CRLF working-copy warnings.
- `git diff --` for the five owned module files: reviewed once after implementation; a misplaced pattern-order sort discovered during that review was corrected before final validation.
- `git status --short -- services/analyzers/function_start_search tasks/2026-10-27_23-48-01_function-start-search-parity-fixes.md`: confirmed only the assigned analyzer/docs/review/task-report paths are changed; unrelated dirty files and shared source were preserved.
- Focused test filter for coordinator validation: `FunctionStartSearchAnalyzerTest.*:AnalyzerPipelineTest.PatternSearchCreatesPositiveCandidate`.
- Per instruction, C++ builds, tests, CMake, formatting, and tidy are explicitly delegated to the main agent and will not be run here.

## Performance and Process Reflection

- Wall-clock duration: 12 minutes 5 seconds, from 23:48:01 to 00:00:06 UTC; stage durations are approximate from tool activity.
- Investigation/source comparison: approximately 3 minutes. Editing/tests/docs: approximately 6 minutes. Final diff review and static validation: approximately 1 minute. Build/test/wait time: 0 minutes.
- Validation command counts: `git diff --check` ran four times (all successful); `git status` ran six times including the initial branch/worktree check; owned diff inspection ran once. C++ tests/builds/CMake/format/tidy ran zero times by explicit instruction, so no test durations or test pass claims are reported.
- Two patch-context retries took less than one minute combined and were resolved with targeted patches. One misplaced pattern-order sort was caught during the one final diff review and moved before validation. No worktree conflicts, rebase, blocked-file edits, parallel-agent conflicts, or duplicated implementation occurred. Existing unrelated dirty state was preserved.
- A similar task would be faster by isolating the XML parser and event-window changes into separate reviewable edits, then capturing actual source line ranges before updating a lengthy historical review. The coordinator-owned shared API requests remain the primary dependency for completing action fidelity.

## Final Outcome

Completed the assigned local parsing and search fixes and documented them against actual Ghidra sources. Regression tests were added but intentionally not executed; the main agent owns centralized validation. Remaining gaps are ordered multi-action retention/deduplication, `setcontext` overlays and non-mutating pseudo-validation, `codeboundary`/protected code and deferred disassembly, processor-provided instruction alignment, and event-scoped delayed phase retries. No binary-specific matching heuristic, shared source, other analyzer, descriptor/scheduling, configuration, or dependency was changed. The recommended central filter is `FunctionStartSearchAnalyzerTest.*:AnalyzerPipelineTest.PatternSearchCreatesPositiveCandidate`.
