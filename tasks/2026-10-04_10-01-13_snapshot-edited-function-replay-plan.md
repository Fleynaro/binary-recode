# Plan: Isolated Edited-Function Snapshot Replay

## Scope

Finish the isolated function snapshot workflow requested by the user: generated tests call the function produced by Edit function through its included header, snapshots are created from the project's default TTD trace, and a standalone test executable validates replay without using the original process address or hook path.

## Remaining Implementation Steps

1. Extend the TTD snapshot proof's pure scalar opcode whitelist to accept `POPCOUNT`, which the real x64 trace emits while lowering parity flags. (Done.)
2. Normalize raw Sleigh memory selectors and direct `ram` varnode copies into explicit bounded global loads/stores for proof analysis; omit the x64 RET stack return-address load from target memory effects. (Done.)
3. Give callbacks a separate cursor positioned at the callback thread/position and use `GloballyConservative` reads for process memory, because callback `IThreadView` defaults to `ThreadLocal` and may omit memory produced by other threads. (Done.)
4. Add a regression to the extraction fixture that models the real trace's `ram` varnodes, parity helper, and RET stack mechanics, then asserts the global snapshot is created with the correct input/output bytes. (Done.)
5. Build and run the focused TTD analysis test suite, including its real TTD trace fixture. (Done.)
6. Rebuild and launch the paired frontend/backend ready workflow, create a snapshot for the fixture's edited function, and verify the RPC response names the created JSON file. (Done.)
7. Compile and execute the generated standalone snapshot test against the edited function source and generated JSON snapshot. (Done.)
8. Run the required focused and final repository validations, inspect both worktree diffs, and update the execution report with commands, durations, outcomes, and remaining limitations. (Done: all 58 native CTest entries, focused frontend tests, and the actual ready-mode standalone snapshot test passed.)

## Acceptance Checks

- Generated source includes the edited function's canonical header and invokes `run_all_snapshots<&filler_engine_a>` directly.
- Generated source uses snapshot module/RVA identity only as stored-data identity, without `TargetAddress::main_executable` or original-process target resolution.
- Snapshot extraction against `recode/traces/test_analyzers_integration.run` succeeds for `filler_engine_a` in `test_analyzers_integration.exe` and produces at least one JSON snapshot.
- The snapshot JSON is consumed by a standalone CMake test executable that compiles the editable `.cpp` and passes its recorded invocation comparison.
- Regression, focused build/test, relevant format/static-analysis, and final integration checks are recorded accurately in the execution report.

## Plan Review

Reviewed before continuing implementation on 2026-10-04 UTC.

- [x] Direct-call acceptance criteria match the screenshot and user's clarification that only the edited `.cpp` function is under test.
- [x] Snapshot creation is checked against the actual ready-mode fixture trace and executable rather than only synthetic target data.
- [x] `POPCOUNT` regression is exercised through extraction behavior, preserving the end-to-end proof contract.
- [x] The real trace's direct global `ram` varnodes and RET stack mechanics are represented in the synthetic regression so adapter normalization cannot regress silently.
- [x] TTD's documented `ThreadLocal` limitation is considered; snapshot input/output reads use a cursor at the same callback position with the documented conservative global policy.
- [x] Standalone build/run check proves the generated snapshot feeds an out-of-process executable.
- [x] Validation uses focused checks during iteration and reserves the broad check for the final milestone; all 58 native CTest entries passed.
- [x] Worktree is the repository's paired backend/frontend worktree created by `scripts/create_agent_worktree.bat`.

Review outcome: the expanded steps cover both reported problems, direct-memory Sleigh representation, and the TTD callback policy that caused the global read to disappear. The normalization remains bounded to direct image-global copies and the canonical x64 RET stack load; pointer-indirect and unknown RAM accesses still fail closed. A separate cursor is positioned only for bounded snapshot memory reads, leaving ordered replay callbacks and the main cursor untouched. Cross-thread write validation also checks each write's trace position against the recorded invocation interval so writes during blocking helpers cannot escape the hermeticity audit.
