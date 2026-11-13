# MidBuildCancellationPreservesPreviousGeneration

A second semantic build was cancelled while indexing the second of three function graphs. The API returned a typed cancellation and no partial model; clients retaining the complete earlier generation can still query and serialize exactly the same field evidence.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `cancel-preserves-generation-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 3 / 12 / 21 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 27 / 3 / 18 / 0 |
| Source instructions / exact encodings / observed bytes | 3 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `cancel_reader_one` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `cancel_reader_two` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `cancel_reader_three` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function cancel_reader_one

Entry: `ram:0x92b000`; graph revision: 1; operations: 4; values: 7.

### Independent source-model oracle

```c
struct FxCancellationReader { unsigned int values[8]; };
unsigned int read_one(FxCancellationReader *object);
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x92b000 | 0 | INT_ADD | unique:0x92b100:8 | register:0x8:8, const:0x8:8 |
| ram:0x92b000 | 1 | LOAD | unique:0x92b108:4 | const:0x1:8, unique:0x92b100:8 |
| ram:0x92b000 | 2 | COPY | register:0x0:4 | unique:0x92b108:4 |
| ram:0x92b000 | 3 | RETURN | - | const:0x0:8 |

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

## Function cancel_reader_two

Entry: `ram:0x92b100`; graph revision: 2; operations: 4; values: 7.

### Independent source-model oracle

