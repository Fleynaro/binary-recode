# Core Module Review Report

## Review Metadata

- [x] **Scope:** exactly `HEAD~2..HEAD` (`778c5d87ad` and `3c123d1fda`), limited to `core` and the core-facing portions of the migration.
- [x] **Date:** 2026-09-16.
- [x] **Reviewer:** Kilo, independent read-only pass.
- [x] **Assumption:** runtime/service implementation findings are recorded in sibling reports; this report covers the declarations and invariants exposed by core.

## Review Status

- [x] Scope confirmation.
- [x] Core source, CMake module registration, and tests inspected.
- [x] Contract boundary inspection completed.
- [x] Validation status recorded.
- [x] No implementation fixes applied.

## Findings: Critical

### No findings

No confirmed critical defect was found in the core declarations themselves. The critical task-lifetime defect is in service/runtime ownership and is tracked in [`../REVIEW_REPORT.md`](../REVIEW_REPORT.md#critical-001).

## Findings: High

### No findings

## Findings: Medium

### No findings

The PE/Sleigh field-loss finding is in the adapters, not in the core DTO declarations: [`../REVIEW_REPORT.md`](../REVIEW_REPORT.md#medium-005).

## Findings: Low

### No findings

## Verified Strengths

- [x] `core/domain/address.cppm` preserves address-space identity and checked arithmetic.
- [x] `core/contracts/*.cppm` separates immutable values/providers from runtime ownership.
- [x] `core/domain/pcode.cppm`, `operand.cppm`, and `architecture.cppm` provide explicit fields for p-code, typed operands, and architecture metadata.
- [x] Core CMake registration includes domain, contract, event, and focused test modules.

## Reviewed Areas With No Findings

- [x] Identifier, address, range, bytes, p-code, instruction, and architecture value declarations.
- [x] `IPCodeDecoder`, `IPELoader`, `IDecompiler`, `IAnalyzer`, and operation/task contract declarations.
- [x] Core event draft/envelope declarations and event helper payloads.
- [x] Core CMake target and module registration.

## Validation Results

- [x] Exact two-commit diff and current core source were inspected read-only.
- [x] Existing core test registration was inspected.
- [x] `ctest --test-dir build --output-on-failure`: 49/49 passed.
- [x] `git diff HEAD~2..HEAD --check`: passed.
- [ ] Sanitizer, ABI, and module-interface stress validation were not executed.

## Unresolved Questions And Residual Risks

- [ ] Service adapters must populate all fields promised by the core DTOs; see the cross-module report.
- [ ] Operation cancellation semantics must remain consistent with `OperationContext` after worker-pool remediation.

## Follow-Up Decision

- [x] No core-only remediation is proposed.
- [ ] Cross-module remediation remains open in [`../REVIEW_REPORT.md`](../REVIEW_REPORT.md).

## Review Addendum: Function Termination Contract (2026-09-25)

- Reviewer: Kilo, final self-review.
- Reviewed diff: uncommitted changes against `8b37c613b35143038aa8b471170bbcd2fe661662` on `re/decompile-fun-140001b10`.
- Assumptions: `FunctionSnapshot::no_return` is independent of a full function signature and must survive durable function-state event replay.
- [x] Scope confirmed: [`events/function_events.cppm`](events/function_events.cppm), [`tests/event_codec_tests.cppm`](tests/event_codec_tests.cppm), and event documentation.
- [x] Source inspected: the effective no-return calculation, event payload, idempotency key, projection parser, and decompiler prototype consumer were traced end to end.
- [x] Test inspection completed: core event codec coverage and the real-PE integration assertions were inspected.
- [x] Validation status recorded below.
- [x] Areas not inspected: historical external project stores from previous software versions; migration impact is recorded as a residual risk.

### critical
- [x] No findings.

### high
- [x] No findings.

### medium
- [x] No findings.

### low
- [x] No findings.

## Verified Strengths
- [x] The event stores `no_return` independently from optional signature data.
- [x] The stable function idempotency key changes when the effective no-return contract changes, allowing reanalysis to append an updated snapshot.
- [x] The event test verifies both serialized state and distinct keys for returning/non-returning snapshots.

## Reviewed Areas With No Findings
- [x] Function event payload construction and projection replay default handling.
- [x] Core event codec regression and its CMake registration.
- [x] The integration assertion for `engine_abort.no_return` and caller decompilation.

## Validation Results
- [x] `build.bat core`: passed; `core_domain_tests` passed 1/1.
- [x] `build.bat integration`: passed the real-PE caller decompilation regression.
- [x] `build.bat all`: passed all 56 registered tests in 513.96 seconds.
- [x] `format.bat core`: completed; incidental formatter changes in untouched core files were removed from the final diff.
- [x] `tidy.bat core --check`: completed read-only; clang-tidy skipped MSVC module consumers because `.ifc` files are unsupported.
- [x] `git diff --check`: passed; only line-ending normalization warnings were emitted.

## Unresolved Questions
- [x] None requiring a user decision.

## Residual Risks
- [x] Historical function events that predate the `no_return` field replay as `false`; a subsequent analyzer run now has a distinct idempotency key and can persist the recomputed fact.
- [x] clang-tidy could not inspect C++ module consumers; MSVC compilation and full-suite execution cover the available validation.

## Remediation Tracking
- [x] No findings require remediation.

## Final Follow-Up Decision
- [x] No critical, high, or medium finding IDs are proposed for remediation.

## Parallel Batch Decompilation Self-Review (2026-09-26)

- [x] Scope confirmed: the batch callback contract in [`contracts/decompiler.cppm`](contracts/decompiler.cppm) and bounded instruction-range query in [`contracts/project_query.cppm`](contracts/project_query.cppm).
- [x] Reviewer: Kilo, implementation self-review. Reviewed diff: uncommitted changes against `33c23a7` on `re/batch-decomp`.
- [x] Assumptions: the callback span is borrowed only for the callback duration; function keys and query ranges use normalized project addresses.
- [x] Source inspection: public result/consumer lifetime and query contracts were compared with their runtime implementations.
- [x] Test inspection: the project test checks range membership and ordered batch results across multiple waves.
- [x] Areas not inspected: external downstream implementations of `IProjectQuery` outside this repository.

### Findings By Severity

#### critical
- [x] No findings in this diff; remediation not applicable.

#### high
- [x] No findings in this diff; remediation not applicable.

#### medium
- [x] No findings in this diff; remediation not applicable.

#### low
- [x] No findings in this diff; remediation not applicable.

### Verified Strengths And Reviewed Areas

- [x] Batch result ownership is explicitly borrowed and bounded to one wave.
- [x] Range queries specify deterministic address order and return only requested instructions.
- [x] Existing unrelated core findings above are unchanged and outside this review scope.

### Validation Results

- [x] `build.bat project`, `build.bat rpc`, and `build.bat decompiler` passed; full `build.bat all` is tracked in the task report.
- [x] Final `build.bat all`: 56/56 CTest targets passed in 355.64 seconds.
- [x] `tidy.bat core --check` completed but processed zero files because the wrapper skips MSVC module consumers.
- [x] `git diff --check` passed.

### Unresolved Questions And Residual Risks

- [x] No blocking question remains; downstream `IProjectQuery` implementations would need to implement the additive range query.
- [x] No benchmark with 100,000 synthetic function keys was run; bounded-wave correctness is covered by project tests.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs from this diff are proposed for remediation.
## Self-Review Addendum: Bitfield Layout Contract (2026-09-29 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: the uncommitted bitfield diff in core, limited to the canonical field layout rules, event-preserved fields, and their tests.
- [x] Reviewed diff: current paired-worktree changes against HEAD; no commit was created.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-29 UTC.
- [x] Assumptions: bitOffset is least-significant-bit based within the field allocation length; type-category and integer-width checks belong to typed runtime/decompiler boundaries.
- [x] Source inspection: [data_type.cppm](domain/data_type.cppm), [data_type_tests.cppm](tests/data_type_tests.cppm), and [type_events.cppm](events/type_events.cppm).
- [x] Test inspection: stable event codec fields, disjoint shared storage, bit overlap, ordinary overlap, out-of-range storage, and union rejection.
- [x] Validation status: final full C++ build/test passed 56/56 CTest suites.
- [x] Areas not inspected: external consumers of DataTypeDescriptor outside this repository; no data-type API version migration was requested.

### Findings by Severity

#### critical
- [x] No findings in this diff.

#### high
- [x] No findings in this diff.

#### medium
- [x] No findings in this diff.

#### low
- [x] No findings in this diff.

### Finding Remediation Status

- [x] No findings require remediation; no finding IDs are open.

### Verified Strengths and Reviewed Areas With No Findings

- [x] Disjoint bit ranges may share a storage span, while overlapping bit ranges and collisions with ordinary fields are rejected.
- [x] Ordinary fields reject nonzero bit offsets; union bitfields are rejected consistently with the runtime editor and provider.
- [x] Event codec tests assert bitOffset and bitSize survive serialization.
- [x] Type referential validity and selected integer width remain at boundaries that can resolve referenced descriptors.

### Validation Results

- [x] Final .\build.bat all: 56/56 CTest suites passed; total CTest time 329.06 seconds.
- [x] .\format.bat core: passed.
- [x] .\tidy.bat core --check: exited successfully but processed 0/144 module consumers because clang-tidy cannot parse the MSVC .ifc inputs.
- [x] git diff --check: passed; only line-ending normalization warnings were emitted.

### Unresolved Questions and Residual Risks

- [x] No core layout question remains open. Union bitfields are intentionally unsupported by this feature; runtime RPC and UI enforce that invariant.
- [x] Core validation cannot validate a field’s referenced integer type without a type catalog; runtime RPC and native materialization apply those checks.

### Final Summary

- [x] Critical findings: 0.
- [x] High findings: 0.
- [x] Medium findings: 0.
- [x] Low findings: 0.

#### Critical/High/Medium Fix Plan

- [x] No critical, high, or medium findings remain; no remediation IDs are proposed.

#### Medium/Low Follow-up

- [x] No core-only follow-up is required.

#### Validation Coverage

- [x] Layout validation, event serialization, full C++ build, focused module formatting, and available read-only static analysis were reviewed.

#### Reviewer Sign-off

- [x] Review complete. No findings require another remediation pass.
