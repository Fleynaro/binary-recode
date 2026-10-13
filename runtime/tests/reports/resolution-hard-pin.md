# RES-06-mvp - Hard pin beats a higher score

## 1. Scenario and contract

- Rationale: Selection must honor explicit intent while retaining supported competing interpretations.
- Expected: The pinned body is selected with its root support; the other body remains grounded.
- Forbidden: A ranking score alone cannot override the pin or withdraw the other body.
- Architecture clauses: hypothesis identity and support separation; scoped eligibility; coherent local resolution.

## 2. Inputs

- Fixture: deterministic in-memory registry; no binary bytes or low p-code are supplied.
- Query scope: main
- Scoring policy: local-greedy-v1
- Proof-closure limit: 4096
- Recipe-attempt limit: 16384
- Requested subjects:
  - function:player-update
- Seeded hard pins:
  - function:player-update -> Pinned body (hyp-sha256-v1-a7be8d92a1bccfe3fc678224e6c358b8)
- Ranking signals:
  - Higher score body (hyp-sha256-v1-a863375bb8e345c7ab5894f9678cde0c) -> 1000
- Seeded hypotheses:
  - Pinned body (hyp-sha256-v1-a7be8d92a1bccfe3fc678224e6c358b8)
  - Higher score body (hyp-sha256-v1-a863375bb8e345c7ab5894f9678cde0c)

## 3. Snapshot ledger

| Step | Logical action | Registry state | Resolution identity |
|---|---|---|---|
| BEFORE | Seed fixed candidates and supports | 2 named hypotheses; 2 named recipes | None |
| AFTER | Run read-only resolver | Same registry rows and activation tags | hyp-sha256-v1-670d66385f5f012a6bf90b2a111ff597 |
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
| Pinned body (hyp-sha256-v1-a7be8d92a1bccfe3fc678224e6c358b8) | FunctionHypothesis | function:player-update | main | None | yes |
| Higher score body (hyp-sha256-v1-a863375bb8e345c7ab5894f9678cde0c) | FunctionHypothesis | function:player-update | main | None | yes |

| Recipe | Conclusion | Scope | AND-premises | Active tags | Grounded |
|---|---|---|---|---|---|
| Pinned body support (drv-sha256-v1-c3d34807678d1e3ce88a178d69f362af) | Pinned body (hyp-sha256-v1-a7be8d92a1bccfe3fc678224e6c358b8) | project-wide | None | pin-candidate-support | yes |
| Higher-score body support (drv-sha256-v1-f0100045b24dd9de8339bb2b145c1668) | Higher score body (hyp-sha256-v1-a863375bb8e345c7ab5894f9678cde0c) | project-wide | None | score-candidate-support | yes |

- Assessments and calibrated confidence: Not applicable; ranking scores are request inputs only.
- Withdrawals in this scenario: None; resolver is read-only.

## 9. Type relationships

Not applicable: this fixture has no type relationship evidence.

## 10. Recovered fields, layouts, prototypes, and tags

Not applicable: this resolver slice does not infer declarations or semantic tags.

## 11. Resolution and selected outputs

- Resolution hypothesis: hyp-sha256-v1-670d66385f5f012a6bf90b2a111ff597
- Input fingerprint: hyp-sha256-v1-c838a9983f837e1135cbf8f92f763289
- Identical repeated query: same identity
- Selected candidates: 1
- Unresolved subjects: 0

| Subject | Selected candidate | Chosen sufficient recipe |
|---|---|---|
| function:player-update | Pinned body (hyp-sha256-v1-a7be8d92a1bccfe3fc678224e6c358b8) | Pinned body support (drv-sha256-v1-c3d34807678d1e3ce88a178d69f362af) |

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
| function:player-update | Pinned body (hyp-sha256-v1-a7be8d92a1bccfe3fc678224e6c358b8) |

| Expected selected candidate | Expected recipe |
|---|---|
| Pinned body (hyp-sha256-v1-a7be8d92a1bccfe3fc678224e6c358b8) | Pinned body support (drv-sha256-v1-c3d34807678d1e3ce88a178d69f362af) |

- Expected holes: None
- Tested subject count: 1.
- Selected candidate count: 1.
- Independent fixture expectation comparison: match.
