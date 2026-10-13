# MIG-01 / MIG-02 - Legacy current-function migration

## 1. Scenario and contract

A legacy function entity has three committed snapshots: an initial short body, a widened body, and a rename, each with a distinct signature. The shadow importer must materialize exactly the latest body/name/prototype interpretation, retain exact instruction bytes and ABI assignments, and replay deterministically. Historical snapshots remain history and do not become simultaneous alternatives. This test does not perform the per-kind authority cut.

## 2. Inputs

| Source sequence | Legacy event | Body end | Name / return type | Parameter type |
|---:|---|---:|---|---|
| 1-2 | ListingStateChanged | N/A | N/A | N/A |
| 3-4 | TypeStateChanged | N/A | legacy-return-3 descriptor | legacy-argument-3 descriptor |
| 5 | FunctionStateChanged | 0x1001 | old_name / legacy-return-1 | legacy-argument-1 |
| 6 | FunctionStateChanged | 0x1005 | old_name / legacy-return-2 | legacy-argument-2 |
| 7 | FunctionStateChanged | 0x1005 | latest_name / legacy-return-3 | legacy-argument-3 |

Artifact identity uses the fixed fixture digest; code space is `ram`. Exact seeded bytes are `55 48` at `0x1000` and `89 e5` at `0x1004`. The importer selects only descriptors named by the current function snapshot and records exact type-hypothesis references in its prototype.

## 3. Snapshot ledger

| Step | Event head | State | Identity |
|---|---:|---|---|
| Seeded legacy history | 7 | Three function revisions; two listing rows | `legacy-function-001` |
| Shadow import | 23 | Candidate events and manifest committed | Body `hyp-sha256-v1-ae7bb481ae21f6f2483a396bcdea8e53` |
| Reopened project | 23 | Same IDs; no new event | Body `hyp-sha256-v1-ae7bb481ae21f6f2483a396bcdea8e53` |

## 4. Decoded CFG and matching High CFG

Not applicable: migration preserves existing listing bytes and does not run a decompiler.

## 5. DFG

Not applicable: no data-flow graph is produced.

## 6. Memory observations

Not applicable: the fixture has no memory operations.

## 7. Conditions and occurrences

Not applicable: no branch or value conditions are inferred.

## 8. Hypotheses and support graph

| Role | ID | Payload or relation | Eligible |
|---|---|---|---|
| Current body | `hyp-sha256-v1-ae7bb481ae21f6f2483a396bcdea8e53` | `[0x1000, 0x1006)`; exact starts and bytes retained | yes |
| Current name | `hyp-sha256-v1-45f425149bb658c4edc8f0a8b2a49cab` | `latest_name`, owned by current body | yes |
| Current prototype | `hyp-sha256-v1-af18a6dcb3a6133058cf430521156545` | Return/parameter IDs, comments, flags, convention, and storage from revision 3; owned by current body | yes |
| Return type | `hyp-sha256-v1-912c4b7cc4bcdd45a1128033f31a072a` | Complete current signed integer descriptor | yes |
| Parameter type | `hyp-sha256-v1-a65ca572bacd25a3517a264e061bdb8d` | Complete current signed integer descriptor | yes |

The manifest records one function mapping, two direct type mappings, zero skipped or unresolved references, and `shadow` body/name/prototype/type authorities.

## 9. Type relationships

Not applicable: exact current descriptors are imported without deriving cross-source type relationships.

## 10. Recovered fields, layouts, prototypes, and tags

One current prototype is preserved as a body-owned hypothesis with exact ordered parameters, ABI storage, and mandatory direct return/parameter type references. Recursive type-graph linking, prototype resolution, fields, layouts, and tags remain pending.

## 11. Resolution and selected outputs

The legacy compatibility query still returns `latest_name`. Candidate data is shadow-only; no hypothesis-backed compatibility resolver or writer cut is asserted.

## 12. Query transcript

| Query | Result |
|---|---|
| Exact-entry body candidates at `ram:0x1000` | 1 eligible candidate |
| Candidate-owned names | 1 eligible name: `latest_name` |
| Prototype subject candidates | 1 eligible revision-3 prototype |
| Direct referenced types | 2 eligible descriptor hypotheses |
| Prototype ABI storage | return register +0x23, argument register +0x1 |
| Candidate evidence | Two exact instruction byte sequences |

## 13. BEFORE / AFTER / DELTA

| State | Body candidates | Names | Prototypes | DataTypes | Manifest |
|---|---:|---|---|---|---|
| Before import | 0 | 0 | 0 | 0 | absent |
| After import | 1 | latest_name | revision 3 | 2 current descriptors | complete, three mappings |
| After reopen | 1, same ID | latest_name, same ID | same revision-3 ID | unchanged; revision stable |

Historical body/name/prototype snapshots were not imported as alternatives.

## 14. Invariant and oracle results

| Invariant | Expected | Observed |
|---|---|---|
| Current body interpretation count | 1 | 1 |
| Body-end convention | half-open `0x1006` | half-open `0x1006` |
| Exact decode evidence | both listing byte sequences | both preserved |
| Prototype payload | all revision-3 signature fields | exact |
| Mandatory prototype closure | body plus both current type IDs | exact |
| Manifest mapping | source entity and two type IDs to current hypotheses | exact IDs match |
| Replay identity and revision | unchanged | unchanged |
| Historical alternatives | none imported | none present |
