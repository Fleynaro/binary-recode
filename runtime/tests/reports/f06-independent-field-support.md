# F06 Independent SameType Field Support

| Lifecycle state | X graph | H20 active proof routes | H20 eligible |
|---|---|---:|---|
| Initial | eligible, two export recipes | 2 (dX, dW) | yes |
| One X export activation withdrawn | eligible, one export recipe | 2 (dX, dW) | yes |
| Last X export activation withdrawn | ineligible | 1 (dW) | yes |
| Last W export activation withdrawn | ineligible | 0 | no; immutable record retained |

Independent observations lift to one field identity on `T_ROOT`. Each recipe retains its own source field and binding relation; neither function graph is a mandatory owner of H20.
