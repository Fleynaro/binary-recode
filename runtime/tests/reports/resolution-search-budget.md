# RES-09-bounded-search - Recipe search limit preserves an explicit unresolved result

## 1. Scenario and contract

- Rationale: Alternative proof search must have a request-wide bound independent of proof depth.
- Expected: The target remains unselected and is reported as a hole when its dependency recipe exceeds the budget.
- Forbidden: The resolver cannot publish the target with an incomplete proof closure.
- Architecture clauses: hypothesis identity and support separation; scoped eligibility; coherent local resolution.

## 2. Inputs

- Fixture: deterministic in-memory registry; no binary bytes or low p-code are supplied.
- Query scope: project-wide
- Scoring policy: local-greedy-v1
- Proof-closure limit: 4096
- Recipe-attempt limit: 1
- Requested subjects:
  - a:function:target
- Seeded hard pins:
  - None
- Ranking signals:
  - None
- Seeded hypotheses:
  - Required dependency (hyp-sha256-v1-7b3425e6ce23c2b2d6f6b83190fd96ed)
  - Target candidate (hyp-sha256-v1-8832c948b17bd4101f7646f66f9d37d3)

## 3. Snapshot ledger

| Step | Logical action | Registry state | Resolution identity |
|---|---|---|---|
| BEFORE | Seed fixed candidates and supports | 2 named hypotheses; 2 named recipes | None |
| AFTER | Run read-only resolver | Same registry rows and activation tags | hyp-sha256-v1-ccd0ff6c705db30631bc16036e48c1c3 |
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
| Required dependency (hyp-sha256-v1-7b3425e6ce23c2b2d6f6b83190fd96ed) | FunctionHypothesis | z:function:dependency | project-wide | None | yes |
| Target candidate (hyp-sha256-v1-8832c948b17bd4101f7646f66f9d37d3) | CallTargetHypothesis | a:function:target | project-wide | None | yes |

| Recipe | Conclusion | Scope | AND-premises | Active tags | Grounded |
|---|---|---|---|---|---|
| Dependency root (drv-sha256-v1-333f9c8390da21e8637234fdbdb2d6be) | Required dependency (hyp-sha256-v1-7b3425e6ce23c2b2d6f6b83190fd96ed) | project-wide | None | dependency-root-tag | yes |
| Target recipe (drv-sha256-v1-bf12d60a1f81ab4ecc509b6ccd1726c8) | Target candidate (hyp-sha256-v1-8832c948b17bd4101f7646f66f9d37d3) | project-wide | Required dependency (hyp-sha256-v1-7b3425e6ce23c2b2d6f6b83190fd96ed) | target-support-tag | yes |

- Assessments and calibrated confidence: Not applicable; ranking scores are request inputs only.
- Withdrawals in this scenario: None; resolver is read-only.

## 9. Type relationships

Not applicable: this fixture has no type relationship evidence.

## 10. Recovered fields, layouts, prototypes, and tags

Not applicable: this resolver slice does not infer declarations or semantic tags.

## 11. Resolution and selected outputs

- Resolution hypothesis: hyp-sha256-v1-ccd0ff6c705db30631bc16036e48c1c3
- Input fingerprint: hyp-sha256-v1-f5e973a0510aa4b4227b448b78e7325f
- Selected candidates: 0
- Unresolved subjects: 1

| Subject | Selected candidate | Chosen sufficient recipe |
|---|---|---|

| Hole subject | Reason | Candidates considered |
|---|---|---|
| a:function:target | Recipe search reached its configured attempt limit before a coherent proof closure was found. | Target candidate (hyp-sha256-v1-8832c948b17bd4101f7646f66f9d37d3) |

## 12. Query transcript

Not applicable: no public project or RPC query is wired to the shadow resolver.

## 13. BEFORE / AFTER / DELTA

- BEFORE: the seeded hypotheses and activation tags are visible in the support table above.
- AFTER: the resolver returns one immutable result and does not mutate registry state.
- DELTA: no candidates, recipes, or activation tags were added or withdrawn; selection exists only in the returned resolution value.

## 14. Invariant/oracle results

| Expected subject | Expected candidate |
|---|---|

| Expected selected candidate | Expected recipe |
|---|---|

- Expected holes: a:function:target
- Tested subject count: 1.
- Selected candidate count: 0.
- Independent fixture expectation comparison: match.
