# LifetimeHistoryUsesCfgNotAddressOrder

The merge block has a lower address than the conditional call block. Lifetime views must therefore follow actual CFG predecessor histories rather than assigning epochs by the graph's address-ordered operation list.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `cfg-lifetime-history-join-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 10 / 16 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 2 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 1 |
| Relations / fields / type uses / frontiers | 20 / 2 / 18 / 5 |
| Source instructions / exact encodings / observed bytes | 4 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `cfg_lifetime_history_join` | 0 / 4 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `cfg_lifetime_history_join` at `ram:0xd52000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function cfg_lifetime_history_join

Entry: `ram:0xd52000`; graph revision: 1; operations: 10; values: 16.

### Independent source-model oracle

```c
struct ReusedAddress { unsigned int value; };
void conditional_lifetime_path(ReusedAddress *p, bool release) {
    unsigned int before = p->value;
    if (release) external_deallocate(p);
    unsigned int after = p->value; // One incoming path crossed an opaque call.
}

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd52000 | 0 | INT_ADD | unique:0xd52100:8 | register:0x8:8, const:0x20:8 |
| ram:0xd52000 | 1 | LOAD | unique:0xd52108:4 | const:0x1:8, unique:0xd52100:8 |
| ram:0xd52000 | 2 | INT_NOTEQUAL | unique:0xd5210c:1 | const:0x1:1, const:0x0:1 |
| ram:0xd52000 | 3 | CBRANCH | - | const:0xd52020:8, unique:0xd5210c:1 |
| ram:0xd52001 | 0 | BRANCH | - | const:0xd52010:8 |
| ram:0xd52010 | 0 | INT_ADD | unique:0xd52110:8 | register:0x8:8, const:0x20:8 |
| ram:0xd52010 | 1 | LOAD | unique:0xd52118:4 | const:0x1:8, unique:0xd52110:8 |
| ram:0xd52010 | 2 | RETURN | - | const:0x0:8 |
| ram:0xd52020 | 0 | CALL | - | const:0xf12000:8, register:0x8:8 |
| ram:0xd52020 | 1 | BRANCH | - | const:0xd52010:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_4
  B_F0_1 -->|e3 / guarded| B_F0_2
  B_F0_2 -->|e4 / unconditional| B_F0_3
  B_F0_4 -->|e5 / unconditional| B_F0_3
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 4 | `const:1:1 != const:0:1` | no |
| 3 | 1 | 2 | `const:1:1 == const:0:1` | no |
| 4 | 2 | 3 | `true` | no |
| 5 | 4 | 3 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 32 | no |
| 2 | 7 | 4 bytes | read | 32 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `((true && const:1:1 != const:0:1) &#124;&#124; (true && const:1:1 == const:0:1))` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G1 | 1 | no | +0x20/4B / R | F0, F1 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O16 (cfg_lifetime_history_join / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (cfg_lifetime_history_join / op2)` |
| `O16 (cfg_lifetime_history_join / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (cfg_lifetime_history_join / op2)` |
| `O11 (cfg_lifetime_history_join / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (cfg_lifetime_history_join / op2)` |
| `O11 (cfg_lifetime_history_join / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (cfg_lifetime_history_join / op2)` |
| `O23 (cfg_lifetime_history_join / V14)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `((true && const:1:1 != const:0:1) &#124;&#124; (true && const:1:1 == const:0:1))` | `O6 (cfg_lifetime_history_join / op7)` |
| `O23 (cfg_lifetime_history_join / V14)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `((true && const:1:1 != const:0:1) &#124;&#124; (true && const:1:1 == const:0:1))` | `O6 (cfg_lifetime_history_join / op7)` |
| `O14 (cfg_lifetime_history_join / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `((true && const:1:1 != const:0:1) &#124;&#124; (true && const:1:1 == const:0:1))` | `O6 (cfg_lifetime_history_join / op7)` |
| `O14 (cfg_lifetime_history_join / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `((true && const:1:1 != const:0:1) &#124;&#124; (true && const:1:1 == const:0:1))` | `O6 (cfg_lifetime_history_join / op7)` |
| `O13 (cfg_lifetime_history_join / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O2 (cfg_lifetime_history_join / op3)` |
| `O13 (cfg_lifetime_history_join / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O3 (cfg_lifetime_history_join / op4)` |
| `O11 (cfg_lifetime_history_join / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (cfg_lifetime_history_join / op2)` |
| `O14 (cfg_lifetime_history_join / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `((true && const:1:1 != const:0:1) &#124;&#124; (true && const:1:1 == const:0:1))` | `O6 (cfg_lifetime_history_join / op7)` |
| `O25 (cfg_lifetime_history_join / V16)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O8 (cfg_lifetime_history_join / op9)` |
| `O16 (cfg_lifetime_history_join / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (cfg_lifetime_history_join / op2)` |
| `O23 (cfg_lifetime_history_join / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `((true && const:1:1 != const:0:1) &#124;&#124; (true && const:1:1 == const:0:1))` | `O6 (cfg_lifetime_history_join / op7)` |
| `O14 (cfg_lifetime_history_join / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C6 / `((true && const:1:1 != const:0:1) &#124;&#124; (true && const:1:1 == const:0:1))` | `O5 (cfg_lifetime_history_join / op6)` |
| `O23 (cfg_lifetime_history_join / V14)` | data pointer | 64 bits | whole value | upper requirement | none | must | C6 / `((true && const:1:1 != const:0:1) &#124;&#124; (true && const:1:1 == const:0:1))` | `O5 (cfg_lifetime_history_join / op6)` |
| `O23 (cfg_lifetime_history_join / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C6 / `((true && const:1:1 != const:0:1) &#124;&#124; (true && const:1:1 == const:0:1))` | `O5 (cfg_lifetime_history_join / op6)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e3 | `==` | O19 (8) | O20 (8) | O2 | may |
| C1 | 1 | yes | F0 | - | B1 | e2 | `!=` | O19 (8) | O20 (8) | O2 | may |
| C5 | 0 | yes | F0 | - | B1 | e3 | `==` | O19 (8) | O20 (8) | O2 | may |
| C5 | 1 | yes | F0 | - | B1 | e2 | `!=` | O19 (8) | O20 (8) | O2 | may |
| C6 | 0 | yes | F0 | - | B1 | e3 | `==` | O19 (8) | O20 (8) | O2 | may |
| C6 | 1 | yes | F0 | - | B1 | e3 | `==` | O19 (8) | O20 (8) | O2 | may |
| C6 | 1 | yes | F0 | - | B1 | e2 | `!=` | O19 (8) | O20 (8) | O2 | may |
| C6 | 2 | yes | F0 | - | B1 | e2 | `!=` | O19 (8) | O20 (8) | O2 | may |
| C6 | 2 | yes | F0 | - | B1 | e3 | `==` | O19 (8) | O20 (8) | O2 | may |
| C6 | 3 | yes | F0 | - | B1 | e2 | `!=` | O19 (8) | O20 (8) | O2 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O10["F0 / V1"]
  O11["F0 / V2"]
  O12["F0 / V3"]
  O13["F0 / V4"]
  O14["F0 / V5"]
  O15["F0 / V6"]
  O16["F0 / V7"]
  O17["F0 / V8"]
  O18["F0 / V9"]
  O19["F0 / V10"]
  O20["F0 / V11"]
  O23["F0 / V14"]
  O16 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O11
  O23 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O14
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O11
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O11
  O18 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O12
  O11 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O12
  O19 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O13
  O20 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O13
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O14
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O14
  O18 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O15
  O14 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O15
  O16 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c2 / boundary O23| O23
  O10 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c3 / boundary O23| O23
  O16 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O11
  O23 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O14
  O16 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O11
  O23 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c6 / boundary O5| O14
  O16 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O11
  O23 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c6 / boundary O5| O14
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O16 | unspecified | O11 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +32 bytes | address calculation | O23 | unspecified | O14 | unspecified | 1 | `((true && const:1:1 != const:0:1) || (true && const:1:1 == const:0:1))` | must | 6 |
| computed dependency | address calculation | O16 | unspecified | O11 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O17 | unspecified | O11 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O18 | unspecified | O12 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O11 | unspecified | O12 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O19 | unspecified | O13 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O20 | unspecified | O13 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O23 | unspecified | O14 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O17 | unspecified | O14 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O18 | unspecified | O15 | unspecified | - | `true` | may | 6 |
| computed dependency | memory load | O14 | unspecified | O15 | unspecified | - | `true` | may | 6 |
| PHI alternative | PHI alternative | O16 | unspecified | O23 | unspecified | 2 | `true` | may | 23 |
| PHI alternative | PHI alternative | O10 | unspecified | O23 | unspecified | 3 | `true` | may | 23 |
| subobject / delta +32 bytes | address calculation | O16 | unspecified | O11 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +32 bytes | address calculation | O23 | unspecified | O14 | unspecified | 1 | `((true && const:1:1 != const:0:1) || (true && const:1:1 == const:0:1))` | must | 6 |
| address expression / delta +32 bytes | address calculation | O16 | unspecified | O11 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +32 bytes | address calculation | O23 | unspecified | O14 | unspecified | 6 | `((true && const:1:1 != const:0:1) || (true && const:1:1 == const:0:1))` | must | 5 |
| subobject / delta +32 bytes | address calculation | O16 | unspecified | O11 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +32 bytes | address calculation | O23 | unspecified | O14 | unspecified | 6 | `((true && const:1:1 != const:0:1) || (true && const:1:1 == const:0:1))` | must | 5 |

## Independent machine oracle

### MUST

- The pre-branch and post-merge field reads both use receiver displacement +0x20.
- The unresolved direct call is reachable on one predecessor only, so the merged object view is incomplete.

### MAY

- The after-read path may refer to replacement storage when the call path releases the original object.

### MUST NOT

- The post-merge access is the same complete runtime object on every predecessor.

## Unresolved frontiers

- **lifetime_history_join_is_ambiguous** at `cfg_lifetime_history_join/O7` / G1 / context C1: The CFG merge combines paths with different possible lifetime-boundary histories. This field view keeps their observations queryable, but object-instance continuity is unknown.
- **call_target_unresolved** at `cfg_lifetime_history_join/O9`: The call has an unresolved target alternative; known targets remain indexed separately.
- **residual_unknown_call_target** at `cfg_lifetime_history_join/V1` / context C3: Callee return binding includes an unresolved target, clobber, or execution path.
- **local_store_not_proven_reaching** at `cfg_lifetime_history_join/O2` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `cfg_lifetime_history_join/O7` / G1 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
