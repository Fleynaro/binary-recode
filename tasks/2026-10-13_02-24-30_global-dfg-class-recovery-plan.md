# Global DFG Reliability and Class Recovery Plan

## Objective

Complete the three phases below in order. Do not begin a later phase until the previous phase meets its acceptance criteria and its changes have been committed. The overall objective is complete only when all three phases are implemented, validated, and committed, and the recovery report demonstrates high-accuracy reconstruction against the fixture's source model.

## Phase 1 — Repair the Six Failing Global DFG Tests

### Starting failures

The last full Global DFG run reported 92 passing and six failing cases:

1. `GlobalDfgCallBoundary.BodyMutationInvalidatesCallTargetOverlay`
2. `GlobalDfgCallBoundary.UnknownNestedCallCannotClaimPreservation`
3. `GlobalDfgCallBoundary.DefiniteCalleeWriteStopsOlderCallerDefinition`
4. `GlobalDfgCallBoundary.ForwardSliceFollowsBoundCallerStateIntoCallee`
5. `GlobalDfgCallBoundary.MultipleTargetsJoinPreservedAndUnknownEffects`
6. `GlobalDfgCallBoundary.RecursiveStorageSummaryConvergesAndInvalidatesOnTargetChange`

Treat these as observed starting failures, not as proof that their current causes are identical. Reproduce each against the current source before changing code. Separate implementation regressions from stale expectations, nondeterminism, test contamination, and environment failures.

### Work

- [x] Re-run each failing test alone and capture its exact assertion, return category, and relevant telemetry.
- [x] Trace each failure to the responsible call-target overlay, preservation/clobber summary, recursive summary cache, or traversal behavior.
- [x] Fix production behavior when the test exposes a behavioral defect. Change expectations only when a test is demonstrably stale, and document the actual contract and evidence.
- [x] Add or refine narrow regression assertions so each repaired behavior remains independently covered.
- [x] Run the six tests individually, then the complete `global_dfg` target test suite.
- [x] Review generated reports, test output, telemetry, and the final diff; confirm all six are resolved and no new regressions were introduced.
- [x] Commit the Phase 1 changes only after the entire target test suite passes. Record the commit hash in the execution report and continue to Phase 2.

### Acceptance gate

`.\build.bat global_dfg --test` passed all registered Global DFG tests, including all six cases above (98/98). Phase 1 was committed as `982c744f` before Phase 2 began.

## Phase 2 — Add Five Missing Boundary-Case Tests

### Coverage audit

- [x] Read the Global DFG design and public query contracts, then inventory existing unit and Low P-code integration scenarios. Include current tests for call outputs, implicit inputs, traversal, memory, guards/discriminators, recursion, stack arguments, array addressing, incomplete targets, and snapshots.
- [x] Identify five important boundary cases that are not already covered in substance. Avoid duplicating an existing test under a new name. Record the gap and the failure mode each new case is meant to catch.
- [x] Finalize five distinct tests from the audit. The audit confirmed several candidate categories already have direct coverage and selected the distinct gaps below.

| New integration case | Existing coverage and remaining gap | Failure mode to detect |
|---|---|---|
| One callsite with guarded PHI alternatives | Call contexts from distinct caller functions and local PHIs exist; no test joins two mutually exclusive values at one shared call operation. | A call input drops one source or the joined path condition, merges the two SSA sources, or forward traversal treats one definition as a consumer of the other. |
| Partial EAX result across a call boundary | EAX-to-RAX composition is covered only inside a local graph; no call-output query checks an explicit zero-extension rule versus missing partial-register semantics. | A caller's old high bytes leak through, or an unsupported partial result is reported as exact. |
| Pointer-chase dereference budget | A two-load pointer chase resolves with depth 4; no test checks the explicit depth-exhaustion result. | Budget exhaustion loops, loses the reason, or returns the final field constant without resolving its pointer chain. |
| Positive stack-pointer transit A→B→C | Direct fifth/sixth stack arguments and the negative “do not forward automatically” case exist; no test proves B can explicitly LOAD and STORE a fifth pointer into C's outgoing area. | Frame adjustment or return-address accounting maps the wrong slot, or a stored object pointer is dropped on a transit call. |
| Context search with a residual indirect caller target | DFG call-output resolution retains a known value plus residual Unknown; contextual field search is tested with complete callers but not a known caller plus an unresolved target. | The search discards proven field evidence or incorrectly reports its caller contexts as exhaustive. |

