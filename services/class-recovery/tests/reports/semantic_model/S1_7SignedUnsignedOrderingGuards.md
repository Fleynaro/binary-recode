# S1_7SignedUnsignedOrderingGuards

The guards compare object fields with signed and unsigned ordering. One payload executes on the taken edge; the other executes after the unsigned comparison fails.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `signed-unsigned-ordering-guards-v1` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 2 / 18 / 26 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 4 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 46 / 4 / 44 / 2 |
| Source instructions / exact encodings / observed bytes | 6 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `unsigned_fallthrough_guard` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `signed_ordering_guard` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function signed_ordering_guard

Entry: `ram:0x821000`; graph revision: 1; operations: 9; values: 13.

### Independent source-model oracle

```c
struct SignedRecord { int discriminator; unsigned int payload; };
unsigned int read_if_negative(SignedRecord *object) {
    if (object->discriminator < 0) return object->payload;
    return 0;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x821000 | 0 | INT_ADD | unique:0x821100:8 | register:0x8:8, const:0x8:8 |
| ram:0x821000 | 1 | LOAD | unique:0x821108:4 | const:0x1:8, unique:0x821100:8 |
| ram:0x821000 | 2 | INT_SLESS | unique:0x82110c:1 | unique:0x821108:4, const:0x0:4 |
| ram:0x821000 | 3 | CBRANCH | - | const:0x821003:8, unique:0x82110c:1 |
| ram:0x821001 | 0 | RETURN | - | const:0x0:8 |
| ram:0x821003 | 0 | INT_ADD | unique:0x821110:8 | register:0x8:8, const:0x10:8 |
| ram:0x821003 | 1 | LOAD | unique:0x821118:4 | const:0x1:8, unique:0x821110:8 |
| ram:0x821003 | 2 | COPY | register:0x0:4 | unique:0x821118:4 |
| ram:0x821003 | 3 | RETURN | - | const:0x0:8 |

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
| 2 | 1 | 3 | `value:v2[unique:8524040:4] <s const:0:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8524040:4] >=s const:0:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 7 | 4 bytes | read | 16 | no |

## Function unsigned_fallthrough_guard

Entry: `ram:0x822000`; graph revision: 2; operations: 9; values: 13.

### Independent source-model oracle

