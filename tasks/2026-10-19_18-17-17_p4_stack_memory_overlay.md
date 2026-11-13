# P4 Stack Memory Overlay

## Task Statement

Continue the Program Semantic Model implementation after checkpoint commit `96b3107c`. Investigate and implement the safe portion, if supported by the current contracts, of exporting exact frame-relative stack fields from Class Recovery into the Global DFG memory overlay. Preserve stack activation/lifetime distinctions, including recursive invocations, and do not merge stack slots solely because functions use the same offset or field shape. Add focused machine-only coverage for the supported binding and query behavior, retain conservative behavior when activation identity cannot be proven, refresh and validate any affected reports, add or update OpenTelemetry assertions at existing operation boundaries, and update service documentation and the P4/G07 progress log. Run the narrowest relevant build and tests. If the current Global DFG overlay cannot represent the required activation scope without unsound aliasing, document that blocker and implement the strongest safe contract/test boundary rather than exporting misleading coordinates. This slice is not intended to claim completion of general memory epochs, alias-driven updates, or concurrency semantics.

## Execution Timeline

- 2026-10-19 18:17:17 UTC - Created this report before investigating the next P4/G07 gap.
- 2026-10-19 18:17–18:20 UTC (estimated) - Traced stack region identity construction and the Global DFG memory-coordinate contract. Confirmed that the former uses function anchor plus static lifetime epoch and the latter has no dynamic activation or call-context coordinate; the resolver compares exact region identity and byte range as an alias proof.
- 2026-10-19 18:20–18:21 UTC (estimated) - Kept stack out of the overlay and clarified the API/model comments, README limitation, P4 progress log, and existing stack-exclusion assertion so clients cannot mistake a static frame class for a runtime activation handle.
- 2026-10-19 18:21–18:24 UTC - Ran the focused TLS/global/stack separation test and its report Mermaid validator after the contract module change; both passed. Reviewed the resulting diff.

## Implementation Details

No stack bindings were added. The Global DFG `GlobalDfgMemoryRegionCoordinate` carries stable region identity, byte offset, width, target-set completeness, and certainty, but no runtime stack activation token. The overlay is keyed by a static function graph and memory-access row. Class Recovery's stack region digest includes the function anchor and inferred static lifetime epoch, which are shared by repeated dynamic invocations of the same static frame. Global DFG's exact range relation consequently treats equal region identities and byte intervals as exact aliases. Exporting those rows would allow a store from one invocation to satisfy a read in a later or recursive invocation even when the frames are distinct.

The contract comments now explicitly describe stack origins/regions as function-scoped abstractions rather than concrete activation handles. The service README and P4/G07 log record the missing prerequisite: access bindings must be qualified by call context/activation, and the resolver must compare those activation coordinates while returning Unknown for incomplete or incompatible routes. The existing `SeparatesStaticTlsAndStackStorageOrigins` stress test continues to assert that stack and dynamically aligned accesses receive no static/TLS overlay rows; its failure message now explains the reason. This preserves the safe behavior without claiming cross-call stack support.

## Problems and Resolutions

The limiting factor is semantic identity, not missing stack-offset arithmetic. A function-plus-epoch coordinate cannot distinguish repeated calls, recursion depth, or the frame selected by an escaped stack pointer. The current one-coordinate-per-static-access overlay cannot represent caller-specific alternatives for a helper reached from different frames. It would be unsafe to widen the accepted origins without extending both the durable/query contract and Global DFG resolver state to carry invocation scope. The plan now records this prerequisite. No runtime behavior was changed in this slice.

## Validation

- `services\class-recovery\build.bat --test --snapshot-mode=verify --gtest_filter=ClassRecoveryStress.SeparatesStaticTlsAndStackStorageOrigins` — run once after documentation/comment/test-message edits; passed. `class_recovery_tests` passed (0.12 sec) and `class_recovery_mermaid_validation` passed (31.40 sec), with 32.06 seconds total CTest time and approximately 185 seconds total including module rebuild/reconfiguration.
- `git diff --check` — pending final review.
- The test is a negative boundary check for stack export plus positive RAM/TLS overlay and same-thread TLS call resolution. No full Class Recovery suite or unrelated service suite was run. No formatter or static analyzer was run because repository instructions prohibit them unless requested.

## Performance and Process Reflection

Elapsed time at the final focused test review was approximately 6 minutes 52 seconds (18:17:17–18:24:09 UTC). Investigation consumed about 3 minutes, contract/documentation edits about 1 minute, the build and test about 3 minutes 5 seconds, and the final diff/report review under 1 minute. The single focused build reconfigured and rebuilt dependent C++ module targets after the public contract comments changed, taking about 185 seconds; CTest itself took 32.06 seconds. This was a single focused run and no full-suite rerun was needed because the implementation intentionally preserves the pre-existing omission boundary. There were no agent or worktree conflicts. The previous TLS checkpoint's recent build activity had fully ended before this run.

## Final Outcome

The investigation established that exporting stack coordinates through the existing overlay would be unsound because dynamic activation identity is absent. The contract and documentation now state the limitation precisely, the existing machine fixture continues to enforce stack omission while checking RAM/TLS behavior, and the focused test plus Mermaid validation passed. P4/G07 and the overall Program Semantic Model remain incomplete. A future positive stack-overlay implementation must first add call-context-qualified access bindings and resolver-side activation matching, then test repeated calls, recursion, and escaped stack arguments.
