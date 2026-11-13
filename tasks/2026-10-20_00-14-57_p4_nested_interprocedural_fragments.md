# P4 Nested Interprocedural Memory Fragments

## Task Statement

Continue the active Program Semantic Model work after checkpoint `b2c42aed`. Test the interaction between exact nested callsite address rebasing and Global DFG's interprocedural byte-fragment composition. Build a machine-only three-function fixture where a caller initializes a byte container, passes a pointer through a relay that applies a constant displacement, and a writer callee updates only part of the container before the caller reads the full value. Verify that the result composes callee-written bytes with caller-preserved bytes in the correct address order, keeps callsite route and fragment provenance, and retains uncertainty for uncovered bytes or ambiguous target mappings. Add focused tests, telemetry assertions, an integration Markdown report with route visualization, categorized snapshot generation and verification, update documentation and the P4/G07 design continuation, and validate dependent Class Recovery behavior if the resolver fix changes shared memory semantics. Commit this completed slice, then continue the broader Program Semantic Model goal.

## Execution Timeline

- 2026-10-20 00:14:57 UTC: Started this P4/G07 continuation after checkpoint `b2c42aed`.
- 00:18 UTC (approx.): Reviewed direct-call byte-fragment coverage and nested stack-address rebasing. Existing tests covered both independently, but not partial writes through a pointer-adjusting relay.
- 00:18 UTC (approx.): Added the three-function fixture. Its first REWRITE run compiled but failed because nested caller-entry bytes collapsed to `unknown_call_or_memory_history` before the outer caller could supply known bytes.
- 01:16 UTC: Implemented sparse entry-reaching fragment propagation across a memory-transparent relay and preservation of caller STORE provenance when splitting a scalar source.
- 01:35 UTC: On resuming validation, the added residual-target assertion failed: a known writer plus an open target set returned the known byte map but lost `has_unresolved_remainder`.
- 01:38–01:46 UTC: Iterated on uncertainty propagation. The first attempt propagated all incomplete reasons and broke the ordinary entry-memory composition case; a second still classified entry Unknown too broadly. The passing rule preserves the explicit entry-hole Unknowns as rebaseable while propagating independent Unknown alternatives such as residual targets. The test also checks the specific residual Unknown detail and a nonempty reason without coupling to whichever memory-history reason was encountered first.
- 01:47 UTC: Focused Global DFG regression, neighboring memory/rebase tests, and dependent Class Recovery memory-state test passed.
- 01:49 UTC: Moved report generation after publishing the residual target so the checked-in call graph and traversal render the dotted unresolved edge as well as the known writer route. REWRITE and subsequent VERIFY both passed.
- 01:51:37 UTC: Mermaid validation parsed the updated interprocedural report set; `git diff --check` passed.

## Implementation Details

