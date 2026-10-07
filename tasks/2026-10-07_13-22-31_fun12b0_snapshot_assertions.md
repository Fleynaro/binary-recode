# FUN_1400012B0 Snapshot Assertions — Execution Report

## Task Statement

Restore exact snapshot byte assertions for `FUN_1400012B0`, including the expected return bytes `[180, 0, 0, 0, 0, 0, 0, 0]`, the returned-pointer mock effect byte `[80]`, and the module-global output bytes `[5, 0, 0, 0]`. Keep the test capable of finding the matching invocation among multiple generated snapshots, explain why those exact values matter, and validate the focused RPC test in the current worktree.

## Execution Timeline

- **2026-10-07 13:22:31 UTC:** Started this correction in the existing worktree; reviewed the `FUN_1400012B0` predicate that had been generalized in the preceding change.
- **First focused attempt:** Added the requested values but initially treated 85 as a top-level global input and the first indirect-call result as eight bytes. The test failed in 42.96 seconds. Reading the supplied snapshot JSON showed both assumptions were wrong: 85 is the second call's global effect, and the first call returns a four-byte `int4`.
- **Corrected assertions:** Moved the 85 check to the global mock effect and matched the four-byte result separately from the eight-byte `uint8` caller return. Kept exact checks for the returned byte and final global output.
- **Focused validation:** The filtered `build.bat rpc --test` run passed, including the RPC integration case (29.83 seconds) and both SDK test targets; a direct rerun using the review recording passed the same RPC case in 24.39 seconds.
- **Trace comparison:** A separate older indexed-callback recording did not contain this documented invocation and therefore failed the exact-sample predicate. The test passed with recordings that contain the supplied 180/85/80/5 sample.
- **Final checks:** RPC formatting, read-only clang-tidy, and `git diff --check` completed.

## Implementation Details

Restored fixed byte checks in [backend_service_snapshot_tests.cppm](../runtime/rpc/tests/backend_service_snapshot_tests.cppm) while keeping the existing search across all `FUN_1400012B0` snapshot files. The predicate now verifies:

- the first mock result is the four-byte `int4` value `[180, 0, 0, 0]`;
- the caller's `uint8` `expectedReturn` is `[180, 0, 0, 0, 0, 0, 0, 0]`;
- the indirect callee's returned-pointer effect injects `[80]`;
- the callee's global effect supplies `[85, 0, 0, 0]` before the caller XOR;
- the caller's resulting global output is `[5, 0, 0, 0]`.

I had removed the exact expectations when I generalized the predicate to accept semantically equivalent invocations. That kept the test flexible across snapshots but discarded the documented injection contract. The correction now requires the known sample among all invocation files and then runs the test reimplementation against that exact snapshot.

## Problems and Resolutions

- The supplied JSON has no top-level `inputs` record for the global value 85. It records 85 as a `module_global` effect on the second mock call, so checking `inputs` was incorrect.
- The first indirect callee returns an `int4` and therefore has four result bytes. Only the caller's `uint8` `expectedReturn` uses eight bytes.
- The older indexed-callback trace does not contain this fixed sample. The exact-value test is validated against analyzer recordings that contain the user's documented invocation.

## Validation

Commands were run from the current worktree root. `<documented-analyzer-trace>` and `<review-trace>` refer to existing retained recordings; no traces were modified.

```powershell
$env:TTD_TEST_TRACE = '<documented-analyzer-trace>'
.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.SnapshotCreationCapturesAdditionalAnalyzerFunctionExamples

$env:TTD_TEST_TRACE = '<review-trace>'
.\build\runtime\rpc\tests\recode_runtime_rpc_tests.exe '--gtest_filter=BackendServiceIntegrationTest.SnapshotCreationCapturesAdditionalAnalyzerFunctionExamples'

.\format.bat rpc
.\tidy.bat rpc --check
git diff --check
```

- Filtered build and CTest: **exit 0**, 3/3 CTest targets passed; `SnapshotCreationCapturesAdditionalAnalyzerFunctionExamples` passed in 29.83 seconds, total CTest time 30.10 seconds.
- Direct replay test with the review trace: **1/1 passed** in 24.39 seconds.
- An initial focused run with incomplete byte assumptions failed in 42.96 seconds. An older indexed-callback trace also did not match the documented sample; these attempts exposed the wrong value location/width and trace mismatch, not an implementation regression.
- `format.bat rpc`: passed, 92 files formatted.
- `tidy.bat rpc --check`: exit 0, 2 files processed and 90 module consumers skipped because clang-tidy cannot parse MSVC `.ifc` consumers.
- `git diff --check`: passed.

## Performance and Process Reflection

- **Wall-clock duration:** approximately 13 minutes, from 13:22:31 to 13:35 UTC.
- **Estimated activity split:** investigation and snapshot-shape inspection about 4 minutes; editing and formatting about 2 minutes; building and test execution about 4 minutes; trace discovery, retries, and waiting about 3 minutes. Estimates are based on tool timings and milestone timestamps.
- **Validation counts:** one filtered build/test run passed; one direct focused replay run passed. Two earlier trace/assertion attempts failed and are documented above. Formatting and tidy each ran once after the correction.
- The first build rebuilt more RPC dependencies than expected after formatting updated timestamps. Reusing the resulting build made the later direct run fast. A future run could use the direct test binary immediately after an incremental wrapper build.
- No worktree, parallel-agent, merge, or rebase overhead occurred. No UI E2E tests were run.

## Final Outcome

The `FUN_1400012B0` snapshot test again asserts the exact injected sample values: result and caller return 180, pointer effect 80, global mock effect 85, and final global output 5. The focused RPC test passes on traces containing that documented sample. The test still scans all generated snapshots, so it supports multiple invocation files without weakening the required sample contract.
