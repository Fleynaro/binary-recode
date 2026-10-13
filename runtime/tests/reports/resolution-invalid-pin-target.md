# RES-04-invalid-pin-target - A hard pin must identify the pinned subject

## 1. Scenario and contract

- Rationale: Stable IDs are exact candidate identities and must never become address or subject fallbacks.
- Expected: The unrelated candidate is not selected and the requested subject remains an explicit hole.
- Forbidden: The resolver cannot reinterpret a wrong-subject ID as a selection for the requested subject.
- Architecture clauses: hypothesis identity and support separation; scoped eligibility; coherent local resolution.

## 2. Inputs

- Fixture: deterministic in-memory registry; no binary bytes or low p-code are supplied.
- Query scope: main
- Scoring policy: local-greedy-v1
- Proof-closure limit: 4096
- Recipe-attempt limit: 16384
- Requested subjects:
  - function:requested
- Seeded hard pins:
  - function:requested -> Unrelated function (hyp-sha256-v1-e4740d83f211732ddeb5faaee2a3ce7b)
- Ranking signals:
  - None
- Seeded hypotheses:
  - Unrelated function (hyp-sha256-v1-e4740d83f211732ddeb5faaee2a3ce7b)

## 3. Snapshot ledger

| Step | Logical action | Registry state | Resolution identity |
|---|---|---|---|
| BEFORE | Seed fixed candidates and supports | 1 named hypotheses; 1 named recipes | None |
| AFTER | Run read-only resolver | Same registry rows and activation tags | hyp-sha256-v1-0c93ee3c370b62c41ac53a1f98035ae4 |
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
| Unrelated function (hyp-sha256-v1-e4740d83f211732ddeb5faaee2a3ce7b) | FunctionHypothesis | function:unrelated | main | None | yes |

| Recipe | Conclusion | Scope | AND-premises | Active tags | Grounded |
|---|---|---|---|---|---|
| Unrelated function root (drv-sha256-v1-04c624f8b2564d6ec8c3431302340f23) | Unrelated function (hyp-sha256-v1-e4740d83f211732ddeb5faaee2a3ce7b) | project-wide | None | unrelated-support | yes |

- Assessments and calibrated confidence: Not applicable; ranking scores are request inputs only.
- Withdrawals in this scenario: None; resolver is read-only.

## 9. Type relationships

Not applicable: this fixture has no type relationship evidence.

## 10. Recovered fields, layouts, prototypes, and tags

Not applicable: this resolver slice does not infer declarations or semantic tags.

## 11. Resolution and selected outputs

- Resolution hypothesis: hyp-sha256-v1-0c93ee3c370b62c41ac53a1f98035ae4
- Input fingerprint: hyp-sha256-v1-b463534f02b31c903d1d4f5b528d1b3b
- Selected candidates: 0
- Unresolved subjects: 1

| Subject | Selected candidate | Chosen sufficient recipe |
|---|---|---|

| Hole subject | Reason | Candidates considered |
|---|---|---|
| function:requested | The hard pin does not identify a registered candidate for this subject. | None |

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

- Expected holes: function:requested
- Tested subject count: 1.
- Selected candidate count: 0.
- Independent fixture expectation comparison: match.
