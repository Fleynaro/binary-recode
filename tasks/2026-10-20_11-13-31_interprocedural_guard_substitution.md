# Interprocedural Guard Substitution for Memory Facts

## Task Statement

Continue the Program Semantic Model implementation under the P4/G07 gate in [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). Bind caller predicate operands to caller fields and the exact object memory base used by interprocedural current-memory routes, while keeping caller and callee scopes distinct. Keep separate callsites and caller object identities distinct, preserve partial or unknown guard information, and avoid promoting facts when memory-epoch or alias evidence is insufficient. Add focused integration tests and paired semantic/raw Global DFG reports, required telemetry and comments, update module documentation and the plan, and run the narrowest relevant Class Recovery build/tests. This slice must not claim that caller predicates are transferred into callee-local facts or that P4/G07 is closed.

## Execution Timeline

- 2026-10-20 11:13:31 UTC — Started after checkpoint `2adab8dc`; selected caller-predicate substitution as the next documented P4/G07 gap.
- 2026-10-20 11:20 UTC — Added a durable caller-scoped proof link from a guard predicate operand to its field observation and exact object argument; bumped semantic rules to v26 and snapshot schema to v39.
- 2026-10-20 11:21 UTC — First focused build found a source-editing escape error in 13 schema assertions; normalized all 20 current-schema assertions across the tests.
- 2026-10-20 11:23 UTC — Focused build compiled successfully; VERIFY showed expected stale golden-report diffs after rule identity and the route report changed. Mermaid validation passed.
- 2026-10-20 11:27 UTC — Focused behavioral execution exposed that the guarded transit-only fixture has no materialized call_argument row. Rejected the assumption that such a row must exist; the proof now uses the exact caller memory-base substitution and an owner root whose graph storage equals that base, with an ABI relation retained only as optional corroboration.
- 2026-10-20 11:34 UTC — Reworking route validation and assertions around the resolver-proven base/root link before the next focused build.
- 2026-10-20 11:41 UTC — Confirmed the caller field group contains a root at the exact route base. Fixed the binding phase to use the already-proved range pair before `binding_complete` is finalized, and the filtered test now passes all model, serialization, root-scope, and telemetry assertions; only stale report snapshots fail VERIFY.

- 2026-10-20 11:45 UTC - Rewrote all Class Recovery semantic/raw report baselines after reviewing the v26 identity changes and new route column; the complete Class Recovery test and Mermaid targets passed in REWRITE mode.
- 2026-10-20 11:51 UTC - Corrected report wording to describe root-storage proof and optional ABI corroboration, added a structured-log assertion for the bounded proof count, and passed the complete focused suite in VERIFY mode.

## Implementation Details

- Rule set v26 keeps only full-width argument relations whose callee storage is the routed memory base, excluding scalar/vector argument rows from memory evidence.
- Each typed caller guard field binding retains the guard route/predicate/operand, caller field observation, caller object-root occurrence, and an optional exact ABI relation when Global DFG materialized one. The root storage is checked against the resolver's caller memory base; the caller predicate remains in caller scope.
- Snapshot schema v39 stores these proof links, validates caller/function/group scope and optional ABI corroboration, and includes the records in stable model identity. The semantic report adds a readable guard-field-to-object-root column; aggregate span and structured-log counters expose only bounded counts.
- The shared guarded-call fixture includes a decoy scalar write and checks that caller guards remain distinct, the relay does not inherit them, only exact base-argument rows are retained, the caller guard field belongs to the routed object root, snapshots preserve the proof, and both spans and structured logs report the aggregate link count.

## Problems and Resolutions

- The first test edit over-escaped the schema literals. Rewrote all 20 current-schema assertions with valid C++ escapes; subsequent compilation passed.
- The transit-only fixture has exact resolver memory-base substitution but no materialized call_argument row. The model now uses a caller object-root occurrence whose storage exactly matches the route base, and stores a call_argument row only as optional corroboration. This avoids inventing an ABI edge while still tying the caller guard field to the routed object.
- Guard links were initially conditioned on `route.binding_complete` before the binder assigned it at the end of the hop. Changed the condition to the already-computed exact range binding; the guarded route fixture now creates both expected proof links.
- v26 changes the semantic model identity, so the report tree changed even where fixture facts did not. Paired snapshots were regenerated together, the focused route report was inspected, and the full report set then passed VERIFY and Mermaid parsing.

