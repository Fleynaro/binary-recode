# Program Semantic Model: Interprocedural Byte and Bit Ranges

## Task Statement

Continue the Program Semantic Model toward the requirements in [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). Investigate the documented P4/G07 gap for byte- and bit-fragment memory provenance across calls. Add focused packed-field integration cases in which a callee stores a wider memory word and a caller observes only a selected byte and bit range. Verify that the semantic model and paired reports retain the exact source-to-destination mapping, call route, and uncertainty. Fix Class Recovery behavior where the tests expose a real limitation. Include comments, reports, documentation, and preserve conservative behavior where a mapping cannot be proven.

## Execution Timeline

- 2026-10-20 10:43:45 UTC — Began this P4/G07 continuation after checkpoint `0c1fe391`.
- 10:43–10:48 UTC (estimated) — Read the current memory-state resolver, bit-mapping helpers, test fixtures, and the P4/G07 design notes. Confirmed that exact current-memory projection handled equal-width stores, but did not project a fully covered subrange from a wider store.
- 10:48–10:55 UTC (estimated) — Implemented source-bit range projection for a single complete memory component, added load-constant reconstruction, and added little-endian and big-endian call fixtures.
- 10:55–11:00 UTC (estimated) — Fixed a compile error caused by a missing helper type import; then fixed the big-endian constant expectation by reconstructing the accessed load value from the original wider constant and byte order.
- 11:00–11:06 UTC (estimated) — Advanced the semantic rules marker to v25, extended migration/compatibility checks, generated paired reports, and fixed a duplicate test variable name found during a full snapshot rewrite build.
- 11:06–11:12 UTC — Regenerated reports in REWRITE mode and verified the focused test target in VERIFY mode. The final direct CTest run passed 2/2 tests in 28.70 seconds.

## Implementation Details

- Added `project_memory_component_bit_mappings` and `project_memory_component_constant_value` to [semantic_bit_mapping.cppm](../services/class-recovery/src/semantic_bit_mapping.cppm). The first projects address-ordered byte fragments to exact source and accessed-memory bit ranges, including the byte reversal required for big-endian storage. The second reconstructs a load constant only when one known constant component fully covers the load container and the widths fit the supported integer representation.
- Updated [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) to accept one exact memory component that fully covers a load, even when that component originates from a wider STORE operand. The resolver validates graph/revision identity, source operation/value identity, byte coverage, endianness, and bounds. It keeps partial or multi-component composition conservative and does not relabel computed dependencies as copies.
- Clarified the source mapping contract in [class_recovery.cppm](../core/contracts/class_recovery.cppm), advanced the semantic rule-set identity to `program-semantic-model.rules.v25`, and updated compatibility and schema-migration tests.
- Added little-endian and big-endian integration scenarios to [class_recovery_memory_state_route_tests.cppm](../services/class-recovery/tests/class_recovery_memory_state_route_tests.cppm). Each has a callee storing a qword and a caller loading a dword at `+0x14`, then selecting packed bits `[3,8)`. Assertions check exact component coverage, source and destination bit ranges, endian-specific mapping, constant values, typed call routes, snapshot round trips, and paired reports.
- Regenerated semantic and raw Global DFG reports under [semantic_model reports](../services/class-recovery/tests/reports/semantic_model/) and [Global DFG bitfield reports](../services/class-recovery/tests/reports/global_dfg/bitfields/). The rule-set identity change also updated the existing report corpus to v25.
- Updated the service and test [README](../services/class-recovery/README.md) and [test README](../services/class-recovery/tests/README.md), and recorded this continuation in the design plan.

## Problems and Resolutions

- The first build of the new projection helper failed because its implementation omitted the `SemanticMemoryValueBitMapping` import. Added the import and rebuilt.
- The initial big-endian integration expectation exposed that the resolver retained source bit mappings but did not compute the narrower load's constant value from a wider source constant. Added explicit byte-order-aware reconstruction; the accessed big-endian dword is now `0x55667788`.
- The first full REWRITE build found a duplicate test marker name introduced while extending migration checks. Renamed the v25 marker and reran the complete focused target.
- The final checkout's `LastTestsFailed.log` still contained `class_recovery_tests` from an older run at 16:00 local time. Its timestamp predates the current VERIFY log; a fresh direct CTest invocation confirmed both current tests pass.
- General memory epochs, alias-driven strong/weak updates, multiple-component composition, stack activation identity, loop/join proof completeness, and opaque-call clobber handling remain outside this slice. The P4/G07 plan gate is still open.

## Validation

- `.\services\class-recovery\build.bat --test --snapshot-mode=rewrite` — completed successfully after correcting the duplicate test marker. CTest reported 2/2 selected tests passed; the Class Recovery executable ran 156 tests across 37 suites, and Mermaid validation parsed 4,627 diagrams across 644 Markdown reports. The final CTest stage took 29.28 seconds.
- `.\services\class-recovery\build.bat --test --snapshot-mode=verify` — completed; the resulting `build/Testing/Temporary/LastTest.log` records both selected tests as passed.
- `ctest --test-dir build -R "class_recovery_tests|class_recovery_mermaid_validation" --output-on-failure` — passed 2/2 tests; 28.70 seconds total (Class Recovery 10.62 seconds, Mermaid validation 18.05 seconds).
- The final direct CTest run is the authoritative VERIFY result. It checks the regenerated report snapshots and Mermaid syntax. No full-project build or unrelated test suite was run.
- `git diff --check` — no whitespace errors; Git emitted only its configured LF-to-CRLF conversion notices for modified files.
- Committed this checkpoint as `3558e83c` (`Project interprocedural memory fragments`).

## Performance and Process Reflection

- Total wall-clock duration: about 28 minutes 37 seconds (10:43:45–11:12:22 UTC).
- Estimated active time: investigation 5 minutes, implementation and test work 12 minutes, report/documentation review 4 minutes. Build and test waiting accounted for about 3 minutes; the remainder was tool setup, snapshot-mode reconfiguration, and review.
- The full focused build/test target was run in REWRITE mode once successfully, then in VERIFY mode, followed by one direct focused CTest run to obtain an unambiguous exit code. The repeated suite was justified because rewriting the snapshots alone does not verify the committed baselines.
- One REWRITE compile attempt failed on the duplicate marker, and an earlier helper compile failed on a missing import; both were fixed before the successful run. The big-endian test also caught a real semantic gap before its expectation was updated.
- No parallel agents or worktree conflicts occurred. A faster workflow would run the narrow two new integration cases first, then one REWRITE and one VERIFY at the milestone; this slice required extra rebuilds because the public rule identity and test migrations changed.

## Final Outcome

- Implemented exact projection from a wider callee STORE to one fully covered caller LOAD, including endian-aware bit mappings and load-constant reconstruction.
- Added and reviewed the little-endian and big-endian integration cases and their paired reports; all focused tests and report parsing pass.
- This checkpoint advances one interprocedural byte/bit boundary. It does not complete P4/G07 or the overall Program Semantic Model plan; multi-component composition, general memory epochs, stack-frame activation identity, aliasing updates, and opaque-call effects remain follow-up work.
