# Range-Aware Type Evidence over Exact Value Flow

## Task Statement

Continue the important incomplete Program Semantic Model requirements in the `global-isolated-dfg` worktree. Implement range-aware type-evidence propagation over exact bit-range value-flow relations so that a type use on one value lane (for example, XMM bits `[32,64)`) can propagate to the corresponding source lane without being interpreted as the type of the whole vector. Preserve full-value behavior, bit coordinates, context, certainty, and provenance. Keep computed dependencies, incomplete mappings, malformed ranges, and mismatched widths from becoming exact type transfers. Update the public semantic contract and snapshot compatibility as needed, add focused positive and negative tests, and validate the service.

## Execution Timeline

- **2026-11-04 21:45 UTC**: Started after full Class Recovery and Global DFG VERIFY passed for the preceding guarded interprocedural-memory increment.
- **2026-11-04 22:00 UTC (approx.)**: Added range-qualified evidence to the public contract, exact-range worklist state, model identity and JSON/compact schema v55; added the synthetic two-lane case and real wide-word integration assertions.
- **2026-11-04 22:15 UTC (approx.)**: Fixed compiler errors from immutable snapshot row access and ordered-key use of `SemanticBitRange`; corrected schema-54 JSON admission and the synthetic constraint direction after the first focused run exposed both.
- **2026-11-04 22:26 UTC**: Three focused tests passed in REWRITE and VERIFY. The generated report now shows the two subject intervals on the 64-bit carrier. Started the final full Class Recovery REWRITE to refresh generated reports and check the suite-wide contract impact.
- **2026-11-04 22:39 UTC (approx.)**: The first full REWRITE ran 320 tests: 304 passed, 1 skipped, and 15 failed. Failures came from stale schema assertions, outdated SIMD-wide-value expectations, and a legacy downgrade helper that did not understand the new ranges.
- **2026-11-04 22:45 UTC (approx.)**: Updated current schema assertions to v55, added a safe v55-to-v54 downgrade that discards lane-only evidence only when building a much older v31 fixture, and made SIMD assertions require precise lane intervals on the wide carrier.
- **2026-11-04 22:48 UTC (approx.)**: A focused recheck passed 13 of 15 formerly failing tests; two remaining failures expected model identity v24. Updating those expectations to v26 made both filtered tests pass.
- **2026-11-04 23:09 UTC**: Full Class Recovery VERIFY passed all three CTest targets. Main suite: 808.55 s; loader identity: 0.22 s; categorized Mermaid validation: 22.05 s; total: 830.76 s.

## Implementation Details

- The current `SemanticTypeEvidence` identifies a value occurrence and semantic width but cannot say which bits of a wider storage value carry that interpretation. The adjacent `SemanticUseObservation` already has a bit-range coordinate for the used value.
- The intended change is to retain explicit value-bit ranges on type evidence and propagate them only over equal-width source/destination ranges from exact transfer relations. Full-width evidence keeps its current representation and behavior. Range identity must participate in solver deduplication, model identity, query exposure, and snapshots.
- Snapshot decoding must preserve older schemas by interpreting rows without a range as whole-value evidence. Any schema/rule version change must stay internal to serialized model semantics; generated reports must not add volatile model identity or ruleset labels.
- Implemented `SemanticTypeEvidence::subject_bits`, with `[0,0)` denoting whole-value evidence and exact half-open coordinates denoting lane evidence. The worklist state and dedup identity carry both endpoints; relation endpoints must be nonempty, in-bounds, equal-width mappings, and evidence polarity controls forward versus backward traversal. Computed relations, mismatched context, invalid ranges, and incompatible widths do not propagate.
- Model hashing includes the range under the new v49 rule contract and identity component v30. Snapshot JSON/compact schema v55 stores null for whole-value rows and explicit coordinates for lanes; schemas through v54 retain the whole-value default. The v54 migration helper rejects attempts to discard a real explicit range.
- Whole-value field-shape, pointer, and regular type-graph consumers now ignore range-qualified rows where they do not yet model selected ranges. Semantic reports display range coordinates in the type-use table and field content interpretations.
- The real `WideWordCopyAndSubpieceFieldLanes` fixture now asserts the float requirement maps to `[0,32)` and the integer requirement to `[32,64)` of its loaded 64-bit word, then round-trips both through the snapshot codec. A synthetic two-lane regression checks range separation, bounds, computed-edge rejection, certainty, direction, and OTel range-count telemetry.
- Relevant code includes [`class_recovery.cppm`](../core/contracts/class_recovery.cppm), [`semantic_type_constraints.cppm`](../services/class-recovery/src/semantic_type_constraints.cppm), [`semantic_snapshot_codec.cppm`](../services/class-recovery/src/semantic_snapshot_codec.cppm), and [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm).

## Problems and Resolutions

