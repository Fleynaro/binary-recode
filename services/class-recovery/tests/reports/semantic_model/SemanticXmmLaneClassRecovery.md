# SemanticXmmLaneClassRecovery

A packed field read selects the second 32-bit lane from a full XMM load, computes that lane, and writes the recomposed 128-bit value to another object offset.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `xmm-field-fixture-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 1 / 8 / 14 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 2 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 31 / 8 / 17 / 0 |
| Source instructions / exact encodings / observed bytes | 1 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `xmm_lane_round_trip` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `xmm_lane_round_trip` at `ram:0x820000` | little-endian | unknown | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function xmm_lane_round_trip

Entry: `ram:0x820000`; graph revision: 1; operations: 8; values: 14.

### Independent source-model oracle

```c
struct PackedVector { float lane_0; float lane_1; float lane_2; float lane_3; };
void transform(PackedVector *source, PackedVector *destination) {
    PackedVector value = load_16_bytes(source);
    value.lane_1 = value.lane_1 * 2.0f;
    store_16_bytes(destination, value);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x820000 | 0 | INT_ADD | unique:0x820010:8 | register:0x8:8, const:0x20:8 |
| ram:0x820000 | 1 | LOAD | register:0x100:16 | const:0x1:8, unique:0x820010:8 |
| ram:0x820000 | 2 | SUBPIECE | unique:0x820040:4 | register:0x100:16, const:0x4:4 |
| ram:0x820000 | 3 | FLOAT_MULT | unique:0x820044:4 | unique:0x820040:4, const:0x40000000:4 |
| ram:0x820000 | 4 | INSERT | register:0x108:16 | register:0x100:16, unique:0x820044:4, const:0x20:4, const:0x20:4 |
| ram:0x820000 | 5 | INT_ADD | unique:0x820060:8 | register:0x8:8, const:0x40:8 |
| ram:0x820000 | 6 | STORE | - | const:0x1:8, unique:0x820060:8, register:0x108:16 |
| ram:0x820000 | 7 | COPY | register:0x0:4 | unique:0x820044:4 |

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
| 1 | 2 | 16 bytes | read | 32 | no |
| 2 | 7 | 16 bytes | write | 64 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O11 (F0/V4), O14 (F0/V7) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O11, O14 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 32 | 16 bytes | whole access |  | read | floating point (subject bits [32,64), 32 bits, must) | `true` | must | machine observation |
| G0 | 32 | 16 bytes | memory[0,32) |  | read | floating point (subject bits [32,64), 32 logical bits, must) | `true` | must | machine observation |
| G0 | 32 | 16 bytes | value[0,32) -> memory[32,64) |  | read | floating point (32 logical bits, must) | `true` | must | machine observation |
| G0 | 32 | 16 bytes | memory[64,128) |  | read | floating point (subject bits [32,64), 64 logical bits, 32-bit carrier, must) | `true` | must | machine observation |
| G0 | 64 | 16 bytes | whole access |  | write | floating point (subject bits [32,64), 32 bits, must) | `true` | must | machine observation |
| G0 | 64 | 16 bytes | memory[0,32) |  | write | floating point (subject bits [32,64), 32 logical bits, must) | `true` | must | machine observation |
| G0 | 64 | 16 bytes | value[0,32) -> memory[32,64) |  | write | floating point (32 logical bits, must) | `true` | must | machine observation |
| G0 | 64 | 16 bytes | memory[64,128) |  | write | floating point (subject bits [32,64), 64 logical bits, 32-bit carrier, must) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 8 | yes | +0x20/16B / R<br>+0x20/16B memory[0,32) / R<br>+0x20/16B map{V[0,32)->M[32,64)} / R / floating point<br>+0x20/16B memory[64,128) / R<br>+0x40/16B / W<br>+0x40/16B memory[0,32) / W<br>+0x40/16B map{V[0,32)->M[32,64)} / W / floating point<br>+0x40/16B memory[64,128) / W | F0, F1, F2, F3, F4, F5, F6, F7 |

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
| `O15 (xmm_lane_round_trip / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (xmm_lane_round_trip / op2)` |
| `O15 (xmm_lane_round_trip / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (xmm_lane_round_trip / op2)` |
| `O8 (xmm_lane_round_trip / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (xmm_lane_round_trip / op2)` |
| `O8 (xmm_lane_round_trip / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (xmm_lane_round_trip / op2)` |
| `O15 (xmm_lane_round_trip / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (xmm_lane_round_trip / op7)` |
| `O15 (xmm_lane_round_trip / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (xmm_lane_round_trip / op7)` |
| `O13 (xmm_lane_round_trip / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (xmm_lane_round_trip / op7)` |
| `O13 (xmm_lane_round_trip / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (xmm_lane_round_trip / op7)` |
| `O11 (xmm_lane_round_trip / V4)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O3 (xmm_lane_round_trip / op4)` |
| `O10 (xmm_lane_round_trip / V3)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O3 (xmm_lane_round_trip / op4)` |
| `O8 (xmm_lane_round_trip / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (xmm_lane_round_trip / op2)` |
| `O13 (xmm_lane_round_trip / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O6 (xmm_lane_round_trip / op7)` |
| `O15 (xmm_lane_round_trip / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (xmm_lane_round_trip / op2)` |
| `O15 (xmm_lane_round_trip / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O6 (xmm_lane_round_trip / op7)` |
| `O9 (xmm_lane_round_trip / V2)` | floating point | 32 bits | [32,64) | upper requirement | none | must | - | `O2 (xmm_lane_round_trip / op3)` |
| `O12 (xmm_lane_round_trip / V5)` | floating point | 32 bits | [32,64) | lower alternative | none | must | - | `O4 (xmm_lane_round_trip / op5)` |
| `O14 (xmm_lane_round_trip / V7)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O7 (xmm_lane_round_trip / op8)` |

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
  O6["F0 / op7"]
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
  O19["F0 / V12"]
  O20["F0 / V13"]
  O21["F0 / V14"]
  O15 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O8
  O15 -->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O13
  O9 -->|exact bits / extraction / 32..64 to 0..32 / c- / boundary O2| O10
  O9 -->|exact bits / composition / 0..32 to 0..32 / c- / boundary O4| O12
  O9 -->|exact bits / composition / 64..128 to 64..128 / c- / boundary O4| O12
  O10 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O3| O11
  O11 -->|exact bits / composition / 0..32 to 32..64 / c- / boundary O4| O12
  O11 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O7| O14
  O12 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O6| O6
  O12 -->|exact bits / exact identity / 32..64 to 32..64 / c- / boundary O6| O6
  O12 -->|exact bits / exact identity / 64..128 to 64..128 / c- / boundary O6| O6
  O19 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O3| O11
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O8
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O8
  O17 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O9
  O8 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O9
  O9 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O2| O10
  O18 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O2| O10
  O10 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O11
  O19 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O11
  O9 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O4| O12
  O11 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O4| O12
  O20 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O4| O12
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O13
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O13
  O15 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O8
  O15 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O13
  O15 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O8
  O15 -->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O13
  O15 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O8
  O15 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O13
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O15 | unspecified | O8 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +64 bytes | address calculation | O15 | unspecified | O13 | unspecified | 0 | `true` | must | 6 |
| exact bits | extraction | O9 | [32,64) | O10 | [0,32) | - | `true` | must | 2 |
| exact bits | composition | O9 | [0,32) | O12 | [0,32) | - | `true` | must | 4 |
| exact bits | composition | O9 | [64,128) | O12 | [64,128) | - | `true` | must | 4 |
| computed dependency | computed | O10 | [0,32) | O11 | [0,32) | - | `true` | must | 3 |
| exact bits | composition | O11 | [0,32) | O12 | [32,64) | - | `true` | must | 4 |
| exact bits | exact identity | O11 | [0,32) | O14 | [0,32) | - | `true` | must | 7 |
| exact bits | exact identity | O12 | [0,32) | O6 | [0,32) | - | `true` | must | 6 |
| exact bits | exact identity | O12 | [32,64) | O6 | [32,64) | - | `true` | must | 6 |
| exact bits | exact identity | O12 | [64,128) | O6 | [64,128) | - | `true` | must | 6 |
| computed dependency | computed | O19 | [0,32) | O11 | [0,32) | - | `true` | must | 3 |
| computed dependency | address calculation | O15 | unspecified | O8 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O16 | unspecified | O8 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O17 | unspecified | O9 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O8 | unspecified | O9 | unspecified | - | `true` | may | 1 |
| computed dependency | extraction | O9 | unspecified | O10 | unspecified | - | `true` | may | 2 |
| computed dependency | extraction | O18 | unspecified | O10 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O10 | unspecified | O11 | unspecified | - | `true` | may | 3 |
| computed dependency | computed | O19 | unspecified | O11 | unspecified | - | `true` | may | 3 |
| computed dependency | composition | O9 | unspecified | O12 | unspecified | - | `true` | may | 4 |
| computed dependency | composition | O11 | unspecified | O12 | unspecified | - | `true` | may | 4 |
| computed dependency | composition | O20 | unspecified | O12 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O15 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O21 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| subobject / delta +32 bytes | address calculation | O15 | unspecified | O8 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +64 bytes | address calculation | O15 | unspecified | O13 | unspecified | 0 | `true` | must | 6 |
| address expression / delta +32 bytes | address calculation | O15 | unspecified | O8 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +64 bytes | address calculation | O15 | unspecified | O13 | unspecified | 0 | `true` | must | 5 |
| subobject / delta +32 bytes | address calculation | O15 | unspecified | O8 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +64 bytes | address calculation | O15 | unspecified | O13 | unspecified | 0 | `true` | must | 5 |

## Independent machine oracle

### MUST

- The source access is 16 bytes at +0x20 and the destination access is 16 bytes at +0x40.
- Transparent value flow exposes the selected source lane [32,64) and retains SUBPIECE, FLOAT_MULT, INSERT, LOAD, and STORE provenance.

### MAY

- The second lane is a 32-bit floating-point candidate because FLOAT_MULT consumes it.

### MUST NOT

- The arithmetic result is not reported as an exact copy of the original lane.
- The destination field is not falsely narrowed to a four-byte memory write.

## Unresolved frontiers

No unresolved frontiers were returned.
