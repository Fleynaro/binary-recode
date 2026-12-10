# TypedGuardContextClassRecovery

Two functions use the same tag comparison text. The model must retain the actual SSA LOAD operand and exact CFG edge in function-scoped typed contexts.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `typed-guard-context-fixture-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 1 |
| Completeness | complete |
| Functions / operations / values | 2 / 18 / 26 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 4 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 46 / 4 / 44 / 0 |
| Source instructions / exact encodings / observed bytes | 6 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `typed_guard_first` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `typed_guard_second` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-c4e78040f41cac6a...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-d6287425deace9f6...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-9ccc1c13261a1664...` |
| Derived complete image-set identity | `unavailable` |
| Known mapped bytes / regions / relocations | 4 B / 1 / 0 |
| All provider-mapped modules fully covered | no / unknown coverage |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `ram:0x81a000 (absolute fallback)` | 4 B | `gdf-machine-data-region-sha256-v1-67abdd721024f0ff...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-67abdd721024f0ff...` | read-only, non-executable | little-endian | absolute fallback |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function typed_guard_first

Entry: `ram:0x818000`; graph revision: 1; operations: 9; values: 13.

### Independent source-model oracle

```c
struct Guarded { unsigned int type; unsigned int payload; };
unsigned int read_first(Guarded *object) {
    if (object->type == 1) return object->payload;
    return 0;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x818000 | 0 | INT_ADD | unique:0x818100:8 | register:0x8:8, const:0x8:8 |
| ram:0x818000 | 1 | LOAD | unique:0x818108:4 | const:0x1:8, unique:0x818100:8 |
| ram:0x818000 | 2 | INT_EQUAL | unique:0x81810c:1 | unique:0x818108:4, const:0x1:4 |
| ram:0x818000 | 3 | CBRANCH | - | const:0x818003:8, unique:0x81810c:1 |
| ram:0x818001 | 0 | RETURN | - | const:0x0:8 |
| ram:0x818003 | 0 | INT_ADD | unique:0x818110:8 | register:0x8:8, const:0x10:8 |
| ram:0x818003 | 1 | LOAD | unique:0x818118:4 | const:0x1:8, unique:0x818110:8 |
| ram:0x818003 | 2 | COPY | register:0x0:4 | unique:0x818118:4 |
| ram:0x818003 | 3 | RETURN | - | const:0x0:8 |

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
| 2 | 1 | 3 | `value:v2[unique:8487176:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8487176:4] != const:1:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 7 | 4 bytes | read | 16 | no |

## Function typed_guard_second

Entry: `ram:0x819000`; graph revision: 2; operations: 9; values: 13.

### Independent source-model oracle

