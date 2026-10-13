# RES-08-mvp - Out-of-scope support stays unknown

## 1. Scenario and contract

- Rationale: Scope is part of semantic applicability and cannot be erased by successful support in another context.
- Expected: The main-scope query selects nothing and reports the debug-only candidate as a hole.
- Forbidden: Debug evidence cannot be promoted into an unconditional or main-scope function interpretation.
- Architecture clauses: hypothesis identity and support separation; scoped eligibility; coherent local resolution.

## 2. Inputs

- Fixture: deterministic in-memory registry; no binary bytes or low p-code are supplied.
- Query scope: main
- Scoring policy: local-greedy-v1
- Proof-closure limit: 4096
- Recipe-attempt limit: 16384
- Requested subjects:
  - function:conditional
- Seeded hard pins:
  - None
- Ranking signals:
  - None
- Seeded hypotheses:
  - Debug-only body (hyp-sha256-v1-1e8db81efee00c6729c95a4cd56fbb19)

## 3. Snapshot ledger

| Step | Logical action | Registry state | Resolution identity |
|---|---|---|---|
| BEFORE | Seed fixed candidates and supports | 1 named hypotheses; 1 named recipes | None |
| AFTER | Run read-only resolver | Same registry rows and activation tags | hyp-sha256-v1-08ed23a77cb4ed9a1f5351a0806393cd |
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
| Debug-only body (hyp-sha256-v1-1e8db81efee00c6729c95a4cd56fbb19) | FunctionHypothesis | function:conditional | debug | None | yes |

| Recipe | Conclusion | Scope | AND-premises | Active tags | Grounded |
|---|---|---|---|---|---|
| Debug discovery (drv-sha256-v1-5f0b77c552885b03298c427065a66e9b) | Debug-only body (hyp-sha256-v1-1e8db81efee00c6729c95a4cd56fbb19) | debug | None | debug-discovery-activation | yes |

- Assessments and calibrated confidence: Not applicable; ranking scores are request inputs only.
- Withdrawals in this scenario: None; resolver is read-only.

## 9. Type relationships

Not applicable: this fixture has no type relationship evidence.

## 10. Recovered fields, layouts, prototypes, and tags

Not applicable: this resolver slice does not infer declarations or semantic tags.

## 11. Resolution and selected outputs

- Resolution hypothesis: hyp-sha256-v1-08ed23a77cb4ed9a1f5351a0806393cd
- Input fingerprint: hyp-sha256-v1-237c74c9c4c0f661d6cd324d2f8c8391
- Selected candidates: 0
- Unresolved subjects: 1

| Subject | Selected candidate | Chosen sufficient recipe |
|---|---|---|

| Hole subject | Reason | Candidates considered |
|---|---|---|
| function:conditional | No supported candidate has a coherent in-scope proof closure. | Debug-only body (hyp-sha256-v1-1e8db81efee00c6729c95a4cd56fbb19) |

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

- Expected holes: function:conditional
- Tested subject count: 1.
- Selected candidate count: 0.
- Independent fixture expectation comparison: match.
