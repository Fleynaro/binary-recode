# P4 Interprocedural Memory Guards

## Task Statement

Continue the Program Semantic Model implementation after checkpoint 984e1941. Investigate and implement the next bounded
P4/G07 capability: preserving caller path guards and memory-state alternatives when Global DFG resolves memory effects
across call boundaries. Keep invocations of the same callee distinct when their guards or memory bindings differ.
Add positive and negative tests for exact interprocedural propagation and unresolved bindings or clobbers, instrument
the aggregate query stages, review affected snapshots, and use focused Global DFG and dependent Class Recovery
validation. Keep P4/G07 open until the remaining lifetime, alias, call-clobber, and global/TLS/stack requirements pass.

## Execution Timeline

- 2026-10-19 17:19:49 UTC - Created this report before investigation and implementation.
- 2026-10-19 17:20:42 UTC - Audited the memory branch of `resolve_call_output_locked`, the public query span, and existing call-context tests. The resolver retained caller byte alternatives and callee STORE provenance, but did not attach the exact caller CALL operation's path guard. Existing guarded cross-return tests covered slices rather than memory outputs.
- 2026-10-19 17:24 UTC (approx.) - First implementation and tests showed `conjoin_guard_expressions` intentionally collapses any conjunction containing `unknown`. Kept that conservative behavior and added typed `GlobalDfgInvocationGuard` rows keyed by call-site ID. Byte composition carries nested context rows without turning unresolved data into an exact map.
- 2026-10-19 17:30-17:36 UTC (approx.) - Extended OTel query attributes/logging, documented the result contract, and ran Global DFG plus dependent Class Recovery filters. The call-boundary suite exposed an unconditional entry tail-transfer false partial; the resolver now distinguishes that case from an incomplete caller path.
- 2026-10-19 17:38:38 UTC - Final focused Global DFG and Class Recovery validation passed; reviewed the diff, docs, snapshots, and `git diff --check`.

## Implementation Details

