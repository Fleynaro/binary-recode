# S1_7InequalityAndGuardSubjectIdentity

The report contrasts a same-object `kind != 1` payload guard with a payload read on p that is guarded by q.kind == 1. Typed predicate rows preserve the exact LOAD subject so consumers cannot turn exclusion of one tag into a concrete variant or transfer q's condition onto p.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `s1-7-guard-subjects-v1` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 2 / 17 / 26 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 4 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 41 / 4 / 40 / 1 |
| Source instructions / exact encodings / observed bytes | 6 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `s1_7_unrelated_guard_subject` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `s1_7_not_equal_guard` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function s1_7_not_equal_guard

Entry: `ram:0x823000`; graph revision: 1; operations: 9; values: 13.

### Independent source-model oracle

```c
struct TaggedRecord { unsigned int kind; unsigned int payload; };
unsigned int read_when_not_one(TaggedRecord *p) {
    if (p->kind != 1) return p->payload;
    return 0;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x823000 | 0 | INT_ADD | unique:0x823100:8 | register:0x8:8, const:0x8:8 |
| ram:0x823000 | 1 | LOAD | unique:0x823108:4 | const:0x1:8, unique:0x823100:8 |
| ram:0x823000 | 2 | INT_NOTEQUAL | unique:0x82310c:1 | unique:0x823108:4, const:0x1:4 |
| ram:0x823000 | 3 | CBRANCH | - | const:0x823003:8, unique:0x82310c:1 |
| ram:0x823001 | 0 | RETURN | - | const:0x0:8 |
| ram:0x823003 | 0 | INT_ADD | unique:0x823110:8 | register:0x8:8, const:0x10:8 |
| ram:0x823003 | 1 | LOAD | unique:0x823118:4 | const:0x1:8, unique:0x823110:8 |
| ram:0x823003 | 2 | COPY | register:0x0:4 | unique:0x823118:4 |
| ram:0x823003 | 3 | RETURN | - | const:0x0:8 |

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
| 2 | 1 | 3 | `value:v2[unique:8532232:4] != const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8532232:4] == const:1:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 7 | 4 bytes | read | 16 | no |

## Function s1_7_unrelated_guard_subject

Entry: `ram:0x824000`; graph revision: 2; operations: 8; values: 13.

### Independent source-model oracle

