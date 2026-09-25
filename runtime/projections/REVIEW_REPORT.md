# Review Report: Entity Recency Projection

## Review Record

- [x] Scope confirmation: reviewed the uncommitted `global-search-defaults` diff against `HEAD`, limited to event timestamp tracking in the software-model projection.
- [x] Source inspection: inspected [`software_model_projection.cppm`](software_model_projection.cppm) and the query contract at [`project_query.cppm`](../../core/contracts/project_query.cppm).
- [x] Test inspection: inspected [`backend_service_integration_tests.cppm`](../rpc/tests/backend_service_integration_tests.cppm), which checks timestamp presence and descending ordering through the RPC.
- [x] Validation status: native backend/test targets compiled and the focused Global Search integration test passed. Clang-tidy skipped C++ module consumers.

Date: 2026-09-23. Reviewer: Kilo. Reviewed diff: uncommitted worktree changes against `HEAD`.

## Assumptions

- Projection rebuild replays persisted event envelopes and therefore reconstructs recency without an additional database column.
- `aggregate_id` is the stable entity identity used by search results for function, symbol, and type events.

## Findings By Severity

### critical

- [x] No findings.

### high

- [x] No findings.

### medium

- [x] No findings.

### low

- [x] No findings.

## Verified Strengths

- [x] Timestamp metadata is rolled back with the rest of projection state if batch application fails.
- [x] Full replay clears and reconstructs timestamp metadata from the durable event stream.
- [x] The legacy type-event path also records timestamp metadata before returning.

## Reviewed Areas With No Findings

- [x] Batch rollback, replay reset, timestamp lookup, event application, and member ownership.
- [x] RPC-level test for non-increasing timestamps after sorting.

## Validation Results

- [x] `build.bat rpc` compiled the native RPC target.
- [x] The focused Global Search integration test passed.
- [x] `tidy.bat runtime --check` completed but skipped all 101 module consumers because clang-tidy cannot consume MSVC `.ifc` files.

## Unresolved Questions

- [x] None requiring a user decision.

## Residual Risks

- [x] Timestamp reconstruction depends on the existing event log retaining each entity's state-change envelopes.
- [x] The current analysis fixture does not contain data-string symbols, so native string-result behavior is not directly represented in the focused integration fixture.

## Final Follow-Up Decision

- [x] No remediation is pending because no findings were identified.

## Review Addendum: No-Return Projection (2026-09-25)

- Reviewer: Kilo, final self-review.
- Reviewed diff: uncommitted changes against `8b37c613b35143038aa8b471170bbcd2fe661662` on `re/decompile-fun-140001b10`.
- Assumptions: old function events may omit `no_return`; absence must retain the domain default, while new events preserve the explicit analyzer fact.
- [x] Scope confirmed: [`software_model_projection.cppm`](software_model_projection.cppm), [`README.md`](README.md), and function-event encoding in [`function_events.cppm`](../../core/events/function_events.cppm).
- [x] Source inspected: `FunctionStateChanged` decoding, optional field behavior, and function snapshot assignment were reviewed.
- [x] Test inspection completed: event codec and real-PE caller tests verify persisted state reaches the decompiler.
- [x] Validation status recorded below.
- [x] Areas not inspected: replay of a production user database from a pre-change release.

### critical
- [x] No findings.

### high
- [x] No findings.

### medium
- [x] No findings.

### low
- [x] No findings.

## Verified Strengths
- [x] Missing legacy payload fields default to `false`, preserving backward-readable event data.
- [x] New event payloads round-trip `no_return` for calls without a complete signature.

## Reviewed Areas With No Findings
- [x] Function entity upsert, address/range parsing, and other projection fields are unchanged.
- [x] No changes were made to unrelated memory, symbol, reference, or type projections.

## Validation Results
- [x] `build.bat integration`: passed the project query and decompilation assertions.
- [x] `build.bat all`: passed all 56 registered tests in 513.96 seconds.
- [x] `format.bat runtime`: completed.
- [x] `tidy.bat runtime --check`: completed read-only; C++ module consumers were skipped by clang-tidy.
- [x] `git diff --check`: passed.

## Unresolved Questions
- [x] None affecting the current event parser contract.

## Residual Risks
- [x] Older persisted events cannot reconstruct a no-return fact they never stored until analysis is rerun; the new idempotency key permits the refreshed event to replace that state.
- [x] clang-tidy is unavailable for this MSVC module consumer.

## Remediation Tracking
- [x] No findings require remediation.

## Final Follow-Up Decision
- [x] No critical, high, or medium finding IDs are proposed for remediation.
