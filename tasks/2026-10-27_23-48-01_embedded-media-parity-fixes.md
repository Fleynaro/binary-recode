# Embedded Media Parity Fixes

## Task Statement

Implement the authorized local portion of the Ghidra 12.3 Embedded Media parity audit in `C:\RE\wt\analyzer-oracle-min\re`. First reverify finding EMB-HIGH-002 against the actual `EmbeddedMediaAnalyzer` execution path, specifically whether the Java analyzer invokes `ImageIO` or `JPEGDataType.getValue()` as part of `CreateDataCmd` acceptance, or only invokes `JPEGDataType.getLength()`. A lazy display decoder does not establish analyzer acceptance; do not add a decoder or dependency for an unsupported false positive. Reverify and fix genuine local JPEG and AIFF length/overflow/signed parsing branches (EMB-MEDIUM-002), plus media signature/minimum-size conditions, with tests. Shared event-scope and bounded-overlap API work is deferred for later coordination; make no shared edits. Do not edit CMake, add third-party dependencies, or run C++ builds, tests, formatting, or analyzer CLI. Do not clear loader-owned data in tests. Add meaningful English comments, update documentation and the audit report to distinguish implemented, unverified, and withdrawn findings, and return source paths, regression filters, and shared requests.

## Execution Timeline

- 2026-10-27 23:48:01Z: Started authorized embedded-media implementation follow-up; created this report before investigation or edits.
- 2026-10-27 23:49Z (approx.): Traced `EmbeddedMediaAnalyzer.addedCore()` through `CreateDataCmd.applyTo()`, `DataUtilities.createData()`, `ListingDB.createData()`, and `CodeManager.createCodeUnit()`. Confirmed that JPEG `getValue()` is not invoked by this analyzer path, but `JPEGDataType.getLength()` is invoked and calls `ImageIO.read()` before returning an applicable consumed length.
- 2026-10-27 23:50Z (approx.): Compared native JPEG/AIFF/WAVE length handling and all registered signature lengths/masks; preserved EMB-HIGH-002 as an actual unresolved analyzer acceptance gap rather than withdrawing it as a display-only concern.
- 2026-10-27 23:51Z (approx.): Updated local signed AIFF and WAVE length calculations, JPEG mask and signature prefilter minima, and added focused parser regression cases. No fixtures or loader-owned records were cleared or changed.
- 2026-10-27 23:52Z (approx.): Updated embedded-media README, Ghidra port evidence, and audit findings with confirmed call-chain evidence, implemented/unresolved/deferred status, and the exact unapproved decoder boundary.
- 2026-10-27 23:53Z (approx.): Reviewed source/test/docs diffs and scoped worktree status; no build/test command was run.

## Implementation Details

Changed [`embedded_media.cppm`](../services/analyzers/embedded_media/src/embedded_media.cppm) to decode AIFF's little-endian field as the signed Java int, reject non-positive and header-addition-overflow values, and require the resulting length to fit the candidate span. WAVE now mirrors signed `getInt(4) + 8` semantics using widened arithmetic before accepting a positive length. The signature prefilter now uses JPEG's wildcard bytes 2..5, its exact 11-byte pattern, WAVE's 15-byte signature, and AU's four-byte signature. Added public pure parser predicates for focused tests and source comments documenting why those boundaries matter.

Added parser tests in [`embedded_media_tests.cppm`](../services/analyzers/embedded_media/tests/embedded_media_tests.cppm) for signature masks/minimum lengths, AIFF signed/overflow/truncation boundaries, and WAVE signed addition and 15-byte minimum. Updated [`README.md`](../services/analyzers/embedded_media/README.md), [`GHIDRA_PORT.md`](../services/analyzers/embedded_media/GHIDRA_PORT.md), and the requested [audit report](../services/analyzers/embedded_media/review/2026-10-27_18-41-41_ghidra-12.3-parity-audit.md).

No shared code, CMake, dependency, fixture binary/source, or other analyzer module was modified by this worker. The worktree contains concurrent changes from other workers outside this task's scope; they were not modified.

## Problems and Resolutions

EMB-HIGH-002 was initially described in the audit as a possible display-decoder mismatch. Source tracing proved it is an analyzer-acceptance mismatch: `CreateDataCmd` leads to `CodeManager.createCodeUnit()`, which invokes `Dynamic.getLength()`; JPEG's `getLength()` calls `ImageIO.read()` and fails data creation when no image decodes. The analyzer does not call `getValue()`. No decoder was added because no runtime integration/dependency was authorized and no parity-equivalent WIC/libjpeg behavior can be assumed. This remains open with exact Java evidence and a requested differential test plan in the audit report.

Event-scoped region reads (EMB-HIGH-001) and bounded code/data overlap checks (EMB-MEDIUM-001) require shared scheduler/context APIs owned by the coordinator; intentionally deferred without shared edits. The first timestamp command used unsupported PowerShell 5.1 `Get-Date -AsUTC` and failed; it was corrected with `.ToUniversalTime()`. One combined Git command reported “not a git repository” due to the runner's effective invocation directory; a subsequent explicit `git -C` against the specified worktree succeeded. Neither issue affected source changes.

## Validation

No C++ build, GoogleTest, analyzer CLI, CMake, Ninja, formatter, or static-analysis command was run, per the task constraints. Read-only Java source inspection confirmed the JPEG call path and signed field behavior; native source, test, and Markdown diffs were inspected. A scoped `git diff --check` completed without whitespace findings; Git emitted only expected LF-to-CRLF normalization warnings. Scoped `git status` confirmed changes are confined to the embedded-media source/tests/docs/review and this report, in addition to unrelated concurrent worktree changes.

Regression filters for the next authorized C++ validation are `EmbeddedMediaParserTest.*` and `EmbeddedMediaIntegrationTest.*`; a combined GoogleTest filter is `EmbeddedMediaParserTest.*:EmbeddedMediaIntegrationTest.*`. These tests were not executed here.

## Performance and Process Reflection

Task duration was 6 minutes 2 seconds wall-clock, from 23:48:01Z to the final source/status check at 23:54:03Z. Estimated active investigation was about 2.5 minutes; editing and diff review about 3 minutes; build/test/waiting time was zero. Each regression filter was specified but run zero times. One timestamp command failed due to the PowerShell version and was immediately corrected; one combined Git inspection failed due to effective runner directory and was rerun explicitly with `git -C`; estimated lost time was under 15 seconds total. No parallel-agent/worktree conflict occurred in the authorized files; unrelated concurrent changes were left untouched. For a repeat, inspect the analyzer-to-dynamic-datatype call chain before classifying JPEG parity, and keep parser helper APIs small and directly unit-testable; do not spend time trying decoder alternatives before dependency approval.

## Final Outcome

Implemented AIFF signed/overflow handling, WAVE signed dynamic length handling, and exact JPEG/WAVE/AU search signature minima/mask behavior, with focused parser tests and synchronized module/audit documentation. EMB-HIGH-002 is verified but unresolved until an approved ImageIO-compatible integration is selected and differentially tested. Event scope and bounded overlap remain shared coordinator work. No builds/tests were run by instruction.
