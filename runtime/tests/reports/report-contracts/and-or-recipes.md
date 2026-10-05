# REPORT-AND-OR - Alternative proof recipes retain AND premises

## Hypotheses

| ID | Label | Required owner | Precision | Active support |
|---|---|---|---|---|
| H_a | Load evidence | owner:fn-A | exact | read-activation |
| H_b | Store evidence | owner:fn-A | approximate | write-activation |
| H_field | Field at offset 0x20 | owner:fn-A | bounded | field-activation |
| H_owner | Function body | None | exact | body-active |

| Recipe | Conclusion | Premise logic | Active support | Eligible |
|---|---|---|---|---|
| R_and | H_field | H_a AND H_b | and-activation | yes |
| R_or | H_field | H_owner | or-activation | yes |
- Recipes for the same conclusion are OR alternatives; premises in one recipe are AND requirements.

## Graphs

### DFG_A

```mermaid
flowchart TD
  N0["load u32"]
  N1["field result"]
  N0 -->|data operand 0| N1
```

| Edge | Source | Destination | Role | Operand ordinal | Precision |
|---|---|---|---|---:|---|
| E0 | v0 | v1 | data | 0 | exact |

| Node | Local identity | Label |
|---|---|---|
| N0 | v0 | load u32 |
| N1 | v1 | field result |

## Conditions

| ID | Expression | Knowledge state |
|---|---|---|
| None | None | None |

## Diagnostics

| Code | Complete message |
|---|---|
| None | None |

## BEFORE / AFTER / DELTA

- Step 1: BEFORE: both sufficient recipes are active.
- Step 2: AFTER: withdrawing R_and still leaves the R_or support.
- Step 3: DELTA: H_field remains eligible through one complete alternative.
