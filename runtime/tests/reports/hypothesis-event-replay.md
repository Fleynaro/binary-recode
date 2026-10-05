# Event-backed hypothesis replay

## After initial event batch

### Hypothesis candidates

| Hypothesis | Kind | Subject | Required references | Eligible |
|---|---|---|---|---|
| Function | FunctionHypothesis:v1 | function:entry:0x140001000 | — | yes |
| Function CFG | FunctionCfgHypothesis:v1 | cfg:function:entry:0x140001000 | Function | yes |

### Sufficient derivation recipes

| Recipe | Conclusion | AND-premises | Eligible |
|---|---|---|---|
| CFG export | Function CFG | Function | yes |
| Discovery | Function | ∅ | yes |

## After withdrawing the CFG support tag

### Hypothesis candidates

| Hypothesis | Kind | Subject | Required references | Eligible |
|---|---|---|---|---|
| Function | FunctionHypothesis:v1 | function:entry:0x140001000 | — | yes |
| Function CFG | FunctionCfgHypothesis:v1 | cfg:function:entry:0x140001000 | Function | no |

### Sufficient derivation recipes

| Recipe | Conclusion | AND-premises | Eligible |
|---|---|---|---|
| CFG export | Function CFG | Function | no |
| Discovery | Function | ∅ | yes |

## After rejecting an invalid two-event batch

### Hypothesis candidates

| Hypothesis | Kind | Subject | Required references | Eligible |
|---|---|---|---|---|
| Function | FunctionHypothesis:v1 | function:entry:0x140001000 | — | yes |
| Function CFG | FunctionCfgHypothesis:v1 | cfg:function:entry:0x140001000 | Function | no |

### Sufficient derivation recipes

| Recipe | Conclusion | AND-premises | Eligible |
|---|---|---|---|
| CFG export | Function CFG | Function | no |
| Discovery | Function | ∅ | yes |

## After close and replay

### Hypothesis candidates

| Hypothesis | Kind | Subject | Required references | Eligible |
|---|---|---|---|---|
| Function | FunctionHypothesis:v1 | function:entry:0x140001000 | — | yes |
| Function CFG | FunctionCfgHypothesis:v1 | cfg:function:entry:0x140001000 | Function | no |

### Sufficient derivation recipes

| Recipe | Conclusion | AND-premises | Eligible |
|---|---|---|---|
| CFG export | Function CFG | Function | no |
| Discovery | Function | ∅ | yes |
