# RES-04-mvp - Conflicting pins leave a local hole

## 1. Scenario and contract

- Rationale: An infeasible pinned component must not make unrelated supported project subjects unavailable.
- Expected: The primary function remains unresolved while the exact shared-tail pin and independent function are kept.
- Forbidden: The resolver cannot violate either hard pin or select the candidate with an unsupported proof closure.
- Architecture clauses: hypothesis identity and support separation; scoped eligibility; coherent local resolution.

## 2. Inputs

- Fixture: deterministic in-memory registry; no binary bytes or low p-code are supplied.
- Query scope: main
- Scoring policy: local-greedy-v1
- Proof-closure limit: 4096
- Recipe-attempt limit: 16384
- Requested subjects:
  - function:primary
  - function:shared-tail
  - function:independent
- Seeded hard pins:
  - function:primary -> Primary function (hyp-sha256-v1-a80a16671e253d275f57b223c02efcd4)
  - function:shared-tail -> Pinned body B (hyp-sha256-v1-693f213c3290b9e9f5e7c6920b7923bd)
- Ranking signals:
  - None
- Seeded hypotheses:
  - Independent function (hyp-sha256-v1-0cd98a12f3698dbaa611dc5ba3822756)
  - Required body A (hyp-sha256-v1-1f4b51d232ff40013d81ae25fe3ddd9e)
  - Pinned body B (hyp-sha256-v1-693f213c3290b9e9f5e7c6920b7923bd)
  - Primary function (hyp-sha256-v1-a80a16671e253d275f57b223c02efcd4)

## 3. Snapshot ledger

| Step | Logical action | Registry state | Resolution identity |
|---|---|---|---|
| BEFORE | Seed fixed candidates and supports | 4 named hypotheses; 4 named recipes | None |
| AFTER | Run read-only resolver | Same registry rows and activation tags | hyp-sha256-v1-75d34491a106b3a224a0606c5188e96d |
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
| Independent function (hyp-sha256-v1-0cd98a12f3698dbaa611dc5ba3822756) | FunctionHypothesis | function:independent | main | None | yes |
| Required body A (hyp-sha256-v1-1f4b51d232ff40013d81ae25fe3ddd9e) | FunctionHypothesis | function:shared-tail | main | None | yes |
| Pinned body B (hyp-sha256-v1-693f213c3290b9e9f5e7c6920b7923bd) | FunctionHypothesis | function:shared-tail | main | None | yes |
| Primary function (hyp-sha256-v1-a80a16671e253d275f57b223c02efcd4) | FunctionHypothesis | function:primary | main | Required body A (hyp-sha256-v1-1f4b51d232ff40013d81ae25fe3ddd9e) | yes |

| Recipe | Conclusion | Scope | AND-premises | Active tags | Grounded |
|---|---|---|---|---|---|
| body A root (drv-sha256-v1-5eecc80bd22575c7af2de18ca6713797) | Required body A (hyp-sha256-v1-1f4b51d232ff40013d81ae25fe3ddd9e) | project-wide | None | shared-body-support | yes |
| independent root (drv-sha256-v1-752e35ca0b5730838116035c8bbfab50) | Independent function (hyp-sha256-v1-0cd98a12f3698dbaa611dc5ba3822756) | project-wide | None | independent-support | yes |
| body B root (drv-sha256-v1-a5e2e848e6e645b8e5a8f33ccdbe65b9) | Pinned body B (hyp-sha256-v1-693f213c3290b9e9f5e7c6920b7923bd) | project-wide | None | pinned-body-support | yes |
| primary root (drv-sha256-v1-aeb98bfc792011b3a476ecead04e44e1) | Primary function (hyp-sha256-v1-a80a16671e253d275f57b223c02efcd4) | project-wide | None | primary-support | yes |

- Assessments and calibrated confidence: Not applicable; ranking scores are request inputs only.
- Withdrawals in this scenario: None; resolver is read-only.

## 9. Type relationships

Not applicable: this fixture has no type relationship evidence.

## 10. Recovered fields, layouts, prototypes, and tags

Not applicable: this resolver slice does not infer declarations or semantic tags.

## 11. Resolution and selected outputs

- Resolution hypothesis: hyp-sha256-v1-75d34491a106b3a224a0606c5188e96d
- Input fingerprint: hyp-sha256-v1-aa5e3525ab3b56df861d062148bd37ad
- Selected candidates: 2
- Unresolved subjects: 1

| Subject | Selected candidate | Chosen sufficient recipe |
|---|---|---|
| function:independent | Independent function (hyp-sha256-v1-0cd98a12f3698dbaa611dc5ba3822756) | independent root (drv-sha256-v1-752e35ca0b5730838116035c8bbfab50) |
| function:shared-tail | Pinned body B (hyp-sha256-v1-693f213c3290b9e9f5e7c6920b7923bd) | body B root (drv-sha256-v1-a5e2e848e6e645b8e5a8f33ccdbe65b9) |

| Hole subject | Reason | Candidates considered |
|---|---|---|
| function:primary | The hard-pinned candidate is missing, unsupported, out of scope, over the proof-closure bound, or conflicts with selected proof closure. | Primary function (hyp-sha256-v1-a80a16671e253d275f57b223c02efcd4) |

## 12. Query transcript

Not applicable: no public project or RPC query is wired to the shadow resolver.

## 13. BEFORE / AFTER / DELTA

- BEFORE: the seeded hypotheses and activation tags are visible in the support table above.
- AFTER: the resolver returns one immutable result and does not mutate registry state.
- DELTA: no candidates, recipes, or activation tags were added or withdrawn; selection exists only in the returned resolution value.

## 14. Invariant/oracle results

| Expected subject | Expected candidate |
|---|---|
| function:independent | Independent function (hyp-sha256-v1-0cd98a12f3698dbaa611dc5ba3822756) |
| function:shared-tail | Pinned body B (hyp-sha256-v1-693f213c3290b9e9f5e7c6920b7923bd) |

| Expected selected candidate | Expected recipe |
|---|---|
| Independent function (hyp-sha256-v1-0cd98a12f3698dbaa611dc5ba3822756) | independent root (drv-sha256-v1-752e35ca0b5730838116035c8bbfab50) |
| Pinned body B (hyp-sha256-v1-693f213c3290b9e9f5e7c6920b7923bd) | body B root (drv-sha256-v1-a5e2e848e6e645b8e5a8f33ccdbe65b9) |

- Expected holes: function:primary
- Tested subject count: 3.
- Selected candidate count: 2.
- Independent fixture expectation comparison: match.
