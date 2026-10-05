# MIG-02 - Source-order-independent current-state migration

## 1. Scenario and contract

Two independent project histories contain the same current functions, listings, and referenced type descriptors, but their eight source events are appended in opposite orders. The current-state importer must sort by stable semantic identity so the complete migration event sequence, manifest mapping, and candidate query output are identical.

## 2. Source orders

| Fixture | Seed order | Source events |
|---|---|---:|
| Forward | Types, listings, then functions | 8 |
| Reverse | Functions, listings, then types | 8 |

## 3. Migration trace comparison

| Check | Result |
|---|---|
| Migration envelopes including the manifest | 31 |
| Manifest count per project | 1 |
| Candidate bodies | 2 |
| Candidate-owned names | 2 |
| Exact forward/reverse trace equality | pass |
| Length-framed trace SHA-256 | `c1e7b240227531393f66b77018b58309161d5551b4ed91d72ca3dc52a1f22796` |

## 4. Decoded CFG and matching High CFG

Not applicable: source event order is permuted without running a decompiler.

## 5. DFG

Not applicable: no graph export is produced.

## 6. Memory observations

Not applicable: no memory observations are seeded or inferred.

## 7. Conditions and occurrences

Not applicable: the import fixture has no conditional evidence.

## 8. Hypotheses and support graph

| Legacy entity | Body hypothesis | Name hypothesis | Prototype hypothesis |
|---|---|---|---|
| `migration-order-first` | `hyp-sha256-v1-9d3cb73d0ed47eb8196fd321980728d1` | `hyp-sha256-v1-a3955629a69a1a923607023bcc94b445` | `hyp-sha256-v1-c687fd5832d12c67e3232092c055bd8a` |
| `migration-order-second` | `hyp-sha256-v1-8e0bf9d2a28306fb46034cc1046f2ddc` | `hyp-sha256-v1-fd893e54563d2a57b2e7654628d32332` | `hyp-sha256-v1-125cb9e377f6d20c0aa28d19400bab24` |

The two body-owned names and prototypes refer to the exact body IDs in each manifest row.

## 9. SameType

Not inferred: descriptor IDs and payloads are imported without equality claims.

## 10. Recovered fields, layouts, prototypes, and tags

Both complete source prototypes are retained. No struct fields, layout, semantic tags, or SameType relations are inferred.

## 11. Resolution and selected outputs

The candidates remain shadow data; no per-kind authority cut or selected resolver is asserted.

## 12. Query transcript

| Entry | Body hypothesis | Name hypothesis | Name |
|---|---|---|---|
| `ram:0x3000` | `hyp-sha256-v1-9d3cb73d0ed47eb8196fd321980728d1` | `hyp-sha256-v1-a3955629a69a1a923607023bcc94b445` | `first_ordered_name` |
| `ram:0x3100` | `hyp-sha256-v1-8e0bf9d2a28306fb46034cc1046f2ddc` | `hyp-sha256-v1-fd893e54563d2a57b2e7654628d32332` | `second_ordered_name` |

## 13. BEFORE / AFTER / DELTA

| Transition | Candidate state | Manifest state |
|---|---|---|
| Before migration | No hypothesis body/name/prototype candidates | Absent |
| Forward source order | Two body/name/prototype candidates | One complete mapping |
| Reverse source order | Same exact candidate IDs and payloads | Identical mapping bytes |

## 14. Invariant and oracle results

| Invariant | Expected | Observed |
|---|---|---|
| Current-only import | One interpretation per source entity | Two bodies and their current names |
| Deterministic event ordering | Same exact migration records after source permutation | Equal |
| Manifest mapping order | Stable entry/entity ordering | Equal manifest payload |
| Stable candidate IDs | Independent of source sequence order | Equal body and name IDs |
