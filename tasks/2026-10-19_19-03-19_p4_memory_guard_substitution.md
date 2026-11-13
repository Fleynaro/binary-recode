# P4 Interprocedural Memory Guard Substitution

## Task Statement

Continue the Program Semantic Model / Class Recovery implementation after checkpoint commits `f0eb4c6d` and `0dbdeb60`. Address the next open P4/G07 area in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`: carry guarded current-memory alternatives and caller predicates through nested interprocedural calls. Implement a bounded machine-only slice with exact provenance, explicit incomplete frontiers, telemetry, reviewed reports, focused tests, and VERIFY validation. Preserve MUST/MAY certainty. Do not claim full G07 completion. Commit this verified increment before proceeding to additional plan work.

The focused acceptance case is a guarded caller that calls a transit-only relay, which calls a writer that stores a new discriminator value. The caller then reads a payload under the historical guard. The service must resolve the current bytes from the writer STORE while preserving the caller and relay call contexts and exact argument/base substitutions, including when the relay has no local SSA read of its implicit ABI argument.

## Execution Timeline

- 2026-10-19 19:03:19 UTC — Created this execution report for the next bounded P4/G07 implementation slice.
- Investigated the current discriminator analysis and memory resolver. The initial nested-route test exposed a direct-target-only validation that rejected `caller -> relay -> writer` even though the query carried a nested call route.
- Added a full exact route check using invocation callsites, per-hop owners, selected target sets, and operation provenance. The test still failed; a focused raw memory query then showed the underlying resolver returned `unknown_call_or_memory_history` for the transit-only relay.
- Extended memory-call alias mapping to consider exact integer/pointer ABI argument ports in addition to local memory accesses. The raw query and discriminator analysis then passed, revealing a separate Class Recovery gap: the relay's implicit argument had no local SSA value and therefore no ordinary `call_argument` relation row.
- Added exact caller/callee memory-base substitutions to Global DFG invocation contexts and the Class Recovery route contract. Route completeness requires a resolver-proven full-width identity mapping; canonical call-argument relations remain supplemental provenance and cannot independently prove that the same object crosses a hop.
- Extended schema-v34 encoding/decoding and validation, model identity, structured logging/span counts, and the semantic report route table. Added a two-hop integration test that asserts `RDI -> RCX -> RCX`, caller guard retention, writer STORE provenance, snapshot round-trip, and telemetry.
- REWRITE validation passed; reviewed both generated reports and confirmed the semantic route table shows two complete hops and the current discriminator value `0x2` from the writer STORE.
- VERIFY validation passed after the build wrapper reconfigured the CMake cache from REWRITE back to VERIFY.
- Final review bounded the new ABI-base candidate scan by the remaining shared resolver-state budget, so checking multiple possible pointer ports cannot multiply the public query limit. Added an explicit unknown frontier when that shared budget runs out.
- Report review found and corrected a checklist statement that had claimed argument-relation proof for a transit-only fixture. The rendered report now describes the exact full-width storage substitutions it actually shows. Final REWRITE and VERIFY runs both passed.

## Implementation Details

- [Global DFG contract](../core/contracts/global_dfg.cppm) now keeps exact caller/callee memory-base storage with per-call guards.
- [Global DFG service](../services/global_dfg/src/global_dfg_service.cppm) maps symbolic object bases through ABI pointer ports for transit-only functions, records target-specific substitutions, and validates the complete nested caller-to-STORE chain.
- [Class Recovery contract](../core/contracts/class_recovery.cppm), [service](../services/class-recovery/src/class_recovery_service.cppm), and [snapshot codec](../services/class-recovery/src/semantic_snapshot_codec.cppm) retain, bind, hash, validate, and serialize call routes. Route completeness requires an exact nonempty full-width memory-base substitution; materialized call-argument rows remain extra provenance but cannot prove object identity by themselves.
- [Integration test and report renderer](../services/class-recovery/tests/class_recovery_tests.cppm) exercise a guarded `caller -> relay -> writer` STORE route. The [semantic report](../services/class-recovery/tests/reports/semantic_model/GuardedCalleeStoreCurrentMemoryRoute.md) visualizes guards and exact base substitutions; the [raw Global DFG report](../services/class-recovery/tests/reports/global_dfg/memory/GuardedCalleeStoreCurrentMemoryRoute.md) retains the Low P-code/CFG and DFG context.
- Updated [Class Recovery documentation](../services/class-recovery/src/README.md), [test catalog](../services/class-recovery/tests/README.md), [Global DFG documentation](../services/global_dfg/README.md), [Global DFG source notes](../services/global_dfg/src/README.md), and the design-plan continuation in [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- **Nested store rejected as stale local evidence.** The discriminator validator required the root caller's direct target set to contain the final STORE owner. A relay made that condition false. Replaced it with full-route validation across every exact callsite and target transition, while requiring provenance to contain each call operation and the route to terminate at the STORE owner.
- **Two-hop memory query retained Unknown.** The memory resolver only searched a callee's local memory-access bases. A transit-only relay had no LOAD/STORE, so its ABI parameter was not mapped to the next callee's RCX input. ABI pointer-class ports are now also candidates; only a unique full-width pointer identity mapping is retained. Ambiguous mappings remain unresolved.
- **Class Recovery lacked a relation row for an implicit relay formal.** The relay's RCX was used only through the implicit ABI call effect and did not have a persistent local SSA value. The route contract now stores the exact caller/callee memory-base pair proven by Global DFG, rather than fabricating an SSA node; relation indexes remain available where the model actually materializes call-argument rows.
- **Snapshot validation initially rejected the route.** Cross-function memory-state validation recognized only a direct `call_argument` relation. It now validates the ordered resolver route and requires every complete hop to retain an exact, nonempty, full-width memory-base substitution ending at the STORE-owning function. A relation for an unrelated argument is not sufficient.
- **Nested alias candidates could consume a multiplied query budget.** The ABI-port scan originally passed the full query budget into each nested input resolver. It now passes only the remaining shared budget, accumulates nested states, and records an explicit unresolved remainder if the scan cannot rule out additional aliases.
- **One tool invocation was aborted before returning output.** No result was inferred from it; the same focused build/test command was rerun and completed in later iterations.

## Validation

- Focused REWRITE command: `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryMemoryStateIntegration.RetainsGuardedCalleeStoreInvocationRoute --snapshot-mode=rewrite`. Seven REWRITE invocations were run across the slice. The first four failed in sequence with `stale_local_discriminator_evidence`, `unknown_call_or_memory_history`, incomplete route binding, and snapshot provenance validation failure; the fifth passed, then the budget-accounting and exact-base-proof review updates were each rechecked successfully. The final three REWRITE runs passed the filtered integration test and Mermaid validation (2/2 CTest entries each).
- Focused VERIFY command: `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryMemoryStateIntegration.RetainsGuardedCalleeStoreInvocationRoute --snapshot-mode=verify`. Three VERIFY invocations were run; the final VERIFY passed (2/2 CTest entries: the filtered Class Recovery test and Mermaid validation).
- Final report review confirmed two ordered route rows: `register:0x38:8 -> register:0x8:8` and `register:0x8:8 -> register:0x8:8`; the outer row keeps the typed caller guard, the writer STORE supplies `0x2`, and both hop and route completeness are `yes`. The report shows these exact memory-base substitutions; call-argument relations are supplemental only.
- `git diff --check` found no whitespace errors in source changes. On the staged generated raw Global DFG report it reported one blank line at EOF; that line is retained because it is part of the exact REWRITE output and VERIFY passes. The generated semantic and raw Global DFG reports were reviewed; the focused Mermaid validator passed in both REWRITE and VERIFY runs.
- Validation stayed focused on the changed integration behavior. The complete Class Recovery suite and full project suite were not run for this increment.

## Performance and Process Reflection

- Elapsed wall time from report creation through final validation was about 1 hour 25 minutes (2026-10-19 19:03:19–20:28:48 UTC). Much of the wall time was consumed by Windows C++ module dependency rebuilds and investigation across the Global DFG resolver and Class Recovery snapshot layers.
- Ten focused build/test invocations were run: seven REWRITE and three VERIFY. The initial six invocations took an estimated 13 minutes; the four final review runs added about 8 minutes. Exact durations for the first five failed iterations were not captured individually; their recorded 30-second session chunks and CTest durations put them in an estimated 1:45–3:35 range. Later runs were observed at roughly 1:50–2:25 each, including rebuild and Mermaid validation.
- Switching REWRITE and VERIFY caused repeated CMake reconfiguration and dependent module rebuilds. Recent configurations each took about 3.5 seconds to configure and 1.6–1.8 seconds to generate; builds compiled roughly 35–59 targets before the two selected CTest entries ran. The Mermaid validator took about 16–20 seconds and the filtered GoogleTest invocation under one second.
- Investigation/edit/review time was approximately 45–50 minutes; build/test waiting totaled about 21 minutes; the remainder was diff review, report inspection, and tool overhead. These are estimates from the timeline and command output.
- No parallel agents, competing worktrees, rebases, blocked files, or duplicated edits were involved. No formatting or static-analysis tools were run.
- For similar work, keep the snapshot mode stable until the final gate, add a raw resolver assertion before changing higher-level model contracts, and compile public-contract edits together to reduce repeated module rebuilds.

## Final Outcome

- Completed the bounded exact guarded-memory-route slice for resolved current-discriminator STORE alternatives, including nested calls through a transit-only function, exact pointer-base substitution, shared query-budget accounting, schema-v34 persistence, telemetry, a focused integration fixture, and paired categorized reports.
- The verified route does not infer that the old caller discriminator remains current after the writer STORE; the report explicitly separates historical caller guard from current value `0x2`.
- Full P4/G07 and the overall Program Semantic Model/Class Recovery plan remain incomplete. General memory epochs/lifetimes, alias-driven strong/weak updates, activation identity, volatile/atomic and opaque-call clobbers, and open/unmapped route cases remain future work.
