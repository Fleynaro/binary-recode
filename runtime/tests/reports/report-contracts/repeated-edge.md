# REPORT-REPEATED-EDGE - Repeated operands remain separate graph edges

## Hypotheses

| ID | Label | Required owner | Precision | Active support |
|---|---|---|---|---|
| None | None | None | None | None |

| Recipe | Conclusion | Premise logic | Active support | Eligible |
|---|---|---|---|---|
| None | None | None | None | None |
- Recipes for the same conclusion are OR alternatives; premises in one recipe are AND requirements.

## Graphs

### DFG_REPEAT

```mermaid
flowchart TD
  N0["same value"]
  N1["phi result"]
  N0 -->|phi-input operand 0| N1
  N0 -->|phi-input operand 1| N1
```

| Edge | Source | Destination | Role | Operand ordinal | Precision |
|---|---|---|---|---:|---|
| edge-0 | v0 | v1 | phi-input | 0 | exact |
| edge-1 | v0 | v1 | phi-input | 1 | exact |

| Node | Local identity | Label |
|---|---|---|
| N0 | v0 | same value |
| N1 | v1 | phi result |

## Conditions

| ID | Expression | Knowledge state |
|---|---|---|
| None | None | None |

## Diagnostics

| Code | Complete message |
|---|---|
| None | None |

## BEFORE / AFTER / DELTA

None
