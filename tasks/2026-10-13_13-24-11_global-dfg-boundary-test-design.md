# Design Ten Realistic Global DFG Boundary Integration Tests

## Task Statement

Inspect the current global DFG integration tests and propose ten important additional boundary tests intended to expose implementation defects. Favor cases that commonly occur in compiled binaries and avoid exotic or excessively adversarial scenarios. Identify coverage already present, explain the distinct gap each proposed test addresses, and define the fixture, expected semantic checks, traversal checks, and failure signals.

## Execution Timeline

- 2026-10-13 13:24:11 UTC: Started the coverage investigation in the existing worktree. Inventoried integration and unit tests and read the service/test documentation. Created this report before substantive investigation.
- 13:25-13:31 UTC (approximate): Compared the existing transit, partial-register, memory, stack, matched-return, and discriminator cases with proposed combinations. Inspected nearby resolver and recovery implementation paths.
- 13:31-13:34 UTC (approximate): Refined the shortlist to avoid duplicates of existing unit coverage. Identified three particularly useful assumption boundaries: terminal-block reachability, self-pointer lifetime, and using a common pointer-producing call as a nested-type identity.
- 13:34-13:38 UTC (approximate): Wrote the ten test designs and added a navigation link to the owning test README. Distinguished hard correctness assertions from optional precision targets at documented conservative boundaries.
- 13:38:47 UTC: Checked that the plan contains exactly ten cases, that every relative Markdown source link resolves, and that the README diff has no whitespace errors. Completed this report.

## Implementation Details

The deliverable is [BOUNDARY_INTEGRATION_TEST_PLAN.md](../services/global_dfg/tests/BOUNDARY_INTEGRATION_TEST_PLAN.md), with stable IDs BT-01 through BT-10, proposed GoogleTest names, priorities, common-binary motivations, minimal machine-state fixtures, expected producer/guard/provenance assertions, traversal origins, report requirements, and links to the nearest existing coverage. [The test README](../services/global_dfg/tests/README.md) now links the plan.

The inspected revision is `9d0cb2c1a61eaffa34f7b2925780bd424fffb0d5`. The inventory contains 18 ordinary integration tests, one large class-recovery integration test, and 85 unit/contract tests. Relevant files inspected include:

- [Ordinary integration tests](../services/global_dfg/tests/global_dfg_integration_tests.cppm).
- [Class-recovery integration fixture](../services/global_dfg/tests/class_recovery_integration_tests.cppm).
- [Unit and contract tests](../services/global_dfg/tests/global_dfg_tests.cppm), especially matched returns, memory updates, stack transforms, partial writes, and unreachable input use.
- [Service/query implementation](../services/global_dfg/src/global_dfg_service.cppm), especially callee exit collection, implicit-entry output handling, symbolic memory effects, frame transforms, and traversal call frames.
- [Recovery implementation](../services/global_dfg/src/class_recovery.cppm), especially constructor-target grouping and self-pointer rebasing.
- [Portable graph/query contract](../core/contracts/global_dfg.cppm), [recovery contract](../core/contracts/global_dfg_class_recovery.cppm), and module READMEs.

Eight proposals concern graph/service behavior and two concern class-recovery ownership/type aggregation. The first implementation priorities are unreachable callee exits, overwritten self links, repeated call sites, and out-parameter writes. All ten remain proposed tests; no implementation defect was claimed as reproduced, and no source or baseline was changed.

## Problems and Resolutions

- Existing coverage already includes many obvious candidate tests. Comparing proposed scenarios with adjacent unit tests removed redundant simple transit, EAX zero-extension, residual-target, and constant stack-shift proposals. The resulting cases exercise distinct combinations and object/state lifetimes.
- Some documented limitations intentionally return Unknown. The plan explicitly separates an unsound exact answer from a conservative result or a desired precision improvement. In particular, conditional entry rebinding, pointer effects, cyclic memory, and ambiguous pointee identity must not be tested using unjustified exactness expectations.
- Several broad source reads exceeded the output budget. Narrower reads of the relevant helper/body sections recovered the needed evidence. One native search containing embedded quote punctuation broadened unexpectedly under Windows argument handling; a subsequent explicit `rg -e` search inspected the intended source file.
- The newly supplied repository rules require shared `tests/report_snapshots.cppm` snapshot ownership, but that file is absent from this worktree. Recorded this integration prerequisite in the test plan; no snapshot infrastructure was changed during this design task.

## Validation

- Inventory command: `rg -n '^TEST\(|^TEST_F\(|^TEST_P\(' services/global_dfg/tests`. Separate per-file counts confirmed 85 unit cases, 18 ordinary integration cases, and one class-recovery case.
- Documentation check: a PowerShell script counted `^## BT-[0-9]{2}:` headings and resolved every relative Markdown link in the plan. Result: 10 cases and no invalid relative links. Run once.
- `git diff --check`: passed for the README change. Git emitted only its line-ending normalization warning. Run once before finalizing.
- Manual source cross-checks confirmed each listed coverage gap differs from its named nearest test and that source observations are labelled as hypotheses rather than verified failures.
- Builds, GoogleTest, RPC, and runtime telemetry sessions were intentionally not run: this task produces test designs and changes only Markdown, with no implementation or new executable tests. No formatting or static-analysis tools were used.
- No source modules, generated report baselines, or production interfaces were modified.

## Performance and Process Reflection

- Total duration through final validation: approximately 14 minutes 36 seconds, from 13:24:11 to 13:38:47 UTC. Investigation/selection took about 11 minutes; plan and README editing about 3 minutes; final validation about 36 seconds. These phase durations are estimates based on milestone times, not separate timers.
- Build/test runs: zero. This avoided rebuilding unrelated C++ modules for a documentation/design task. The heading/link validation and diff check each ran once.
- Tool waiting/setup time was negligible; source reads generally completed in less than one second. Approximately one minute of review effort was spent recovering focused source context after overly broad/truncated reads. No code, dependency, or infrastructure execution failure occurred.
- No parallel agents, worktree conflicts, rebases, or duplicated implementation work occurred.
- A similar task would be faster by generating a compact test-name/assertion coverage matrix first, then reading only source sections for candidate gaps. The current cases were prioritized by distinct semantic risk rather than by adding more variants of already-covered constants or register names.

## Final Outcome

Completed the design task. Ten realistic boundary integration tests are documented with priorities, concrete fixtures, expected graph/traversal checks, and report requirements. The plan is linked from the owning test README. The proposed defects remain hypotheses until the corresponding tests are implemented and executed. The snapshot module's absence and the class-recovery ambiguity-policy question are explicit implementation prerequisites, rather than hidden assumptions.
