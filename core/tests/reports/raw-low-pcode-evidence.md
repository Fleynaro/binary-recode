# IR-03/F21: raw Low P-Code storage evidence before High optimization

## 1. Scenario and contract

Provider Low P-Code must remain available beside the optimized High DFG so later analysis can inspect register and call-site storage evidence. Retention does not prove that an observed register is a parameter, argument, return value, or clobber.

## 2. Inputs

- Instruction: `program:0x1000`; portable storage values use the fixture's declared address-space labels and byte widths.
- No prototype, calling convention, semantic hypothesis, or parameter name is supplied.
- Raw operations include a register read through `COPY`, a direct `CALL` target, and unknown numeric opcode 65000.

## 3. Snapshot ledger

- One deterministic DFG payload was encoded and decoded; no project event revision or live registry snapshot is involved.
- A payload without the optional `rawLowPcode` field decodes as an empty raw section for additive backward compatibility.

## 4. Decoded CFG and matching High CFG

The unchanged synthetic High CFG has two incoming routes to one merge block:

```mermaid
flowchart TD
  B0 -->|out 0 / in 0| B2
  B1 -->|out 0 / in 1| B2
```

## 5. DFG and raw provider operations

| Ordinal | Instruction | Opcode | Numeric | Family | Output | Ordered inputs |
|---:|---|---|---:|---|---|---|
| 0 | `program:0x1000` | `COPY` | 1 | `copy` | `unique+0x40:8` | `registers+0x8:8` |
| 1 | `program:0x1000` | `CALL` | 7 | `direct_call` | None | `const+0x2000:8` |
| 2 | `program:0x1000` | `UNKNOWN` | 65000 | `opaque` | None | `registers+0x10:8` |

The High DFG remains two SSA operations with six ordered use/definition edges; raw rows do not replace or mutate it.

## 6. Memory observations

No raw `LOAD` or `STORE` is present. Alias, reaching-store, and memory-version conclusions are therefore not applicable.

## 7. Conditions and occurrences

No branch or predicate appears in this raw fixture; path conditions and context binding are not inferred.

## 8. Hypotheses and support graph

The codec fixture publishes no hypothesis or derivation. In production, the DFG remains owned by the exact body and High CFG records.

## 9. SameType

Not applicable: storage overlap and raw copies do not establish type equality.

## 10. Recovered fields, layouts, prototypes, and tags

None. In particular, `registers+0x8:8` is recorded as storage only and is not promoted to a parameter or member.

## 11. Resolution and selected outputs

Not applicable: no resolver or compatibility projection is called.

## 12. Query transcript

- `rawLowPcode(offset=0, limit=2)` returned 2 of 3 rows.
- `rawLowPcode(offset=2, limit=2)` returned the final row from the same immutable payload.
- Concatenated page rows match the independently specified provider operations: PASS.

## 13. BEFORE / AFTER / DELTA

No project state changed. The graph payload gained a separate raw section; the High CFG, High DFG, candidate, and support state remain unchanged.

## 14. Invariant and oracle results

- Raw operation count: 3 (expected 3).
- Ordered raw round-trip equals independent inputs: PASS.
- Raw page concatenation equals independent inputs: PASS.
- Non-contiguous per-instruction ordinals and zero-width storage were rejected: PASS.
- Older payloads without the additive raw section decode with no raw observations: PASS.
- No result in this test labels a raw register access as a proven ABI parameter.
