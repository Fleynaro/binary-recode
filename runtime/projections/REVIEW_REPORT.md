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

## Parallel Decompilation Projection Self-Review (2026-09-26)

- [x] Scope confirmed: shared-reader locking and `instructions_in()` range lookup in [`software_model_projection.cppm`](software_model_projection.cppm), plus the [`project_query.cppm`](../../core/contracts/project_query.cppm) contract.
- [x] Reviewer: Kilo, implementation self-review. Reviewed diff: uncommitted changes against `33c23a7` on `re/batch-decomp`.
- [x] Assumptions: all projection mutations take the same exclusive shared-mutex lock; stored instruction ranges use inclusive end addresses.
- [x] Source inspection: read methods, write methods, index lookup, and range iteration were checked together.
- [x] Test inspection: project integration asserts every returned instruction belongs to the requested body.
- [x] Areas not inspected: cross-process persistence or sanitizer instrumentation.

### Findings By Severity

#### critical
- [x] No findings in this diff.

#### high
- [x] No findings in this diff.

#### medium
- [x] No findings in this diff.

#### low
- [x] No findings in this diff.

### Verified Strengths And Reviewed Areas

- [x] Query methods use shared locks while event application retains exclusive locking.
- [x] Range traversal begins at `lower_bound` for each normalized address range and filters by address space.
- [x] Existing event replay and rollback behavior is unchanged.

### Validation Results

- [x] Focused project, RPC, and full-suite builds passed; timing is recorded in the task report.
- [x] `tidy.bat runtime --check` skipped module consumers; `git diff --check` passed.
- [x] `build.bat all`: full build passed; 56/56 CTest targets passed in 355.64 seconds.

### Unresolved Questions And Residual Risks

- [x] No blocking question remains; the API intentionally returns value snapshots rather than live references.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs from this diff are proposed for remediation.

## Self-Review Addendum: Persisted CFG and Conditional Branches (2026-09-29 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: Reviewed [`software_model_projection.cppm`](software_model_projection.cppm) and event replay coverage in [`end_to_end_tests.cppm`](../../tests/integration/end_to_end_tests.cppm): backward-compatible reconstruction of stored instruction and block facts.
- [x] Reviewed diff: working-tree changes against HEAD 4352aeb on branch main.
- [x] Reviewer and date: Codex implementation self-review, 2026-09-29 UTC.
- [x] Assumptions: direct decoded branch targets, valid fallthrough addresses, and persisted instruction facts define the CFG available to the viewer.
- [x] Source and regression-test inspection completed for the scope stated above.
- [x] Validation status recorded below.
- [x] Not inspected: no live user runtime RPC instance was discoverable, so the active VS Code process could not be queried; the checked-in PE fixture exercises the same backend path.

### Findings by Severity

#### critical
- [x] No findings in this task diff.

#### high
- [x] No findings in this task diff.

#### medium
- [x] No findings in this task diff.

#### low
- [x] No findings in this task diff.

### Verified Strengths

- [x] The fixture function at 0x1400013A0 is split at the conditional branch fallthrough 0x1400013AF and taken target 0x1400013C3.
- [x] Function-state events retain block ownership and topology; projection replay and RPC return those facts.
- [x] The RPC response distinguishes taken and fallthrough edges and reports each instruction's actual owning block.

### Reviewed Areas With No Findings

- [x] Compatibility with older blockless function events is covered by canonical-flow reconstruction.
- [x] CFG facts are available before the optional legacy analysis pass and remain present after projection replay.
- [x] The generated Markdown changes only reflect newly visible block counts and CFG event fields.

### Validation Results

- [x] `RECODE_BUILD_DIR=C:\RE\re\build-cfg-verification .\build.bat all`: full build completed and all 56/56 CTest suites passed (CTest elapsed 349.07 seconds).
- [x] Focused core CFG/event tests passed 2/2; the RPC conditional-branch test passed 1/1; both focused integration scenarios passed 1/1 each.
- [x] `format.bat core`, `format.bat runtime`, `format.bat tests` and read-only `tidy.bat core --check`, `tidy.bat runtime --check`, `tidy.bat tests --check` completed. Clang-tidy skipped MSVC module consumers because it cannot read their `.ifc` imports.
- [x] `git diff --check` passed.

