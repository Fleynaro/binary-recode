# Hypothesis support lifecycle

## Initial: both recipes are supported

### Hypothesis candidates

| Hypothesis | Kind | Subject | Required references | Eligible |
|---|---|---|---|---|
| A | ObservationHypothesis | node:A | — | yes |
| B | ObservationHypothesis | node:B | — | yes |
| C | ObservationHypothesis | node:C | — | yes |
| Field | StructFieldHypothesis | type:X/offset:0x20 | Owner | yes |
| Owner | FunctionHypothesis | function:X | — | yes |

### Sufficient derivation recipes

| Recipe | Conclusion | AND-premises | Eligible |
|---|---|---|---|
| field-from-A-AND-B | Field | A AND B | yes |
| field-from-C | Field | C | yes |
| observation-A-root | A | ∅ | yes |
| observation-B-root | B | ∅ | yes |
| observation-C-root | C | ∅ | yes |
| owner-root | Owner | ∅ | yes |

## After withdrawing A: the C recipe keeps Field eligible

### Hypothesis candidates

| Hypothesis | Kind | Subject | Required references | Eligible |
|---|---|---|---|---|
| A | ObservationHypothesis | node:A | — | no |
| B | ObservationHypothesis | node:B | — | yes |
| C | ObservationHypothesis | node:C | — | yes |
| Field | StructFieldHypothesis | type:X/offset:0x20 | Owner | yes |
| Owner | FunctionHypothesis | function:X | — | yes |

### Sufficient derivation recipes

| Recipe | Conclusion | AND-premises | Eligible |
|---|---|---|---|
| field-from-A-AND-B | Field | A AND B | no |
| field-from-C | Field | C | yes |
| observation-A-root | A | ∅ | no |
| observation-B-root | B | ∅ | yes |
| observation-C-root | C | ∅ | yes |
| owner-root | Owner | ∅ | yes |

## After withdrawing C: the A AND B recipe is incomplete

### Hypothesis candidates

| Hypothesis | Kind | Subject | Required references | Eligible |
|---|---|---|---|---|
| A | ObservationHypothesis | node:A | — | no |
| B | ObservationHypothesis | node:B | — | yes |
| C | ObservationHypothesis | node:C | — | no |
| Field | StructFieldHypothesis | type:X/offset:0x20 | Owner | no |
| Owner | FunctionHypothesis | function:X | — | yes |

### Sufficient derivation recipes

| Recipe | Conclusion | AND-premises | Eligible |
|---|---|---|---|
| field-from-A-AND-B | Field | A AND B | no |
| field-from-C | Field | C | no |
| observation-A-root | A | ∅ | no |
| observation-B-root | B | ∅ | yes |
| observation-C-root | C | ∅ | no |
| owner-root | Owner | ∅ | yes |

## After a fresh A assertion: A AND B supports Field again

### Hypothesis candidates

| Hypothesis | Kind | Subject | Required references | Eligible |
|---|---|---|---|---|
| A | ObservationHypothesis | node:A | — | yes |
| B | ObservationHypothesis | node:B | — | yes |
| C | ObservationHypothesis | node:C | — | no |
| Field | StructFieldHypothesis | type:X/offset:0x20 | Owner | yes |
| Owner | FunctionHypothesis | function:X | — | yes |

### Sufficient derivation recipes

| Recipe | Conclusion | AND-premises | Eligible |
|---|---|---|---|
| field-from-A-AND-B | Field | A AND B | yes |
| field-from-C | Field | C | no |
| observation-A-root | A | ∅ | yes |
| observation-B-root | B | ∅ | yes |
| observation-C-root | C | ∅ | no |
| owner-root | Owner | ∅ | yes |
