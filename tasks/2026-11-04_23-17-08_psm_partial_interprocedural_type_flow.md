# Partial Interprocedural Memory Type Flow

## Task Statement

Continue the important open P5 requirement in the Program Semantic Model plan: propagate type-use evidence through an exact direct-call memory route when a caller LOAD reads a contiguous fragment of a wider callee STORE value. Preserve the source and destination bit ranges, guard/context, certainty, and call/store/load provenance. Keep computed transformations, incomplete or ambiguous routes, unsupported endian scatter maps, and uncertain mappings from becoming exact type-transfer relations. Extend focused integration assertions and generated semantic/raw Global DFG reports, including a negative boundary for scattered mappings, and validate the change.

## Execution Timeline

- **2026-11-04 23:17 UTC**: Started after the range-aware local type-evidence change passed the complete Class Recovery VERIFY suite and Mermaid report validation.
- **2026-11-04 23:2x UTC (approx.)**: Extended the memory-to-type projection to accept one contiguous source fragment that exactly covers the LOAD result; added positive little-endian and negative scattered big-endian assertions, telemetry checks, and both report traversals.
- **2026-11-04 23:31–23:34 UTC**: Rebuilt and linked the Class Recovery test executable, then ran focused snapshot VERIFY. The selected executable was rebuilt because the implementation and test module changed.
- **2026-11-04 23:35 UTC**: Re-ran focused VERIFY with captured exit status and checked whitespace; both passed.
- **2026-11-04 23:36 UTC**: Ran the complete memory-state and type-capability GoogleTest suites under snapshot VERIFY; all 24 selected tests passed.
- **2026-11-04 23:37 UTC**: Updated service documentation and the P5 plan continuation; reviewed generated reports for volatile identity/ruleset metadata.

## Implementation Details

- The current interprocedural memory type-transfer pass only accepts a full-width source value mapped as `[0,N)` to a full-width LOAD result `[0,N)`. The memory resolver already preserves exact contiguous fragments such as source bits `[32,64)` of a qword mapped to the caller's dword LOAD `[0,32)`.
- The projection accepts a single exact mapping that fully covers the destination LOAD while selecting an in-bounds, equal-width source subrange. It emits `ExactBits` only for that source/destination interval pair and retains the conservative call route, guard, weakest-certainty, and provenance checks.
- `ProjectsPackedFieldFromWiderCalleeStore` checks source `[32,64)` -> LOAD `[0,32)`, range-qualified integer-use propagation, MAY certainty, structured OTel span/log counts, and forward/backward report traversals. `ProjectsPackedBigEndianFieldFromWiderCalleeStore` proves that four scattered endian segments do not become one interval relation.
- Updated [Class Recovery README](../services/class-recovery/README.md) and the [P5 design-plan continuation](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). Paired generated reports are [little-endian semantic](../services/class-recovery/tests/reports/semantic_model/PackedFieldSourceFragmentAcrossDirectCall.md), [little-endian Global DFG](../services/class-recovery/tests/reports/global_dfg/bitfields/PackedFieldSourceFragmentAcrossDirectCall.md), and corresponding [big-endian semantic](../services/class-recovery/tests/reports/semantic_model/PackedFieldSourceFragmentAcrossBigEndianDirectCall.md) and Global DFG report.

## Problems and Resolutions

- The first positive assertion expected MUST certainty, but the exact caller/callee ABI binding is MAY. The implementation correctly retained MAY; the test oracle was corrected to require MAY and to verify the type-use interval stays limited to source bits `[32,64)`.
- The first negative-case telemetry assertion expected a scattered mapping to count as a width rejection. The scan had combined malformed width and unsupported mapping buckets; it now increments the mapping counter for logical/scattered maps and reserves the width counter for malformed widths.
- The first focused test attempt exposed both mismatches above. After correction, focused REWRITE and VERIFY pass. No remaining implementation failure was observed.

## Validation

- `cmd /c build.bat class_recovery --test --snapshot-mode=REWRITE --gtest_filter=ClassRecoveryMemoryStateIntegration.ProjectsPackedFieldFromWiderCalleeStore:ClassRecoveryMemoryStateIntegration.ProjectsPackedBigEndianFieldFromWiderCalleeStore` — focused tests passed after the two assertion/telemetry corrections; CTest time was about 0.15 seconds. An earlier invocation failed on the assertions described above; its exact duration was not retained.
- `cmd /c build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryMemoryStateIntegration.ProjectsPackedFieldFromWiderCalleeStore:ClassRecoveryMemoryStateIntegration.ProjectsPackedBigEndianFieldFromWiderCalleeStore` — 2 GoogleTests passed; both CTest entries passed in 0.11 seconds. A subsequent no-op-build rerun also exited 0 in 2.18 seconds.
- `cmd /c build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryMemoryStateIntegration.*:ClassRecoveryTypeCapabilityIntegration.*` — all 24 selected GoogleTests passed; the test executable took 0.65 seconds and both CTest entries passed.
- `ctest --test-dir build -R class_recovery_mermaid_validation --output-on-failure` — passed in 22.65 seconds; parsed 6,552 Mermaid diagrams across 897 Markdown reports.
- `git diff --check` — passed. Git emitted only existing LF-to-CRLF working-copy warnings.
- The complete Class Recovery suite was not rerun for this narrow increment; its immediately preceding run took 830.76 seconds and passed all 3 CTest targets. The focused memory/type suites and corpus-wide Mermaid check were used for fast feedback. A full suite remains appropriate at the next broader P5 checkpoint.

## Performance and Process Reflection

- Elapsed task time was about 20 minutes (23:17–23:37 UTC). Code/report review and edits took approximately 15 minutes; the final link/rebuild and wait took about 2 minutes 45 seconds. The two new tests took 0.11 seconds in VERIFY; the broader 24-test selection took 0.65 seconds; Mermaid validation took 22.65 seconds.
- Focused REWRITE ran twice (one assertion-failing attempt, one pass); focused VERIFY ran twice (both final checks passed); the 24-test memory/type filter ran once; Mermaid validation ran once. The repeated no-op focused VERIFY was used to capture a reliable exit status after the first build output had been truncated by the tool.
- No parallel agents, worktree conflicts, or duplicated implementation occurred. The full suite was intentionally not repeated because it had just passed in the preceding milestone and costs about 14 minutes; this increment used the directly affected test suites plus complete report-diagram parsing instead.
- A better workflow would capture the test process exit status and timing directly on the first run, retain a concise build log, and run the wider memory/type filter immediately after the first focused correction.

## Final Outcome

- Completed for the contiguous partial interprocedural transfer case. A caller dword LOAD can now constrain exactly the matching source subrange of a wider callee STORE; computed, multi-segment/scattered, ambiguous, or incomplete maps remain unresolved. Both categorized reports show the bounded route, and focused VERIFY, 24 related tests, and Mermaid validation pass.
- The wider P5 type-solver objective remains open, including scattered-map constraints, multiple route alternatives, generalized indirect-target support, broader aliasing, and recursive/polymorphic closure. The complete Class Recovery suite was not rerun after this increment. No commit was made.