## Validation

- The first `.\services\class-recovery\build.bat --test` failed at compile time on malformed schema string escapes; corrected those literals, and the next build compiled all affected targets.
- The initial full VERIFY run completed 156 GTests but found 122 stale report snapshots after v26 identity/schema/report changes. Mermaid validation passed (41.43 sec). Those diffs were expected from the new model identity and were reviewed before rewriting.
- Three filtered runs of `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryMemoryStateIntegration.KeepsSiblingCallRoutesToSharedStoreDistinct` exposed and then fixed argument-row/root-binding assumptions. The latest run passed all fixture assertions, snapshot round-trip and corruption rejection, and telemetry assertions; CTest still returned failure only because the two expected reports are stale. Its Mermaid validator passed (16.01 sec).
- Final `\.\services\class-recovery\build.bat --test --snapshot-mode=rewrite` passed both CTest targets: Class Recovery GTests in 12.93 sec and Mermaid validation in 18.37 sec (31.34 sec total CTest; about 95 sec command wall time including build/link).
- Final `\.\services\class-recovery\build.bat --test --snapshot-mode=verify` passed both CTest targets: Class Recovery GTests in 11.23 sec and Mermaid validation in 17.22 sec (28.58 sec total CTest; about 100 sec command wall time including CMake configuration and rebuild).
- Inspected [the guarded shared-callee semantic report](../services/class-recovery/tests/reports/semantic_model/GuardedSharedCalleeCallsiteMemoryRoutesRemainDistinct.md): both mutually exclusive caller routes link `G1 +0x4/4B` through caller root `O40` to exact caller memory base `register:0x38:8`; the relay hop has no inherited guard proof. `git diff --check` found no whitespace errors.
## Performance and Process Reflection

- Start time: 2026-10-20 11:13:31 UTC; final report review was at approximately 11:52 UTC, for about 39 minutes wall-clock duration. Estimated allocation: 10 minutes investigation/design, 9 minutes editing and report review, 17 minutes waiting for builds/tests, and 3 minutes final diff/report work. These categories sum to the wall time; command wait is not double-counted.
- Validation runs: 7 invocations of the focused `build.bat --test` workflow (one initial compile failure, one stale full VERIFY, three filtered iterations, one full REWRITE, and one full VERIFY). The initial compile failure took about 60 sec; first full VERIFY/build about 113 sec including 59.12 sec CTest (17.42 sec GTests, 41.43 sec Mermaid); filtered iterations took about 107, 117, and 117 sec due C++ module dependency recompilation, with 0.12/0.09/0.18 sec selected GTest runs and 18.02/16.12/16.01 sec Mermaid checks. Final REWRITE took about 95 sec wall time and final VERIFY about 100 sec. Final CTest durations were 31.34 sec and 28.58 sec respectively.
- Switching snapshot mode from REWRITE back to VERIFY reconfigured CMake and recompiled the affected test target, so the final verification took about 100 sec despite the passing rewrite run. No full project build, formatter, or static-analysis command ran; the focused Class Recovery mode covers the changed contracts, service, codec, tests, and reports. No parallel-agent or worktree conflicts occurred.
- A faster iteration would finalize the public route-proof contract and fixture assertions before changing the module interface, then do one dependent build followed by one rewrite/VERIFY cycle. Avoiding premature C++ string edits from PowerShell would also prevent the initial escape-related retry.
## Final Outcome

- This scoped route-proof slice is implemented and validated: guarded caller operands are bound to exact caller object roots and current-memory routes; the snapshot codec persists and validates the handles; focused tests cover caller/callee scoping, an unrelated scalar decoy, corrupt snapshots, and bounded span/log telemetry; paired reports pass snapshot comparison and Mermaid validation. P4/G07 and the broader Program Semantic Model goal remain active because this work does not implement general epoch/alias transfer, full guard substitution into arbitrary callee-local facts, clobbers, lifetime modeling, or all remaining gate fixtures. The next continuation must take another open P4/G07 item from the design plan.
