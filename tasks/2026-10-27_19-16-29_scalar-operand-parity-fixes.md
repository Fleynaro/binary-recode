# Scalar Operand Parity Follow-Up

## Task Statement

Implement the authorized scalar-operand portion of the Ghidra 12.3 parity audit in `C:\RE\wt\analyzer-oracle-min\re` only. Ownership is limited to `services/analyzers/scalar_operand_references` source, tests, README, GHIDRA_PORT evidence, and its review report. Re-read original `ScalarOperandAnalyzer` helper semantics. Implement confirmed local discrepancies SOR-007 and SOR-002 only to the extent the existing native model supports them, plus other strictly local corrections that can be proven and tested. Do not edit Data Reference, shared infrastructure, analyzer registration, profiles, or other analyzers. Preserve descriptor subscriptions until coordinated event-channel migration. When a shared operand/address/offset-reference API is required, report the exact request instead of editing shared code. Add regression tests for changes without weakening assertions or silently changing expected outputs. Keep English comments and module documentation synchronized. Use `apply_patch` for edits. Do not run builds, tests, CLI, CMake, Ninja, format, or tidy because the main agent owns validation. Maintain the original review report with accurate implemented versus unverified status, and report changed files, Java evidence, test filters, and remaining discrepancies.

## Execution Timeline

- 2026-10-27 19:16:29 UTC: Began implementation follow-up using the authorized worktree and scope.
- 2026-10-27 19:16 UTC: Re-read native analyzer, tests, README, GHIDRA_PORT, original review, Java `checkOperands`, `addReference`, `checkOffcutFuncRef`, and `checkForJumpTable`, and the native decoded operand model.
- 2026-10-27 19:16 UTC: Confirmed SOR-007 was an audit false positive: native's existing `reference.operand_index == operand_index` clause already rejects a different-target edge on the same operand. Plan is to strengthen its test rather than alter the correct implementation.
- 2026-10-27 19:16 UTC: Determined SOR-002's exact Java scalar width is not carried by `sleigh_runtime::Operand`; its `value_mask` is instruction-length-sized and no explicit scalar bit length is exposed to this analyzer. Width inference from that mask would be unsupported, so relocation matching is deferred with a precise shared-model request.
- 2026-10-27 19:17 UTC: Strengthened `PreservesExistingOperandReference` to use different existing and scalar destinations, source-checked the suppression predicate and original DATA-edge assertion, synchronized README/GHIDRA_PORT, and corrected the original SOR-007 review finding.

## Implementation Details

- Changed [`scalar_operand_references_tests.cppm`](../services/analyzers/scalar_operand_references/tests/scalar_operand_references_tests.cppm) so `PreservesExistingOperandReference` adds an existing DATA edge to `0x140002000` while its scalar resolves to `0x140003000`; the test asserts the speculative edge is absent and the original edge remains.
- Updated [`README.md`](../services/analyzers/scalar_operand_references/README.md) and [`GHIDRA_PORT.md`](../services/analyzers/scalar_operand_references/GHIDRA_PORT.md) to document same-operand precedence and the unresolved scalar-width contract.
- Corrected [`2026-10-27_18-41-41_ghidra-12.3-parity-audit.md`](../services/analyzers/scalar_operand_references/review/2026-10-27_18-41-41_ghidra-12.3-parity-audit.md): SOR-007 is withdrawn as a false positive; SOR-002 and the other verified findings remain unresolved.
- No analyzer source change was justified. Descriptor subscriptions remain unchanged per coordination instruction; no shared source was edited.

## Problems and Resolutions

- The audit claimed SOR-007 allowed a different-target reference on the same operand, but the code's first disjunct compares only `operand_index` and already rejects it. Resolution: correct the audit and strengthen the regression scenario to prove the existing behavior.
- Java relocation comparison depends on `Scalar.bitLength()` (8/16/32/64). Native `sleigh_runtime::Operand` exposes one optional numeric value and a byte mask sized to the instruction, not a scalar bit-width contract. Resolution: do not guess from the mask or relocation type; document the required shared API.

## Validation

- Read-only source verification only. No build/test/CLI/CMake/Ninja/format/tidy command will be run per instruction; the main agent owns validation.
- Focused validation filter for the strengthened test: `AnalyzerPipelineTest.PreservesExistingOperandReference`. Not run in this task.
- Manual diff review confirmed changes are limited to the authorized module documentation/test/review and this task report. No changes were made to Data Reference, shared infrastructure, registrations, profiles, or other analyzers.
- No exact command duration applies because no validation command was run.

## Performance and Process Reflection

- Total wall-clock duration: approximately 2 minutes (estimate from the supplied 19:16:29 UTC start and final source/report review around 19:18 UTC). Investigation took about 1 minute; edits and review about 1 minute.
- Build/test time: 0 minutes; no builds or tests were run by design.
- Investigation was limited to scalar analyzer code/model/tests/docs and the authoritative Java helper methods. No retries, build setup, or worktree conflicts occurred. Concurrent untracked review/task reports from other agents were observed but left untouched.
- This follow-up was faster by treating audit claims as hypotheses and rechecking the exact predicate before modifying behavior. For remaining relocation work, adding a scalar bit-width to the shared decoder contract is the necessary prerequisite rather than trying local inference.

## Final Outcome

Completed the authorized local follow-up: strengthened the SOR-007 regression scenario and updated module documentation/review to withdraw that false positive. No analyzer source fix was needed. SOR-002 remains unresolved pending an explicit scalar bit-width in the shared decoded-operand API; SOR-001, SOR-003 through SOR-006 remain as audited. Main-agent validation of `AnalyzerPipelineTest.PreservesExistingOperandReference` is pending. No prohibited validation commands were run.