- Extended `compose_entry_fragments` in [global_dfg_service.cppm](../services/global_dfg/src/global_dfg_service.cppm) to carry sparse byte maps through a relay whose incoming memory is the resolver's explicit “memory state enters the function without a local store” Unknown. This is permitted only when the callee has exact entry-reaching fragments; arbitrary Unknowns and non-memory-entry holes still reject composition.
- A composed sparse map keeps uncovered bytes marked as reaching caller entry. The query returns that map beside an explicit Unknown until an outer caller supplies the missing bytes. Complete maps merge caller-preserved bytes with callee-written bytes in address order.
- Scalar caller fragments now retain their exact source STORE node. The composer combines caller and callee proof certainty conservatively and continues to reject computed or unresolved inputs as exact copies.
- When a sparse map is present, the resolver no longer lets its expected entry-memory Unknown hide an independent Unknown alternative from an unresolved indirect-call target.
- Added `CallsiteNestedStackAddressTranslationComposesPartialByteFragments` to [global_dfg_integration_tests.cppm](../services/global_dfg/tests/global_dfg_integration_tests.cppm). The caller seeds `0x11223344` at `RSP+0x104`; the relay adds `0x10`; the writer stores two bytes at `RDX-0xb`, replacing destination bytes 1–2. Assertions cover the full four-byte composition, caller and writer STORE provenance, both exact rebase routes, a five-byte query with one uncovered byte, telemetry spans/attributes, and a follow-up with a known writer plus a residual unknown target.
- The golden [integration report](../services/global_dfg/tests/reports/interprocedural/CallsiteNestedStackAddressTranslationComposesPartialByteFragments.md) renders three local graphs, the exact caller-to-relay-to-writer route, the address-ordered fragment evidence, the wider partial query, and the known-plus-residual target state. The report is now generated after the target set opens so its call graph and traversals show that dotted edge.
- Updated [Global DFG documentation](../services/global_dfg/README.md), [test documentation](../services/global_dfg/tests/README.md), [report catalog](../services/global_dfg/tests/reports/README.md), and the [P4/G07 design continuation](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- The original regression exposed that a partial callee map was discarded when the relay's incoming memory was represented by an entry Unknown. The resolver now carries sparse known fragments and leaves exact holes for the outer caller to fill.
- The residual-target follow-up exposed a second bug: the outer resolver suppressed all callee incompleteness whenever it found a sparse map. It now distinguishes the two explicit entry-memory Unknown details from independent Unknown alternatives and propagates the latter.
- An initial uncertainty fix treated any non-`partial_memory_byte_coverage` reason as independent uncertainty. The existing full-width scenario then failed with `unknown_call_or_memory_history`; that reason can describe the expected entry-memory hole and is not sufficient by itself. The final rule uses the Unknown alternative's detail for this distinction.
- A test initially required the exact reason `residual_unknown_call_target`. That was too strict because the full composition may already have a more local memory-history reason. The assertion now checks that the result is incomplete, has a nonempty reason, retains the exact residual-target Unknown, and still includes a provenance-bearing known byte map.
- Changing `RECODE_TEST_SNAPSHOT_MODE` between REWRITE and VERIFY makes the repository wrapper reconfigure the preserved build tree and rebuild dependent C++ modules. Both modes were run as required; no clean build was performed.

## Validation

All commands ran from the worktree root with MSVC and the preserved RelWithDebInfo build.

| Command / scope | Result | Duration |
|---|---|---:|
| Initial `build.bat global_dfg --test --gtest_filter=...ComposesPartialMemoryFragments --snapshot-mode=rewrite` | Compiled; new regression failed at `unknown_call_or_memory_history` | ~82 s |
| Sparse-fragment implementation, same focused REWRITE command | Passed | ~107 s |
| Renamed `...ComposesPartialByteFragments` focused REWRITE | Passed and generated categorized baseline | ~39 s |
| Focused VERIFY of the renamed test | Passed | ~66 s |
| Four focused Global DFG memory/rebase/relay/fragment filters | Passed, 1/1 CTest entry | ~2.5 s |
| Dependent `ClassRecoveryMemoryStateIntegration.RetainsGuardedCalleeStoreInvocationRoute` | Passed, 2/2 CTest entries including Mermaid validation | ~103 s |
| Global DFG filters repeated after the residual-entry safety guard | Passed, 1/1 CTest entry | ~66 s |
| Dependent Class Recovery memory-state filter repeated after that guard | Passed, 2/2 CTest entries | ~120 s |
| Focused test after adding telemetry assertions | Passed | ~28 s |
| Initial residual-target assertion on resumed state | Failed: `has_unresolved_remainder` was false | ~3.5 s |
| First uncertainty-propagation attempt | Failed the original full-width composition with `unknown_call_or_memory_history` | ~70 s |
| Entry-Unknown classification refinement | Failed the original full-width composition with the same reason | ~80 s |
| Independent-Unknown propagation attempt | All behavior assertions passed; exact incomplete-reason expectation failed | ~71 s |
| Final focused VERIFY after correcting the reason assertion | Passed, 1/1 CTest entry | ~61 s |
| Four focused Global DFG memory/rebase/relay/fragment filters on final resolver code | Passed, 1/1 CTest entry | ~2.4 s |
| Dependent Class Recovery memory-state filter on final resolver code | Passed, 2/2 CTest entries | ~111 s |
| Focused REWRITE after moving report generation past residual-target publication | Passed and updated baseline | ~71 s |
| Focused VERIFY of the updated report | Passed | ~69 s |
| `node services\class-recovery\tests\mermaid_validation\validate_mermaid_reports.mjs services\global_dfg\tests\reports\interprocedural` | Parsed 370 diagrams across 38 reports | ~2.5 s |
| `git diff --check` | Passed; only line-ending normalization warnings for two existing Markdown files | <1 s |

The full project suite was intentionally not run; the repository requires focused feature and dependent-consumer validation for this scope. No formatting or static-analysis tool was run because it was not requested.

## Performance and Process Reflection

- Wall-clock elapsed from the report's start timestamp to final validation: 1 h 36 min 40 s. This includes a long pause/turn boundary and is not equivalent to active work time.
- Summed measured build/test/parser commands took approximately 19 minutes. The latest four full Global DFG rebuild attempts took about 4.7 minutes and were needed to evaluate resolver uncertainty propagation; they exposed and then verified the precise distinction between entry holes and residual targets.
- Snapshot REWRITE and VERIFY each triggered a CMake reconfiguration and rebuilt dependent test modules; together they took about 2 min 20 s. The Class Recovery consumer rebuild took about 1 min 51 s on the final resolver state.
- Investigation and editing time were not separately instrumented. Based on the tool timeline, active source/design/report work was approximately 25–35 minutes; remaining wall time was pause/turn-boundary time. This is an estimate, not process telemetry.
- No agents, parallel worktrees, rebases, or blocked files were involved. The preserved build was reused throughout; no clean build or full-project suite was run.
- For similar module-heavy changes, add the uncertainty regression before broadening resolver propagation, keep snapshot mode stable until the final baseline refresh, and run the consumer build once after the focused producer tests pass.

## Final Outcome

- Completed the nested partial-byte composition fix, preserving known caller/writer bytes and STORE provenance across exact callsite rebasing.
- Added the focused telemetry-backed integration test and a categorized Markdown report that includes both the sparse-byte route and unresolved-target alternative; the golden verifies byte-for-byte in VERIFY mode and all report diagrams parse.
- Focused Global DFG and dependent Class Recovery validations pass. The working changes are ready for the requested checkpoint commit; the broader Program Semantic Model goal remains active and requires further P4/G07 work.
