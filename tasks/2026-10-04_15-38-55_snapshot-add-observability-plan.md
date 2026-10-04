# Plan: Snapshot Creation for the `add` Function

## Task Statement

Investigate and fix why creating a snapshot for the generated `add` function reports success but creates no snapshot. Inspect OpenTelemetry operation `op_1c1902d4-4764-42a8-95f5-13b001434c85`; improve telemetry and logs if that trace does not expose the cause. Add and run runtime/RPC and integration tests. The user explicitly forbids creating or running E2E tests. The user continues to launch and test the extension with `dev:extension:real:ready`.

The user attached screenshots showing `recode/functions/FUN_140001070/FUN_140001070.cpp` with `int4 add(undefined8 param_1, int4 param_2, int4 param_3)`, its sum assignment/return body, a scan summary with `created: 0`, `snapshots: 0`, `invocations: 1`, `unsupported: 1` and an unsupported-parameter diagnostic, followed by a misleading `Function snapshots created` success toast.

## Investigation and Design

### Findings

- Tempo query `{ span.recode.operation_id = "op_1c1902d4-4764-42a8-95f5-13b001434c85" }` found trace `dae12d57a97959539fa9dfa5d68313bc`.
- The extension and RPC spans completed with transport/result `ok`; the backend snapshot span reports one target, one invocation, zero snapshots, and one unsupported invocation. It contains no diagnostic reason.
- The attached warning supplies the missing reason: `undefined8 param_1` is represented as an eight-byte `DataTypeKind::unknown`, which the Windows x64 ABI proof currently rejects before replay persistence. This is an opaque register value in the shown implementation; no body use or pointer dereference is shown.
- The generic write-completion toast is keyed only to successful RPC completion. The command already reports the domain result separately, so the generic toast incorrectly says “Function snapshots created” when the extraction result has zero snapshots.

### Approved implementation sequence

1. Extend the ABI proof to accept one-through-eight-byte `unknown` values as opaque integer bits only when stored in the correct positional Windows x64 integer register. Keep them out of pointer-root analysis so any dereference through such an unresolved value continues to fail closed. Preserve pointer classification requirements for resolved object pointers.
2. Add a TTD analysis regression that proves an `undefined8`-style value can be captured and serialized for a pure scalar target and a negative case proving an unresolved pointer dereference remains unsupported. Add a runtime/RPC integration regression against the analyzer fixture to confirm the function metadata preserves the unknown eight-byte argument shape used by the extractor.
3. Replace the generic creation-success wording for `traceTestSnapshot/*` with neutral completion wording; retain write-method classification and copyable operation/trace ID actions. Keep the result-count notification and its partial-result warning as the command's authoritative user feedback. Add extension unit coverage for the no-snapshot result and the neutral notification.
4. Add bounded snapshot result telemetry at the worker and RPC boundaries: unsupported target count and first diagnostic code/context (parameter ordinal, bounded type kind, and width when the ABI proof supplies them). Mark unsupported or partial outcomes distinctly and emit warning-level structured logs. Do not record snapshot contents, argument values, paths, or dynamic diagnostic text as span attributes.
5. Update TTD analysis README and runtime/RPC API documentation for opaque unresolved scalar handling and its fail-closed pointer-memory boundary.
6. Format and run focused validation through repository wrappers: runtime/RPC integration tests, TTD analysis/integration tests, and the two focused extension unit test files. Do not create or run E2E tests and do not run the `integration` build mode (it selects the architecture end-to-end suite).

## Plan Review

Reviewed before implementation in [`review/2026-10-04_15-38-55_snapshot-add-plan-review.md`](review/2026-10-04_15-38-55_snapshot-add-plan-review.md). The sequence was approved with the safety boundary and validation scope above. No implementation began before this review.

## Execution Notes

- The focused `ttd_analysis` mode also generates its trace by running `ttd_recorder_tests`. The selected `GTEST_FILTER` initially leaked into that preparatory CTest and prevented trace generation. Added `--unset=GTEST_FILTER` to the preparation process in `build.bat`, then verified the filtered analysis case end to end through the native TTD integration path.
- Rebuilt the tracked symbolized debuggee fixture after changing its source signature so recorded invocation values match the new `undefined8` argument contract.
- The generic snapshot notification also owns the operation/trace ID copy actions. The final implementation keeps those actions and changes the message to `Function snapshot extraction completed`, while the command summary remains responsible for reporting whether any files were created.
- The full focused RPC and TTD integration commands, extension unit tests, formatter/tidy checks, and no-E2E constraint are recorded in the execution report.