```c
struct FxCancellationReader { unsigned int values[8]; };
unsigned int read_one(FxCancellationReader *object);
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x92b100 | 0 | INT_ADD | unique:0x92b200:8 | register:0x8:8, const:0x10:8 |
| ram:0x92b100 | 1 | LOAD | unique:0x92b208:4 | const:0x1:8, unique:0x92b200:8 |
| ram:0x92b100 | 2 | COPY | register:0x0:4 | unique:0x92b208:4 |
| ram:0x92b100 | 3 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F1([function entry])
  B_F1_1["block 1"]
  ENTRY_F1 -->|entry e1| B_F1_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 16 | no |

## Function cancel_reader_three

Entry: `ram:0x92b200`; graph revision: 3; operations: 4; values: 7.

### Independent source-model oracle

```c
struct FxCancellationReader { unsigned int values[8]; };
unsigned int read_one(FxCancellationReader *object);
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x92b200 | 0 | INT_ADD | unique:0x92b300:8 | register:0x8:8, const:0x18:8 |
| ram:0x92b200 | 1 | LOAD | unique:0x92b308:4 | const:0x1:8, unique:0x92b300:8 |
| ram:0x92b200 | 2 | COPY | register:0x0:4 | unique:0x92b308:4 |
| ram:0x92b200 | 3 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  ENTRY_F2 -->|entry e1| B_F2_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 24 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O5 (F0/V2), O6 (F0/V3) |
| 1 | O16 (F1/V2), O17 (F1/V3) |
| 2 | O27 (F2/V2), O28 (F2/V3) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O5, O6 | `copy.same-width.bits.v1` |
| 1 | O16, O17 | `copy.same-width.bits.v1` |
| 2 | O27, O28 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 24 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x8/4B / R | F0 |
| S1 | G1 | 1 | yes | +0x10/4B / R | F1 |
| S2 | G2 | 1 | yes | +0x18/4B / R | F2 |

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
| `O7 (cancel_reader_one / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (cancel_reader_one / op2)` |
| `O7 (cancel_reader_one / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (cancel_reader_one / op2)` |
| `O4 (cancel_reader_one / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (cancel_reader_one / op2)` |
| `O4 (cancel_reader_one / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (cancel_reader_one / op2)` |
| `O18 (cancel_reader_two / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (cancel_reader_two / op2)` |
| `O18 (cancel_reader_two / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (cancel_reader_two / op2)` |
| `O15 (cancel_reader_two / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (cancel_reader_two / op2)` |
| `O15 (cancel_reader_two / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (cancel_reader_two / op2)` |
| `O29 (cancel_reader_three / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O23 (cancel_reader_three / op2)` |
| `O29 (cancel_reader_three / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O23 (cancel_reader_three / op2)` |
| `O26 (cancel_reader_three / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O23 (cancel_reader_three / op2)` |
| `O26 (cancel_reader_three / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O23 (cancel_reader_three / op2)` |
| `O4 (cancel_reader_one / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (cancel_reader_one / op2)` |
| `O15 (cancel_reader_two / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O12 (cancel_reader_two / op2)` |
| `O26 (cancel_reader_three / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O23 (cancel_reader_three / op2)` |
| `O7 (cancel_reader_one / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (cancel_reader_one / op2)` |
| `O18 (cancel_reader_two / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O12 (cancel_reader_two / op2)` |
| `O29 (cancel_reader_three / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O23 (cancel_reader_three / op2)` |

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
  O4["F0 / V1"]
  O5["F0 / V2"]
  O6["F0 / V3"]
  O7["F0 / V4"]
  O8["F0 / V5"]
  O9["F0 / V6"]
  O15["F1 / V1"]
  O16["F1 / V2"]
  O17["F1 / V3"]
  O18["F1 / V4"]
  O19["F1 / V5"]
  O20["F1 / V6"]
  O26["F2 / V1"]
  O27["F2 / V2"]
  O28["F2 / V3"]
  O29["F2 / V4"]
  O30["F2 / V5"]
  O31["F2 / V6"]
  O7 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O18 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O15
  O29 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O26
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O9 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O4 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O5 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O2| O6
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O15
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O15
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O16
  O15 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O16
  O16 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O13| O17
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O26
  O30 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O26
  O31 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O23| O27
  O26 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O23| O27
  O27 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O24| O28
  O7 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O18 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O15
  O29 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O26
  O7 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O18 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O15
  O29 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O22| O26
  O7 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O18 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O15
  O29 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O22| O26
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O18 | unspecified | O15 | unspecified | 1 | `true` | must | 12 |
| address expression / delta +24 bytes | address calculation | O29 | unspecified | O26 | unspecified | 2 | `true` | must | 23 |
| computed dependency | address calculation | O7 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O8 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O9 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O4 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| exact bits | exact identity | O5 | [0,32) | O6 | [0,32) | - | `true` | must | 2 |
| computed dependency | address calculation | O18 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O19 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O20 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| computed dependency | memory load | O15 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| exact bits | exact identity | O16 | [0,32) | O17 | [0,32) | - | `true` | must | 13 |
| computed dependency | address calculation | O29 | unspecified | O26 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O30 | unspecified | O26 | unspecified | - | `true` | may | 22 |
| computed dependency | memory load | O31 | unspecified | O27 | unspecified | - | `true` | may | 23 |
| computed dependency | memory load | O26 | unspecified | O27 | unspecified | - | `true` | may | 23 |
| exact bits | exact identity | O27 | [0,32) | O28 | [0,32) | - | `true` | must | 24 |
| subobject / delta +8 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +16 bytes | address calculation | O18 | unspecified | O15 | unspecified | 1 | `true` | must | 12 |
| subobject / delta +24 bytes | address calculation | O29 | unspecified | O26 | unspecified | 2 | `true` | must | 23 |
| address expression / delta +8 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +16 bytes | address calculation | O18 | unspecified | O15 | unspecified | 1 | `true` | must | 11 |
| address expression / delta +24 bytes | address calculation | O29 | unspecified | O26 | unspecified | 2 | `true` | must | 22 |
| subobject / delta +8 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +16 bytes | address calculation | O18 | unspecified | O15 | unspecified | 1 | `true` | must | 11 |
| subobject / delta +24 bytes | address calculation | O29 | unspecified | O26 | unspecified | 2 | `true` | must | 22 |

## Independent machine oracle

### MUST

- The earlier complete generation retains one four-byte LOAD from each of three graph bodies.
- Cancellation is reported at the node-scan boundary and returns no model.

### MAY

- Clients holding the immutable prior generation may continue querying it after the failed build.

### MUST NOT

- A cancelled staging build mutates the previous model or its durable snapshot.

## Unresolved frontiers

No unresolved frontiers were returned.
