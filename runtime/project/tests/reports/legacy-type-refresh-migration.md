# MIG-09 - Type-aware migration reducer refresh

## 1. Scenario and contract

A legacy v2 manifest already supports a body, name, and body-only prototype. The v4 importer must add the current descriptor closure, withdraw the superseded v2 prototype support, and later refresh the same type identity after a TypeStateChanged event. A later TypeRemoved event must leave the type ID explicitly unresolved and withdraw its old direct support. Stale type/prototype support must be withdrawn while the latest known closure remains eligible. Reopen after refresh must not append another manifest.

## 2. Inputs

The function is `legacy-type-refresh-function` at `ram:0x4200` with name `refresh_name`, one exact instruction (`48 89`), signature revision 4, and current `legacy-return-4` / `legacy-argument-4` descriptors. After v4 upgrade, the return descriptor changes name, declaration, and revision.

## 3. Snapshot ledger

| Step | Event head | State |
|---|---:|---|
| Seeded v2 source and manifest | 14 | Body/name plus body-only prototype |
| v4 closure upgrade | 25 | Two type hypotheses; body-owned prototype refreshed; old v2 support withdrawn |
| Type edit and reimport | 35 | Updated return type/prototype eligible; prior import support withdrawn |
| TypeRemoved and reimport | 42 | Return ID unresolved; removed type and old prototype supports inactive |
| Reopen | 42 | Stable head and manifest count |

## 4. Decoded CFG and matching High CFG

Not applicable; migration preserves source bytes and does not decompile.

## 5. DFG

Not applicable.

## 6. Memory observations

Not applicable.

## 7. Conditions and occurrences

Not applicable.

## 8. Hypotheses and support graph

The final prototype requires the current body, updated return descriptor, and unchanged parameter descriptor. The earlier v2 prototype and first v4 return/prototype assertions remain immutable history but are unsupported by this import after refresh.

## 9. Type relationships

Not inferred: stable type IDs are preserved as source identity and not related across archives.

## 10. Recovered fields, layouts, prototypes, and tags

Direct current signature descriptors are imported and linked. Recursive field/layout relations and prototype resolution remain pending.

## 11. Resolution and selected outputs

The compatibility view remains legacy-authoritative; no per-kind authority cut is asserted.

## 12. Query transcript

The removed return-type subject retains two immutable IDs, neither eligible. The prototype subject retains four immutable IDs; its latest payload marks the return type missing, keeps the parameter type resolved, and remains body-owned.

## 13. BEFORE / AFTER / DELTA

| State | Types | Prototypes | Active stale support | Manifest |
|---|---:|---:|---:|---:|
| Before v4 | 0 | 1 body-only | not applicable | v2 |
| After v4 | 2 | 2 total, 1 eligible | v2 withdrawn | v4 |
| After type refresh | 3 total type IDs | 3 total, 1 eligible | prior type and prototype withdrawn | v4 |
| After TypeRemoved | 3 historical IDs, 0 eligible return types | 4 total, 1 partial prototype eligible | removed type support withdrawn | v4 partial |
| Reopen | unchanged | unchanged | unchanged | stable head |

## 14. Invariant and oracle results

| Invariant | Expected | Observed |
|---|---|---|
| Direct prototype closure | current body + current return and parameter types | exact |
| Superseded importer support | withdrawn | stale type/prototype activation sets empty |
| Type-event freshness | TypeStateChanged and TypeRemoved trigger reimport | both source revisions covered |
| Missing direct type | unresolved in prototype and manifest | explicit missing state and partial status |
| Repeated open | no new manifest | stable head; four manifests total |
