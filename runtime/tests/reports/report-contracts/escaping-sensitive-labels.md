# REPORT-ESCAPING - Markup-sensitive evidence remains literal

## Hypotheses

| ID | Label | Required owner | Precision | Active support |
|---|---|---|---|---|
| None | None | None | None | None |

| Recipe | Conclusion | Premise logic | Active support | Eligible |
|---|---|---|---|---|
| None | None | None | None | None |
- Recipes for the same conclusion are OR alternatives; premises in one recipe are AND requirements.

## Graphs

### DFG_SAFE

```mermaid
flowchart TD
  N0["value &quot;left&#124;right&quot; &lt;script&gt;&amp; 'tag' `tick`"]
  N1["result"]
  N0 -->|data&#124;flow operand 0| N1
```

| Edge | Source | Destination | Role | Operand ordinal | Precision |
|---|---|---|---|---:|---|
| edge\|0 | v0 | v1 | data\|flow | 0 | exact |

| Node | Local identity | Label |
|---|---|---|
| N0 | v0 | value &quot;left\|right&quot; &lt;script&gt;&amp; &#39;tag&#39; &#96;tick&#96; |
| N1 | v1 | result |

## Conditions

| ID | Expression | Knowledge state |
|---|---|---|
| None | None | None |

## Diagnostics

| Code | Complete message |
|---|---|
| DIAG\|HTML | quote &quot; pipe \| tag &lt;danger&gt; &amp; apostrophe &#39; |

## BEFORE / AFTER / DELTA

None