```c
struct UnsignedRecord { unsigned int discriminator; unsigned int payload; };
unsigned int read_if_at_least_five(UnsignedRecord *object) {
    if (object->discriminator < 5) return 0;
    return object->payload;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x822000 | 0 | INT_ADD | unique:0x822100:8 | register:0x8:8, const:0x8:8 |
| ram:0x822000 | 1 | LOAD | unique:0x822108:4 | const:0x1:8, unique:0x822100:8 |
| ram:0x822000 | 2 | INT_LESS | unique:0x82210c:1 | unique:0x822108:4, const:0x5:4 |
| ram:0x822000 | 3 | CBRANCH | - | const:0x822003:8, unique:0x82210c:1 |
| ram:0x822003 | 0 | RETURN | - | const:0x0:8 |
| ram:0x822001 | 0 | INT_ADD | unique:0x822110:8 | register:0x8:8, const:0x10:8 |
| ram:0x822001 | 1 | LOAD | unique:0x822118:4 | const:0x1:8, unique:0x822110:8 |
| ram:0x822001 | 2 | COPY | register:0x0:4 | unique:0x822118:4 |
| ram:0x822001 | 3 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F1([function entry])
  B_F1_1["block 1"]
  B_F1_2["block 2"]
  B_F1_3["block 3"]
  ENTRY_F1 -->|entry e1| B_F1_1
  B_F1_1 -->|e2 / guarded| B_F1_3
  B_F1_1 -->|e3 / guarded| B_F1_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:8528136:4] <u const:5:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8528136:4] >=u const:5:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 6 | 4 bytes | read | 16 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O13 (F0/V5), O14 (F0/V6) |
| 1 | O35 (F1/V5), O36 (F1/V6) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O13, O14 | `copy.same-width.bits.v1` |
| 1 | O35, O36 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G0 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v2[unique:slot1:4] >=u const:5:4)` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v2[unique:slot1:4] <s const:0:4)` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G1 | 2 | yes | +0x8/4B / R / integer<br>+0x10/4B / R | F0, F1, F2, F3 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |
| G5 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O15 (unsigned_fallthrough_guard / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (unsigned_fallthrough_guard / op2)` |
| `O15 (unsigned_fallthrough_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (unsigned_fallthrough_guard / op2)` |
| `O9 (unsigned_fallthrough_guard / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (unsigned_fallthrough_guard / op2)` |
| `O9 (unsigned_fallthrough_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (unsigned_fallthrough_guard / op2)` |
| `O15 (unsigned_fallthrough_guard / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] >=u const:5:4)` | `O5 (unsigned_fallthrough_guard / op6)` |
| `O15 (unsigned_fallthrough_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] >=u const:5:4)` | `O5 (unsigned_fallthrough_guard / op6)` |
| `O12 (unsigned_fallthrough_guard / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] >=u const:5:4)` | `O5 (unsigned_fallthrough_guard / op6)` |
| `O12 (unsigned_fallthrough_guard / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] >=u const:5:4)` | `O5 (unsigned_fallthrough_guard / op6)` |
| `O37 (signed_ordering_guard / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O23 (signed_ordering_guard / op2)` |
| `O37 (signed_ordering_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O23 (signed_ordering_guard / op2)` |
| `O31 (signed_ordering_guard / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O23 (signed_ordering_guard / op2)` |
| `O31 (signed_ordering_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O23 (signed_ordering_guard / op2)` |
| `O37 (signed_ordering_guard / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] <s const:0:4)` | `O28 (signed_ordering_guard / op7)` |
| `O37 (signed_ordering_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v2[unique:slot1:4] <s const:0:4)` | `O28 (signed_ordering_guard / op7)` |
| `O34 (signed_ordering_guard / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] <s const:0:4)` | `O28 (signed_ordering_guard / op7)` |
| `O34 (signed_ordering_guard / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v2[unique:slot1:4] <s const:0:4)` | `O28 (signed_ordering_guard / op7)` |
| `O11 (unsigned_fallthrough_guard / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O2 (unsigned_fallthrough_guard / op3)` |
| `O10 (unsigned_fallthrough_guard / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O2 (unsigned_fallthrough_guard / op3)` |
| `O11 (unsigned_fallthrough_guard / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O3 (unsigned_fallthrough_guard / op4)` |
| `O33 (signed_ordering_guard / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O24 (signed_ordering_guard / op3)` |
| `O32 (signed_ordering_guard / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O24 (signed_ordering_guard / op3)` |
| `O33 (signed_ordering_guard / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O25 (signed_ordering_guard / op4)` |
| `O9 (unsigned_fallthrough_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (unsigned_fallthrough_guard / op2)` |
| `O12 (unsigned_fallthrough_guard / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v2[unique:slot1:4] >=u const:5:4)` | `O5 (unsigned_fallthrough_guard / op6)` |
| `O31 (signed_ordering_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O23 (signed_ordering_guard / op2)` |
| `O34 (signed_ordering_guard / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(true && value:v2[unique:slot1:4] <s const:0:4)` | `O28 (signed_ordering_guard / op7)` |
| `O15 (unsigned_fallthrough_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (unsigned_fallthrough_guard / op2)` |
| `O15 (unsigned_fallthrough_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v2[unique:slot1:4] >=u const:5:4)` | `O5 (unsigned_fallthrough_guard / op6)` |
| `O37 (signed_ordering_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O23 (signed_ordering_guard / op2)` |
| `O37 (signed_ordering_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(true && value:v2[unique:slot1:4] <s const:0:4)` | `O28 (signed_ordering_guard / op7)` |
| `O9 (unsigned_fallthrough_guard / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] >=u const:5:4)` | `O0 (unsigned_fallthrough_guard / op1)` |
| `O12 (unsigned_fallthrough_guard / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C6 / `(true && value:v2[unique:slot1:4] >=u const:5:4)` | `O4 (unsigned_fallthrough_guard / op5)` |
| `O12 (unsigned_fallthrough_guard / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `(true && value:v2[unique:slot1:4] >=u const:5:4)` | `O4 (unsigned_fallthrough_guard / op5)` |
| `O15 (unsigned_fallthrough_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C6 / `(true && value:v2[unique:slot1:4] >=u const:5:4)` | `O4 (unsigned_fallthrough_guard / op5)` |
| `O15 (unsigned_fallthrough_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `(true && value:v2[unique:slot1:4] >=u const:5:4)` | `O4 (unsigned_fallthrough_guard / op5)` |
| `O31 (signed_ordering_guard / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] <s const:0:4)` | `O22 (signed_ordering_guard / op1)` |
| `O34 (signed_ordering_guard / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C10 / `(true && value:v2[unique:slot1:4] <s const:0:4)` | `O27 (signed_ordering_guard / op6)` |
| `O34 (signed_ordering_guard / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C11 / `(true && value:v2[unique:slot1:4] <s const:0:4)` | `O27 (signed_ordering_guard / op6)` |
| `O37 (signed_ordering_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C10 / `(true && value:v2[unique:slot1:4] <s const:0:4)` | `O27 (signed_ordering_guard / op6)` |
| `O37 (signed_ordering_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C11 / `(true && value:v2[unique:slot1:4] <s const:0:4)` | `O27 (signed_ordering_guard / op6)` |
| `O15 (unsigned_fallthrough_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C6 / `(true && value:v2[unique:slot1:4] >=u const:5:4)` | `O4 (unsigned_fallthrough_guard / op5)` |
| `O15 (unsigned_fallthrough_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C7 / `(true && value:v2[unique:slot1:4] >=u const:5:4)` | `O4 (unsigned_fallthrough_guard / op5)` |
| `O37 (signed_ordering_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C10 / `(true && value:v2[unique:slot1:4] <s const:0:4)` | `O27 (signed_ordering_guard / op6)` |
| `O37 (signed_ordering_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C11 / `(true && value:v2[unique:slot1:4] <s const:0:4)` | `O27 (signed_ordering_guard / op6)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e3 | `>= unsigned` | O10 (32) | O18 (32) | O2 | may |
| C3 | 0 | yes | F1 | - | B1 | e2 | `< signed` | O32 (32) | O40 (32) | O24 | may |
| C5 | 0 | yes | F0 | - | B1 | e3 | `>= unsigned` | O10 (32) | O18 (32) | O2 | may |
| C6 | 0 | yes | F0 | - | B1 | e3 | `>= unsigned` | O10 (32) | O18 (32) | O2 | may |
| C7 | 0 | yes | F0 | - | B1 | e3 | `>= unsigned` | O10 (32) | O18 (32) | O2 | may |
| C9 | 0 | yes | F1 | - | B1 | e2 | `< signed` | O32 (32) | O40 (32) | O24 | may |
| C10 | 0 | yes | F1 | - | B1 | e2 | `< signed` | O32 (32) | O40 (32) | O24 | may |
| C11 | 0 | yes | F1 | - | B1 | e2 | `< signed` | O32 (32) | O40 (32) | O24 | may |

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
  O20["F0 / V12"]
  O31["F1 / V1"]
  O32["F1 / V2"]
  O33["F1 / V3"]
  O34["F1 / V4"]
  O35["F1 / V5"]
  O36["F1 / V6"]
  O37["F1 / V7"]
  O38["F1 / V8"]
  O39["F1 / V9"]
  O40["F1 / V10"]
  O43["F1 / V13"]
  O15 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O9
  O15 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O5| O12
  O37 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O31
  O37 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O28| O34
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O9
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O9
  O17 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O10
  O9 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O10
  O10 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O11
  O18 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O11
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O12
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O12
  O17 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O5| O13
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O5| O13
  O13 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O6| O14
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O31
  O38 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O31
  O39 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O23| O32
  O31 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O23| O32
  O32 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O24| O33
  O40 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O24| O33
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O34
  O43 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O34
  O39 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O28| O35
  O34 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O28| O35
  O35 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O29| O36
  O15 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O9
  O15 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O5| O12
  O37 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O31
  O37 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O28| O34
  O15 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O9
  O15 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O9
  O15 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c6 / boundary O4| O12
  O15 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c7 / boundary O4| O12
  O37 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O22| O31
  O37 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O22| O31
  O37 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c10 / boundary O27| O34
  O37 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c11 / boundary O27| O34
  O15 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O9
  O15 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O9
  O15 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c6 / boundary O4| O12
  O15 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c7 / boundary O4| O12
  O37 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O22| O31
  O37 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O22| O31
  O37 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c10 / boundary O27| O34
  O37 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c11 / boundary O27| O34
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O15 | unspecified | O9 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O15 | unspecified | O12 | unspecified | 1 | `(true && value:v2[unique:slot1:4] >=u const:5:4)` | must | 5 |
| address expression / delta +8 bytes | address calculation | O37 | unspecified | O31 | unspecified | 2 | `true` | must | 23 |
| address expression / delta +16 bytes | address calculation | O37 | unspecified | O34 | unspecified | 3 | `(true && value:v2[unique:slot1:4] <s const:0:4)` | must | 28 |
| computed dependency | address calculation | O15 | unspecified | O9 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O16 | unspecified | O9 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O17 | unspecified | O10 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O9 | unspecified | O10 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O10 | unspecified | O11 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O18 | unspecified | O11 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O15 | unspecified | O12 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O20 | unspecified | O12 | unspecified | - | `true` | may | 4 |
| computed dependency | memory load | O17 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O12 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| exact bits | exact identity | O13 | [0,32) | O14 | [0,32) | - | `true` | must | 6 |
| computed dependency | address calculation | O37 | unspecified | O31 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O38 | unspecified | O31 | unspecified | - | `true` | may | 22 |
| computed dependency | memory load | O39 | unspecified | O32 | unspecified | - | `true` | may | 23 |
| computed dependency | memory load | O31 | unspecified | O32 | unspecified | - | `true` | may | 23 |
| computed dependency | computed | O32 | unspecified | O33 | unspecified | - | `true` | may | 24 |
| computed dependency | computed | O40 | unspecified | O33 | unspecified | - | `true` | may | 24 |
| computed dependency | address calculation | O37 | unspecified | O34 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O43 | unspecified | O34 | unspecified | - | `true` | may | 27 |
| computed dependency | memory load | O39 | unspecified | O35 | unspecified | - | `true` | may | 28 |
| computed dependency | memory load | O34 | unspecified | O35 | unspecified | - | `true` | may | 28 |
| exact bits | exact identity | O35 | [0,32) | O36 | [0,32) | - | `true` | must | 29 |
| subobject / delta +8 bytes | address calculation | O15 | unspecified | O9 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +16 bytes | address calculation | O15 | unspecified | O12 | unspecified | 1 | `(true && value:v2[unique:slot1:4] >=u const:5:4)` | must | 5 |
| subobject / delta +8 bytes | address calculation | O37 | unspecified | O31 | unspecified | 2 | `true` | must | 23 |
| subobject / delta +16 bytes | address calculation | O37 | unspecified | O34 | unspecified | 3 | `(true && value:v2[unique:slot1:4] <s const:0:4)` | must | 28 |
| address expression / delta +8 bytes | address calculation | O15 | unspecified | O9 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O15 | unspecified | O9 | unspecified | 1 | `(true && value:v2[unique:slot1:4] >=u const:5:4)` | must | 0 |
| address expression / delta +16 bytes | address calculation | O15 | unspecified | O12 | unspecified | 6 | `(true && value:v2[unique:slot1:4] >=u const:5:4)` | must | 4 |
| address expression / delta +16 bytes | address calculation | O15 | unspecified | O12 | unspecified | 7 | `(true && value:v2[unique:slot1:4] >=u const:5:4)` | must | 4 |
| address expression / delta +8 bytes | address calculation | O37 | unspecified | O31 | unspecified | 2 | `true` | must | 22 |
| address expression / delta +8 bytes | address calculation | O37 | unspecified | O31 | unspecified | 3 | `(true && value:v2[unique:slot1:4] <s const:0:4)` | must | 22 |
| address expression / delta +16 bytes | address calculation | O37 | unspecified | O34 | unspecified | 10 | `(true && value:v2[unique:slot1:4] <s const:0:4)` | must | 27 |
| address expression / delta +16 bytes | address calculation | O37 | unspecified | O34 | unspecified | 11 | `(true && value:v2[unique:slot1:4] <s const:0:4)` | must | 27 |
| subobject / delta +8 bytes | address calculation | O15 | unspecified | O9 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O15 | unspecified | O9 | unspecified | 1 | `(true && value:v2[unique:slot1:4] >=u const:5:4)` | must | 0 |
| subobject / delta +16 bytes | address calculation | O15 | unspecified | O12 | unspecified | 6 | `(true && value:v2[unique:slot1:4] >=u const:5:4)` | must | 4 |
| subobject / delta +16 bytes | address calculation | O15 | unspecified | O12 | unspecified | 7 | `(true && value:v2[unique:slot1:4] >=u const:5:4)` | must | 4 |
| subobject / delta +8 bytes | address calculation | O37 | unspecified | O31 | unspecified | 2 | `true` | must | 22 |
| subobject / delta +8 bytes | address calculation | O37 | unspecified | O31 | unspecified | 3 | `(true && value:v2[unique:slot1:4] <s const:0:4)` | must | 22 |
| subobject / delta +16 bytes | address calculation | O37 | unspecified | O34 | unspecified | 10 | `(true && value:v2[unique:slot1:4] <s const:0:4)` | must | 27 |
| subobject / delta +16 bytes | address calculation | O37 | unspecified | O34 | unspecified | 11 | `(true && value:v2[unique:slot1:4] <s const:0:4)` | must | 27 |

## Independent machine oracle

### MUST

- The signed field comparison remains signed-less with a 32-bit operand width.
- The unsigned payload's fallthrough route is unsigned-greater-or-equal to 5.
- Each guard's left occurrence is the discriminator LOAD from the same function.

### MAY

- The predicates are edge-qualified scalar constraints, not global class discriminators.

### MUST NOT

- Signed comparison is not rewritten as unsigned ordering.
- Fallthrough is not mislabeled with the unsigned-less source predicate.
- Ordering guards do not fabricate equality or SameType relations.

## Unresolved frontiers

- **unclassified_local_discriminator_guard** at `unsigned_fallthrough_guard/V7` / G0: Same-object discriminator and caller-context analysis returned an open frontier.
- **unclassified_local_discriminator_guard** at `signed_ordering_guard/V7` / G1: Same-object discriminator and caller-context analysis returned an open frontier.
