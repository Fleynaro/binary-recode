# TaggedPointerMaskKeepsBitMappingAndPointeeOwnerSeparate

A tagged pointer is loaded from an owner slot, normalized by clearing three low bits, and dereferenced. The index preserves the mask transformation and child owner while refusing to label the bitwise result as an exact copy of the tagged input.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `S3.5_tagged_pointer_mask` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 7 / 11 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 1 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 19 / 3 / 16 / 1 |
| Source instructions / exact encodings / observed bytes | 1 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `tagged_pointer_reader` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `tagged_pointer_reader` at `ram:0xa42000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function tagged_pointer_reader

Entry: `ram:0xa42000`; graph revision: 1; operations: 7; values: 11.

### Independent source-model oracle

```c
struct TaggedOwner { unsigned long long tagged_child; };
struct Child { unsigned int value_0x10; };
unsigned int read_tagged(TaggedOwner *p) {
    Child *child = (Child *)(p->tagged_child & ~0x7ULL);
    return child->value_0x10;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa42000 | 0 | INT_ADD | unique:0xa42100:8 | register:0x8:8, const:0x0:8 |
| ram:0xa42000 | 1 | LOAD | unique:0xa42108:8 | const:0x1:8, unique:0xa42100:8 |
| ram:0xa42000 | 2 | INT_AND | unique:0xa42110:8 | unique:0xa42108:8, const:0xfffffffffffffff8:8 |
| ram:0xa42000 | 3 | INT_ADD | unique:0xa42118:8 | unique:0xa42110:8, const:0x10:8 |
| ram:0xa42000 | 4 | LOAD | unique:0xa42120:4 | const:0x1:8, unique:0xa42118:8 |
| ram:0xa42000 | 5 | COPY | register:0x0:4 | unique:0xa42120:4 |
| ram:0xa42000 | 6 | RETURN | - | const:0x0:8 |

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
| 2 | 5 | 4 bytes | read | 16 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O11 (F0/V5), O12 (F0/V6) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O11, O12 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 0 | 8 bytes | whole access |  | read | data pointer (subject bits [3,64), 64 bits, must, C0: true) | `true` | must | machine observation |
| G0 | 0 | 8 bytes | memory[3,64) |  | read | data pointer (61 logical bits, 64-bit carrier, must, C0: true)<br/>data pointer (61 logical bits, must, C0: true) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 2 | yes | +0x0/8B / R<br>+0x0/8B memory[3,64) / R / data pointer | F0, F2 |
| S1 | G1 | 1 | no | +0x10/4B / R | F1 |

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
| `O13 (tagged_pointer_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (tagged_pointer_reader / op2)` |
| `O13 (tagged_pointer_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (tagged_pointer_reader / op2)` |
| `O7 (tagged_pointer_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (tagged_pointer_reader / op2)` |
| `O7 (tagged_pointer_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (tagged_pointer_reader / op2)` |
| `O9 (tagged_pointer_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O4 (tagged_pointer_reader / op5)` |
| `O9 (tagged_pointer_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O4 (tagged_pointer_reader / op5)` |
| `O10 (tagged_pointer_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O4 (tagged_pointer_reader / op5)` |
| `O10 (tagged_pointer_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O4 (tagged_pointer_reader / op5)` |
| `O7 (tagged_pointer_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (tagged_pointer_reader / op2)` |
| `O10 (tagged_pointer_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O4 (tagged_pointer_reader / op5)` |
| `O13 (tagged_pointer_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (tagged_pointer_reader / op2)` |
| `O9 (tagged_pointer_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O4 (tagged_pointer_reader / op5)` |
| `O8 (tagged_pointer_reader / V2)` | data pointer | 64 bits | [3,64); logical view `O9 (tagged_pointer_reader / V3)` [3,64) | upper requirement | none | must | C0 / `true` | `O2 (tagged_pointer_reader / op3)` |
| `O8 (tagged_pointer_reader / V2)` | data pointer | 64 bits | [3,64); logical view `O9 (tagged_pointer_reader / V3)` [3,64) | upper requirement | read pointee | must | C0 / `true` | `O2 (tagged_pointer_reader / op3)` |
| `O9 (tagged_pointer_reader / V3)` | data pointer | unspecified | whole value | lower alternative | none | must | C0 / `true` | `O1 (tagged_pointer_reader / op2)` |
| `O9 (tagged_pointer_reader / V3)` | data pointer | unspecified | whole value | upper requirement | none | must | C0 / `true` | `O1 (tagged_pointer_reader / op2)` |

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
  O7["F0 / V1"]
  O8["F0 / V2"]
  O9["F0 / V3"]
  O10["F0 / V4"]
  O11["F0 / V5"]
  O12["F0 / V6"]
  O13["F0 / V7"]
  O14["F0 / V8"]
  O15["F0 / V9"]
  O16["F0 / V10"]
  O17["F0 / V11"]
  O13 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O7
  O9 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O10
  O8 -->|exact bits / mask / 3..64 to 3..64 / c- / boundary O2| O9
  O9 -.->|computed dependency / computed / 3..64 to 3..64 / c- / boundary O3| O10
  O13 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O7
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O7
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O8
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O8
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O9
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O9
  O9 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O10
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O10
  O15 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O11
  O10 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O11
  O11 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O5| O12
  O9 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O10
  O13 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O7
  O9 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O10
  O9 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O10
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +0 bytes | address calculation | O13 | unspecified | O7 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O9 | unspecified | O10 | unspecified | 0 | `true` | must | 4 |
| exact bits | mask | O8 | [3,64) | O9 | [3,64) | - | `true` | must | 2 |
| computed dependency | computed | O9 | [3,64) | O10 | [3,64) | - | `true` | must | 3 |
| computed dependency | address calculation | O13 | unspecified | O7 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O14 | unspecified | O7 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O15 | unspecified | O8 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O7 | unspecified | O8 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O8 | unspecified | O9 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O16 | unspecified | O9 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O9 | unspecified | O10 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O17 | unspecified | O10 | unspecified | - | `true` | may | 3 |
| computed dependency | memory load | O15 | unspecified | O11 | unspecified | - | `true` | may | 4 |
| computed dependency | memory load | O10 | unspecified | O11 | unspecified | - | `true` | may | 4 |
| exact bits | exact identity | O11 | [0,32) | O12 | [0,32) | - | `true` | must | 5 |
| subobject / delta +16 bytes | address calculation | O9 | unspecified | O10 | unspecified | 0 | `true` | must | 4 |
| address expression / delta +0 bytes | address calculation | O13 | unspecified | O7 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +16 bytes | address calculation | O9 | unspecified | O10 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +16 bytes | address calculation | O9 | unspecified | O10 | unspecified | 0 | `true` | must | 3 |

## Independent machine oracle

### MUST

- The tagged-pointer slot is an exact eight-byte read at +0x00.
- The pointee payload is a separate four-byte read at +0x10 from the transformed pointer view.
- The upper bits retain an exact range map while the full transform remains explicitly marked as a mask.
- Only tagged bits [3,64) receive a pointer type view, anchored to the normalized logical pointer.
- An opaque-address frontier keeps the exact child view while recording that its parent-object relation is unresolved.

### MAY

- The mask may represent alignment-tag removal before dereference.

### MUST NOT

- Clearing tag bits is a full-width exact copy or exact-value identity.
- The raw tagged carrier receives a whole-value pointer interpretation.
- The pointee's +0x10 read is a field at +0x10 in the wrapper object.

## Unresolved frontiers

- **opaque_address_root** at `tagged_pointer_reader/O5` / G1 / context C0: The field is anchored at a computed pointer view; its relationship to an earlier object remains unresolved.