The shared-callsite test confirms the current contract precisely: the resolver returns two distinct SSA definitions, and each source definition keeps its own complete local guard in the graph. The call-input result attaches the complete disjunction of paths reaching the shared CALL to both alternatives; it does not yet expose a one-to-one source-to-branch-guard relation. Forward slices keep the source definitions separate and do not list the sibling definition as a consumer. This is a known precision limit for callers that need value-specific predicates and must not be mistaken for an exact per-alternative guard claim in Phase 3.

### Work

- [x] Implement five independently named regression tests using minimal hand-authored Low P-code fixtures where possible.
- [x] For interprocedural cases, assert exact function-qualified values, edge kinds, guards/certainty, and completeness reasons instead of only checking node presence.
- [x] Add focused telemetry checks when a case covers an instrumented operation or diagnostic boundary.
- [x] Run each new case alone and the complete Global DFG target suite; fix any failures before continuing.
- [x] Update test documentation and any golden reports deliberately after inspecting generated diffs. No new report golden was required for these five cases; existing report goldens remained unchanged and passed in the complete target run.
- [x] Commit the Phase 2 changes only after the complete Global DFG target passes. Phase 2 was committed as `15e4dfaf` before Phase 3 begins.

### Acceptance gate

Five genuinely new coverage gaps are closed, all five tests pass, and `.\build.bat global_dfg --test` passes. The Phase 2 changes are committed before Phase 3 begins.

## Phase 3 — Interprocedural Class and Structure Recovery

### Architecture and implementation

- [x] Study the current Global DFG APIs, traversal semantics, call/input/output resolution, memory facts, discriminator analysis, telemetry conventions, CMake targets, and generated-report workflow before designing the recovery layer.
- [x] Implement the class/structure recovery analyzer in its own `.cppm` module, separate from the large integration-test fixture. Keep its input/output model explicit and strongly typed. Extend service contracts only where a concrete query or evidence requirement cannot be met by existing interfaces.
- [x] Instrument meaningful recovery boundaries with OpenTelemetry spans, bounded attributes, structured outcome/failure logs, and correlation with the active operation/context. Add focused instrumentation tests for important spans, attributes, and failure diagnostics. Do not emit raw binary or full fixture payloads.
- [x] Keep the implementation and comments in English. Add module-purpose, API, type/member, helper, and test documentation comments required by repository rules. Update relevant module documentation and CMake registration.

### Source-model fixture

- [x] Add a separate large integration-test `.cppm` file containing a deterministic hand-authored Low P-code program and an independently specified source-model oracle. The analyzer must see only Low P-code and Global DFG facts; source declarations/sketches are used only as the test oracle and explanatory report material.
- [x] Define two independent tagged hierarchies. Each hierarchy has a base type with a `type` discriminator and at least two variants. Include variant-specific fields that must be separated by discriminator evidence.
- [x] Define two additional standalone classes/structures that do not have a discriminator. The fixture also includes separate Payload and Node layouts for stack-argument and recursion coverage.
- [x] Include a shared pointed-to `XXX`-like structure used by classes in both hierarchies. Give it a field at offset `0x20`, and include nested access with the shape `p->field_0x10->field_0x20`. Require aggregation to infer that separate contexts reference the same pointed-to type when their evidence agrees.
- [x] Implement methods as ordinary functions whose first argument is an instance pointer. Include field reads and writes, pointer-field reads, and address-derived memory accesses.
- [x] Include guarded interprocedural contexts: functions Y and Z call shared function X with the same receiver shape but distinct path guards (`type == 1` for one variant and `type == 2` for another). Assert that X's evidence is attributed to both variants and that the enclosing base/entity type is concluded only during final aggregation.
- [x] Include transitive parameter and return flows modeled after `TransitRegisterAcrossThreeFunctions.md` and `TransitiveRaxReturnAcrossThreeFunctions.md`. Assert traversals cross each relay and preserve provenance/completeness accurately.
- [x] Include at least one five-argument function where the fifth argument is a pointer to a class instance, is passed via the configured ABI stack slot, and is dereferenced to produce field evidence. Assert its caller STORE, callee stack LOAD, recovered instance type, and traversal route.
- [x] Include an implicit recursive call cycle with a terminating condition. Assert that analysis terminates within explicit budgets, reports any conservative widening/partial result, and does not merge incompatible call contexts.
- [x] Include an indexed array access represented by `field_offset + i1 * s1` (a one-dimensional array is sufficient). Assert recovered base offset, index source, and element stride separately; do not infer an array from a lone unexplained displacement.

