# Global DFG Integration Reports Review

## Review Metadata

- **Date:** 2026-10-13 UTC
- **Reviewer:** Codex
- **Reviewed commits:** Audit started at `26d8d722` (`test(global-dfg): add reports for boundary integration cases`); HEAD at report completion is `7457474c` (`test(global-dfg): align class layout oracle with fixture offsets`). The class-oracle change was already present in the worktree at audit start and was tested before it was committed.
- **Reviewed state:** The class-recovery fixture and changed report were pre-existing at audit start, then included in commit `7457474c` during the audit. The focused class-recovery test passed against the same content. This review did not make those source/report edits.
- **Scope:** All 22 Markdown files currently present under [`../tests/reports/`](../tests/reports/), their owning integration-test fixtures, and the report generator's CFG/DFG/traversal serialization.

## Review Approach and Assumptions

The reports describe hand-authored Low P-code fixtures. Their C-like snippets explain the fixture and are not inputs to graph construction. This review treats the fixture's Low P-code, explicit flow facts, machine profile, and assertions as the source of truth; it does not claim that a fixture reproduces a particular compiler's emitted binary.

The review compared checked-in golden reports with their current test owners, checked operation and function inventory consistency, checked CFG edge tables against their diagrams, and validated every Mermaid fence with Mermaid's parser. Traversal diagram node/edge counts and endpoints were also checked against the summaries printed immediately above each graph.

## Inspected Sources and Tests

- [`global_dfg_integration_tests.cppm`](../tests/global_dfg_integration_tests.cppm): all report-producing Low P-code integration fixtures, including register/stack ABI cases, transit-only return resolution, sequential calls, recursion, XMM lane memory flow, and boundary cases.
- [`class_recovery_integration_tests.cppm`](../tests/class_recovery_integration_tests.cppm): the class-recovery fixture, its independent layout oracle, and the two generated reports.
- [`global_dfg_report_generator.cppm`](../tests/global_dfg_report_generator.cppm): local CFG/DFG rendering, storage-output collapsing, traversal orientation, completeness notes, and complete-text golden comparison.
- [`global_dfg_tests.cppm`](../tests/global_dfg_tests.cppm): the million-node performance test and its build-tree output path.
- [`tests/README.md`](../tests/README.md): documented ownership and output location for the performance artifact.

## Findings

Scores use a 1-10 importance scale: critical 9-10, high 7-8, medium 4-6, and low 1-3. The score reflects the effect on report trust and review coverage, not a measured defect in the production service.

### Medium

#### RPT-MED-01 - Unowned fastcall report uses an abstract stack model and has no traversal section - 5/10

