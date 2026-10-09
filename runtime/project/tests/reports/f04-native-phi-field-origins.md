# Native F04 diamond field origins

The no-PDB fixture merges two independent function-entry pointers before one four-byte LOAD at `+0x20`. Each member candidate stays on its own stable ABI-slot subject and is visible only under the exact DFG-scoped branch context. No type equality, member type, or complete layout is inferred.

## Evidence

| Observation | Result |
|---|---|
| Native MULTIEQUAL input routes | 2 candidates |
| High CFG entry block | `0` |
| Exact High-Pcode MULTIEQUAL | operation `26`, block `2`, operands 0 and 1 have captured predecessor edges |
| Merged field access | operation `16` reads from the phi output |
| Function-entry field offset | `+0x20` |
| Access width | 4 bytes |
| Exact field context | `native-entry-phi-field.v1:hyp-sha256-v1-68a8a89e433f77e647c6df52cd13ca7a` |

## Route-dependent candidates

| ABI slot | Offset | Width | Exact guard ID | Query | Recipe |
|---:|---:|---:|---|---|---|
| 0 | `+0x20` | 4 bytes | `condition-sha256-v1-fdda41c7a7793adfb125b72f545e432bafb4342f1132842bba296955606a9bb5` | visible with context | 1 independent LOAD recipe |
| 1 | `+0x20` | 4 bytes | `condition-sha256-v1-a610014ee1947db3ff8514bc17066ba11ab8de8b5e0ab39cc1a7c04dab5b54e6` | visible with context | 1 independent LOAD recipe |

## CFG and DFG route correspondence

| Phi operand | Entry branch route | Phi predecessor edge | ABI slot | Guard ID |
|---:|---|---|---:|---|
| 0 | `0->2` false CBRANCH (direct merge) | `0->2` conditional | 0 | `condition-sha256-v1-fdda41c7a7793adfb125b72f545e432bafb4342f1132842bba296955606a9bb5` |
| 1 | `0->1` true CBRANCH then 1->2 fall-through | `1->2` fall-through | 1 | `condition-sha256-v1-a610014ee1947db3ff8514bc17066ba11ab8de8b5e0ab39cc1a7c04dab5b54e6` |

## Durable outcome

Both guarded field hypotheses are eligible after graph publication and remain queryable after project reopen. The query requires the exact DFG condition context; the default query excludes both.
