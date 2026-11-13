# LoadedPointerCreatesDistinctPointeeFieldOwner

A pointer slot and the object reached through its loaded contents produce distinct owner views and separate field-offset evidence.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `stress-pointer-slot-child-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 1 / 5 / 8 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 14 / 2 / 14 / 0 |
| Source instructions / exact encodings / observed bytes | 1 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `pointer_slot_child` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function pointer_slot_child

Entry: `ram:0x970000`; graph revision: 1; operations: 5; values: 8.

### Independent source-model oracle

```c
struct Child { unsigned int value_0x08; };
struct Owner { Child *field_0x00; };
unsigned int read_child(Owner *owner) { return owner->field_0x00->value_0x08; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x970000 | 0 | INT_ADD | unique:0x970100:8 | register:0x8:8, const:0x0:8 |
| ram:0x970000 | 1 | LOAD | unique:0x970108:8 | const:0x1:8, unique:0x970100:8 |
| ram:0x970000 | 2 | INT_ADD | unique:0x970110:8 | unique:0x970108:8, const:0x8:8 |
| ram:0x970000 | 3 | LOAD | unique:0x970118:4 | const:0x1:8, unique:0x970110:8 |
| ram:0x970000 | 4 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  ENTRY_F0 -->|entry e1| B_F0_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 8 bytes | read | 0 | no |
| 2 | 4 | 4 bytes | read | 8 | no |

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
| G0 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x0/8B / R / data pointer | F0 |
| S1 | G1 | 1 | yes | +0x8/4B / R | F1 |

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
| `O9 (pointer_slot_child / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (pointer_slot_child / op2)` |
| `O9 (pointer_slot_child / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (pointer_slot_child / op2)` |
| `O5 (pointer_slot_child / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (pointer_slot_child / op2)` |
| `O5 (pointer_slot_child / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (pointer_slot_child / op2)` |
| `O6 (pointer_slot_child / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (pointer_slot_child / op4)` |
| `O6 (pointer_slot_child / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (pointer_slot_child / op4)` |
| `O7 (pointer_slot_child / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (pointer_slot_child / op4)` |
| `O7 (pointer_slot_child / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (pointer_slot_child / op4)` |
| `O5 (pointer_slot_child / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (pointer_slot_child / op2)` |
| `O7 (pointer_slot_child / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (pointer_slot_child / op4)` |
| `O9 (pointer_slot_child / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (pointer_slot_child / op2)` |
| `O6 (pointer_slot_child / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (pointer_slot_child / op4)` |
| `O6 (pointer_slot_child / V2)` | data pointer | unspecified | whole value | lower alternative | none | must | C0 / `true` | `O1 (pointer_slot_child / op2)` |
| `O6 (pointer_slot_child / V2)` | data pointer | unspecified | whole value | upper requirement | none | must | C0 / `true` | `O1 (pointer_slot_child / op2)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| - | - | - | - | - | - | - | No typed edge atoms | - | - | - | unknown |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O5["F0 / V1"]
  O6["F0 / V2"]
  O7["F0 / V3"]
  O8["F0 / V4"]
  O9["F0 / V5"]
  O10["F0 / V6"]
  O11["F0 / V7"]
  O12["F0 / V8"]
  O9 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O5
  O6 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O7
  O9 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O5
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O5
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O6
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O6
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O7
  O12 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O7
  O11 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O3| O8
  O7 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O3| O8
  O6 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O7
  O9 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O5
  O6 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O7
  O6 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O7
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +0 bytes | address calculation | O9 | unspecified | O5 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O6 | unspecified | O7 | unspecified | 0 | `true` | must | 3 |
| computed dependency | address calculation | O9 | unspecified | O5 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O10 | unspecified | O5 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O11 | unspecified | O6 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O5 | unspecified | O6 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O6 | unspecified | O7 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O12 | unspecified | O7 | unspecified | - | `true` | may | 2 |
| computed dependency | memory load | O11 | unspecified | O8 | unspecified | - | `true` | may | 3 |
| computed dependency | memory load | O7 | unspecified | O8 | unspecified | - | `true` | may | 3 |
| subobject / delta +8 bytes | address calculation | O6 | unspecified | O7 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +0 bytes | address calculation | O9 | unspecified | O5 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O6 | unspecified | O7 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +8 bytes | address calculation | O6 | unspecified | O7 | unspecified | 0 | `true` | must | 2 |

## Independent machine oracle

### MUST

- The 8-byte pointer load is owned by the root object at +0x00.
- The 4-byte scalar load is owned by the loaded pointee at +0x08.

### MAY

- No candidate projection expected.

### MUST NOT

- The pointee's +0x08 field is a field in the root object.

## Unresolved frontiers

No unresolved frontiers were returned.