```c
struct Guarded { unsigned int type; unsigned int payload; };
unsigned int read_second(Guarded *object) {
    if (object->type == 1) return object->payload;
    return 0;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x819000 | 0 | INT_ADD | unique:0x819100:8 | register:0x8:8, const:0x8:8 |
| ram:0x819000 | 1 | LOAD | unique:0x819108:4 | const:0x1:8, unique:0x819100:8 |
| ram:0x819000 | 2 | INT_EQUAL | unique:0x81910c:1 | unique:0x819108:4, const:0x1:4 |
| ram:0x819000 | 3 | CBRANCH | - | const:0x819003:8, unique:0x81910c:1 |
| ram:0x819001 | 0 | RETURN | - | const:0x0:8 |
| ram:0x819003 | 0 | INT_ADD | unique:0x819110:8 | register:0x8:8, const:0x10:8 |
| ram:0x819003 | 1 | LOAD | unique:0x819118:4 | const:0x1:8, unique:0x819110:8 |
| ram:0x819003 | 2 | COPY | register:0x0:4 | unique:0x819118:4 |
| ram:0x819003 | 3 | RETURN | - | const:0x0:8 |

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
| 2 | 1 | 3 | `value:v2[unique:8491272:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8491272:4] != const:1:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 7 | 4 bytes | read | 16 | no |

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
| G0 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |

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
| `O15 (typed_guard_first / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (typed_guard_first / op2)` |
| `O15 (typed_guard_first / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (typed_guard_first / op2)` |
| `O9 (typed_guard_first / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (typed_guard_first / op2)` |
| `O9 (typed_guard_first / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (typed_guard_first / op2)` |
| `O15 (typed_guard_first / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (typed_guard_first / op7)` |
| `O15 (typed_guard_first / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (typed_guard_first / op7)` |
| `O12 (typed_guard_first / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (typed_guard_first / op7)` |
| `O12 (typed_guard_first / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (typed_guard_first / op7)` |
| `O37 (typed_guard_second / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O23 (typed_guard_second / op2)` |
| `O37 (typed_guard_second / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O23 (typed_guard_second / op2)` |
| `O31 (typed_guard_second / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O23 (typed_guard_second / op2)` |
| `O31 (typed_guard_second / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O23 (typed_guard_second / op2)` |
| `O37 (typed_guard_second / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O28 (typed_guard_second / op7)` |
| `O37 (typed_guard_second / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O28 (typed_guard_second / op7)` |
| `O34 (typed_guard_second / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O28 (typed_guard_second / op7)` |
| `O34 (typed_guard_second / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O28 (typed_guard_second / op7)` |
| `O11 (typed_guard_first / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O2 (typed_guard_first / op3)` |
| `O10 (typed_guard_first / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O2 (typed_guard_first / op3)` |
| `O11 (typed_guard_first / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O3 (typed_guard_first / op4)` |
| `O33 (typed_guard_second / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O24 (typed_guard_second / op3)` |
| `O32 (typed_guard_second / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O24 (typed_guard_second / op3)` |
| `O33 (typed_guard_second / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O25 (typed_guard_second / op4)` |
| `O9 (typed_guard_first / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (typed_guard_first / op2)` |
| `O12 (typed_guard_first / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (typed_guard_first / op7)` |
| `O31 (typed_guard_second / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O23 (typed_guard_second / op2)` |
| `O34 (typed_guard_second / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O28 (typed_guard_second / op7)` |
| `O15 (typed_guard_first / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (typed_guard_first / op2)` |
| `O15 (typed_guard_first / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (typed_guard_first / op7)` |
| `O37 (typed_guard_second / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O23 (typed_guard_second / op2)` |
| `O37 (typed_guard_second / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O28 (typed_guard_second / op7)` |
| `O9 (typed_guard_first / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O0 (typed_guard_first / op1)` |
| `O12 (typed_guard_first / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C6 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (typed_guard_first / op6)` |
| `O12 (typed_guard_first / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (typed_guard_first / op6)` |
| `O15 (typed_guard_first / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C6 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (typed_guard_first / op6)` |
| `O15 (typed_guard_first / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (typed_guard_first / op6)` |
| `O31 (typed_guard_second / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O22 (typed_guard_second / op1)` |
| `O34 (typed_guard_second / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C10 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O27 (typed_guard_second / op6)` |
| `O34 (typed_guard_second / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C11 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O27 (typed_guard_second / op6)` |
| `O37 (typed_guard_second / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C10 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O27 (typed_guard_second / op6)` |
| `O37 (typed_guard_second / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C11 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O27 (typed_guard_second / op6)` |
| `O15 (typed_guard_first / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C6 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (typed_guard_first / op6)` |
| `O15 (typed_guard_first / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C7 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (typed_guard_first / op6)` |
| `O37 (typed_guard_second / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C10 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O27 (typed_guard_second / op6)` |
| `O37 (typed_guard_second / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C11 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O27 (typed_guard_second / op6)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e2 | `==` | O10 (32) | O18 (32) | O2 | may |
| C3 | 0 | yes | F1 | - | B1 | e2 | `==` | O32 (32) | O40 (32) | O24 | may |
| C5 | 0 | yes | F0 | - | B1 | e2 | `==` | O10 (32) | O18 (32) | O2 | may |
| C6 | 0 | yes | F0 | - | B1 | e2 | `==` | O10 (32) | O18 (32) | O2 | may |
| C7 | 0 | yes | F0 | - | B1 | e2 | `==` | O10 (32) | O18 (32) | O2 | may |
| C9 | 0 | yes | F1 | - | B1 | e2 | `==` | O32 (32) | O40 (32) | O24 | may |
| C10 | 0 | yes | F1 | - | B1 | e2 | `==` | O32 (32) | O40 (32) | O24 | may |
| C11 | 0 | yes | F1 | - | B1 | e2 | `==` | O32 (32) | O40 (32) | O24 | may |
| C12 | 0 | yes | F0 | O15 | B1 | e2 | `==` | O10 (32) | O18 (32) | O2 | may |
| C13 | 0 | yes | F1 | O37 | B1 | e2 | `==` | O32 (32) | O40 (32) | O24 | may |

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
  O21["F0 / V13"]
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
  O15 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O12
  O37 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O31
  O37 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O28| O34
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O9
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O9
  O17 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O10
  O9 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O10
  O10 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O11
  O18 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O11
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O12
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O12
  O17 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O13
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O13
  O13 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O7| O14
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
  O15 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O12
  O37 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O31
  O37 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O28| O34
  O15 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O9
  O15 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O9
  O15 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c6 / boundary O5| O12
  O15 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c7 / boundary O5| O12
  O37 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O22| O31
  O37 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O22| O31
  O37 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c10 / boundary O27| O34
  O37 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c11 / boundary O27| O34
  O15 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O9
  O15 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O9
  O15 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c6 / boundary O5| O12
  O15 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c7 / boundary O5| O12
  O37 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O22| O31
  O37 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O22| O31
  O37 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c10 / boundary O27| O34
  O37 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c11 / boundary O27| O34
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O15 | unspecified | O9 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O15 | unspecified | O12 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 6 |
| address expression / delta +8 bytes | address calculation | O37 | unspecified | O31 | unspecified | 2 | `true` | must | 23 |
| address expression / delta +16 bytes | address calculation | O37 | unspecified | O34 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 28 |
| computed dependency | address calculation | O15 | unspecified | O9 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O16 | unspecified | O9 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O17 | unspecified | O10 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O9 | unspecified | O10 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O10 | unspecified | O11 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O18 | unspecified | O11 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O15 | unspecified | O12 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O21 | unspecified | O12 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O17 | unspecified | O13 | unspecified | - | `true` | may | 6 |
| computed dependency | memory load | O12 | unspecified | O13 | unspecified | - | `true` | may | 6 |
| exact bits | exact identity | O13 | [0,32) | O14 | [0,32) | - | `true` | must | 7 |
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
| subobject / delta +16 bytes | address calculation | O15 | unspecified | O12 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 6 |
| subobject / delta +8 bytes | address calculation | O37 | unspecified | O31 | unspecified | 2 | `true` | must | 23 |
| subobject / delta +16 bytes | address calculation | O37 | unspecified | O34 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 28 |
| address expression / delta +8 bytes | address calculation | O15 | unspecified | O9 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O15 | unspecified | O9 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 0 |
| address expression / delta +16 bytes | address calculation | O15 | unspecified | O12 | unspecified | 6 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 5 |
| address expression / delta +16 bytes | address calculation | O15 | unspecified | O12 | unspecified | 7 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 5 |
| address expression / delta +8 bytes | address calculation | O37 | unspecified | O31 | unspecified | 2 | `true` | must | 22 |
| address expression / delta +8 bytes | address calculation | O37 | unspecified | O31 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 22 |
| address expression / delta +16 bytes | address calculation | O37 | unspecified | O34 | unspecified | 10 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 27 |
| address expression / delta +16 bytes | address calculation | O37 | unspecified | O34 | unspecified | 11 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 27 |
| subobject / delta +8 bytes | address calculation | O15 | unspecified | O9 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O15 | unspecified | O9 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 0 |
| subobject / delta +16 bytes | address calculation | O15 | unspecified | O12 | unspecified | 6 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 5 |
| subobject / delta +16 bytes | address calculation | O15 | unspecified | O12 | unspecified | 7 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 5 |
| subobject / delta +8 bytes | address calculation | O37 | unspecified | O31 | unspecified | 2 | `true` | must | 22 |
| subobject / delta +8 bytes | address calculation | O37 | unspecified | O31 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 22 |
| subobject / delta +16 bytes | address calculation | O37 | unspecified | O34 | unspecified | 10 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 27 |
| subobject / delta +16 bytes | address calculation | O37 | unspecified | O34 | unspecified | 11 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 27 |

## Independent machine oracle

### MUST

- Each guarded +0x10 read carries a typed equality atom whose left occurrence is the same function's +0x08 LOAD result.
- The typed predicate and its edge identity survive value-only snapshot reload.

### MAY

- The predicate is an edge-qualified may alternative, not a globally exhaustive type classification.

### MUST NOT

- Equal display strings from different function-local SSA graphs do not share a context or merge their operand identities.

## Unresolved frontiers

No unresolved frontiers were returned.
