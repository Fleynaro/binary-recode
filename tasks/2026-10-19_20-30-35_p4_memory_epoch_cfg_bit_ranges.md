# P4 CFG Memory Epoch and Bit-Range Continuation

## Task Statement

Continue the Program Semantic Model / Class Recovery implementation from checkpoint commit `762b22a3`. Follow the open P4/G07 work in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, focusing this bounded increment on byte- and bit-range-aware current-memory definitions across local CFG branches and joins. Preserve each reaching STORE as a separate guarded alternative, keep MUST/MAY certainty sound under overlap and incomplete paths, and expose unsupported paths as explicit frontiers. Add focused machine-only tests, paired categorized Markdown reports, bounded telemetry and structured logs, update the plan and module documentation, and verify the generated snapshots. Do not claim P4/G07 complete; continue with the next open plan item after this increment is committed.

The initial coverage audit found separate tests for byte-width partial overlap, volatile/atomic barriers, local guarded epochs, and packed value flow, but no durable current-memory fact carried a selected packed bit interval through a read-modify-write. The implementation therefore adds one local packed-field current-state scenario with exact provenance and conservative handling for unresolved mappings. It does not attempt to duplicate the existing byte-overlap matrix or claim general P4/G07 completion.

## Execution Timeline

- 2026-10-19 20:30:35 UTC — Created this report at task start after checkpoint `762b22a3`.
- Audited P4/G07 and the current memory-epoch and packed-bit tests. Chose a two-branch read-modify-write fixture whose joined LOAD extracts bits `[3,6)`.
- Added schema-v35 contract and codec fields for the selected packed range and STORE-value-to-container maps; added a resolver-backed projection stage, aggregate telemetry, and paired report coverage.
- Built the fixture and diagnosed a resolver representation detail: direct local STORE alternatives carry the resolved SSA value and STORE provenance, not necessarily a `memory_component`. The projection now accepts that shape only when exactly one provenance STORE writes that exact SSA value; partial, composed, ambiguous, and unknown routes stay frontiers.
- Adjusted the fixture to use one stable RCX memory base for branch STOREs and the joined LOAD. Its earlier computed `RCX + 8` address form normalized the read and write bases differently, so the local resolver correctly left the query unresolved.
- Added codec checks for out-of-range and missing maps, plus a valid fragmented-map case where adjacent exact source intervals jointly cover the selected packed lane. Snapshot validation now proves coverage over the union of source intervals.
- Added bit ranges to unresolved packed-memory frontiers and deduplicated repeated frontier rows for the same operation, owner, context, and selected range. Refreshed both categorized reports.
- 2026-10-19 21:08 UTC — Focused schema-v35 test passed in REWRITE mode; both report Mermaid fences validated. A final VERIFY run and full Class Recovery suite remain pending.

## Implementation Details

- [Core contracts](../core/contracts/class_recovery.cppm) add packed selection coordinates and exact STORE-value-to-memory bit mappings to current-memory facts and alternatives.
- [Semantic snapshot codec](../services/class-recovery/src/semantic_snapshot_codec.cppm) persists the fields in schema v35, preserves older-schema defaults, validates bounds and widths, and accepts adjacent mapping fragments when their union covers the selected packed range.
- [Class Recovery service](../services/class-recovery/src/class_recovery_service.cppm) queries Global DFG immediately before packed LOADs. It records a fact only for exact local STORE provenance or an exact single-component route with known byte order. A direct resolver result is accepted only when one provenance STORE's third input matches the exact resolved SSA value. Unsupported routes remain partial frontiers. The service also emits bounded stage span attributes and a structured aggregate log.
- [Memory epoch integration tests](../services/class-recovery/tests/class_recovery_memory_epoch_tests.cppm) add a two-arm packed byte read-modify-write fixture, branch guard and reaching-store assertions, traversal assertions, v35 round-trip and validation checks, and paired report generation.
- [Semantic report](../services/class-recovery/tests/reports/semantic_model/S3_10PackedCurrentMemoryAlternativesRetainBitRanges.md) displays selected bits, both guarded STORE alternatives, source maps, and the genuinely unresolved entry-memory frontiers. [Raw Global DFG report](../services/class-recovery/tests/reports/global_dfg/bitfields/S3_10PackedCurrentMemoryAlternativesRetainBitRanges.md) renders the local CFG and value-flow routes.
- Updated [service documentation](../services/class-recovery/src/README.md) and [test documentation](../services/class-recovery/tests/README.md) for schema v35 and the new scenario.

## Problems and Resolutions

- The first compile found that the new map type collided with an existing alias-overlap type. Renamed it to `SemanticMemoryValueBitMapping`.
- The next compile found a decode helper used before its local declaration. Decoded and validated the nullable selected range inline.
- A comparison mixed a `StorageLocation` with a Low P-code input ID. Changed the check to compare the resolved SSA value ID with STORE input 2, then separately validate its width.
- Initial test expectations assumed the field was at owner offset `+8`; the semantic owner anchor was the explicit address expression, so its actual offset was zero. Removing the pointer-add expression made read and write normalized bases directly identical and left the test focused on memory-state bit provenance.
- The Global DFG resolver returned exact STORE alternatives through value identity and operation provenance rather than a memory-component row. Added a strict unique-provenance match instead of treating missing components as missing evidence or inferring from storage alone.
- The first traversal assertion expected a whole `INT_OR` computed-support edge. The fixture's constants and preserve mask let transparent traversal prove exact copied ranges and exact constant fills. Corrected the test oracle to assert those precise relations, avoiding a false computed edge.
- Schema coverage originally required one source interval to span a selected field. Changed it to union coverage and added a valid test with the selected `[3,6)` field split across adjacent exact mappings.
- One diagnostic edit used nonexistent `SemanticFrontier` members and failed compilation. Updated it to the actual `occurrence` and `explanation` fields.

