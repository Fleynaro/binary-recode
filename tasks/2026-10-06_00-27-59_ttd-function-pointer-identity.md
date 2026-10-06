# Task Execution Report: TTD Function-Pointer Identity Validation

## Task Statement

Implement user plan item 145 in the paired worktree at `C:\RE\wt\ttd-snapshot-tests\re-vscode` and, if needed, `C:\RE\wt\ttd-snapshot-tests\re\sdk\patch`. Validate that generic transformed C++ mock calls through function pointers, member pointers, and virtual dispatch match the actually selected edited function against the stable module/RVA identity recorded by TTD, including callsites selecting different overrides across snapshots. Do not weaken isolation by executing original callees or serializing captured oracle code or addresses. First inspect existing typed `FunctionReference`/`TargetAddress` mapping and SDK identity-aware dispatch; implement the smallest sound mapping and regression tests rejecting a wrong override/function pointer. Do not perform UI/E2E work. Run focused frontend unit tests and SDK identity tests, format only affected frontend/C++ module wrappers, and maintain this report. Do not edit `services/debugger/win_ttd/analysis`, the backend RPC test file, shared coverage plan, or main execution report. Preserve all staged changes and do not stage or commit. If current generated source metadata cannot safely support the behavior, make no speculative patch and report an evidence-based blocker plus the smallest required contract/source metadata change.

## Execution Timeline

- `2026-10-06 00:27:59Z`: Began task; inspected both paired worktree statuses. The frontend has staged changes in the transform and two related tests. The backend has extensive staged changes, including SDK patch files, and additional unrelated/parallel unstaged changes.
- `00:28-00:29Z`: Reviewed frontend instructions and the relevant staged transform/SDK diffs. Confirmed explicit SDK `FunctionReference` dispatch supplies `TargetAddress` and validates `mockCalls[].callee`; generic function-pointer/member wrappers dispatch through `invoke_next_function`, which checks ordered arguments/results but not callee identity.
- `00:29Z`: Traced generated metadata and runner. `transformGeneratedFunctionSource` gets a translation-unit-local map derived from included generated headers, and only transforms identities represented in visible source tokens. The generated runner passes the tested function identity and prototype fingerprint, not a callable registry. The existing local metadata cannot establish which compiled edited override or function pointer a generic runtime expression selected. Avoided speculative product changes under the explicit safety condition.
- `00:29-00:30Z`: Ran focused frontend transform/project-build tests and SDK identity tests. The SDK wrapper completed its patch build and CTest targets; a direct filtered GoogleTest invocation confirmed both identity cases.
- `2026-10-06 00:30:08Z` (local clock `+05:00`): Final status and whitespace checks passed. This task added only its execution report; a separate untracked task report appeared concurrently and was left untouched. No product source/test changes, staging, or commits were made.

## Implementation Details

- No product implementation was made because the current generated source contract cannot safely map a dynamic edited callable selection to the stable recorded callee identity.
- The frontend's `generatedFunctionAddresses` map is scoped to address-backed function headers included by one source file and supplies identities for symbols lexically referenced by that source; it is not a registry of edited callable addresses or virtual slots. `runtimePatchTransform.ts` has no per-invocation/per-callee snapshot metadata input.
- The generated snapshot adapter in [`runtimePatchSnapshot.ts`](../../re-vscode/extension/src/runtimePatchSnapshot.ts) passes only `SnapshotFunctionIdentity` for the edited target plus its prototype fingerprint. It emits no selected-callee registry.
- The SDK's identity-taking `invoke_indirect_call(TargetAddress, ...)` and `invoke_indirect_member_call(TargetAddress, ...)` validate stable identity, but the generic generated wrappers call `invoke_snapshot_test_next_function`, and `SnapshotTestRuntime::invoke_next_function` advances by order and verifies arguments without comparing the expected `callee`.
- The minimal required contract/source metadata is a generated registry mapping each stable callee `(module, RVA)` to the corresponding compiled edited callable identity, together with a safe way for each transformed indirect/member/virtual call expression to report the actually selected registry entry. For virtual dispatch, generated source metadata must identify the edited virtual slot/override mapping; a trace-process vtable/function pointer cannot be used. SDK dispatch must reject unregistered or mismatched selections before consuming mock results. The registry must be runtime-compiled metadata only and must not serialize original code or addresses.
- References: [`runtimePatchTransform.ts`](../../re-vscode/extension/src/runtimePatchTransform.ts), [`runtimePatchSnapshot.ts`](../../re-vscode/extension/src/runtimePatchSnapshot.ts), [`patch_runtime.cppm`](../sdk/patch/patch_runtime.cppm), [`snapshot_test_context.cppm`](../sdk/patch/snapshot_test_context.cppm), [`snapshot_test_runtime.cppm`](../sdk/patch/snapshot_test_runtime.cppm), and [`dynamic-ttd-snapshot-coverage-plan.md`](2026-10-05_13-55-54_dynamic-ttd-snapshot-coverage-plan.md).