- The first focused compile failed because the custom `SemanticRowTable::back()` view is immutable. The decoder now constructs and range-populates a local evidence value before appending it.
- The next compile failed because `SemanticBitRange` intentionally has equality but no ordering operator and cannot be used directly in a `std::set<std::tuple<...>>`; type-evidence canonicalization keys the two numeric endpoints separately.
- The first focused test run found JSON decoder admission listed schema versions only through 53 plus the current 55. Schema 54 was added as a readable legacy boundary. It also exposed a test expectation that attempted to propagate a lower alternative backward; the fixture now uses an upper requirement for that lane, matching the solver's directional rule.
- The initial full suite exposed 15 failing test cases. Stale schema markers and the model identity prefix were updated for the v49/v55 contract. The schema-v31 compatibility fixture now removes range-qualified type-evidence rows before crossing into schemas that cannot encode them, so old decoders do not widen one lane's type into a whole-value claim.
- Two SIMD assertions prohibited all scalar evidence on the 128-bit carrier. Exact-range propagation correctly made those assertions obsolete; they now require floating-point bits `[0,32)` and integer bits `[32,64)` and still reject a whole-value scalar claim.
- Two initial read-only `rg` commands failed immediately (under one second) because PowerShell parsed Unix-style quoting and wildcard paths differently. Reissued the searches using simple PowerShell-compatible arguments; no files were changed by the failed commands.

## Validation

- `cmd /c build.bat class_recovery --test --snapshot-mode=REWRITE --gtest_filter=ClassRecoveryTypeCapabilityConstraints.PropagatesTypeEvidenceAcrossExactBitRangesWithoutWidening:ClassRecoverySnapshotTest.DefaultsSchema54TypeEvidenceToWholeValue:ClassRecoveryPackedIntegration.PreservesWideWordCopyAndReportsSubpieceFieldLanes` — passed all three selected GoogleTests. CTest reported the class-recovery and loader-identity targets passing; the filtered loader target had no matching test. Build and test execution took about 4 minutes after a cold module dependency rescan.
- The same command with `--snapshot-mode=VERIFY` — passed all three selected tests and both selected CTest targets. Build/reconfigure took about 153 seconds; test execution took 0.50 seconds.
- Focused REWRITE refreshed [`WideWordCopyAndSubpieceFieldLanes.md`](../services/class-recovery/tests/reports/semantic_model/WideWordCopyAndSubpieceFieldLanes.md); the field rows now show `floating point (subject bits [0,32))` and `integer (subject bits [32,64))`, and the type-evidence table includes a subject-range column.
- `git diff --check` — passed; Git emitted only expected LF/CRLF working-copy notices.
- `cmd /c build.bat class_recovery --test --snapshot-mode=REWRITE` initially exited 1 after 813.05 s: 320 main tests ran (304 passed, 1 skipped, 15 failed), loader identity passed, and Mermaid validation passed in 28.48 s.
- A filtered REWRITE of all 15 former failing tests took about 128 s including module rebuild: 13 passed; the two remaining failures were stale model identity v24 expectations. A second filtered REWRITE of those two tests passed both CTest targets in 24.44 s.
- Final `cmd /c build.bat class_recovery --test --snapshot-mode=VERIFY` passed 3/3 CTest targets: main suite 808.55 s, loader identity 0.22 s, Mermaid validation 22.05 s, total 830.76 s. No report drift was found.
- The full test process reached about 3.8 GiB working set while the machine still had about 7 GiB of physical memory free; it completed normally. Global DFG sources were unchanged, and the preceding full Global DFG suite had passed in the guarded-route milestone.

## Performance and Process Reflection

- This work began after a full Class Recovery VERIFY took 904.93 seconds (849.94 seconds for its main target and 54.95 seconds for Mermaid validation) and a full Global DFG VERIFY took 8.02 seconds. The final full Class Recovery VERIFY took 830.76 seconds. The first full REWRITE took 813.05 seconds; focused rechecks took about 128 seconds and 24.44 seconds.
- The two failed focused builds took about 33 and 53 seconds; each exposed one compile defect and stopped promptly. The successful focused REWRITE compile/test took about 199 seconds, and the subsequent VERIFY rebuild took about 153 seconds due broad C++ module dependency rescans. The selected GoogleTests themselves completed in under one second.
- The contract adds two `uint32_t` fields (8 fixed bytes) to each type-evidence row; no per-row allocation was added. Retained state/dedup keys similarly add two fixed coordinates only for active type-flow states.
- Total elapsed wall time from the recorded 21:45 UTC start to final verification at 23:09 UTC was about 84 minutes. Editing, investigation, and build time were not measured separately. The first full run identified suite-wide stale expectations; focused rechecks narrowed the repair before one final full VERIFY. Windows' 30-second command-return ceiling required session continuations for the long commands. No parallel worktree, agent, or merge conflicts occurred.

## Final Outcome

Range-qualified exact type-use propagation, schema compatibility, report visibility, telemetry, synthetic coverage, and the wide-word/SIMD fixtures pass. The full Class Recovery suite and categorized Mermaid validation pass in VERIFY with no report drift. This increment does not complete cross-function packed transfer, P5, or the overall PSM objective. The preceding guarded interprocedural-memory increment is documented in [`2026-11-04_18-47-40_psm_plan_priority.md`](2026-11-04_18-47-40_psm_plan_priority.md).