- **Evidence:** [`MicrosoftX64FastcallSixArgumentsMapRegistersAndStack.md`](../tests/reports/abi/MicrosoftX64FastcallSixArgumentsMapRegistersAndStack.md#L22) advertises two functions with zero memory accesses. Its caller writes `stack:0x20` and `stack:0x28` with `COPY` operations ([lines 72-73](../tests/reports/abi/MicrosoftX64FastcallSixArgumentsMapRegistersAndStack.md#L72)); its callee consumes `stack:0x28` and `stack:0x30` directly as arithmetic inputs ([lines 227-228](../tests/reports/abi/MicrosoftX64FastcallSixArgumentsMapRegistersAndStack.md#L227)). The file has no `DFG traversal` section. A search of the current integration sources finds no test or `verify_function_report` call that owns this filename.
- **Expected:** A report retained as a current integration artifact should have an owning test that regenerates and compares it. A stack-memory claim should make clear whether it tests abstract stack-space varnodes or actual call-frame memory effects, and should include the requested traversal visualizations if it is presented alongside the current traversal reports.
- **Actual:** The report is a checked-in standalone artifact that is not regenerated or compared by the current suite. It describes caller outgoing stack slots and callee entry slots, but the graph contains no `STORE__/`LOAD` memory accesses, and its displayed inputs cannot demonstrate the real RSP-based stack-memory route. The current owned six-argument fixture instead uses RSP-relative `STORE__/`LOAD` operations and includes traversal diagrams ([`MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument.md__, lines 84-85](../tests/reports/abi/MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument.md#L84), [lines 280-281](../tests/reports/abi/MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument.md#L280), and [traversal section](../tests/reports/abi/MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument.md#L502)).
- **Impact:** No incorrect edge in this legacy graph was independently proven, but readers cannot reproduce its claimed stack mapping through the checked-in tests. It can be mistaken for current evidence that the service handled stack arguments as memory, even though its local memory tables are empty.
- **Reproduction:** Run the current `GlobalDfgLowPcodeReports.*` cases and inspect their golden comparisons; they include `MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument` but no test for `MicrosoftX64FastcallSixArgumentsMapRegistersAndStack`. Search the integration source for the old report stem; there is no matching owner.
- **Root cause:** The repository has no ownership link from this report to a current fixture. The history of why it was retained without an owner is not established by the reviewed source.
- **Recommended fix:** Either remove/relocate it as an explicitly historical example, or restore a dedicated fixture that calls `verify_function_report` and states that it tests abstract stack-space varnodes. If it is meant to validate binary-like stack arguments, use RSP-based `STORE__/`LOAD` Low P-code and regenerate the report with traversal diagrams.
- **Regression risk:** Removing it could discard a historical double-precision argument example. If retained, labeling its scope and non-golden status avoids confusing it with the currently owned, memory-backed ABI case.
- **Validation:** The file's Mermaid fences parse, but no current integration test validates its semantic claims. The active six-argument report and its owner test pass.

### Low

#### RPT-LOW-01 - Checked-in performance snapshot is not the result produced by the current test run - 3/10

- **Evidence:** [`MillionNodeIndexedQueries.performance.md`](../tests/reports/performance/MillionNodeIndexedQueries.performance.md#L3) says it records one run and is not a golden. The test writes the current measurement to `build/test-reports/global_dfg/MillionNodeIndexedQueries.performance.md` ([`global_dfg_tests.cppm__, line 4494](../tests/global_dfg_tests.cppm#L4494)); the README documents that build-tree location ([`tests/README.md__, line 16](../tests/README.md#L16)). The checked-in snapshot has no run date or commit identifier. After the focused test in this review, eight timing/memory rows differed from the checked-in copy; for example, build time was 3671.94 ms in the checked-in file and 4842.31 ms in the new build-tree output.
- **Expected:** A tracked measurement should identify the run/revision it describes, or be clearly kept as a historical sample separate from current test evidence. Non-golden measurements should not be read as validated current performance numbers.
- **Actual:** The current test deliberately writes nondeterministic measurements to the build tree, while a prior one-run sample remains under `tests/reports/` without provenance. This is a freshness/documentation problem; the changed values are expected and do not indicate a graph or performance regression.
- **Impact:** A reader may attribute old timing and process-memory values to the reviewed commit. Semantic results such as graph size, cache counts, and the effective-input proof still matched the current test run.
- **Reproduction:** Run `GlobalDfgScale.MillionNodeIndexedQueries`, then compare the tracked report with `build/test-reports/global_dfg/MillionNodeIndexedQueries.performance.md`. Their nondeterministic measurement rows differ by design.
- **Root cause:** The performance test avoids rewriting semantic goldens, but the repository retains an older copy of its non-golden output without a date/revision label.
- **Recommended fix:** Add snapshot date and source revision and label it historical, or remove it from the golden-report directory and use the build-tree artifact for current measurements.
- **Regression risk:** Moving/removing the sample could affect readers who use the report directory as a one-stop index; retain a clearly labeled example elsewhere if needed.
- **Validation:** The scale test passed in the focused run. Its current build-tree output was inspected and compared with the tracked snapshot; no timing thresholds were inferred from the difference.

## Verified Strengths and Areas Without Findings

- **Critical:** No findings.
- **High:** No findings.
- **Medium:** RPT-MED-01 is the only confirmed medium finding. No incorrect DFG/CFG edge or traversal direction was found in the currently owned semantic goldens.
- **Low:** RPT-LOW-01 is the only low finding.
- All 20 current report-producing test cases passed. The class-recovery test also passed with the in-progress explicit-padding source oracle, and compared both of its reports.
- All 191 Mermaid diagrams across the 22 checked-in Markdown reports parse successfully. Structural checks found no unbalanced Markdown fences, unresolved Mermaid edge endpoints, traversal node/edge count mismatches, or mismatch between local CFG diagrams and their edge tables.
- The active return relay report for `return_A -> return_B -> return_C` shows `return_B` with only `CALL` and `RETURN`, as requested; the test rejects a synthetic RAX self-copy and verifies both-direction traversal to the actual producer.
- The three-function recursion fixture has the expected A -> B -> C -> A call cycle, the zero-counter base case in A, an implicit RCX parameter route, and bounded partial traversals. Its report's partial reasons are consistent with call-depth limits.
- The sequential mixed-return fixture has adjacent X, Y, and empty Z calls, then consumes EAX and XMM0_Da; its test verifies the call outputs and the paths to the shared FLOAT_ADD.
- The XMM memory report correctly records a 16-byte load, a four-byte lane at offset `0x4`, multiplication by binary32 `2.0`, preservation of the other lanes, and a separate 16-byte store. Its tests verify memory widths, addresses, register composition, and traversal reachability.
- Local graph tables, operation/value inventories, Low P-code rows, and traversal node/edge summaries were consistent for the active fixtures. The DFG renderer intentionally collapses consumed storage-output SSA values into writer edges; those omissions are represented by the adjacent SSA table and were not treated as missing graph data.

## Unresolved Questions

- Is `MicrosoftX64FastcallSixArgumentsMapRegistersAndStack.md` intended as a historical abstract stack-space example, or should it be retired in favor of the currently owned memory-backed ABI report?
- Should the checked-in performance sample remain in the report directory with provenance, or be kept only as a generated build artifact?

## Areas Not Inspected and Residual Risks

- This was a report/fixture review, not a full correctness audit of every resolver algorithm in `global_dfg_service.cppm`.
- No external binary was lifted to Low P-code for comparison; the audited fixtures are intentionally hand-authored.
- Mermaid grammar was validated, but diagrams were not rendered in a Markdown preview for visual layout or line-wrap review.
- The complete `global_dfg` unit-test suite was not run. Validation was limited to the 20 current report-producing/scale cases because they directly own the reports in scope.
- The only semantic validation available for each generated report is the fixture's assertions plus exact-text golden comparison; that cannot establish correctness for behaviors absent from the fixture.

