# MIG-02 - Partial legacy function import and resume

## 1. Scenario and contract

A current legacy function snapshot references a decoded instruction whose listing bytes are absent at the first migration attempt. The importer must record a partial manifest without inventing decode evidence, expose no candidate, avoid appending another manifest on an unchanged reopen, and resume atomically when a later listing event supplies exact bytes.

## 2. Inputs

| Source event | State |
|---|---|
| FunctionStateChanged at `ram:0x2200` | Body `[0x2200, 0x2201]`, name `resumed_name`, start `0x2200` |
| First import | Listing bytes missing; one explicit skip |
| Repair event | Listing bytes `48 83` at `ram:0x2200` |

No decoder, ABI, source prototype, or type declaration is seeded.

## 3. Snapshot ledger

| Step | Event head | Status | Candidate count |
|---|---:|---|---:|
| Legacy source before import | 1 | Function row lacks byte evidence | 0 |
| First open | 2 | Partial manifest; one skipped entity | 0 |
| Unchanged reopen | 2 | No event appended; partial state retained | 0 |
| Listing repair | 3 | Exact bytes become available | 0 |
| Resumed import | 10 | Complete manifest and candidate batch | 1 |
| Stable reopen | 10 | Same candidate ID and revision | 1 |

## 4. Decoded CFG and matching High CFG

Not applicable: the supplied listing event repairs byte evidence but does not decompile the function.

## 5. DFG

Not applicable: no data-flow graph is produced.

## 6. Memory observations

Not applicable: no memory operations are present.

## 7. Conditions and occurrences

Not applicable: no control-flow conditions are inferred.

## 8. Hypotheses and support graph

| Role | ID | Payload or relation | Eligible |
|---|---|---|---|
| Current body | `hyp-sha256-v1-f85f498d1c565efd5bfaff6108f373bf` | `[0x2200, 0x2202)` with exact bytes `48 83` | yes |
| Current name | `hyp-sha256-v1-a7bbd1a197f968feaeb64b2de00394f4` | `resumed_name`, owned by current body | yes |

The first manifest records one skip. The resumed manifest maps the source entity to deterministic body/name IDs.

## 9. Type relationships

Not applicable: no type relationships are inferred.

## 10. Recovered fields, layouts, prototypes, and tags

Not applicable: only current function body/name facts are imported.

## 11. Resolution and selected outputs

The compatibility function snapshot remains owned by the legacy projection. The candidate is shadow data; no writer cut is asserted.

## 12. Query transcript

| Query | First open | Reopen after repair | Stable reopen |
|---|---|---|---|
| Body candidates at `ram:0x2200` | empty | one eligible candidate | same candidate ID |
| Exact instruction evidence | missing | `48 83` | `48 83` |

## 13. BEFORE / AFTER / DELTA

| Transition | Manifest count | Durable change |
|---|---:|---|
| Initial migration | 1 partial | One skip; no candidates |
| Unchanged reopen | 1 partial | None |
| Listing repair and resume | 2 total | Candidate/support batch and complete manifest |
| Stable reopen | 2 total | None |

## 14. Invariant and oracle results

| Invariant | Expected | Observed |
|---|---|---|
| Missing byte evidence | Never invent a candidate | One skipped source entity |
| Unchanged partial retry | No duplicate manifest | Revision unchanged |
| New source listing event | Retry current snapshot | Import resumes |
| Recovered decode evidence | Exact bytes from listing | `48 83` preserved |
| Repeated complete open | Stable body ID and revision | Unchanged |
| Manifest order | partial then complete | matches |