### Evidence aggregation and output

- [x] Aggregate field evidence from reads and writes through pointer-derived addresses. Retain evidence kind, access width, field offset, pointer chain, function/call context, guard, confidence/completeness, and source graph/value references.
- [x] Use discriminator evidence to keep variant-specific fields separate inside each hierarchy. Aggregate fields shared by variants into their base type only when the oracle and evidence support that conclusion. Keep the two hierarchies distinct unless there is explicit common-type evidence; merge the shared `XXX` target only when pointer-field evidence proves a common target shape.
- [x] Keep untagged class recovery independent of discriminator inference and explain its evidence confidence.
- [x] Compare the recovered result against the source-model oracle field by field. Define exact expected offsets, widths, pointer targets, array stride, discriminator cases, and shared fields. Report missing fields, spurious fields, wrong variant attribution, incorrect merges, and unsupported inferences. Set a high-accuracy acceptance threshold before interpreting results and require all critical layout/type assertions to pass.
- [x] Generate two deterministic golden Markdown reports from the integration test:
  1. The existing `global_dfg_report_generator.cppm` report, covering local CFG/DFG, operations, calls, memory, and selected traversals for the fixture functions.
  2. A new class-recovery report, showing the oracle model, recovered hierarchy diagrams, field layout tables, read/write evidence, nested pointer chains, discriminator contexts, array formula/stride, transit and recursion paths, uncertainty, and an oracle-versus-recovered comparison.
- [x] Keep the traversal section at the end of traversal-focused reports. Use Mermaid diagrams for call/data paths and class relationships; validate generated Markdown fences and Mermaid syntax, and visually inspect rendered output when a parser/preview tool is available.
- [x] Keep generated output deterministic and compare complete report text to checked-in goldens. Inspect every diff before updating baselines.
- [x] Run focused analyzer/integration/telemetry tests and the complete Global DFG target suite. Fix failures and improve evidence modeling until the source classes are reconstructed with high accuracy, not merely until the report looks plausible.
- [x] Commit Phase 3 after its tests, oracle comparison, telemetry assertions, documentation, and both golden reports pass review.

### Acceptance gate

The separate recovery module reconstructs the fixture's two tagged hierarchies, two untagged classes, shared nested `XXX` structure, discriminated field groups, fifth stack argument, transitive call flows, bounded recursion behavior, and indexed array stride at the predeclared high-accuracy threshold. The two generated reports match their checked-in goldens, relevant telemetry is asserted, and the full Global DFG suite passes.

## Completion Record

- Goal status: complete; all three phase gates passed and all phase commits are present.
- Phase 1 test gate: passed, 98/98 tests.
- Phase 1 commit: `982c744f` (`fix(global-dfg): correct transit slice completeness`).
- Phase 2 test gate: passed; all five new cases pass individually and the complete Global DFG target passes.
- Phase 2 commit: `15e4dfaf` (`test(global-dfg): cover boundary resolution cases`).
- Phase 3 pre-commit gate: passed; the final full target run passed 104/104 cases and the class oracle matched 18/18 ranges with zero extra ranges.
- Phase 3 commit: `feat(global-dfg): recover class layouts from graph evidence`.
- Final suite result and oracle accuracy: 104/104 tests; 18/18 oracle ranges (100%); zero extra recovered ranges; 59 Mermaid diagrams parsed successfully.