## Problems and Resolutions

- Existing staged and unstaged work is present in both worktrees. Resolution: preserve it and review relevant diffs before making overlapping edits; do not stage or commit.
- Generic indirect dispatch has no stable identity input. The generic wrapper's `invoke_next_function` deliberately checks only the next ordered mock and arguments, while the available identity-aware APIs require an explicit `TargetAddress`. Inferring an override from call order/arguments would accept a wrong override with matching arguments, and probing/calling the original destination would violate isolation. Resolution: no speculative implementation; report the missing generated callable-registry contract above.
- The SDK build wrapper printed repeated vcpkg lock-wait notices before continuing; it completed successfully. No retry or source workaround was needed.

## Validation

- `pnpm --filter recode-vscode exec tsx --test tests/runtimePatchTransform.test.ts tests/runtimePatchProjectBuild.test.ts` — passed, 20/20 tests. This includes staged transform behavior and a standalone generated runtime-patch compile test; reported total duration was `45.832 s`, including `45.402 s` for the compile test.
- `cmd /c "build.bat patch --test --gtest_filter=*IdentityAware*"` — passed. Patch SDK build succeeded and CTest passed both SDK test targets (2/2). The wrapper output does not expose total wall duration; estimate from the command/output is about 20 seconds. It printed vcpkg lock waits but did not fail.
- `build\sdk\patch\tests\recode_patch_sdk_tests.exe --gtest_filter=*IdentityAware*` — passed, 2/2: `IdentityAwareIndirectCallRejectsUnexpectedRecordedDestination` and `IdentityAwareVirtualMemberCallChecksConcreteDestination`.
- `git diff --check` and `git diff --cached --check` in both paired worktrees — passed. Git emitted only existing LF-to-CRLF working-copy warnings for unrelated changed backend files.
- No formatting wrapper was run: no product source/module was changed, and formatting the staged task changes would exceed the allowed scope. UI/E2E and backend RPC tests were not run as prohibited/out of scope.

## Performance and Process Reflection

- Wall-clock duration was about 2 minutes 9 seconds, from `00:27:59Z` to the final status check at `00:30:08Z`.
- Estimated effort: investigation and contract tracing about 65 seconds; report editing about 15 seconds; validation waiting about 46 seconds for the frontend command plus approximately 20 seconds for the SDK build (these commands ran in parallel, so their wait did not add linearly to wall time); final status/report review about 10 seconds. The SDK command duration is an estimate because the runner did not report elapsed wall time.
- Each frontend command ran once; it was a focused test-file selection, though the project-build test intentionally performs a standalone compile and accounts for nearly all of its 45.8-second duration. The SDK build/test wrapper ran once, followed by one direct filtered SDK executable run. Neither expensive validation was repeated.
- One SDK command encountered transient vcpkg lock waits. A separate untracked task report appeared in the backend worktree after the initial status check; it was not inspected or modified. No shared-file conflict or repository-file lock occurred, and existing staged changes remained untouched. No failed validation command or retry occurred.
- A similar investigation would be faster with a generated-project metadata contract that carries an explicit stable-callee-to-edited-callable registry and callsite selection descriptor into the transformer/SDK; without it, safe implementation is not available from the current inputs.

## Final Outcome

- Blocked from implementing item 145 safely by missing generated callable/virtual-slot identity metadata. Existing identity-aware SDK entry points pass focused tests but are not used by generic transformed indirect/member calls.
- No product files were changed; all staged changes were preserved, and no files were staged or committed by this task.
- Required follow-up is the smallest contract/source metadata change described above, followed by generic wrong-function-pointer and wrong-override tests, including a single callsite selecting different overrides across snapshots.
