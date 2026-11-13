# RelativePointerKeepsEncodedOffsetAndPointeeViewSeparate

A signed 32-bit displacement is read from an object, extended, and combined with the displacement-field address to form a data-dependent pointer. The child payload keeps its exact +0x10 offset within that computed view.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `S3.5_signed_relative_pointer` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 8 / 12 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 20 / 2 / 12 / 1 |
| Source instructions / exact encodings / observed bytes | 1 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `relative_pointer_reader` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `relative_pointer_reader` at `ram:0xa43000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function relative_pointer_reader

Entry: `ram:0xa43000`; graph revision: 1; operations: 8; values: 12.

### Independent source-model oracle

```c
struct RelativeOwner { int relative_child; };
struct RelativeChild { unsigned int payload_0x10; };
unsigned int read_relative(RelativeOwner *p) {
    int *relative = (int *)((char *)&p->relative_child + p->relative_child);
    return *(unsigned int *)((char *)relative + 0x10);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa43000 | 0 | INT_ADD | unique:0xa43100:8 | register:0x8:8, const:0x8:8 |
| ram:0xa43000 | 1 | LOAD | unique:0xa43108:4 | const:0x1:8, unique:0xa43100:8 |
| ram:0xa43000 | 2 | INT_SEXT | unique:0xa43110:8 | unique:0xa43108:4 |
| ram:0xa43000 | 3 | INT_ADD | unique:0xa43118:8 | unique:0xa43100:8, unique:0xa43110:8 |
| ram:0xa43000 | 4 | INT_ADD | unique:0xa43120:8 | unique:0xa43118:8, const:0x10:8 |
| ram:0xa43000 | 5 | LOAD | unique:0xa43128:4 | const:0x1:8, unique:0xa43120:8 |
| ram:0xa43000 | 6 | COPY | register:0x0:4 | unique:0xa43128:4 |
| ram:0xa43000 | 7 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 6 | 4 bytes | read | unknown | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O13 (F0/V6), O14 (F0/V7) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O13, O14 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x8/4B / R | F0 |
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
| `O15 (relative_pointer_reader / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (relative_pointer_reader / op2)` |
| `O15 (relative_pointer_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (relative_pointer_reader / op2)` |
| `O8 (relative_pointer_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (relative_pointer_reader / op2)` |
| `O8 (relative_pointer_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (relative_pointer_reader / op2)` |
| `O11 (relative_pointer_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O5 (relative_pointer_reader / op6)` |
| `O11 (relative_pointer_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O5 (relative_pointer_reader / op6)` |
| `O12 (relative_pointer_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O5 (relative_pointer_reader / op6)` |
| `O12 (relative_pointer_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O5 (relative_pointer_reader / op6)` |
| `O8 (relative_pointer_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (relative_pointer_reader / op2)` |
| `O12 (relative_pointer_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O5 (relative_pointer_reader / op6)` |
| `O15 (relative_pointer_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (relative_pointer_reader / op2)` |
| `O11 (relative_pointer_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O5 (relative_pointer_reader / op6)` |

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
  O15 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O8
  O11 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O12
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O8
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O8
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O9
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O9
  O9 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O10
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O11
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O11
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O12
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O12
  O17 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O5| O13
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O5| O13
  O13 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O6| O14
  O15 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O8
  O11 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O12
  O15 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O8
  O11 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O12
  O15 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O8
  O11 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O12
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O15 | unspecified | O8 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O11 | unspecified | O12 | unspecified | 0 | `true` | must | 5 |
| computed dependency | address calculation | O15 | unspecified | O8 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O16 | unspecified | O8 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O17 | unspecified | O9 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O8 | unspecified | O9 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O9 | unspecified | O10 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O8 | unspecified | O11 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O10 | unspecified | O11 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O11 | unspecified | O12 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O18 | unspecified | O12 | unspecified | - | `true` | may | 4 |
| computed dependency | memory load | O17 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O12 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| exact bits | exact identity | O13 | [0,32) | O14 | [0,32) | - | `true` | must | 6 |
| subobject / delta +8 bytes | address calculation | O15 | unspecified | O8 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +16 bytes | address calculation | O11 | unspecified | O12 | unspecified | 0 | `true` | must | 5 |
| address expression / delta +8 bytes | address calculation | O15 | unspecified | O8 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +16 bytes | address calculation | O11 | unspecified | O12 | unspecified | 0 | `true` | must | 4 |
| subobject / delta +8 bytes | address calculation | O15 | unspecified | O8 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +16 bytes | address calculation | O11 | unspecified | O12 | unspecified | 0 | `true` | must | 4 |

## Independent machine oracle

### MUST

- The encoded displacement remains a four-byte read at owner offset +0x08.
- The computed relative pointer is used as an address and its payload read is +0x10 within that view.
- Transparent value flow retains the signed-extension semantics from 32-bit input to 64-bit result.

### MAY

- The relative target may refer to a nested structure whose complete layout is not visible here.

### MUST NOT

- The displacement value itself is a data pointer.
- The pointee payload belongs to the RelativeOwner at an enormous displacement.

## Unresolved frontiers

- **opaque_address_root** at `relative_pointer_reader/O6` / G1 / context C0: The field is anchored at a computed pointer view; its relationship to an earlier object remains unresolved.
