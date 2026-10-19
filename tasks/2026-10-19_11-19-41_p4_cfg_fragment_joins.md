# P4 CFG Memory-Fragment Joins

## Task Statement

Continue the Program Semantic Model implementation after checkpoint 7cb2fa82. Advance P4/G07 by extending Global
DFG memory-fragment resolution across local CFG branches. Preserve path alternatives and their guards instead of
flattening branch-specific writes. Add positive and negative tests for complete per-path byte compositions and
unresolved paths, retain explicit uncertainty at unsupported calls, alias boundaries, and budgets, instrument the
aggregate query outcome, review and update any affected Markdown snapshots, and keep P4 open until its wider memory,
lifetime, call, global/TLS/stack, and alias requirements are satisfied. Use focused Global DFG and dependent Class
Recovery validation.

## Execution Timeline

- 2026-10-19 11:19:41 UTC - Created this execution report before implementation.
- 2026-10-19 16:52:42 UTC - Resumed the P4/G07 slice in this worktree and inspected the memory probe, CFG edge contracts,
  test helpers, and current report/snapshot workflow.
- 2026-10-19 - Added a bounded CFG-aware byte-fragment probe, guarded positive/negative fixtures, route-budget
  coverage, and aggregate OpenTelemetry attributes.
- 2026-10-19 - Re-ran the focused Global DFG memory suite and dependent Class Recovery packed, bitfield, and
  discriminator-epoch checks after the final resolver changes.

## Implementation Details

- [services/global_dfg/src/global_dfg_service.cppm](../services/global_dfg/src/global_dfg_service.cppm) adds
  probe_memory_composition_cfg_paths_locked. It selects each incoming edge before scanning the associated block,
  so known branch predicates are active while operation guards and STOREs are interpreted. Each route carries its
  own latest-writer byte map, guard, and cycle ancestry.
- Complete per-route maps retain exact destination/source byte offsets, source value IDs, STORE identities, and
  provenance. Distinct maps remain guarded MAY alternatives. Identical complete maps across all exhaustive routes
  collapse to a single unconditional MUST alternative. Incomplete caller-entry coverage and unknown guards produce
  explicit Unknown alternatives.
- Calls, volatile/atomic accesses, uncertain aliases, malformed CFG edges, and incomplete CFGs continue through the
  existing conservative resolver. Re-entered blocks become an explicit unresolved memory-cycle result, and both
  route-state expansion and operation scanning consume the shared query budget.
- resolve_value_at spans now record bounded memory.cfg_path_alternative_count and memory.composition_mode
  attributes. These expose aggregate mode and count without logging addresses or contents.
- [services/global_dfg/tests/global_dfg_tests.cppm](../services/global_dfg/tests/global_dfg_tests.cppm) adds
  DiamondPathsComposeComplementaryByteFragments and DiamondPathsKeepUncoveredByteFragmentsUnknown. They assert
  per-path component ordering, branch guards, STORE provenance, MAY certainty, explicit unknown remainders, and
  one-state budget exhaustion.

## Problems and Resolutions

- An initial large patch did not match the exact source context. The next scripted insertion also failed because the
  source uses location.storage.size as a field, not size(). Neither failed edit changed the source. The helper was
  inserted at a stable method boundary after checking the exact source marker.
- The first compile then caught the same field-versus-method typo in the new byte-map resize call (C2064 at the
  reported source line). Replacing size() with the storage-width field fixed the compile.
- Initial CFG tests fell through to the old resolver with may_alias_write. Diagnostic output showed that operation
  guards were rendered as (true && condition) while CFG edges retained condition. The probe now normalizes and
  conjoins known operation guards with the selected path condition, preserving a truthful guard on each result.
- The first positive-test failure also exposed an assertion lambda indexing components on fallback alternatives.
  The test now checks the alternative kind and component count before inspecting STORE provenance.
- The probe deliberately does not solve memory fixed points for loops or invent skipped-store routes for unknown
  guards. It records Unknown or uses the existing resolver at these boundaries.
- Two report-writing script attempts initially failed during JavaScript parsing because Markdown backticks conflicted
  with the command template delimiter. They made no filesystem changes; the report and plan update succeeded after
  removing inline backtick markup from the templated text.

