# Hypothesis Removal Review

## Scope

- Date: 2026-10-13 UTC
- Reviewer: Codex
- Reviewed change: backend removal commit c0140fd and paired frontend removal commit c6bcca8, plus corrective changes in the current worktree.
- Assumption: the eight requested kinds are retired while unlisted kinds remain available; old event histories remain readable without exposing retired kinds as current model data.
- Inspected: hypothesis event encoding/decoding, projection replay and preview, registry validation and public query paths, focused core/runtime tests, frontend list/graph sources and tests, and git history for the retired kind names.
- Not inspected: every deleted line in the 111-file backend removal commit, interactive UI behavior, or replay against a real pre-removal project database.

## Findings

### Critical

- None.

### High

- [x] HYP-001 - Retired hypothesis events could repopulate the current registry during replay and then appear through generic hypothesis queries. Before the fix, event decoding remained kind-agnostic and projection replay used ordinary registry insertion. Reproduction: open a project whose event history contains a HypothesisRecorded row for one of the eight removed kinds; the row and its support events could be restored and read as current data. The cause was removing the typed workflows without a replay compatibility and read-boundary policy. The fix separates new insertion from durable replay, rejects new writes for retired kinds, retains historical rows only to resolve old events, and filters retired rows and dependent recipes from public queries and eligibility. See [hypothesis.cppm](../../../core/domain/hypothesis.cppm:19), [hypothesis_events.cppm](../../../core/events/hypothesis_events.cppm:305), [hypothesis_store.cppm](../hypothesis_store.cppm:118), [software_model_projection.cppm](../../projections/software_model_projection.cppm:1418), [runtime_tests.cppm](../../tests/runtime_tests.cppm:693), and [event_codec_tests.cppm](../../../core/tests/event_codec_tests.cppm:50). Unit tests cover decoding, replay insertion, public-query suppression, and eligibility; a full database reopen was not exercised.

### Medium

- [x] HYP-002 - Removing graph workflows also removed typed validation for the retained CallTargetHypothesis kind. Generic registry insertion could accept a malformed call-target payload, subject, or owner set from historical events. Reproduction: replay a CallTargetHypothesis row with malformed payload bytes, a noncanonical callsite subject, or missing required owners; before the fix it passed generic identity validation. The fix restores canonical payload, subject, exact-owner, caller/target body, shared resource, callsite-range, and historical graph-owner checks, and rejects new CallTarget writes because its current producer depended on the removed DFG. See [hypothesis_store.cppm](../hypothesis_store.cppm:199) and [runtime_tests.cppm](../../tests/runtime_tests.cppm:742). The removed DFG payload codec cannot be restored without reintroducing that workflow, so the replay check verifies the stable graph-owner shape and related body claims, not the retired graph payload bytes.

### Low

- None.

## Verified Strengths

- The retained CallTarget and StructField presentation branches and tests remain in [HypothesisListViewer.tsx](../../../../re-vscode/webview/src/components/HypothesisListViewer.tsx:404), [hypothesisGraphPresentation.ts](../../../../re-vscode/webview/src/lib/hypothesisGraphPresentation.ts:88), [hypothesisListViewer.test.tsx](../../../../re-vscode/webview/tests/hypothesisListViewer.test.tsx:116), and [hypothesisGraphViewer.test.tsx](../../../../re-vscode/webview/tests/hypothesisGraphViewer.test.tsx:112).
- A source/test search found no frontend references to the eight retired names. Backend references to the serialized names are limited to compatibility classification and its tests; active producers and payload implementations were removed.
- Git history searches for the eight serialized names traced their introducing workflows, including commits ab6e3572, d8597d46, 1a46d35b, 53c8e0f1, and 46034c2a.

## Validation

- Runtime regression tests passed: 2 tests in 19.24 seconds.
- Core event-codec regression test passed: 1 test in 14.25 seconds.
- Final full backend build and CTest passed: 59/59 CTest entries. The command took 721.03 seconds; CTest took 411.62 seconds. See [full build log](../../../build/review-full-tests-final.log) and [CTest log](../../../build/review-build/Testing/Temporary/LastTest.log).
- An earlier isolated run was invalid: two build commands overlapped in one output directory, producing RC1109/C1083 output collisions, and the scratch source root lacked Sleigh specification fixtures, so CTest reported 35/59 passed. The fixtures were added to the isolated publish directory before the final run. The discarded run is recorded in [the overlap log](../../../build/review-overlap-LastTest.log).
- Frontend source/tests were unchanged during this review. The earlier task's frontend build and tests excluding E2E passed; this review's frontend scan found no retired names.

## Areas Not Inspected

- Replay against an actual pre-removal project database.
- Manual UI interaction and E2E scenarios.
- Historical task reports, which can mention retired kinds as project history.