## Validation

- Focused command: `build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.PackedCurrentMemoryAlternativesRetainBitRanges --snapshot-mode=rewrite`.
- The focused command was run 13 times while iterating. Earlier attempts recorded compile or assertion failures; all were investigated and resolved. Recorded failure durations include approximately 17.6 s, 31.9 s, 24.9 s, 117 s for an initial full dependent rebuild, 15.2 s, 6.4 s, 30 s, 24.6 s, and approximately 143 s for the service rebuild that exposed the overstrict traversal assertion. Subsequent iterations completed successfully; the last REWRITE run took approximately 196.6 s including dependent C++ module rebuild and report validation.
- Final focused REWRITE result: both `class_recovery_tests` and `class_recovery_mermaid_validation` passed (2/2). The C++ case passed; Mermaid validation took 90.20 s on this run.
- `git diff --check` passed. Its only output was Git's line-ending conversion warning for modified LF files.
- The packed test round-trips schema v35, rejects an out-of-range selected interval and an uncovered complete route, and accepts a selected lane covered by two adjacent exact maps. It also checks the two guarded STORE alternatives, STORE/value provenance, exact source-to-byte coordinates, computed producer identity, traversal semantics, span attributes, and structured logs.
- Paired reports were regenerated in categorized directories. Mermaid validation passed; the final snapshot VERIFY and complete Class Recovery suite are pending.

## Performance and Process Reflection

- Elapsed wall time at the latest update was about 37 minutes from report creation (UTC timestamps and tool wall-time outputs). This includes analysis, edits, repeated dependent module builds, and report validation.
- Thirteen focused build/test invocations were used, with compile-only iterations after source changes and a REWRITE run only after the report oracle was corrected. Repeated focused runs were necessary because the first failures exposed distinct contract, resolver-shape, and test-oracle issues; they were not independent duplicate checks.
- The largest delay was the final dependent C++ module rebuild plus Mermaid parsing (about 196.6 s end to end; the parser alone took 90.20 s). No parallel agents, worktree conflicts, rebases, or duplicated edits occurred.
- A similar task would be faster with a small direct resolver diagnostic fixture before adding the semantic projection, and with incremental report rendering or caching in the Mermaid validator. Snapshot VERIFY and the broad Class Recovery test suite were deliberately deferred until the focused oracle and REWRITE baseline stabilized.

## Final Outcome

This increment adds schema-v35 packed current-memory provenance, strict exact local STORE matching, conservative unresolved frontiers with selected bit ranges, codec validation for contiguous and fragmented mappings, a CFG integration test, telemetry assertions, and paired categorized reports. It is not a claim that P4/G07, interprocedural STORE fragment composition, or the overall Program Semantic Model objective is complete. Run the pending VERIFY and broader Class Recovery tests, commit this slice, then continue to the next open plan item.

## Completion Update (2026-10-19 21:39 UTC)

The pending validation and checkpoint are complete. `build.bat class_recovery --test --snapshot-mode=rewrite` passed the 147-case Class Recovery test executable and Mermaid validation (2/2 CTest entries; 12.72 s and 18.77 s respectively). The final `build.bat class_recovery --test --snapshot-mode=verify` also passed (147 cases; 2/2 CTest entries; 12.48 s and 22.24 s, 34.76 s total test time). Its build and test invocation took about 92 seconds wall-clock, including reconfiguration and 19 incremental build actions after switching snapshot mode. `git diff --check` passed; Git emitted only expected LF-to-CRLF working-copy warnings.

The initial VERIFY failures were resolved before this final run. Ordinary function-entry memory with no local STORE is now treated as an incoming memory root, not an incomplete packed route. A direct call hop is considered complete without an explicit memory-base pair only after proving a unique direct target, a leaf callee, and no callee memory writes; unknown, indirect, ambiguous, and effectful callees remain incomplete. The packed route itself still requires exact STORE provenance and complete bit-range mapping. The final rewrite refreshed older report snapshots whose route labels changed with the previously committed guarded-route implementation; the subsequent VERIFY confirms those snapshots match current output.

The bounded increment is complete and ready for the checkpoint commit. It closes only local CFG packed current-memory projection for the tested exact routes. The broader P4/G07 gate remains open for general memory epochs, interprocedural fragment composition, aliases and strong/weak updates, lifetimes and activation identity, opaque/volatile/atomic clobbers, and open call routes. No agents or worktree conflicts occurred. From the report start to this update, wall-clock duration was about 69 minutes; earlier repeated focused builds and the 196.6-second focused REWRITE run are documented above. The final VERIFY added about 92 seconds, of which 34.76 seconds were test execution and the remainder was mostly compilation. The next plan increment should be selected from the remaining P4/G07 work after committing this slice.
