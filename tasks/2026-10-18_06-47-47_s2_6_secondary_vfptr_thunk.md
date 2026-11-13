# S2.6 Secondary Virtual Base View and Adjusting Thunk

## Task Statement

Implement S2.6 from the Program Semantic Model plan. Add the planned multiple-inheritance fixture with primary and secondary vfptrs, a secondary-view call through a `this - 0x10` adjusting thunk, and a complete-object field access at `+0x20`. Verify the call target, receiver adjustment, and complete-object field route while preserving the distinction between an adjusted subobject view and exact-bit identity or a separate allocation. Generate and manually review the paired semantic-model and Global DFG Markdown reports, run focused and full Class Recovery validation, update the design plan and this report, then commit the savepoint before continuing the plan.

Analyzer evidence must come from generic Low P-code, ABI and image facts; source sketches are report-only. Retain unresolved alternatives where the image does not prove a closed-world interpretation. Keep changes in the Class Recovery integration fixture and its generated reports, without changing runtime or unrelated services unless the fixture exposes a concrete required defect.

## Execution Timeline

- 2026-10-18 06:47 UTC: Began S2.6 after committing S2.5 as `1fed2175c5f227b3fe18ec275c3725dfc20a4a65`.
- 2026-10-18 06:48–06:52 UTC: Added a single-driver fixture with primary and secondary vfptr stores, distinct read-only table images and relocations, an explicit secondary-view `+0x10`, a `this - 0x10` thunk, and a complete-object health LOAD at `+0x20`. Added the raw machine manifest and semantic assertions.
- 2026-10-18 06:52–06:54 UTC: The first focused REWRITE build failed during compilation because `verify_fixture_semantic_manifest` returns `void` but was wrapped in `ASSERT_TRUE`. Called the helper directly; its internal GoogleTest assertions remain active.
- Before resuming this execution: Two additional focused REWRITE runs reached the test and failed on fixture expectations. The first exposed an expectation that constructor STOREs appear as field rows; the manifest was narrowed to the actual health LOAD field. The next exposed the actual two-read shape per CALLIND and incorrect ID assumptions: the writable object vfptr read remains unresolved as captured-image evidence, the immutable table-slot read resolves through its absolute relocation, a saved driver instruction address is not a graph-local operation ID, and the thunk call receives the RCX COPY output. Exact durations for these earlier runs were not retained in the resumed terminal context.
- 2026-10-18 07:04 UTC: A focused REWRITE compile failed after 6.9 seconds because assertions used a nonexistent `GlobalDfgOperation::value_id`; the operation contract exposes its result as `output`. Corrected both lookups and added an explicit exact-bits relation check from the arithmetic result to the COPY output.
- 2026-10-18 07:04 UTC: Focused REWRITE passed. The Class Recovery test target passed, then Mermaid validation passed; total command wall time was about 56 seconds.
- 2026-10-18 07:05–07:07 UTC: Full VERIFY reconfigured the preserved build from REWRITE to VERIFY, rebuilt the Class Recovery test target, ran all registered Class Recovery tests and validated the report diagrams. The command passed in about 127 seconds wall time.
- 2026-10-18 07:08 UTC: Manually reviewed the generated pair, updated the S2.6 design-plan progress and test README, and ran `git diff --check`. Source and documentation had no whitespace issues; the generated raw DFG snapshot has the generator's extra blank line at EOF, and Git emitted its normal LF-to-CRLF working-copy notices.

## Implementation Details

Added `RebasesSecondaryReceiverToCompleteObjectBeforeFieldAccess` to [class_recovery_dispatch_integration_tests.cppm](../services/class-recovery/tests/class_recovery_dispatch_integration_tests.cppm). Its Low P-code driver stores primary and secondary vfptrs at complete-object offsets `+0x00` and `+0x10`, stores health at `+0x20`, and executes separate primary and secondary CALLINDs. The mutable object image is deliberately not treated as closed immutable evidence; each vptr load is checked against its exact reaching STORE, and each table slot is checked against its separate read-only relocation.

The secondary table selects a thunk that computes `RCX - 0x10`, copies that computed pointer back to RCX, then directly calls the health implementation. Assertions query both call inputs and check the COPY output identity, the exact-bits relation from the arithmetic output to the copied pointer, the `SubobjectAt(+0x10)` relation from complete-object view to secondary entry view, the signed `-0x10` address expression, and the absence of exact pointer-bit identity. The health method's field observation is required at complete-object offset `+0x20`; a secondary-relative `+0x10` report row remains a may-strength call-context projection with its `-0x10` adjustment, not an unconditional declaration on another type.

Generated and manually reviewed the paired reports:

- [Semantic model](../services/class-recovery/tests/reports/semantic_model/S2_6SecondaryVfptrAdjustsToCompleteObject.md)
- [Raw Global DFG](../services/class-recovery/tests/reports/global_dfg/control_flow/S2_6SecondaryVfptrAdjustsToCompleteObject.md)

Updated the implementation progress in [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) and the S2.6 test navigation in [tests/README.md](../services/class-recovery/tests/README.md).

## Problems and Resolutions

- The first fixture build incorrectly asserted around a `void` helper. Removed the invalid wrapper while preserving the helper's own assertions.
- The manifest initially expected constructor STOREs to become field observations. They are memory-write facts, not source field rows in this model; the manifest now asserts the intended health LOAD, while separate machine-manifest entries verify the STOREs.
- Each indirect dispatch produces both an object vfptr read and a table-slot read. The object is writable, so its read correctly remains unresolved as image evidence; the exact runtime STORE-to-LOAD relation resolves the field route, and the table slot independently resolves through a read-only absolute relocation. Assertions now encode those separate evidence roles.
- A driver instruction address was mistakenly compared to a `GlobalDfgId`, and the thunk's direct call input was incorrectly expected to be the arithmetic value rather than the RCX COPY output. Assertions now locate operations by instruction address, use their `output` IDs, and require the model's exact-bits edge for the COPY.
- The first attempt after those fixes used a nonexistent operation member name (`value_id`). The compile failure was limited to the new test assertion and was resolved by using `GlobalDfgOperation::output`.
- No product implementation defect was found; changes are limited to test coverage, generated reports, and documentation.

## Validation

- Focused snapshot rewrite command, run five times total:
  `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryDispatchIntegration.RebasesSecondaryReceiverToCompleteObjectBeforeFieldAccess --snapshot-mode=rewrite`
  - Earlier runs: one compile failure at the helper wrapper; two assertion failures while the fixture oracle, image-read cardinality, and call-input expectations were being corrected; one later compile failure at the operation output member name; one final run passed.
  - Final run: `class_recovery_tests` passed; Mermaid validation passed in 16.80 seconds; CTest total 16.92 seconds; wrapper wall time about 56 seconds.
- Full feature VERIFY command, run once:
  `.\build.bat class_recovery --test --snapshot-mode=verify`
  - Reconfigured REWRITE to VERIFY and rebuilt the Class Recovery test target.
  - `class_recovery_tests` passed in 11.64 seconds; `class_recovery_mermaid_validation` passed in 17.19 seconds; CTest total 29.19 seconds; wrapper wall time about 127 seconds.
- `git diff --check`: exited successfully. It reported the generated raw DFG snapshot's extra blank line at EOF; source and documentation had no whitespace issues. Git also printed line-ending normalization notices for modified text files. The snapshot was retained as generated so VERIFY remains exact.
- Manual report review confirmed separate primary/secondary call-target routes, the two image-read resolutions per CALLIND, the `this - 0x10` adjustment, the canonical complete-object `+0x20` health field, and a context-qualified secondary-view projection. The Mermaid validator parsed both new report snapshots and the full existing Class Recovery report set.
- The complete repository test suite was not run; the affected feature's focused test target and all of its registered report validation were run as required.

## Performance and Process Reflection

The task ran for about 20 minutes 30 seconds from its recorded 06:47:47 UTC start through the 07:08 UTC report update. Approximate effort: 7 minutes investigation and report inspection, 6 minutes fixture/assertion/document editing, 5 minutes build/test execution and waiting, and 2 minutes process/setup and final diff review. These phase estimates are approximate because the earlier execution was compacted.

Five focused REWRITE commands were run. The initial failed compile took about 116 seconds according to the original runner record; two intervening test failures have no recoverable duration in the resumed context; the later compile-only failure took 6.9 seconds; and the final focused pass took about 56 seconds. The full VERIFY ran once and took about 127 seconds wall time, including CMake reconfiguration, target rebuild, CTest and Mermaid validation. The mode switch caused the expected configure and broad target dependency scan, so repeated full checks were avoided. One focused rerun was justified after correcting actual graph semantics; the full feature suite was reserved for the final milestone.

No subagents, extra worktrees, rebases, or parallel-edit conflicts were involved. A future fixture like this would be faster if the test first asserted a compact per-call inventory of image reads and outputs before adding durable semantic expectations; that would expose evidence cardinality and graph-ID types earlier.

## Final Outcome

S2.6 is implemented, paired reports are generated and reviewed, the feature's full Class Recovery VERIFY passes, and the plan and test README are updated. The health field remains canonically at complete-object `+0x20`; its secondary-view `+0x10` route is explicitly a may projection through the `-0x10` thunk adjustment. The changes are ready for the requested savepoint commit. S2.7 and later remain follow-up work; the overall Program Semantic Model plan is not complete.
