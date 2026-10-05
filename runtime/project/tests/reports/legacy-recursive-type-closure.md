# MIG-10 - Recursive current DataType closure

## 1. Scenario and contract

A current function signature reaches a structure whose field references a pointer back to the same structure, a scalar child, and one deliberately missing child. Import must terminate on the cycle, record each reachable descriptor once, and name the unresolved child. A later type edit resolves the hole. A signature edit then makes the recursive nodes unreachable; migration support is withdrawn while independent support for the pointer remains live.

## 2. Source descriptor graph

| Source node | Reference | Expected handling |
|---|---|---|
| `legacy-recursive-node` | `legacy-recursive-pointer` field; `legacy-leaf-scalar` field; `missing-nested-scalar` field | Import node, pointer, and leaf; preserve missing ID in manifest |
| `legacy-recursive-pointer` | `element_type=legacy-recursive-node` | Stop at visited node; no duplicate candidate |
| Signature | Return node; parameter pointer | Prototype requires exact direct type hypotheses and body |

## 3. Replay ledger

| State | Revision | Mapped types | Unresolved IDs | Status |
|---|---:|---:|---|---|
| Initial import | 24 | 3 | `missing-nested-scalar` | partial |
| Type edit resolves field | 34 | 3 | none | complete |
| Signature drops recursive graph | 44 | 1 | none | complete |
| Stable reopen | 44 | 1 | none | unchanged |

## 4. Decoded CFG and matching High CFG

Not applicable: this import validates source bytes but does not decompile the function.

## 5. DFG

Not applicable: no data-flow graph is produced.

## 6. Memory observations

Not applicable: the fixture contains no memory observations.

## 7. Conditions and occurrences

Not applicable: the type graph has no conditional evidence.

## 8. Hypotheses and support graph

| Role | Hypothesis ID | Initial state | After type repair | After signature edit |
|---|---|---|---|---|
| Function body | `hyp-sha256-v1-0354f54dfbf351de01bb0a54eaefcbdc` | eligible | eligible | eligible |
| Recursive node, original | `hyp-sha256-v1-6df0f2f1df3def1d98d47ede6a025a22` | eligible | unsupported | unsupported |
| Recursive node, repaired | `hyp-sha256-v1-9df35315780a5c4463c466d5745ca8b0` | absent | eligible | unsupported |
| Recursive pointer | `hyp-sha256-v1-809ec723ae9bb4bf609b0d32a43ed26c` | eligible | eligible | user-supported |
| Nested scalar leaf | `hyp-sha256-v1-25398f11e50a4d27aa7e7d85d922b4c0` | eligible | eligible | eligible |
| Current prototype | `hyp-sha256-v1-78a4a0dadcb22f2c0d5a7cfac608a8ac` | absent | absent | eligible; body + leaf references |
| Unresolved child | `missing-nested-scalar` | no candidate | resolved by source edit | not referenced |

The final function signature names only the leaf descriptor. The previous prototype IDs remain immutable, but the importer-owned activation for each is withdrawn.

## 9. SameType

Not inferred: descriptor references preserve declared type IDs and do not assert equality between types.

## 10. Recovered fields, layouts, prototypes, and tags

| Object | Result |
|---|---|
| Descriptor payloads | Full current node, pointer, and leaf snapshots retained |
| Prototype direct closure, initial | Body + recursive node + recursive pointer |
| Prototype direct closure, final | Body + leaf scalar |
| Inferred StructField/SameType/layout/tag hypotheses | none; the adapter only imports descriptors |

## 11. Resolution and selected outputs

The compatibility function snapshot remains legacy-authoritative. No per-kind authority cut or coherent prototype resolver is asserted.

## 12. Query transcript

| Snapshot | Type candidates | Prototype candidates | Key query result |
|---|---:|---:|---|
| Initial | 3 eligible | 1 eligible | Nested missing ID appears only in the partial manifest |
| Repaired | 4 total, latest node/pointer/leaf eligible | 2 total, latest eligible | Missing ID cleared |
| Signature update | 4 total, node unsupported and pointer independently supported | 3 total, latest eligible | Manifest contains only leaf mapping |

## 13. BEFORE / AFTER / DELTA

| Change | Immutable history | Support and current manifest |
|---|---|---|
| Initial import | Node/pointer/leaf hypotheses | 3 type mappings; 1 unresolved child; partial |
| Remove missing field | Original and repaired node IDs both retained | Original node and first prototype support withdrawn; complete |
| Change signature to leaf | Both node IDs, pointer, and prior prototypes retained | 3 importer activations withdrawn; independent pointer activation preserved |
| Stable reopen | Same three manifests | No duplicate candidate or event |

## 14. Invariant and oracle results

| Invariant | Expected | Observed |
|---|---|---|
| Recursive cycle terminates | Each reachable descriptor mapped once | 3 mappings |
| Missing nested child is explicit | ID recorded and status partial | `missing-nested-scalar` |
| Type repair triggers reimport | Missing ID removed | Complete v4 manifest |
| Unreachable prior imports are retracted | Importer tags removed | 3 withdrawals; prior prototypes inactive |
| Independent support is preserved | User tag remains | Pointer eligible through user recipe |
| Repeated open is event-stable | No new manifest | Three manifests remain |
