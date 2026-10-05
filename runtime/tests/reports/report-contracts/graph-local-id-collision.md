# REPORT-GRAPH-LOCAL-ID - Local IDs are interpreted with graph identity

## Hypotheses

| ID | Label | Required owner | Precision | Active support |
|---|---|---|---|---|
| None | None | None | None | None |

| Recipe | Conclusion | Premise logic | Active support | Eligible |
|---|---|---|---|---|
| None | None | None | None | None |
- Recipes for the same conclusion are OR alternatives; premises in one recipe are AND requirements.

## Graphs

### DFG_A

```mermaid
flowchart TD
  N0["graph A value"]
  N0 -->|self-reference operand 0| N0
```

| Edge | Source | Destination | Role | Operand ordinal | Precision |
|---|---|---|---|---:|---|
| edge-A | v0 | v0 | self-reference | 0 | exact |

| Node | Local identity | Label |
|---|---|---|
| N0 | v0 | graph A value |

### DFG_B

```mermaid
flowchart TD
  N0["graph B value"]
  N0 -->|self-reference operand 0| N0
```

| Edge | Source | Destination | Role | Operand ordinal | Precision |
|---|---|---|---|---:|---|
| edge-B | v0 | v0 | self-reference | 0 | exact |

| Node | Local identity | Label |
|---|---|---|
| N0 | v0 | graph B value |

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
