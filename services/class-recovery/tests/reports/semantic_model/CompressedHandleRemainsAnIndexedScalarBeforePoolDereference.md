# CompressedHandleRemainsAnIndexedScalarBeforePoolDereference

A four-byte compressed handle is zero-extended, scaled by the fixed pool-entry stride, combined with a separate pool base, and dereferenced at +0x10. The index retains the affine slot equation rather than flattening the handle into a pointer or object displacement.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `S3.5_compressed_pool_handle` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 1 / 9 / 14 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 22 / 2 / 13 / 0 |
| Source instructions / exact encodings / observed bytes | 1 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `compressed_handle_reader` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `compressed_handle_reader` at `ram:0xa44000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function compressed_handle_reader

Entry: `ram:0xa44000`; graph revision: 1; operations: 9; values: 14.

### Independent source-model oracle

```c
struct HandleOwner { unsigned int compressed_child; };
struct PoolEntry { unsigned char reserved[0x10]; unsigned int payload; };
unsigned int read_handle(HandleOwner *p, PoolEntry *pool) {
    unsigned int handle = p->compressed_child;
    return pool[handle].payload;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa44000 | 0 | INT_ADD | unique:0xa44100:8 | register:0x8:8, const:0x8:8 |
| ram:0xa44000 | 1 | LOAD | unique:0xa44108:4 | const:0x1:8, unique:0xa44100:8 |
| ram:0xa44000 | 2 | INT_ZEXT | unique:0xa44110:8 | unique:0xa44108:4 |
| ram:0xa44000 | 3 | INT_MULT | unique:0xa44118:8 | unique:0xa44110:8, const:0x10:8 |
| ram:0xa44000 | 4 | INT_ADD | unique:0xa44120:8 | register:0x10:8, unique:0xa44118:8 |
| ram:0xa44000 | 5 | INT_ADD | unique:0xa44128:8 | unique:0xa44120:8, const:0x10:8 |
| ram:0xa44000 | 6 | LOAD | unique:0xa44130:4 | const:0x1:8, unique:0xa44128:8 |
| ram:0xa44000 | 7 | COPY | register:0x0:4 | unique:0xa44130:4 |
| ram:0xa44000 | 8 | RETURN | - | const:0x0:8 |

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
| 2 | 7 | 4 bytes | read | unknown | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O15 (F0/V7), O16 (F0/V8) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O15, O16 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access | O10 * 16 | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x8/4B / R | F0 |
| S1 | G1 | 1 | yes | +0x10/4B strides{16} / R | F1 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O17 (compressed_handle_reader / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (compressed_handle_reader / op2)` |
| `O17 (compressed_handle_reader / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (compressed_handle_reader / op2)` |
| `O9 (compressed_handle_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (compressed_handle_reader / op2)` |
| `O9 (compressed_handle_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (compressed_handle_reader / op2)` |
| `O21 (compressed_handle_reader / V13)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (compressed_handle_reader / op7)` |
| `O21 (compressed_handle_reader / V13)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (compressed_handle_reader / op7)` |
| `O14 (compressed_handle_reader / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (compressed_handle_reader / op7)` |
| `O14 (compressed_handle_reader / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (compressed_handle_reader / op7)` |
| `O9 (compressed_handle_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (compressed_handle_reader / op2)` |
| `O14 (compressed_handle_reader / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O6 (compressed_handle_reader / op7)` |
| `O13 (compressed_handle_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (compressed_handle_reader / op7)` |
| `O17 (compressed_handle_reader / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (compressed_handle_reader / op2)` |
| `O13 (compressed_handle_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O6 (compressed_handle_reader / op7)` |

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
  O9["F0 / V1"]
  O10["F0 / V2"]
  O11["F0 / V3"]
  O12["F0 / V4"]
  O13["F0 / V5"]
  O14["F0 / V6"]
  O15["F0 / V7"]
  O16["F0 / V8"]
  O17["F0 / V9"]
  O18["F0 / V10"]
  O19["F0 / V11"]
  O20["F0 / V12"]
  O21["F0 / V13"]
  O17 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O9
  O13 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O14
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O9
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O9
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O10
  O9 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O10
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O11
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O12
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O12
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O13
  O12 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O13
  O13 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O14
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O14
  O19 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O15
  O14 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O15
  O15 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O7| O16
  O17 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O9
  O13 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O14
  O17 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O9
  O13 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O14
  O17 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O9
  O13 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O14
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O17 | unspecified | O9 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O13 | unspecified | O14 | unspecified | 0 | `true` | must | 6 |
| computed dependency | address calculation | O17 | unspecified | O9 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O18 | unspecified | O9 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O19 | unspecified | O10 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O9 | unspecified | O10 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O10 | unspecified | O11 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O11 | unspecified | O12 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O20 | unspecified | O12 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O21 | unspecified | O13 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O12 | unspecified | O13 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O13 | unspecified | O14 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O20 | unspecified | O14 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O19 | unspecified | O15 | unspecified | - | `true` | may | 6 |
| computed dependency | memory load | O14 | unspecified | O15 | unspecified | - | `true` | may | 6 |
| exact bits | exact identity | O15 | [0,32) | O16 | [0,32) | - | `true` | must | 7 |
| subobject / delta +8 bytes | address calculation | O17 | unspecified | O9 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +16 bytes | address calculation | O13 | unspecified | O14 | unspecified | 0 | `true` | must | 6 |
| address expression / delta +8 bytes | address calculation | O17 | unspecified | O9 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +16 bytes | address calculation | O13 | unspecified | O14 | unspecified | 0 | `true` | must | 5 |
| subobject / delta +8 bytes | address calculation | O17 | unspecified | O9 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +16 bytes | address calculation | O13 | unspecified | O14 | unspecified | 0 | `true` | must | 5 |

## Independent machine oracle

### MUST

- The compressed handle is a four-byte read at owner offset +0x08.
- The pool payload remains a four-byte read at entry offset +0x10 with a separate pool owner.
- The sixteen-byte pool stride is retained as an affine address term.

### MAY

- The source-level pool entry may have additional fields that are not observed by this function.

### MUST NOT

- The compressed handle is itself a proven data pointer.
- The pool payload is an inline field of HandleOwner at an offset proportional to the handle value.

## Unresolved frontiers

No unresolved frontiers were returned.
