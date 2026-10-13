# RES-06-unrelated-score - Unrelated ranking does not change a requested resolution

## 1. Scenario and contract

- Rationale: Resolution identity should depend only on requested candidate partitions and proof routes.
- Expected: The same requested candidate remains selected after another subject and its score are introduced.
- Forbidden: An unrelated signal must not churn the read-set fingerprint or content-derived result identity.
- Architecture clauses: hypothesis identity and support separation; scoped eligibility; coherent local resolution.

## 2. Inputs

- Fixture: deterministic in-memory registry; no binary bytes or low p-code are supplied.
- Query scope: project-wide
- Scoring policy: local-greedy-v1
- Proof-closure limit: 4096
- Recipe-attempt limit: 16384
- Requested subjects:
  - function:requested-ranking
- Seeded hard pins:
  - None
- Ranking signals:
  - Requested candidate (hyp-sha256-v1-23720f9c3f5ed2124a83c7cfc68ec836) -> 4
  - Outside candidate (hyp-sha256-v1-6cc1472c92c6c155b7cfe1352d376842) -> 1000000
- Seeded hypotheses:
  - Requested candidate (hyp-sha256-v1-23720f9c3f5ed2124a83c7cfc68ec836)
  - Outside candidate (hyp-sha256-v1-6cc1472c92c6c155b7cfe1352d376842)
  - Requested alternative (hyp-sha256-v1-d0bf7d158ac164d37749da0ee56740ae)

## 3. Snapshot ledger

| Step | Logical action | Registry state | Resolution identity |
|---|---|---|---|
| BEFORE | Seed fixed candidates and supports | 3 named hypotheses; 3 named recipes | None |
| AFTER | Run read-only resolver | Same registry rows and activation tags | hyp-sha256-v1-57056bc965398133602c7aca5fb7f3f6 |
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
| Requested candidate (hyp-sha256-v1-23720f9c3f5ed2124a83c7cfc68ec836) | FunctionHypothesis | function:requested-ranking | project-wide | None | yes |
| Outside candidate (hyp-sha256-v1-6cc1472c92c6c155b7cfe1352d376842) | FunctionHypothesis | function:outside-ranking | project-wide | None | yes |
| Requested alternative (hyp-sha256-v1-d0bf7d158ac164d37749da0ee56740ae) | FunctionHypothesis | function:requested-ranking | project-wide | None | yes |

| Recipe | Conclusion | Scope | AND-premises | Active tags | Grounded |
|---|---|---|---|---|---|
| Requested support (drv-sha256-v1-5a8276f33957d86ada7088fc9278b701) | Requested candidate (hyp-sha256-v1-23720f9c3f5ed2124a83c7cfc68ec836) | project-wide | None | requested-primary-support | yes |
| Outside support (drv-sha256-v1-c63ec995a78e5cdcea50f53b7ccdbfa5) | Outside candidate (hyp-sha256-v1-6cc1472c92c6c155b7cfe1352d376842) | project-wide | None | outside-support | yes |
| Alternative support (drv-sha256-v1-f6b2cd11e3539bad2384634d86718292) | Requested alternative (hyp-sha256-v1-d0bf7d158ac164d37749da0ee56740ae) | project-wide | None | requested-alternative-support | yes |

- Assessments and calibrated confidence: Not applicable; ranking scores are request inputs only.
- Withdrawals in this scenario: None; resolver is read-only.

## 9. Type relationships

Not applicable: this fixture has no type relationship evidence.

## 10. Recovered fields, layouts, prototypes, and tags

Not applicable: this resolver slice does not infer declarations or semantic tags.

## 11. Resolution and selected outputs

- Resolution hypothesis: hyp-sha256-v1-57056bc965398133602c7aca5fb7f3f6
- Input fingerprint: hyp-sha256-v1-591eb55894c1a98d6ff6073c5bf16917
- Identical repeated query: same identity
- Selected candidates: 1
- Unresolved subjects: 0

| Subject | Selected candidate | Chosen sufficient recipe |
|---|---|---|
| function:requested-ranking | Requested candidate (hyp-sha256-v1-23720f9c3f5ed2124a83c7cfc68ec836) | Requested support (drv-sha256-v1-5a8276f33957d86ada7088fc9278b701) |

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
| function:requested-ranking | Requested candidate (hyp-sha256-v1-23720f9c3f5ed2124a83c7cfc68ec836) |

| Expected selected candidate | Expected recipe |
|---|---|
| Requested candidate (hyp-sha256-v1-23720f9c3f5ed2124a83c7cfc68ec836) | Requested support (drv-sha256-v1-5a8276f33957d86ada7088fc9278b701) |

- Expected holes: None
- Tested subject count: 1.
- Selected candidate count: 1.
- Independent fixture expectation comparison: match.
