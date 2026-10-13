# RES-02-mvp - Candidate remains supported through a compatible recipe

## 1. Scenario and contract

- Rationale: One conclusion can have several sufficient routes, but the selected route must satisfy exact dependency pins.
- Expected: The call target is justified through parameter B and the selected closure includes that exact parameter.
- Forbidden: The target cannot silently cite the route through incompatible parameter A.
- Architecture clauses: hypothesis identity and support separation; scoped eligibility; coherent local resolution.

## 2. Inputs

- Fixture: deterministic in-memory registry; no binary bytes or low p-code are supplied.
- Query scope: main
- Scoring policy: local-greedy-v1
- Proof-closure limit: 4096
- Recipe-attempt limit: 16384
- Requested subjects:
  - call:caller/0x1000/target
  - function:callee/parameter:0
- Seeded hard pins:
  - function:callee/parameter:0 -> Pinned parameter B (hyp-sha256-v1-04fb2e680373a365441d48e5a56902fc)
- Ranking signals:
  - None
- Seeded hypotheses:
  - Pinned parameter B (hyp-sha256-v1-04fb2e680373a365441d48e5a56902fc)
  - Call target (hyp-sha256-v1-09eea9ca023cf9b00ca06f2ae3c760b7)
  - Parameter A (hyp-sha256-v1-4ee1b65f0400c3dbae91610ac8ffd8e2)

## 3. Snapshot ledger

| Step | Logical action | Registry state | Resolution identity |
|---|---|---|---|
| BEFORE | Seed fixed candidates and supports | 3 named hypotheses; 4 named recipes | None |
| AFTER | Run read-only resolver | Same registry rows and activation tags | hyp-sha256-v1-a5e693c452fd87081bc4244358baf5b1 |
- Durable event history and project revisions: Not applicable; this resolver is still a process-local shadow.

## 4. Decoded CFG and matching High CFG

Not applicable: the fixture tests registry resolution without binary or p-code inputs.

## 5. DFG

Not applicable: no native decompiler graph is created in this resolver-only slice.

## 6. Memory observations

Not applicable: the fixture contains no memory operations.

## 7. Conditions and occurrences

Not applicable: the fixture has no path conditions or call contexts.

## 8. Hypotheses and support graph

Legend: required references are mandatory owners; each recipe is an AND-clause; recipes for one conclusion are OR alternatives.

| Candidate | Kind | Subject | Scope | Required references | Grounded |
|---|---|---|---|---|---|
| Pinned parameter B (hyp-sha256-v1-04fb2e680373a365441d48e5a56902fc) | ParameterHypothesis | function:callee/parameter:0 | main | None | yes |
| Call target (hyp-sha256-v1-09eea9ca023cf9b00ca06f2ae3c760b7) | CallTargetHypothesis | call:caller/0x1000/target | main | None | yes |
| Parameter A (hyp-sha256-v1-4ee1b65f0400c3dbae91610ac8ffd8e2) | ParameterHypothesis | function:callee/parameter:0 | main | None | yes |

| Recipe | Conclusion | Scope | AND-premises | Active tags | Grounded |
|---|---|---|---|---|---|
| target from B (drv-sha256-v1-25e850c77ede6771786f96bf4fcb0bf8) | Call target (hyp-sha256-v1-09eea9ca023cf9b00ca06f2ae3c760b7) | main | Pinned parameter B (hyp-sha256-v1-04fb2e680373a365441d48e5a56902fc) | call-support-B | yes |
| target from A (drv-sha256-v1-48b41e2a14e22a83b751b9ef1a34d08c) | Call target (hyp-sha256-v1-09eea9ca023cf9b00ca06f2ae3c760b7) | main | Parameter A (hyp-sha256-v1-4ee1b65f0400c3dbae91610ac8ffd8e2) | call-support-A | yes |
| parameter A root (drv-sha256-v1-9c9124c0a8783292bb8f0d12b05fcb58) | Parameter A (hyp-sha256-v1-4ee1b65f0400c3dbae91610ac8ffd8e2) | project-wide | None | abi-support-A | yes |
| parameter B root (drv-sha256-v1-da3bf76e1284efe5cb6939f712df08a8) | Pinned parameter B (hyp-sha256-v1-04fb2e680373a365441d48e5a56902fc) | project-wide | None | abi-support-B | yes |

- Assessments and calibrated confidence: Not applicable; ranking scores are request inputs only.
- Withdrawals in this scenario: None; resolver is read-only.

## 9. Type relationships

Not applicable: this fixture has no type relationship evidence.

## 10. Recovered fields, layouts, prototypes, and tags

Not applicable: this resolver slice does not infer declarations or semantic tags.

## 11. Resolution and selected outputs

- Resolution hypothesis: hyp-sha256-v1-a5e693c452fd87081bc4244358baf5b1
- Input fingerprint: hyp-sha256-v1-6f6c93d247cb3884026be79612dc49f9
- Selected candidates: 2
- Unresolved subjects: 0

| Subject | Selected candidate | Chosen sufficient recipe |
|---|---|---|
| call:caller/0x1000/target | Call target (hyp-sha256-v1-09eea9ca023cf9b00ca06f2ae3c760b7) | target from B (drv-sha256-v1-25e850c77ede6771786f96bf4fcb0bf8) |
| function:callee/parameter:0 | Pinned parameter B (hyp-sha256-v1-04fb2e680373a365441d48e5a56902fc) | parameter B root (drv-sha256-v1-da3bf76e1284efe5cb6939f712df08a8) |

| Hole subject | Reason | Candidates considered |
|---|---|---|

## 12. Query transcript

Not applicable: no public project or RPC query is wired to the shadow resolver.

## 13. BEFORE / AFTER / DELTA

- BEFORE: the seeded hypotheses and activation tags are visible in the support table above.
- AFTER: the resolver returns one immutable result and does not mutate registry state.
- DELTA: no candidates, recipes, or activation tags were added or withdrawn; selection exists only in the returned resolution value.

## 14. Invariant/oracle results

| Expected subject | Expected candidate |
|---|---|
| call:caller/0x1000/target | Call target (hyp-sha256-v1-09eea9ca023cf9b00ca06f2ae3c760b7) |
| function:callee/parameter:0 | Pinned parameter B (hyp-sha256-v1-04fb2e680373a365441d48e5a56902fc) |

| Expected selected candidate | Expected recipe |
|---|---|
| Pinned parameter B (hyp-sha256-v1-04fb2e680373a365441d48e5a56902fc) | parameter B root (drv-sha256-v1-da3bf76e1284efe5cb6939f712df08a8) |
| Call target (hyp-sha256-v1-09eea9ca023cf9b00ca06f2ae3c760b7) | target from B (drv-sha256-v1-25e850c77ede6771786f96bf4fcb0bf8) |

- Expected holes: None
- Tested subject count: 2.
- Selected candidate count: 2.
- Independent fixture expectation comparison: match.