```c
struct P { unsigned int payload_at_0x30; };
struct Q { unsigned int kind; };
unsigned int guarded_by_other_object(P *p, Q *q) {
    if (q->kind == 1) return p->payload_at_0x30;
    return 0;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x824000 | 0 | INT_ADD | unique:0x824100:8 | register:0x10:8, const:0x4:8 |
| ram:0x824000 | 1 | LOAD | unique:0x824108:4 | const:0x1:8, unique:0x824100:8 |
| ram:0x824000 | 2 | INT_EQUAL | unique:0x82410c:1 | unique:0x824108:4, const:0x1:4 |
| ram:0x824000 | 3 | CBRANCH | - | const:0x824003:8, unique:0x82410c:1 |
| ram:0x824001 | 0 | RETURN | - | const:0x0:8 |
| ram:0x824003 | 0 | INT_ADD | unique:0x824110:8 | register:0x8:8, const:0x30:8 |
| ram:0x824003 | 1 | LOAD | unique:0x824118:4 | const:0x1:8, unique:0x824110:8 |
| ram:0x824003 | 2 | RETURN | - | const:0x0:8 |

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
| 2 | 1 | 3 | `value:v2[unique:8536328:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8536328:4] != const:1:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 4 | no |
| 2 | 7 | 4 bytes | read | 48 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O34 (F1/V5), O35 (F1/V6) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O34, O35 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 4 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G1 | 48 | 4 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G2 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G2 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v2[unique:slot1:4] != const:1:4)` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x4/4B / R / integer | F0 |
| S1 | G1 | 1 | yes | +0x30/4B / R | F1 |
| S2 | G2 | 2 | yes | +0x8/4B / R / integer<br>+0x10/4B / R | F2, F3 |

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
| G6 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O13 (s1_7_unrelated_guard_subject / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (s1_7_unrelated_guard_subject / op2)` |
| `O13 (s1_7_unrelated_guard_subject / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (s1_7_unrelated_guard_subject / op2)` |
| `O8 (s1_7_unrelated_guard_subject / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (s1_7_unrelated_guard_subject / op2)` |
| `O8 (s1_7_unrelated_guard_subject / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (s1_7_unrelated_guard_subject / op2)` |
| `O19 (s1_7_unrelated_guard_subject / V12)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (s1_7_unrelated_guard_subject / op7)` |
| `O19 (s1_7_unrelated_guard_subject / V12)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (s1_7_unrelated_guard_subject / op7)` |
| `O11 (s1_7_unrelated_guard_subject / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (s1_7_unrelated_guard_subject / op7)` |
| `O11 (s1_7_unrelated_guard_subject / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (s1_7_unrelated_guard_subject / op7)` |
| `O36 (s1_7_not_equal_guard / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O22 (s1_7_not_equal_guard / op2)` |
| `O36 (s1_7_not_equal_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O22 (s1_7_not_equal_guard / op2)` |
| `O30 (s1_7_not_equal_guard / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O22 (s1_7_not_equal_guard / op2)` |
| `O30 (s1_7_not_equal_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O22 (s1_7_not_equal_guard / op2)` |
| `O36 (s1_7_not_equal_guard / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O27 (s1_7_not_equal_guard / op7)` |
| `O36 (s1_7_not_equal_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O27 (s1_7_not_equal_guard / op7)` |
| `O33 (s1_7_not_equal_guard / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O27 (s1_7_not_equal_guard / op7)` |
| `O33 (s1_7_not_equal_guard / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O27 (s1_7_not_equal_guard / op7)` |
| `O10 (s1_7_unrelated_guard_subject / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O2 (s1_7_unrelated_guard_subject / op3)` |
| `O9 (s1_7_unrelated_guard_subject / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O2 (s1_7_unrelated_guard_subject / op3)` |
| `O10 (s1_7_unrelated_guard_subject / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O3 (s1_7_unrelated_guard_subject / op4)` |
| `O32 (s1_7_not_equal_guard / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O23 (s1_7_not_equal_guard / op3)` |
| `O31 (s1_7_not_equal_guard / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O23 (s1_7_not_equal_guard / op3)` |
| `O32 (s1_7_not_equal_guard / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O24 (s1_7_not_equal_guard / op4)` |
| `O8 (s1_7_unrelated_guard_subject / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (s1_7_unrelated_guard_subject / op2)` |
| `O11 (s1_7_unrelated_guard_subject / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (s1_7_unrelated_guard_subject / op7)` |
| `O30 (s1_7_not_equal_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O22 (s1_7_not_equal_guard / op2)` |
| `O33 (s1_7_not_equal_guard / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O27 (s1_7_not_equal_guard / op7)` |
| `O13 (s1_7_unrelated_guard_subject / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (s1_7_unrelated_guard_subject / op2)` |
| `O19 (s1_7_unrelated_guard_subject / V12)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (s1_7_unrelated_guard_subject / op7)` |
| `O36 (s1_7_not_equal_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O22 (s1_7_not_equal_guard / op2)` |
| `O36 (s1_7_not_equal_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O27 (s1_7_not_equal_guard / op7)` |
| `O11 (s1_7_unrelated_guard_subject / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C6 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (s1_7_unrelated_guard_subject / op6)` |
| `O19 (s1_7_unrelated_guard_subject / V12)` | data pointer | 64 bits | whole value | upper requirement | none | must | C6 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (s1_7_unrelated_guard_subject / op6)` |
| `O30 (s1_7_not_equal_guard / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O21 (s1_7_not_equal_guard / op1)` |
| `O33 (s1_7_not_equal_guard / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C9 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O26 (s1_7_not_equal_guard / op6)` |
| `O33 (s1_7_not_equal_guard / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C10 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O26 (s1_7_not_equal_guard / op6)` |
| `O36 (s1_7_not_equal_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C9 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O26 (s1_7_not_equal_guard / op6)` |
| `O36 (s1_7_not_equal_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C10 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O26 (s1_7_not_equal_guard / op6)` |
| `O19 (s1_7_unrelated_guard_subject / V12)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C6 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (s1_7_unrelated_guard_subject / op6)` |
| `O36 (s1_7_not_equal_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C9 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O26 (s1_7_not_equal_guard / op6)` |
| `O36 (s1_7_not_equal_guard / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C10 / `(true && value:v2[unique:slot1:4] != const:1:4)` | `O26 (s1_7_not_equal_guard / op6)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e2 | `==` | O9 (32) | O16 (32) | O2 | may |
| C3 | 0 | yes | F1 | - | B1 | e2 | `!=` | O31 (32) | O39 (32) | O23 | may |
| C5 | 0 | yes | F0 | - | B1 | e2 | `==` | O9 (32) | O16 (32) | O2 | may |
| C6 | 0 | yes | F0 | - | B1 | e2 | `==` | O9 (32) | O16 (32) | O2 | may |
| C8 | 0 | yes | F1 | - | B1 | e2 | `!=` | O31 (32) | O39 (32) | O23 | may |
| C9 | 0 | yes | F1 | - | B1 | e2 | `!=` | O31 (32) | O39 (32) | O23 | may |
| C10 | 0 | yes | F1 | - | B1 | e2 | `!=` | O31 (32) | O39 (32) | O23 | may |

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
  O19["F0 / V12"]
  O20["F0 / V13"]
  O30["F1 / V1"]
  O31["F1 / V2"]
  O32["F1 / V3"]
  O33["F1 / V4"]
  O34["F1 / V5"]
  O35["F1 / V6"]
  O36["F1 / V7"]
  O37["F1 / V8"]
  O38["F1 / V9"]
  O39["F1 / V10"]
  O42["F1 / V13"]
  O13 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O8
  O19 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O11
  O36 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O22| O30
  O36 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O27| O33
  O13 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O8
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O8
  O15 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O9
  O8 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O9
  O9 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O10
  O16 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O10
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O11
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O11
  O15 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O12
  O11 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O12
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O30
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O30
  O38 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O22| O31
  O30 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O22| O31
  O31 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O23| O32
  O39 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O23| O32
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O26| O33
  O42 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O26| O33
  O38 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O27| O34
  O33 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O27| O34
  O34 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O28| O35
  O13 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O8
  O19 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O11
  O36 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O22| O30
  O36 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O27| O33
  O13 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O8
  O19 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c6 / boundary O5| O11
  O36 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O21| O30
  O36 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O21| O30
  O36 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c9 / boundary O26| O33
  O36 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c10 / boundary O26| O33
  O13 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O8
  O19 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c6 / boundary O5| O11
  O36 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O21| O30
  O36 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O21| O30
  O36 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c9 / boundary O26| O33
  O36 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c10 / boundary O26| O33
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +4 bytes | address calculation | O13 | unspecified | O8 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +48 bytes | address calculation | O19 | unspecified | O11 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 6 |
| address expression / delta +8 bytes | address calculation | O36 | unspecified | O30 | unspecified | 2 | `true` | must | 22 |
| address expression / delta +16 bytes | address calculation | O36 | unspecified | O33 | unspecified | 3 | `(true && value:v2[unique:slot1:4] != const:1:4)` | must | 27 |
| computed dependency | address calculation | O13 | unspecified | O8 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O14 | unspecified | O8 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O15 | unspecified | O9 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O8 | unspecified | O9 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O9 | unspecified | O10 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O16 | unspecified | O10 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O19 | unspecified | O11 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O20 | unspecified | O11 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O15 | unspecified | O12 | unspecified | - | `true` | may | 6 |
| computed dependency | memory load | O11 | unspecified | O12 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O36 | unspecified | O30 | unspecified | - | `true` | may | 21 |
| computed dependency | address calculation | O37 | unspecified | O30 | unspecified | - | `true` | may | 21 |
| computed dependency | memory load | O38 | unspecified | O31 | unspecified | - | `true` | may | 22 |
| computed dependency | memory load | O30 | unspecified | O31 | unspecified | - | `true` | may | 22 |
| computed dependency | computed | O31 | unspecified | O32 | unspecified | - | `true` | may | 23 |
| computed dependency | computed | O39 | unspecified | O32 | unspecified | - | `true` | may | 23 |
| computed dependency | address calculation | O36 | unspecified | O33 | unspecified | - | `true` | may | 26 |
| computed dependency | address calculation | O42 | unspecified | O33 | unspecified | - | `true` | may | 26 |
| computed dependency | memory load | O38 | unspecified | O34 | unspecified | - | `true` | may | 27 |
| computed dependency | memory load | O33 | unspecified | O34 | unspecified | - | `true` | may | 27 |
| exact bits | exact identity | O34 | [0,32) | O35 | [0,32) | - | `true` | must | 28 |
| subobject / delta +4 bytes | address calculation | O13 | unspecified | O8 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +48 bytes | address calculation | O19 | unspecified | O11 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 6 |
| subobject / delta +8 bytes | address calculation | O36 | unspecified | O30 | unspecified | 2 | `true` | must | 22 |
| subobject / delta +16 bytes | address calculation | O36 | unspecified | O33 | unspecified | 3 | `(true && value:v2[unique:slot1:4] != const:1:4)` | must | 27 |
| address expression / delta +4 bytes | address calculation | O13 | unspecified | O8 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +48 bytes | address calculation | O19 | unspecified | O11 | unspecified | 6 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 5 |
| address expression / delta +8 bytes | address calculation | O36 | unspecified | O30 | unspecified | 2 | `true` | must | 21 |
| address expression / delta +8 bytes | address calculation | O36 | unspecified | O30 | unspecified | 3 | `(true && value:v2[unique:slot1:4] != const:1:4)` | must | 21 |
| address expression / delta +16 bytes | address calculation | O36 | unspecified | O33 | unspecified | 9 | `(true && value:v2[unique:slot1:4] != const:1:4)` | must | 26 |
| address expression / delta +16 bytes | address calculation | O36 | unspecified | O33 | unspecified | 10 | `(true && value:v2[unique:slot1:4] != const:1:4)` | must | 26 |
| subobject / delta +4 bytes | address calculation | O13 | unspecified | O8 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +48 bytes | address calculation | O19 | unspecified | O11 | unspecified | 6 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 5 |
| subobject / delta +8 bytes | address calculation | O36 | unspecified | O30 | unspecified | 2 | `true` | must | 21 |
| subobject / delta +8 bytes | address calculation | O36 | unspecified | O30 | unspecified | 3 | `(true && value:v2[unique:slot1:4] != const:1:4)` | must | 21 |
| subobject / delta +16 bytes | address calculation | O36 | unspecified | O33 | unspecified | 9 | `(true && value:v2[unique:slot1:4] != const:1:4)` | must | 26 |
| subobject / delta +16 bytes | address calculation | O36 | unspecified | O33 | unspecified | 10 | `(true && value:v2[unique:slot1:4] != const:1:4)` | must | 26 |

## Independent machine oracle

### MUST

- The `not_equal` atom is retained with its exact discriminator LOAD and does not create a concrete tag value.
- The second payload field is guarded by the value occurrence loaded from q+4, while its owner remains p.
- Global DFG discriminator analysis returns no p variant evidence for the q.kind guard.

### MAY

- The `kind != 1` path remains useful history but leaves the set of possible discriminator values open.

### MUST NOT

- `kind != 1` is reported as `kind == 1` or as any single alternative class.
- q.kind == 1 is used to refine p's field group without a same-object proof.

## Unresolved frontiers

- **unclassified_local_discriminator_guard** at `s1_7_not_equal_guard/V7` / G2: Same-object discriminator and caller-context analysis returned an open frontier.
