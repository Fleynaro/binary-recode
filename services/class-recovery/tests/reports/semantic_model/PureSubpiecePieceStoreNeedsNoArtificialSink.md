# PureSubpiecePieceStoreNeedsNoArtificialSink

A word is split into exact four-byte lanes, recomposed with PIECE, and written as one word. The fixture contains no data arithmetic or artificial scalar sink; its real STORE is the only downstream use.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `pure-subpiece-piece-store-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 1 / 8 / 12 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 2 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 26 / 6 / 12 / 0 |
| Source instructions / exact encodings / observed bytes | 1 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `pure_subpiece_piece_memory_copy` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `pure_subpiece_piece_memory_copy` at `ram:0x821800` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function pure_subpiece_piece_memory_copy

Entry: `ram:0x821800`; graph revision: 1; operations: 8; values: 12.

### Independent source-model oracle

```c
struct PackedCopy { unsigned char reserved[0x18]; unsigned long long source; unsigned char reserved_20[8]; unsigned long long destination; };
void copy_by_lanes(PackedCopy *p) {
    unsigned long long word = *(unsigned long long *)((char *)p + 0x18);
    unsigned int low = (unsigned int)word;
    unsigned int high = (unsigned int)(word >> 32);
    unsigned long long rebuilt = ((unsigned long long)high << 32) | low;
    *(unsigned long long *)((char *)p + 0x28) = rebuilt;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x821800 | 0 | INT_ADD | unique:0x821900:8 | register:0x8:8, const:0x18:8 |
| ram:0x821800 | 1 | LOAD | unique:0x821908:8 | const:0x1:8, unique:0x821900:8 |
| ram:0x821800 | 2 | SUBPIECE | unique:0x821910:4 | unique:0x821908:8, const:0x0:4 |
| ram:0x821800 | 3 | SUBPIECE | unique:0x821918:4 | unique:0x821908:8, const:0x4:4 |
| ram:0x821800 | 4 | PIECE | unique:0x821920:8 | unique:0x821918:4, unique:0x821910:4 |
| ram:0x821800 | 5 | INT_ADD | unique:0x821928:8 | register:0x8:8, const:0x28:8 |
| ram:0x821800 | 6 | STORE | - | const:0x1:8, unique:0x821928:8, unique:0x821920:8 |
| ram:0x821800 | 7 | RETURN | - | const:0x0:4 |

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
| 1 | 2 | 8 bytes | read | 24 | no |
| 2 | 7 | 8 bytes | write | 40 | no |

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
| G0 | 24 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G0 | 24 | 8 bytes | memory[0,32) |  | read | unknown (no typed use) | `true` | must | machine observation |
| G0 | 24 | 8 bytes | memory[32,64) |  | read | unknown (no typed use) | `true` | must | machine observation |
| G0 | 40 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G0 | 40 | 8 bytes | memory[0,32) |  | write | unknown (no typed use) | `true` | must | machine observation |
| G0 | 40 | 8 bytes | memory[32,64) |  | write | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 6 | yes | +0x18/8B / R<br>+0x18/8B memory[0,32) / R<br>+0x18/8B memory[32,64) / R<br>+0x28/8B / W<br>+0x28/8B memory[0,32) / W<br>+0x28/8B memory[32,64) / W | F0, F1, F2, F3, F4, F5 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O14 (pure_subpiece_piece_memory_copy / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (pure_subpiece_piece_memory_copy / op2)` |
| `O14 (pure_subpiece_piece_memory_copy / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (pure_subpiece_piece_memory_copy / op2)` |
| `O8 (pure_subpiece_piece_memory_copy / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (pure_subpiece_piece_memory_copy / op2)` |
| `O8 (pure_subpiece_piece_memory_copy / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (pure_subpiece_piece_memory_copy / op2)` |
| `O14 (pure_subpiece_piece_memory_copy / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (pure_subpiece_piece_memory_copy / op7)` |
| `O14 (pure_subpiece_piece_memory_copy / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (pure_subpiece_piece_memory_copy / op7)` |
| `O13 (pure_subpiece_piece_memory_copy / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (pure_subpiece_piece_memory_copy / op7)` |
| `O13 (pure_subpiece_piece_memory_copy / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (pure_subpiece_piece_memory_copy / op7)` |
| `O8 (pure_subpiece_piece_memory_copy / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (pure_subpiece_piece_memory_copy / op2)` |
| `O13 (pure_subpiece_piece_memory_copy / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O6 (pure_subpiece_piece_memory_copy / op7)` |
| `O14 (pure_subpiece_piece_memory_copy / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (pure_subpiece_piece_memory_copy / op2)` |
| `O14 (pure_subpiece_piece_memory_copy / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O6 (pure_subpiece_piece_memory_copy / op7)` |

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
  O6["F0 / op7"]
  O8["F0 / V1"]
  O9["F0 / V2"]
  O10["F0 / V3"]
  O11["F0 / V4"]
  O12["F0 / V5"]
  O13["F0 / V6"]
  O14["F0 / V7"]
  O15["F0 / V8"]
  O16["F0 / V9"]
  O17["F0 / V10"]
  O18["F0 / V11"]
  O19["F0 / V12"]
  O14 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O8
  O14 -->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O13
  O9 -->|exact bits / extraction / 0..32 to 0..32 / c- / boundary O2| O10
  O9 -->|exact bits / extraction / 32..64 to 0..32 / c- / boundary O3| O11
  O10 -->|exact bits / composition / 0..32 to 0..32 / c- / boundary O4| O12
  O11 -->|exact bits / composition / 0..32 to 32..64 / c- / boundary O4| O12
  O12 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O6| O6
  O12 -->|exact bits / exact identity / 32..64 to 32..64 / c- / boundary O6| O6
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O8
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O8
  O16 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O9
  O8 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O9
  O9 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O2| O10
  O17 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O2| O10
  O9 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O3| O11
  O18 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O3| O11
  O11 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O4| O12
  O10 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O4| O12
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O13
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O13
  O14 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O8
  O14 -->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O13
  O14 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O8
  O14 -->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O13
  O14 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O8
  O14 -->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O13
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +24 bytes | address calculation | O14 | unspecified | O8 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +40 bytes | address calculation | O14 | unspecified | O13 | unspecified | 0 | `true` | must | 6 |
| exact bits | extraction | O9 | [0,32) | O10 | [0,32) | - | `true` | must | 2 |
| exact bits | extraction | O9 | [32,64) | O11 | [0,32) | - | `true` | must | 3 |
| exact bits | composition | O10 | [0,32) | O12 | [0,32) | - | `true` | must | 4 |
| exact bits | composition | O11 | [0,32) | O12 | [32,64) | - | `true` | must | 4 |
| exact bits | exact identity | O12 | [0,32) | O6 | [0,32) | - | `true` | must | 6 |
| exact bits | exact identity | O12 | [32,64) | O6 | [32,64) | - | `true` | must | 6 |
| computed dependency | address calculation | O14 | unspecified | O8 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O15 | unspecified | O8 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O16 | unspecified | O9 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O8 | unspecified | O9 | unspecified | - | `true` | may | 1 |
| computed dependency | extraction | O9 | unspecified | O10 | unspecified | - | `true` | may | 2 |
| computed dependency | extraction | O17 | unspecified | O10 | unspecified | - | `true` | may | 2 |
| computed dependency | extraction | O9 | unspecified | O11 | unspecified | - | `true` | may | 3 |
| computed dependency | extraction | O18 | unspecified | O11 | unspecified | - | `true` | may | 3 |
| computed dependency | composition | O11 | unspecified | O12 | unspecified | - | `true` | may | 4 |
| computed dependency | composition | O10 | unspecified | O12 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O14 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O19 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| subobject / delta +24 bytes | address calculation | O14 | unspecified | O8 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +40 bytes | address calculation | O14 | unspecified | O13 | unspecified | 0 | `true` | must | 6 |
| address expression / delta +24 bytes | address calculation | O14 | unspecified | O8 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +40 bytes | address calculation | O14 | unspecified | O13 | unspecified | 0 | `true` | must | 5 |
| subobject / delta +24 bytes | address calculation | O14 | unspecified | O8 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +40 bytes | address calculation | O14 | unspecified | O13 | unspecified | 0 | `true` | must | 5 |

## Independent machine oracle

### MUST

- One physical eight-byte LOAD and one physical eight-byte STORE remain visible.
- SUBPIECE and PIECE expose both exact lane mappings in both read and write observations.
- The backward and forward routes reach the original LOAD and real destination STORE.

### MAY

- The two lane views are retained as exact subranges of their respective eight-byte accesses.

### MUST NOT

- The fixture requires a synthetic COPY or arithmetic consumer to discover either lane.
- The two lanes are rendered as unrelated physical accesses or as a computed dependency.

## Unresolved frontiers

No unresolved frontiers were returned.