### Unresolved Questions

- [x] None blocking for the checked-in fixture and current event/runtime contracts.
- [x] Live-instance behavior remains unverified because runtime RPC discovery returned no live process.

### Residual Risks

- [x] A legacy event can be reconstructed only when its canonical instruction-flow records remain available; absence of both block facts and instructions leaves no graph to infer.

### Final Follow-up Decision

- [x] No critical, high, or medium finding from this diff requires remediation; unrelated historical findings already recorded elsewhere in this report were not reassessed.


---

# Task-Specific Review: Software Model Event Projection (2026-09-30)

- Reviewer: Codex agent (/root).
- Scope: uncommitted redesign diff on branch re/type-editors-redesign-20260930, reviewed against its base; paired frontend branch re-vscode/type-editors-redesign-20260930.
- Assumptions: existing model, projection, revision, event and RPC ownership remain canonical; C++ projection is validated against configured MSVC x64 only.

## Review Checklist

- [x] Scope confirmed for this module.
- [x] Source inspection completed: [software_model_projection.cppm](software_model_projection.cppm), [function event serializer](../../core/events/function_events.cppm)
- [x] Relevant tests inspected: Replay of optional stable prototype parameter identity was inspected for compatibility with old serialized events.
- [x] Validation status reviewed and recorded below.
- [x] Finding remediation status recorded; no confirmed defect found in this module's task diff.
- [x] Final follow-up decision recorded.

## Findings

### critical

No findings.

### high

No findings.

### medium

No findings.

### low

No findings.

## Verified Strengths

- [x] Projection reads a serialized identity when present and retains the historical deterministic fallback when absent.

## Reviewed Areas with No Findings

Replay of optional stable prototype parameter identity was inspected for compatibility with old serialized events.

## Validation Results

Final cmd /c build.bat all passed 56/56 CTest targets, including runtime event/replay coverage.

## Unresolved Questions

- None blocking the reviewed scope. Compatibility evidence covers persisted events created by both new and legacy serializer shapes; IDs remain local to a prototype.

## Areas Not Inspected

- No modified file within the listed module scope was deferred; unrelated files and behavior outside this task diff were not reviewed.

## Residual Risks

- Only Windows MSVC x64 was available for generated layout compile/runtime validation.
- Enum storage remains signed 64-bit; unsigned 64-bit values above INT64_MAX are outside the existing persisted model.

## Remediation Tracking and Final Follow-up Decision

- [x] No critical, high, medium, or low finding IDs are open from this task diff.
- [x] No source remediation is proposed for this review.

## Phase 2 Query Extraction Self-Review (2026-10-01)

### Review Scope

- [x] Scope confirmed: [software_model_projection.cppm](software_model_projection.cppm), child [software_model/query.cppm](software_model/query.cppm), module registration in [../CMakeLists.txt](../CMakeLists.txt), and runtime query/replay tests.
- [x] Reviewer/date: Codex implementation self-review, 2026-10-01.
- [x] Assumptions: projection state/reducer remains authoritative; query locks protect the same maps and queries return stable value copies.
- [x] Source/tests inspected for context lifetimes, lock acquisition, delegation, and query order.
- [x] Validation: final clean full build/test passed 56/56.
- [x] Areas not inspected: event-family reduction was not extracted; see [software_model/REVIEW_REPORT.md](software_model/REVIEW_REPORT.md).

### Findings by Severity

#### critical

- [x] No findings; no remediation items.

#### high

- [x] No findings; no remediation items.

#### medium

- [x] No findings; no remediation items.

#### low

- [x] No findings; no remediation items.

### Verified Strengths and Reviewed Areas With No Findings

- [x] The new query boundary holds only borrowed references and takes the shared lock inside each query operation.
- [x] The parent projection retains reducer mutation, replay, and rollback ownership.
- [x] Query tests and module registration pass in the clean full build.

### Validation, Residual Risks, and Follow-up

- [x] `build.bat all --clean --test`: passed 56/56.
- [x] `git diff --check`: passed.
- [ ] Reducer/event-family decomposition and independent reducer test coverage remain follow-up work.

### Final Follow-up Decision

- [x] No critical, high, or medium finding IDs are proposed for remediation.
