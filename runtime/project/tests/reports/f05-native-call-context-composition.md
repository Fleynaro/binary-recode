# Native F05 three-function field query

| Query result | Evidence |
|---|---|
| Native direct calls | root A -> middle -> leaf; root B -> middle -> leaf |
| Independently derived call contexts | 3 |
| SameType proof edges to the leaf | 4 |
| Retained context sequence | root-to-middle x 2; middle-to-leaf x 2 |
| Leaf field | `+0x40`, width 4, type unknown |
| Composition query exposes leaf field | yes |
| Context-scoped aggregate has exact leaf field | yes |
| Aggregate currentness replays call-context composition | yes |
| Aggregate SameType route preserves ordered relation edges | yes |
| Second caller reaches same leaf field through its own context | yes |
| Cross-caller starting-context substitution | rejected |
| Strict exact-context query exposes leaf field | no |
| Withdraw root A caller-side SameType proof | root A route removed |
| Withdrawn pinned snapshot retains root A route | yes |
| Root B route after root A withdrawal | retained |
| Shared leaf-field support after root A withdrawal | retained |
| Reopen preserves root A route withdrawal | yes |
| Reopen preserves root B route and shared field | yes |
| Withdraw leaf DFG export support | leaf graph owner ineligible |
| Leaf field and call endpoint after owner withdrawal | ineligible, records retained |
| Other root route after leaf owner withdrawal | absent |
| Pinned snapshot before owner withdrawal | original leaf field retained |
| Reopen preserves leaf graph owner withdrawal | yes |
