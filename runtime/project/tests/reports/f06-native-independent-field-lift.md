# Native independent field lift

Two different native function bodies each produce an unconditional four-byte access at `+0x18`. The test explicitly binds both pointee interpretations to one stable root; this is declared binding evidence, not an inferred SameType claim from matching ABI registers.

## Before

| Source | Native evidence | Stable source subject |
|---|---|---|
| X (`hypothesis_f01_entry_field`) | `+0x18`, 4 bytes | X function entry slot |
| W (`hypothesis_f10_callee`) | `+0x18`, 4 bytes | W function entry slot |

## Nominated root after field lift

| Property | Result |
|---|---|
| One shared `+0x18` field identity | yes |
| Independent X and W lift recipes | 2 |
| Repeated X lift is idempotent | yes |

## Support withdrawal and replay

| Action | Result |
|---|---|
| Withdraw all X source-field access tags | root field remains through W: yes |
| Withdraw all X DFG exports while W remains active | X graph, field and binding become ineligible while the shared field stays eligible through W: yes |
| Restore X's graph with a new tag while its field access stays withdrawn | W remains a sufficient proof: yes |
| Withdraw all W source-field access tags | root field becomes ineligible: yes |
| Reactivate an X access with a new tag | root field returns: yes |
| Withdraw all X DFG export activations | graph owner, source field, binding and lift become ineligible: yes |
| Restore the exact graph through a fresh producer tag | original graph and lifted field recover: yes |
| Reopen and replay | exact root field and new activation restored: yes |

The field keeps exact source DFG proof routes. This test does not infer cross-function SameType, merge call contexts, prove object identity, or claim a complete structure layout.