## Validation

- git diff --check passed. Git emitted a working-copy LF-to-CRLF notice for the edited test module; there were no
  whitespace errors.
- Focused Global DFG command:
  services\global_dfg\build.bat --test --gtest_filter=GlobalDfgMemory.DiamondPaths*:GlobalDfgMemory.DiamondJoinRetainsBothGuardedStores:GlobalDfgMemory.OverlappingFieldStoresComposeAddressOrderedBytes
  passed after the guard normalization change.
- Final Global DFG command:
  services\global_dfg\build.bat --test --gtest_filter=GlobalDfgMemory.*
  passed after the final route-budget and test changes. The same filter was run three times during iteration; the
  final run passed in 26.68 seconds, with the test executable reporting 0.11 seconds.
- Dependent Class Recovery command:
  services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryStress.KeepsHistoricalAndCurrentDiscriminatorEpochsSeparate:ClassRecoveryStress.UnalignedBitFieldsKeepReadComputeAndWriteRanges:ClassRecoveryPackedIntegration.RecoversSecondFloatLaneAcrossXmmMemoryRoundTrip
  passed on the final resolver version. Class Recovery tests reported 0.09 seconds; Mermaid validation passed in
  15.79 seconds. This command was run twice; an earlier VERIFY run also passed.
- Build and test wrappers used the existing RelWithDebInfo CMake configuration, serialized MSVC compilation with
  CMAKE_BUILD_PARALLEL_LEVEL=1, and default RECODE_TEST_SNAPSHOT_MODE=VERIFY. No checked-in report snapshot
  required a rewrite. No full-project suite, formatting, or static-analysis command was run.

## Performance and Process Reflection

- The execution report was created at 11:19:41 UTC. The current resumed implementation window began at 16:52:42 UTC
  and reached final review at approximately 17:17 UTC; elapsed active-window wall time was about 24 minutes 37 seconds.
  Report age at this checkpoint was about 5 hours 58 minutes, including roughly 5 hours 33 minutes of continuation
  gap/idle time with no validation command running.
- Build/test wrapper durations recorded in command output were approximately 30.07, 77.90, 25.43, 81.93, 32.42,
  215.30, 92.50, 135.53, and 26.68 seconds (about 11 minutes 58 seconds total). These were nine wrapper runs:
  seven Global DFG invocations and two Class Recovery invocations. The first three Global DFG runs failed during
  compilation or exposed test failures; the remaining focused and dependent checks passed.
- Within the resumed window, approximately 11 minutes 58 seconds went to build/test wrapper wall time; explicit
  status-wait calls accounted for approximately 6 minutes 8 seconds of that total. Investigation, source edits, and
  diff/report review accounted for approximately 12 minutes 39 seconds.
  The long Class Recovery builds recompiled dependent C++ modules after the Global DFG module interface changed.
- Two source-edit attempts failed before changing files because of source-context mismatches; two report-script
  attempts failed before execution due to template parsing. One compile failure and two test-failure runs were
  code/test issues, not environment or dependency failures; each was diagnosed and fixed.
- No parallel agents, worktree conflicts, rebases, or duplicated work occurred. For similar slices, checking exact
  C++ field names and operation-guard rendering before the first patch would avoid the two failed edit attempts and
  one test iteration. The existing build wrapper is necessary for project consistency but C++ module dependencies
  make even focused validation recompile several consumers.

## Final Outcome

- Implemented and validated complete and incomplete byte-fragment composition across local CFG predecessor paths,
  including guarded alternatives, exact STORE provenance, explicit unknown remainders, bounded route expansion, and
  aggregate telemetry.
- Existing straight-line composition and whole-value branch resolution remain covered by neighboring tests.
  Class Recovery snapshot verification and Mermaid validation passed without refreshing baselines.
- This is a checkpoint within the larger Program Semantic Model goal, not completion of P4/G07. Interprocedural guard
  substitution, general byte/bit memory epochs and lifetimes, loop fixed points, opaque-call clobbers, and broader
  global/TLS/stack and alias coverage remain follow-up work.
