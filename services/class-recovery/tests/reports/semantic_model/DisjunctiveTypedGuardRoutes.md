# DisjunctiveTypedGuardRoutes

The same payload load is reachable through a direct first-tag match or a second-tag match after the first comparison fails. The semantic context must preserve OR between routes and AND within the second route.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `guard-route-disjunction-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 13 / 19 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 35 / 3 / 34 / 1 |
| Source instructions / exact encodings / observed bytes | 4 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `typed_guard_disjunction` | 0 / 4 | 0 B | partial | `unavailable` | 0 |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function typed_guard_disjunction

Entry: `ram:0x81c000`; graph revision: 1; operations: 13; values: 19.

### Independent source-model oracle

```c
struct GuardedAlternatives { unsigned int first; unsigned int second; unsigned int payload; };
unsigned int read_payload(GuardedAlternatives *object) {
    if (object->first == 1) return object->payload;
    if (object->second == 2) return object->payload;
    return 0;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x81c000 | 0 | INT_ADD | unique:0x81c100:8 | register:0x8:8, const:0x8:8 |
| ram:0x81c000 | 1 | LOAD | unique:0x81c108:4 | const:0x1:8, unique:0x81c100:8 |
| ram:0x81c000 | 2 | INT_EQUAL | unique:0x81c10c:1 | unique:0x81c108:4, const:0x1:4 |
| ram:0x81c000 | 3 | CBRANCH | - | const:0x81c006:8, unique:0x81c10c:1 |
| ram:0x81c001 | 0 | INT_ADD | unique:0x81c110:8 | register:0x8:8, const:0xc:8 |
| ram:0x81c001 | 1 | LOAD | unique:0x81c118:4 | const:0x1:8, unique:0x81c110:8 |
| ram:0x81c001 | 2 | INT_EQUAL | unique:0x81c11c:1 | unique:0x81c118:4, const:0x2:4 |
| ram:0x81c001 | 3 | CBRANCH | - | const:0x81c006:8, unique:0x81c11c:1 |
| ram:0x81c002 | 0 | RETURN | - | const:0x0:8 |
| ram:0x81c006 | 0 | INT_ADD | unique:0x81c120:8 | register:0x8:8, const:0x10:8 |
| ram:0x81c006 | 1 | LOAD | unique:0x81c128:4 | const:0x1:8, unique:0x81c120:8 |
| ram:0x81c006 | 2 | COPY | register:0x0:4 | unique:0x81c128:4 |
| ram:0x81c006 | 3 | RETURN | - | const:0x0:8 |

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
  B_F0_2 -->|e4 / guarded| B_F0_4
  B_F0_2 -->|e5 / guarded| B_F0_3
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 4 | `value:v2[unique:8503560:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8503560:4] != const:1:4` | no |
| 4 | 2 | 4 | `value:v5[unique:8503576:4] == const:2:4` | no |
| 5 | 2 | 3 | `value:v5[unique:8503576:4] != const:2:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 6 | 4 bytes | read | 12 | no |
| 3 | 11 | 4 bytes | read | 16 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O20 (F0/V8), O21 (F0/V9) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O20, O21 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G0 | 12 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(true && value:v2[unique:slot1:4] != const:1:4)` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `(((true && value:v2[unique:slot1:4] != const:1:4) && value:v5[unique:slot4:4] == const:2:4) &#124;&#124; (true && value:v2[unique:slot1:4] == const:1:4))` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 2 | yes | +0x8/4B / R / integer<br>+0xc/4B / R / integer | F0, F1 |
| S1 | G1 | 1 | yes | +0x10/4B / R | F2 |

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
| `O22 (typed_guard_disjunction / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (typed_guard_disjunction / op2)` |
| `O22 (typed_guard_disjunction / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (typed_guard_disjunction / op2)` |
| `O13 (typed_guard_disjunction / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (typed_guard_disjunction / op2)` |
| `O13 (typed_guard_disjunction / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (typed_guard_disjunction / op2)` |
| `O22 (typed_guard_disjunction / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O5 (typed_guard_disjunction / op6)` |
| `O22 (typed_guard_disjunction / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O5 (typed_guard_disjunction / op6)` |
| `O16 (typed_guard_disjunction / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O5 (typed_guard_disjunction / op6)` |
| `O16 (typed_guard_disjunction / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O5 (typed_guard_disjunction / op6)` |
| `O30 (typed_guard_disjunction / V18)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(((true && value:v2[unique:slot1:4] != const:1:4) && value:v5[unique:slot4:4] == const:2:4) &#124;&#124; (true && value:v2[unique:slot1:4] == const:1:4))` | `O10 (typed_guard_disjunction / op11)` |
| `O30 (typed_guard_disjunction / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `(((true && value:v2[unique:slot1:4] != const:1:4) && value:v5[unique:slot4:4] == const:2:4) &#124;&#124; (true && value:v2[unique:slot1:4] == const:1:4))` | `O10 (typed_guard_disjunction / op11)` |
| `O19 (typed_guard_disjunction / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(((true && value:v2[unique:slot1:4] != const:1:4) && value:v5[unique:slot4:4] == const:2:4) &#124;&#124; (true && value:v2[unique:slot1:4] == const:1:4))` | `O10 (typed_guard_disjunction / op11)` |
| `O19 (typed_guard_disjunction / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `(((true && value:v2[unique:slot1:4] != const:1:4) && value:v5[unique:slot4:4] == const:2:4) &#124;&#124; (true && value:v2[unique:slot1:4] == const:1:4))` | `O10 (typed_guard_disjunction / op11)` |
| `O15 (typed_guard_disjunction / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O2 (typed_guard_disjunction / op3)` |
| `O14 (typed_guard_disjunction / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O2 (typed_guard_disjunction / op3)` |
| `O15 (typed_guard_disjunction / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O3 (typed_guard_disjunction / op4)` |
| `O18 (typed_guard_disjunction / V6)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O6 (typed_guard_disjunction / op7)` |
| `O17 (typed_guard_disjunction / V5)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O6 (typed_guard_disjunction / op7)` |
| `O18 (typed_guard_disjunction / V6)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O7 (typed_guard_disjunction / op8)` |
| `O13 (typed_guard_disjunction / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (typed_guard_disjunction / op2)` |
| `O16 (typed_guard_disjunction / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O5 (typed_guard_disjunction / op6)` |
| `O19 (typed_guard_disjunction / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `(((true && value:v2[unique:slot1:4] != const:1:4) && value:v5[unique:slot4:4] == const:2:4) &#124;&#124; (true && value:v2[unique:slot1:4] == const:1:4))` | `O10 (typed_guard_disjunction / op11)` |
| `O22 (typed_guard_disjunction / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (typed_guard_disjunction / op2)` |
| `O22 (typed_guard_disjunction / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O5 (typed_guard_disjunction / op6)` |
| `O30 (typed_guard_disjunction / V18)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `(((true && value:v2[unique:slot1:4] != const:1:4) && value:v5[unique:slot4:4] == const:2:4) &#124;&#124; (true && value:v2[unique:slot1:4] == const:1:4))` | `O10 (typed_guard_disjunction / op11)` |
| `O13 (typed_guard_disjunction / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O0 (typed_guard_disjunction / op1)` |
| `O16 (typed_guard_disjunction / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O4 (typed_guard_disjunction / op5)` |
| `O16 (typed_guard_disjunction / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C8 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O4 (typed_guard_disjunction / op5)` |
| `O22 (typed_guard_disjunction / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O4 (typed_guard_disjunction / op5)` |
| `O22 (typed_guard_disjunction / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C8 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O4 (typed_guard_disjunction / op5)` |
| `O19 (typed_guard_disjunction / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C10 / `(((true && value:v2[unique:slot1:4] != const:1:4) && value:v5[unique:slot4:4] == const:2:4) &#124;&#124; (true && value:v2[unique:slot1:4] == const:1:4))` | `O9 (typed_guard_disjunction / op10)` |
| `O30 (typed_guard_disjunction / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C10 / `(((true && value:v2[unique:slot1:4] != const:1:4) && value:v5[unique:slot4:4] == const:2:4) &#124;&#124; (true && value:v2[unique:slot1:4] == const:1:4))` | `O9 (typed_guard_disjunction / op10)` |
| `O22 (typed_guard_disjunction / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C7 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O4 (typed_guard_disjunction / op5)` |
| `O22 (typed_guard_disjunction / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C8 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O4 (typed_guard_disjunction / op5)` |
| `O30 (typed_guard_disjunction / V18)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C10 / `(((true && value:v2[unique:slot1:4] != const:1:4) && value:v5[unique:slot4:4] == const:2:4) &#124;&#124; (true && value:v2[unique:slot1:4] == const:1:4))` | `O9 (typed_guard_disjunction / op10)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e3 | `!=` | O14 (32) | O25 (32) | O2 | may |
| C2 | 0 | yes | F0 | - | B1 | e2 | `==` | O14 (32) | O25 (32) | O2 | may |
| C2 | 1 | yes | F0 | - | B1 | e3 | `!=` | O14 (32) | O25 (32) | O2 | may |
| C2 | 1 | yes | F0 | - | B2 | e4 | `==` | O17 (32) | O28 (32) | O6 | may |
| C3 | 0 | yes | F0 | O30 | B1 | e2 | `==` | O14 (32) | O25 (32) | O2 | may |
| C4 | 0 | yes | F0 | O30 | B2 | e4 | `==` | O17 (32) | O28 (32) | O6 | may |
| C6 | 0 | yes | F0 | - | B1 | e3 | `!=` | O14 (32) | O25 (32) | O2 | may |
| C7 | 0 | yes | F0 | - | B1 | e3 | `!=` | O14 (32) | O25 (32) | O2 | may |
| C8 | 0 | yes | F0 | - | B1 | e3 | `!=` | O14 (32) | O25 (32) | O2 | may |
| C9 | 0 | yes | F0 | - | B1 | e2 | `==` | O14 (32) | O25 (32) | O2 | may |
| C9 | 1 | yes | F0 | - | B1 | e3 | `!=` | O14 (32) | O25 (32) | O2 | may |
| C9 | 1 | yes | F0 | - | B2 | e4 | `==` | O17 (32) | O28 (32) | O6 | may |
| C10 | 0 | yes | F0 | - | B1 | e2 | `==` | O14 (32) | O25 (32) | O2 | may |
| C10 | 1 | yes | F0 | - | B1 | e2 | `==` | O14 (32) | O25 (32) | O2 | may |
| C10 | 1 | yes | F0 | - | B1 | e3 | `!=` | O14 (32) | O25 (32) | O2 | may |
| C10 | 1 | yes | F0 | - | B2 | e4 | `==` | O17 (32) | O28 (32) | O6 | may |
| C10 | 2 | yes | F0 | - | B1 | e3 | `!=` | O14 (32) | O25 (32) | O2 | may |
| C10 | 2 | yes | F0 | - | B2 | e4 | `==` | O17 (32) | O28 (32) | O6 | may |
| C10 | 2 | yes | F0 | - | B1 | e2 | `==` | O14 (32) | O25 (32) | O2 | may |
| C10 | 3 | yes | F0 | - | B1 | e3 | `!=` | O14 (32) | O25 (32) | O2 | may |
| C10 | 3 | yes | F0 | - | B2 | e4 | `==` | O17 (32) | O28 (32) | O6 | may |
| C11 | 0 | yes | F0 | O30 | B1 | e2 | `==` | O14 (32) | O25 (32) | O2 | may |
| C11 | 1 | yes | F0 | O30 | B1 | e3 | `!=` | O14 (32) | O25 (32) | O2 | may |
| C11 | 1 | yes | F0 | O30 | B2 | e4 | `==` | O17 (32) | O28 (32) | O6 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O13["F0 / V1"]
  O14["F0 / V2"]
  O15["F0 / V3"]
  O16["F0 / V4"]
  O17["F0 / V5"]
  O18["F0 / V6"]
  O19["F0 / V7"]
  O20["F0 / V8"]
  O21["F0 / V9"]
  O22["F0 / V10"]
  O23["F0 / V11"]
  O24["F0 / V12"]
  O25["F0 / V13"]
  O27["F0 / V15"]
  O28["F0 / V16"]
  O30["F0 / V18"]
  O31["F0 / V19"]
  O22 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O13
  O22 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c1 / boundary O5| O16
  O30 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O10| O19
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O13
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O13
  O24 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O14
  O13 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O14
  O14 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O15
  O25 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O15
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O16
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O16
  O24 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O5| O17
  O16 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O5| O17
  O17 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O6| O18
  O28 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O6| O18
  O30 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O19
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O19
  O24 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O10| O20
  O19 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O10| O20
  O20 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O11| O21
  O22 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c3 / boundary O30| O30
  O22 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c4 / boundary O30| O30
  O22 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O13
  O22 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c1 / boundary O5| O16
  O30 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O10| O19
  O22 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O13
  O22 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O13
  O22 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c7 / boundary O4| O16
  O22 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c8 / boundary O4| O16
  O30 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c10 / boundary O9| O19
  O22 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O13
  O22 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O13
  O22 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c7 / boundary O4| O16
  O22 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c8 / boundary O4| O16
  O30 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c10 / boundary O9| O19
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O22 | unspecified | O13 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +12 bytes | address calculation | O22 | unspecified | O16 | unspecified | 1 | `(true && value:v2[unique:slot1:4] != const:1:4)` | must | 5 |
| address expression / delta +16 bytes | address calculation | O30 | unspecified | O19 | unspecified | 2 | `(((true && value:v2[unique:slot1:4] != const:1:4) && value:v5[unique:slot4:4] == const:2:4) || (true && value:v2[unique:slot1:4] == const:1:4))` | must | 10 |
| computed dependency | address calculation | O22 | unspecified | O13 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O23 | unspecified | O13 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O24 | unspecified | O14 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O13 | unspecified | O14 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O14 | unspecified | O15 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O25 | unspecified | O15 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O22 | unspecified | O16 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O27 | unspecified | O16 | unspecified | - | `true` | may | 4 |
| computed dependency | memory load | O24 | unspecified | O17 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O16 | unspecified | O17 | unspecified | - | `true` | may | 5 |
| computed dependency | computed | O17 | unspecified | O18 | unspecified | - | `true` | may | 6 |
| computed dependency | computed | O28 | unspecified | O18 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O30 | unspecified | O19 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O31 | unspecified | O19 | unspecified | - | `true` | may | 9 |
| computed dependency | memory load | O24 | unspecified | O20 | unspecified | - | `true` | may | 10 |
| computed dependency | memory load | O19 | unspecified | O20 | unspecified | - | `true` | may | 10 |
| exact bits | exact identity | O20 | [0,32) | O21 | [0,32) | - | `true` | must | 11 |
| PHI alternative | PHI alternative | O22 | unspecified | O30 | unspecified | 3 | `value:v2[unique:slot1:4] == const:1:4` | may | 30 |
| PHI alternative | PHI alternative | O22 | unspecified | O30 | unspecified | 4 | `value:v5[unique:slot4:4] == const:2:4` | may | 30 |
| subobject / delta +8 bytes | address calculation | O22 | unspecified | O13 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +12 bytes | address calculation | O22 | unspecified | O16 | unspecified | 1 | `(true && value:v2[unique:slot1:4] != const:1:4)` | must | 5 |
| subobject / delta +16 bytes | address calculation | O30 | unspecified | O19 | unspecified | 2 | `(((true && value:v2[unique:slot1:4] != const:1:4) && value:v5[unique:slot4:4] == const:2:4) || (true && value:v2[unique:slot1:4] == const:1:4))` | must | 10 |
| address expression / delta +8 bytes | address calculation | O22 | unspecified | O13 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O22 | unspecified | O13 | unspecified | 1 | `(true && value:v2[unique:slot1:4] != const:1:4)` | must | 0 |
| address expression / delta +12 bytes | address calculation | O22 | unspecified | O16 | unspecified | 7 | `(true && value:v2[unique:slot1:4] != const:1:4)` | must | 4 |
| address expression / delta +12 bytes | address calculation | O22 | unspecified | O16 | unspecified | 8 | `(true && value:v2[unique:slot1:4] != const:1:4)` | must | 4 |
| address expression / delta +16 bytes | address calculation | O30 | unspecified | O19 | unspecified | 10 | `(((true && value:v2[unique:slot1:4] != const:1:4) && value:v5[unique:slot4:4] == const:2:4) || (true && value:v2[unique:slot1:4] == const:1:4))` | must | 9 |
| subobject / delta +8 bytes | address calculation | O22 | unspecified | O13 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O22 | unspecified | O13 | unspecified | 1 | `(true && value:v2[unique:slot1:4] != const:1:4)` | must | 0 |
| subobject / delta +12 bytes | address calculation | O22 | unspecified | O16 | unspecified | 7 | `(true && value:v2[unique:slot1:4] != const:1:4)` | must | 4 |
| subobject / delta +12 bytes | address calculation | O22 | unspecified | O16 | unspecified | 8 | `(true && value:v2[unique:slot1:4] != const:1:4)` | must | 4 |
| subobject / delta +16 bytes | address calculation | O30 | unspecified | O19 | unspecified | 10 | `(((true && value:v2[unique:slot1:4] != const:1:4) && value:v5[unique:slot4:4] == const:2:4) || (true && value:v2[unique:slot1:4] == const:1:4))` | must | 9 |

## Independent machine oracle

### MUST

- The direct route retains first == 1.
- The nested route retains first != 1 AND second == 2.
- Both route groupings survive a value-only snapshot round trip.

### MAY

- Both alternatives are edge-qualified feasible paths, not a global MUST classification.

### MUST NOT

- Flattening the three guard atoms into one conjunction.
- Dropping the first-branch fallthrough predicate from the second route.

## Unresolved frontiers

- **unclassified_local_discriminator_guard** at `typed_guard_disjunction/V10` / G0: Same-object discriminator and caller-context analysis returned an open frontier.
