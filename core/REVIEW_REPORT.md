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
