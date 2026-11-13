# OrdinaryFieldReadRetainsExactComputedStoreSource

Two mutually exclusive branches store different computed dwords to the same ordinary object field at offset 0x18 before a joined read. The current-memory index must retain both exact SSA sources with full-width bit provenance, without claiming either arithmetic producer copied its input.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `ordinary-current-memory-source-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 11 / 16 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 3 |
| Current memory-state facts | 1 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 28 / 3 / 26 / 2 |
| Source instructions / exact encodings / observed bytes | 4 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `ordinary_memory_state_source` | 0 / 4 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `ordinary_memory_state_source` at `ram:0xa21200` | little-endian | unknown | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function ordinary_memory_state_source

Entry: `ram:0xa21200`; graph revision: 1; operations: 11; values: 16.

### Independent source-model oracle

```c
struct Record { unsigned char reserved[0x18]; unsigned int value; };
unsigned int read_after_write(Record *p, unsigned int input, bool choose) {
    if (choose) p->value = input + 7;
    else p->value = input + 3;
    return p->value;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21200 | 0 | INT_ADD | unique:0xa21300:8 | register:0x8:8, const:0x18:8 |
| ram:0xa21200 | 1 | INT_NOTEQUAL | unique:0xa21308:1 | register:0x0:4, const:0x0:4 |
| ram:0xa21200 | 2 | CBRANCH | - | const:0xa21203:8, unique:0xa21308:1 |
| ram:0xa21201 | 0 | INT_ADD | unique:0xa21310:4 | register:0x10:4, const:0x3:4 |
| ram:0xa21201 | 1 | STORE | - | const:0x1:8, unique:0xa21300:8, unique:0xa21310:4 |
| ram:0xa21201 | 2 | BRANCH | - | const:0xa21205:8 |
| ram:0xa21203 | 0 | INT_ADD | unique:0xa21318:4 | register:0x10:4, const:0x7:4 |
| ram:0xa21203 | 1 | STORE | - | const:0x1:8, unique:0xa21300:8, unique:0xa21318:4 |
| ram:0xa21203 | 2 | BRANCH | - | const:0xa21205:8 |
| ram:0xa21205 | 0 | LOAD | unique:0xa21320:4 | const:0x1:8, unique:0xa21300:8 |
| ram:0xa21205 | 1 | RETURN | - | unique:0xa21320:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_3
  B_F0_1 -->|e3 / guarded| B_F0_2
  B_F0_2 -->|e4 / unconditional| B_F0_4
  B_F0_3 -->|e5 / unconditional| B_F0_4
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `register:0:4 != const:0:4` | no |
| 3 | 1 | 2 | `register:0:4 == const:0:4` | no |
| 4 | 2 | 4 | `true` | no |
| 5 | 3 | 4 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 5 | 4 bytes | write | 24 | no |
| 2 | 8 | 4 bytes | write | 24 | no |
| 3 | 10 | 4 bytes | read | 24 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O13, O14, O21 | `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 24 | 4 bytes | whole access |  | read | unknown (no typed use) | `((true && register:0:4 != const:0:4) &#124;&#124; (true && register:0:4 == const:0:4))` | must | machine observation |
| G0 | 24 | 4 bytes | whole access |  | write | integer (32 bits, must) | `(true && register:0:4 == const:0:4)` | must | machine observation |
| G0 | 24 | 4 bytes | whole access |  | write | integer (32 bits, must) | `(true && register:0:4 != const:0:4)` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x18/4B / RW / integer | F0, F1, F2 |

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
| G0 | +0x18 / 4 bytes | `O9 (ordinary_memory_state_source / op10)` | complete alternatives | `O7 (ordinary_memory_state_source / op8)` = `O14 (ordinary_memory_state_source / V4)` / contexts C1 / source bits [0,32) &rarr; memory bits [0,32) / may / guard `(true && register:0:4 != const:0:4)`<br>`O4 (ordinary_memory_state_source / op5)` = `O13 (ordinary_memory_state_source / V3)` / contexts C0 / source bits [0,32) &rarr; memory bits [0,32) / may / guard `(true && register:0:4 == const:0:4)` | C2 / `((true && register:0:4 != const:0:4) &#124;&#124; (true && register:0:4 == const:0:4))` | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O16 (ordinary_memory_state_source / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `(true && register:0:4 == const:0:4)` | `O4 (ordinary_memory_state_source / op5)` |
| `O16 (ordinary_memory_state_source / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `(true && register:0:4 == const:0:4)` | `O4 (ordinary_memory_state_source / op5)` |
| `O11 (ordinary_memory_state_source / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `(true && register:0:4 == const:0:4)` | `O4 (ordinary_memory_state_source / op5)` |
| `O11 (ordinary_memory_state_source / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `(true && register:0:4 == const:0:4)` | `O4 (ordinary_memory_state_source / op5)` |
| `O16 (ordinary_memory_state_source / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:0:4 != const:0:4)` | `O7 (ordinary_memory_state_source / op8)` |
| `O16 (ordinary_memory_state_source / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:0:4 != const:0:4)` | `O7 (ordinary_memory_state_source / op8)` |
| `O11 (ordinary_memory_state_source / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:0:4 != const:0:4)` | `O7 (ordinary_memory_state_source / op8)` |
| `O11 (ordinary_memory_state_source / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:0:4 != const:0:4)` | `O7 (ordinary_memory_state_source / op8)` |
| `O16 (ordinary_memory_state_source / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && register:0:4 != const:0:4) &#124;&#124; (true && register:0:4 == const:0:4))` | `O9 (ordinary_memory_state_source / op10)` |
| `O16 (ordinary_memory_state_source / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && register:0:4 != const:0:4) &#124;&#124; (true && register:0:4 == const:0:4))` | `O9 (ordinary_memory_state_source / op10)` |
| `O26 (ordinary_memory_state_source / V16)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && register:0:4 != const:0:4) &#124;&#124; (true && register:0:4 == const:0:4))` | `O9 (ordinary_memory_state_source / op10)` |
| `O26 (ordinary_memory_state_source / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && register:0:4 != const:0:4) &#124;&#124; (true && register:0:4 == const:0:4))` | `O9 (ordinary_memory_state_source / op10)` |
| `O12 (ordinary_memory_state_source / V2)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O1 (ordinary_memory_state_source / op2)` |
| `O18 (ordinary_memory_state_source / V8)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O1 (ordinary_memory_state_source / op2)` |
| `O12 (ordinary_memory_state_source / V2)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O2 (ordinary_memory_state_source / op3)` |
| `O13 (ordinary_memory_state_source / V3)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O3 (ordinary_memory_state_source / op4)` |
| `O21 (ordinary_memory_state_source / V11)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O3 (ordinary_memory_state_source / op4)` |
| `O14 (ordinary_memory_state_source / V4)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O6 (ordinary_memory_state_source / op7)` |
| `O21 (ordinary_memory_state_source / V11)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O6 (ordinary_memory_state_source / op7)` |
| `O11 (ordinary_memory_state_source / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `(true && register:0:4 == const:0:4)` | `O4 (ordinary_memory_state_source / op5)` |
| `O11 (ordinary_memory_state_source / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && register:0:4 != const:0:4)` | `O7 (ordinary_memory_state_source / op8)` |
| `O26 (ordinary_memory_state_source / V16)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `((true && register:0:4 != const:0:4) &#124;&#124; (true && register:0:4 == const:0:4))` | `O9 (ordinary_memory_state_source / op10)` |
| `O16 (ordinary_memory_state_source / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `(true && register:0:4 == const:0:4)` | `O4 (ordinary_memory_state_source / op5)` |
| `O16 (ordinary_memory_state_source / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && register:0:4 != const:0:4)` | `O7 (ordinary_memory_state_source / op8)` |
| `O11 (ordinary_memory_state_source / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && register:0:4 != const:0:4) &#124;&#124; (true && register:0:4 == const:0:4))` | `O0 (ordinary_memory_state_source / op1)` |
| `O16 (ordinary_memory_state_source / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `((true && register:0:4 != const:0:4) &#124;&#124; (true && register:0:4 == const:0:4))` | `O0 (ordinary_memory_state_source / op1)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C0 | 0 | yes | F0 | - | B1 | e3 | `==` | O18 (32) | O19 (32) | O1 | may |
| C1 | 0 | yes | F0 | - | B1 | e2 | `!=` | O18 (32) | O19 (32) | O1 | may |
| C2 | 0 | yes | F0 | - | B1 | e3 | `==` | O18 (32) | O19 (32) | O1 | may |
| C2 | 1 | yes | F0 | - | B1 | e2 | `!=` | O18 (32) | O19 (32) | O1 | may |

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
  O21["F0 / V11"]
  O22["F0 / V12"]
  O23["F0 / V13"]
  O25["F0 / V15"]
  O26["F0 / V16"]
  O16 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O11
  O16 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O7| O11
  O21 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O3| O13
  O22 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O3| O13
  O21 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O6| O14
  O25 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O6| O14
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O11
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O11
  O18 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O1| O12
  O19 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O1| O12
  O21 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O13
  O21 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O3| O13
  O22 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O13
  O21 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O6| O14
  O21 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O6| O14
  O25 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O6| O14
  O23 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O15
  O26 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O15
  O11 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c3 / boundary O26| O26
  O11 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c4 / boundary O26| O26
  O16 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O11
  O16 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O7| O11
  O16 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O11
  O16 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O11
  O16 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O0| O11
  O16 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O11
  O16 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O11
  O16 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O0| O11
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +24 bytes | address calculation | O16 | unspecified | O11 | unspecified | 0 | `(true && register:0:4 == const:0:4)` | must | 4 |
| address expression / delta +24 bytes | address calculation | O16 | unspecified | O11 | unspecified | 1 | `(true && register:0:4 != const:0:4)` | must | 7 |
| computed dependency | computed | O21 | [0,32) | O13 | [0,32) | - | `(true && register:0:4 == const:0:4)` | must | 3 |
| computed dependency | computed | O22 | [0,32) | O13 | [0,32) | - | `(true && register:0:4 == const:0:4)` | must | 3 |
| computed dependency | computed | O21 | [0,32) | O14 | [0,32) | - | `(true && register:0:4 != const:0:4)` | must | 6 |
| computed dependency | computed | O25 | [0,32) | O14 | [0,32) | - | `(true && register:0:4 != const:0:4)` | must | 6 |
| computed dependency | address calculation | O16 | unspecified | O11 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O17 | unspecified | O11 | unspecified | - | `true` | may | 0 |
| computed dependency | computed | O18 | unspecified | O12 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O19 | unspecified | O12 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O21 | unspecified | O13 | unspecified | - | `true` | may | 3 |
| semantic quantity | computed | O21 | unspecified | O13 | unspecified | - | `true` | hypothesis | 3 |
| computed dependency | computed | O22 | unspecified | O13 | unspecified | - | `true` | may | 3 |
| computed dependency | computed | O21 | unspecified | O14 | unspecified | - | `true` | may | 6 |
| semantic quantity | computed | O21 | unspecified | O14 | unspecified | - | `true` | hypothesis | 6 |
| computed dependency | computed | O25 | unspecified | O14 | unspecified | - | `true` | may | 6 |
| computed dependency | memory load | O23 | unspecified | O15 | unspecified | - | `true` | may | 9 |
| computed dependency | memory load | O26 | unspecified | O15 | unspecified | - | `true` | may | 9 |
| PHI alternative | PHI alternative | O11 | unspecified | O26 | unspecified | 3 | `true` | may | 26 |
| PHI alternative | PHI alternative | O11 | unspecified | O26 | unspecified | 4 | `true` | may | 26 |
| subobject / delta +24 bytes | address calculation | O16 | unspecified | O11 | unspecified | 0 | `(true && register:0:4 == const:0:4)` | must | 4 |
| subobject / delta +24 bytes | address calculation | O16 | unspecified | O11 | unspecified | 1 | `(true && register:0:4 != const:0:4)` | must | 7 |
| address expression / delta +24 bytes | address calculation | O16 | unspecified | O11 | unspecified | 0 | `(true && register:0:4 == const:0:4)` | must | 0 |
| address expression / delta +24 bytes | address calculation | O16 | unspecified | O11 | unspecified | 1 | `(true && register:0:4 != const:0:4)` | must | 0 |
| address expression / delta +24 bytes | address calculation | O16 | unspecified | O11 | unspecified | 2 | `((true && register:0:4 != const:0:4) || (true && register:0:4 == const:0:4))` | must | 0 |
| subobject / delta +24 bytes | address calculation | O16 | unspecified | O11 | unspecified | 0 | `(true && register:0:4 == const:0:4)` | must | 0 |
| subobject / delta +24 bytes | address calculation | O16 | unspecified | O11 | unspecified | 1 | `(true && register:0:4 != const:0:4)` | must | 0 |
| subobject / delta +24 bytes | address calculation | O16 | unspecified | O11 | unspecified | 2 | `((true && register:0:4 != const:0:4) || (true && register:0:4 == const:0:4))` | must | 0 |

## Independent machine oracle

### MUST

- The joined dword LOAD has two separate exact memory-state alternatives from its local STOREs.
- Both source-to-memory routes map value bits [0,32) to memory bits [0,32) and survive snapshot round-trip.
- The stored value remains the INT_ADD output, so the memory fact does not imply an identity copy.

### MAY

- The ordinary field read remains visible as a four-byte field observation.
- The aggregate memory-state span and structured log report an ordinary-field candidate and a fact.

### MUST NOT

- The current-memory fact is missing for the ordinary whole-container LOAD.
- The computed INT_ADD producer is mislabeled as a direct copy of the input register.

## Unresolved frontiers

- **no_caller_for_implicit_entry** at `ordinary_memory_state_source/O5` / context C0: Backward transparent value flow could not reach a complete source for the stored value.
- **no_caller_for_implicit_entry** at `ordinary_memory_state_source/O8` / context C1: Backward transparent value flow could not reach a complete source for the stored value.
