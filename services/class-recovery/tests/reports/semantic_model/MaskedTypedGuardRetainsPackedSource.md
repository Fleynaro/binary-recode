# MaskedTypedGuardRetainsPackedSource

The payload read is guarded by a mask comparison over the packed flags field. The semantic predicate keeps the original LOAD occurrence, the constant mask, and the comparison constant as separate evidence.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `masked-guard-operand-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 11 / 17 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 1 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 30 / 2 / 30 / 1 |
| Source instructions / exact encodings / observed bytes | 3 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `typed_mask_guard` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function typed_mask_guard

Entry: `ram:0x81d000`; graph revision: 1; operations: 11; values: 17.

### Independent source-model oracle

```c
struct PackedFlags { unsigned int flags; unsigned int payload; };
unsigned int read_payload(PackedFlags *packet) {
    if (((packet->flags & 0x0f) & 0x0c) == 0x08) return packet->payload;
    return 0;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x81d000 | 0 | INT_ADD | unique:0x81d100:8 | register:0x8:8, const:0x8:8 |
| ram:0x81d000 | 1 | LOAD | unique:0x81d108:4 | const:0x1:8, unique:0x81d100:8 |
| ram:0x81d000 | 2 | INT_AND | unique:0x81d10c:4 | unique:0x81d108:4, const:0xf:4 |
| ram:0x81d000 | 3 | INT_AND | unique:0x81d110:4 | unique:0x81d10c:4, const:0xc:4 |
| ram:0x81d000 | 4 | INT_EQUAL | unique:0x81d114:1 | unique:0x81d110:4, const:0x8:4 |
| ram:0x81d000 | 5 | CBRANCH | - | const:0x81d006:8, unique:0x81d114:1 |
| ram:0x81d001 | 0 | RETURN | - | const:0x0:8 |
| ram:0x81d006 | 0 | INT_ADD | unique:0x81d120:8 | register:0x8:8, const:0x10:8 |
| ram:0x81d006 | 1 | LOAD | unique:0x81d128:4 | const:0x1:8, unique:0x81d120:8 |
| ram:0x81d006 | 2 | COPY | register:0x0:4 | unique:0x81d128:4 |
| ram:0x81d006 | 3 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_3
  B_F0_1 -->|e3 / guarded| B_F0_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v4[unique:8507664:4] == const:8:4` | no |
| 3 | 1 | 2 | `value:v4[unique:8507664:4] != const:8:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 9 | 4 bytes | read | 16 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O17 (F0/V7), O18 (F0/V8) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O17, O18 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must)<br/>integer (subject bits [0,4), 32 bits, must)<br/>integer (subject bits [2,4), 32 bits, must) | `true` | must | machine observation |
| G0 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v4[unique:slot3:4] == const:8:4)` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 2 | yes | +0x8/4B / R / integer<br>+0x10/4B / R | F0, F1 |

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
| `O19 (typed_mask_guard / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (typed_mask_guard / op2)` |
| `O19 (typed_mask_guard / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (typed_mask_guard / op2)` |
| `O11 (typed_mask_guard / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (typed_mask_guard / op2)` |
| `O11 (typed_mask_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (typed_mask_guard / op2)` |
| `O19 (typed_mask_guard / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v4[unique:slot3:4] == const:8:4)` | `O8 (typed_mask_guard / op9)` |
| `O19 (typed_mask_guard / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v4[unique:slot3:4] == const:8:4)` | `O8 (typed_mask_guard / op9)` |
| `O16 (typed_mask_guard / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v4[unique:slot3:4] == const:8:4)` | `O8 (typed_mask_guard / op9)` |
| `O16 (typed_mask_guard / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v4[unique:slot3:4] == const:8:4)` | `O8 (typed_mask_guard / op9)` |
| `O13 (typed_mask_guard / V3)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O2 (typed_mask_guard / op3)` |
| `O12 (typed_mask_guard / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O2 (typed_mask_guard / op3)` |
| `O14 (typed_mask_guard / V4)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O3 (typed_mask_guard / op4)` |
| `O13 (typed_mask_guard / V3)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O3 (typed_mask_guard / op4)` |
| `O15 (typed_mask_guard / V5)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O4 (typed_mask_guard / op5)` |
| `O14 (typed_mask_guard / V4)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O4 (typed_mask_guard / op5)` |
| `O15 (typed_mask_guard / V5)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O5 (typed_mask_guard / op6)` |
| `O11 (typed_mask_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (typed_mask_guard / op2)` |
| `O16 (typed_mask_guard / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v4[unique:slot3:4] == const:8:4)` | `O8 (typed_mask_guard / op9)` |
| `O19 (typed_mask_guard / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (typed_mask_guard / op2)` |
| `O19 (typed_mask_guard / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v4[unique:slot3:4] == const:8:4)` | `O8 (typed_mask_guard / op9)` |
| `O14 (typed_mask_guard / V4)` | integer | 32 bits | [2,4); logical view `O13 (typed_mask_guard / V3)` [2,4) | lower alternative | none | must | - | `O3 (typed_mask_guard / op4)` |
| `O12 (typed_mask_guard / V2)` | integer | 32 bits | [0,4); logical view `O13 (typed_mask_guard / V3)` [0,4) | upper requirement | none | must | - | `O2 (typed_mask_guard / op3)` |
| `O13 (typed_mask_guard / V3)` | integer | 32 bits | [2,4); logical view `O14 (typed_mask_guard / V4)` [2,4) | upper requirement | none | must | - | `O3 (typed_mask_guard / op4)` |
| `O12 (typed_mask_guard / V2)` | integer | 32 bits | [2,4); logical view `O14 (typed_mask_guard / V4)` [2,4) | upper requirement | none | must | - | `O2 (typed_mask_guard / op3)` |
| `O11 (typed_mask_guard / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v4[unique:slot3:4] == const:8:4)` | `O0 (typed_mask_guard / op1)` |
| `O16 (typed_mask_guard / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `(true && value:v4[unique:slot3:4] == const:8:4)` | `O7 (typed_mask_guard / op8)` |
| `O16 (typed_mask_guard / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `(true && value:v4[unique:slot3:4] == const:8:4)` | `O7 (typed_mask_guard / op8)` |
| `O19 (typed_mask_guard / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `(true && value:v4[unique:slot3:4] == const:8:4)` | `O7 (typed_mask_guard / op8)` |
| `O19 (typed_mask_guard / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `(true && value:v4[unique:slot3:4] == const:8:4)` | `O7 (typed_mask_guard / op8)` |
| `O19 (typed_mask_guard / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `(true && value:v4[unique:slot3:4] == const:8:4)` | `O7 (typed_mask_guard / op8)` |
| `O19 (typed_mask_guard / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `(true && value:v4[unique:slot3:4] == const:8:4)` | `O7 (typed_mask_guard / op8)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e2 | `==` | O12 (32) & 0xc | O24 (32) | O4 | may |
| C3 | 0 | yes | F0 | - | B1 | e2 | `==` | O12 (32) & 0xc | O24 (32) | O4 | may |
| C4 | 0 | yes | F0 | - | B1 | e2 | `==` | O12 (32) & 0xc | O24 (32) | O4 | may |
| C5 | 0 | yes | F0 | - | B1 | e2 | `==` | O12 (32) & 0xc | O24 (32) | O4 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O11["F0 / V1"]
  O12["F0 / V2"]
  O13["F0 / V3"]
  O14["F0 / V4"]
  O15["F0 / V5"]
  O16["F0 / V6"]
  O17["F0 / V7"]
  O18["F0 / V8"]
  O19["F0 / V9"]
  O20["F0 / V10"]
  O21["F0 / V11"]
  O22["F0 / V12"]
  O23["F0 / V13"]
  O24["F0 / V14"]
  O27["F0 / V17"]
  O19 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O11
  O19 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O16
  O12 -->|exact bits / mask / 0..4 to 0..4 / c- / boundary O2| O13
  O13 -->|exact bits / mask / 2..4 to 2..4 / c- / boundary O3| O14
  O14 -.->|computed dependency / unresolved mapping / 2..4 to 0..8 / c- / boundary O4| O15
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O11
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O11
  O21 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O12
  O11 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O12
  O12 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O2| O13
  O22 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O2| O13
  O13 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O3| O14
  O23 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O3| O14
  O14 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O15
  O24 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O15
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O16
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O16
  O21 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O17
  O16 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O17
  O17 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O9| O18
  O19 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O11
  O19 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O16
  O19 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O11
  O19 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O11
  O19 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O7| O16
  O19 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O7| O16
  O19 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O11
  O19 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O11
  O19 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O7| O16
  O19 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O7| O16
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O11 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O19 | unspecified | O16 | unspecified | 1 | `(true && value:v4[unique:slot3:4] == const:8:4)` | must | 8 |
| exact bits | mask | O12 | [0,4) | O13 | [0,4) | - | `true` | must | 2 |
| exact bits | mask | O13 | [2,4) | O14 | [2,4) | - | `true` | must | 3 |
| computed dependency | unresolved mapping | O14 | [2,4) | O15 | [0,8) | - | `true` | must | 4 |
| computed dependency | address calculation | O19 | unspecified | O11 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O20 | unspecified | O11 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O21 | unspecified | O12 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O11 | unspecified | O12 | unspecified | - | `true` | may | 1 |
| computed dependency | mask | O12 | unspecified | O13 | unspecified | - | `true` | may | 2 |
| computed dependency | mask | O22 | unspecified | O13 | unspecified | - | `true` | may | 2 |
| computed dependency | mask | O13 | unspecified | O14 | unspecified | - | `true` | may | 3 |
| computed dependency | mask | O23 | unspecified | O14 | unspecified | - | `true` | may | 3 |
| computed dependency | computed | O14 | unspecified | O15 | unspecified | - | `true` | may | 4 |
| computed dependency | computed | O24 | unspecified | O15 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O19 | unspecified | O16 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O27 | unspecified | O16 | unspecified | - | `true` | may | 7 |
| computed dependency | memory load | O21 | unspecified | O17 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O16 | unspecified | O17 | unspecified | - | `true` | may | 8 |
| exact bits | exact identity | O17 | [0,32) | O18 | [0,32) | - | `true` | must | 9 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O11 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +16 bytes | address calculation | O19 | unspecified | O16 | unspecified | 1 | `(true && value:v4[unique:slot3:4] == const:8:4)` | must | 8 |
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O11 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O11 | unspecified | 1 | `(true && value:v4[unique:slot3:4] == const:8:4)` | must | 0 |
| address expression / delta +16 bytes | address calculation | O19 | unspecified | O16 | unspecified | 4 | `(true && value:v4[unique:slot3:4] == const:8:4)` | must | 7 |
| address expression / delta +16 bytes | address calculation | O19 | unspecified | O16 | unspecified | 5 | `(true && value:v4[unique:slot3:4] == const:8:4)` | must | 7 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O11 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O11 | unspecified | 1 | `(true && value:v4[unique:slot3:4] == const:8:4)` | must | 0 |
| subobject / delta +16 bytes | address calculation | O19 | unspecified | O16 | unspecified | 4 | `(true && value:v4[unique:slot3:4] == const:8:4)` | must | 7 |
| subobject / delta +16 bytes | address calculation | O19 | unspecified | O16 | unspecified | 5 | `(true && value:v4[unique:slot3:4] == const:8:4)` | must | 7 |

## Independent machine oracle

### MUST

- The guard's source occurrence is the +0x08 flags LOAD.
- The left operand mask is 0x0c and the right comparison value remains an independent constant occurrence.
- Schema-v11 snapshot reload preserves the mask in both the compatibility atom list and route formula.

### MAY

- The +0x10 payload read remains conditional on the exact edge carrying the masked equality.

### MUST NOT

- The INT_AND result is reported as if it were the original field value.
- The mask is dropped from the durable typed predicate.

## Unresolved frontiers

- **unsupported_value_transfer** at `typed_mask_guard/V2` / context C0 / bits [0,4): Transparent value flow stopped before every packed-field route was resolved.