- The missing context is specifically the caller's `operation_guards[call.boundary->operation]` entry. The callee exit guard and caller pre-call memory-state alternatives are already represented independently, so they must be conjoined at the call-output boundary without flattening alternative maps.
- Existing tests around `CrossReturnContextsKeepCallerGuardsMatched` establish guard-qualified return behavior for slices, but no memory-output test asserts call-site guard retention.
- `conjoin_guard_expressions` intentionally reduces a conjunction containing an unknown factor to the unknown marker. Interprocedural invocation predicates therefore require a separate typed result field; changing the normalizer would make conservative resolver guards appear more precise.
- Changed [global_dfg.cppm](../core/contracts/global_dfg.cppm) to expose call-site-qualified invocation guards on resolver alternatives. [global_dfg_service.cppm](../services/global_dfg/src/global_dfg_service.cppm) attaches those rows to register and memory outputs, unions nested rows during partial byte composition, keeps display guards conservative, and recognizes an unconditional entry-block tail transfer. The public query span reports guard availability/completeness and the number of guarded alternatives; a bounded debug log marks unresolved caller path context.
- Added [global_dfg_tests.cppm](../services/global_dfg/tests/global_dfg_tests.cppm) coverage for two distinct guarded callers sharing one partial memory writer and for an unavailable callee body. Both scenarios check exact memory provenance or retained Unknown, and the exact test checks OTel attributes.
- Updated [GLOBAL_DFG_GUIDE.md](../services/global_dfg/GLOBAL_DFG_GUIDE.md) and the P4 continuation log in [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- The service has multiple call-output paths, including an iterative return-relay early return. The guard-attachment helper must cover relay, memory, and ordinary register results consistently; this is being handled inside the shared locked resolver rather than only in the memory branch.
- The first focused compile failed with MSVC C3861 because the guard helper was declared after the iterative relay branch that calls it. Moved the helper before that branch; this was a declaration-order error, not a behavior or dependency failure.
- The first focused test execution found that exact composed memory alternatives normalize `(true && predicate)` to `predicate`, so raw operation-guard string equality was an invalid assertion. Updated it to compare the semantic predicate fragment while also asserting the new structured call-site guard. The unresolved-target case showed the intended Unknown guard collapse; the new field now carries its exact caller guard independently.
- The broader call-boundary filter found one valid entry `BRANCHIND` tail transfer was incorrectly marked partial: its guard is incomplete only because the outgoing target edge is unresolved, while the transfer executes unconditionally at the function entry. The caller-context helper now recognizes an entry-block tail transfer with no non-entry predecessor as unconditionally reached; target-set uncertainty remains handled by the ordinary call resolver. Telemetry is derived from the structured context result so it reports this distinction accurately.

## Validation

- `services/global_dfg/build.bat --test --gtest_filter=GlobalDfgMemory.CallOutputMemoryAlternativesRetainCallerGuards:GlobalDfgMemory.UnresolvedCallOutputMemoryRetainsGuardedUnknown` - four runs: 26.92 seconds (C3861 declaration-order compile failure), about 68.17 seconds (both tests failed on guard-string normalization), 23.58 seconds (exact shared-callee case passed; unresolved case exposed `unknown` absorption), and about 76.53 seconds (both passed after adding typed invocation context).
- `services/global_dfg/build.bat --test --gtest_filter=GlobalDfgMemory.*` - 1.95 seconds, passed.
- `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryStress.KeepsHistoricalAndCurrentDiscriminatorEpochsSeparate:ClassRecoveryStress.OpaqueCallKeepsHistoricalGuardAndLeavesCurrentTagOpen:ClassRecoveryStress.ConditionalAliasRetainsCompetingTagStoreAlternatives` - two runs: about 93.72 seconds and 109.28 seconds, both passed. The final run rebuilt the dependent modules and passed `class_recovery_mermaid_validation` in 15.67 seconds. Snapshot mode stayed VERIFY and no report baselines changed.
- `services/global_dfg/build.bat --test --gtest_filter=GlobalDfgCallBoundary.*` - 2.01 seconds; 33 of 34 cases passed, and `ExternalAddressTargetsIndirectTailJump` exposed an over-conservative guard classification. After the entry-tail fix, the combined `GlobalDfgMemory.*:GlobalDfgCallBoundary.*` filter passed in 3.66 seconds. A focused rerun of the two new tests plus the entry-tail regression passed in about 64.33 seconds.
- `git diff --check` - passed in about 0.25 seconds after the final documentation edit; only expected LF/CRLF working-copy notices appeared.
- Full project tests and formatting/static-analysis were not run; this slice used the focused service suites and its directly dependent Class Recovery fixtures as required by repository guidance.

## Performance and Process Reflection

- Total wall-clock time was 18 minutes 49 seconds (17:19:49-17:38:38 UTC). Investigation, implementation, report/documentation edits, and final review together took about 11 minutes; the ten focused build/test wrapper runs took about 7 minutes 50 seconds.
- The 10 validation wrapper invocations took approximately 26.92, 68.17, 23.58, 76.53, 1.95, 93.72, 2.01, 64.33, 3.66, and 109.28 seconds. Twelve explicit `write_stdin` waits were needed because the Windows command runner returns after a 30-second ceiling; their combined wait time was about 4 minutes 20 seconds. No idle sleep or external setup wait occurred.
- Two longer rebuilds recompiled dependent C++ module consumers after the contract/service BMI changed. This was necessary to validate both Global DFG and Class Recovery downstream behavior. The repeated Class Recovery run verified the final service change rather than relying on the earlier passing build.
- There were no agent, worktree, or source-control conflicts. The initial approach tried to combine an unknown guard string with a known caller predicate; the focused negative test quickly showed that the existing normalizer deliberately discards that combination. Designing a typed context field at the start would have avoided two test-iteration cycles.
- Future slices should first add a contract-level test for precise context retention alongside unresolved effects, then implement resolver propagation. Keep using focused filters; no full-project suite was needed here.

## Final Outcome

- This slice is complete: exact caller invocation context survives call-output queries, including partial byte-map composition and unresolved callee effects; OTel, docs, focused Global DFG tests, and dependent Class Recovery checks are updated and passing.
- P4/G07 remains open. This change does not yet substitute typed guard subjects through call arguments, implement general byte/bit memory epochs or lifetime, prove alias-driven strong/weak updates, or cover opaque/volatile/atomic/global/TLS/stack memory effects. Continue with the next P4 item after checkpointing this slice.
