# ExactLocalMemoryRoundTripCarriesTypeUse

A four-byte value is stored to a receiver field, read back from the same current-memory version, and used by floating multiplication. The report shows the exact memory provenance and the propagated f32 use.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `local-memory-type-flow-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 5 / 9 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 2 |
| Current memory-state facts | 1 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 14 / 2 / 16 / 1 |
| Source instructions / exact encodings / observed bytes | 5 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `store_load_float_round_trip` | 0 / 5 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `store_load_float_round_trip` at `ram:0x846400` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function store_load_float_round_trip

Entry: `ram:0x846400`; graph revision: 1; operations: 5; values: 9.

### Independent source-model oracle

```c
struct Sample { float field_0x08; };
float store_load_float_round_trip(Sample *p, float input) {
    p->field_0x08 = input;
    return p->field_0x08 * 2.0f;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x846400 | 0 | INT_ADD | unique:0x846500:8 | register:0x8:8, const:0x8:8 |
| ram:0x846401 | 0 | STORE | - | const:0x1:8, unique:0x846500:8, register:0x100:4 |
| ram:0x846402 | 0 | LOAD | unique:0x846508:4 | const:0x1:8, unique:0x846500:8 |
| ram:0x846403 | 0 | FLOAT_MULT | unique:0x846510:4 | unique:0x846508:4, const:0x40000000:4 |
| ram:0x846404 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | write | 8 | no |
| 2 | 3 | 4 bytes | read | 8 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | floating point (32 bits, must) | `true` | must | machine observation |
| G0 | 8 | 4 bytes | whole access |  | write | floating point (32 bits, may)<br/>floating point (32 bits, must, C0: true) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x8/4B / RW / floating point | F0, F1 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| G0 | +0x8 / 4 bytes | `O2 (store_load_float_round_trip / op3)` | complete alternatives | `O1 (store_load_float_round_trip / op2)` = `O11 (store_load_float_round_trip / V7)` / contexts C0 / source bits [0,32) &rarr; memory bits [0,32) / must / guard `true` | C0 / `true` | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O8 (store_load_float_round_trip / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (store_load_float_round_trip / op2)` |
| `O8 (store_load_float_round_trip / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (store_load_float_round_trip / op2)` |
| `O5 (store_load_float_round_trip / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (store_load_float_round_trip / op2)` |
| `O5 (store_load_float_round_trip / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (store_load_float_round_trip / op2)` |
| `O8 (store_load_float_round_trip / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (store_load_float_round_trip / op3)` |
| `O8 (store_load_float_round_trip / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (store_load_float_round_trip / op3)` |
| `O5 (store_load_float_round_trip / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (store_load_float_round_trip / op3)` |
| `O5 (store_load_float_round_trip / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (store_load_float_round_trip / op3)` |
| `O7 (store_load_float_round_trip / V3)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O3 (store_load_float_round_trip / op4)` |
| `O6 (store_load_float_round_trip / V2)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O3 (store_load_float_round_trip / op4)` |
| `O5 (store_load_float_round_trip / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (store_load_float_round_trip / op2)` |
| `O5 (store_load_float_round_trip / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (store_load_float_round_trip / op3)` |
| `O8 (store_load_float_round_trip / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (store_load_float_round_trip / op2)` |
| `O8 (store_load_float_round_trip / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (store_load_float_round_trip / op2)` |
| `O11 (store_load_float_round_trip / V7)` | floating point | 32 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (store_load_float_round_trip / op3)` |
| `O11 (store_load_float_round_trip / V7)` | floating point | 32 bits | whole value | upper requirement | none | may | - | `O1 (store_load_float_round_trip / op2)` |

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
  O5["F0 / V1"]
  O6["F0 / V2"]
  O7["F0 / V3"]
  O8["F0 / V4"]
  O9["F0 / V5"]
  O10["F0 / V6"]
  O11["F0 / V7"]
  O12["F0 / V8"]
  O8 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O5
  O8 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O5
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O5
  O9 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O5
  O10 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2| O6
  O5 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2| O6
  O6 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O7
  O12 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O7
  O8 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O5
  O8 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O5
  O8 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O5
  O8 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O5
  O11 -->|exact bits / memory load / 0..32 to 0..32 / c0 / boundary O2| O6
  O11 -.->|type assignability / unspecified / unspecified to unspecified / c- / boundary none| O6
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O8 | unspecified | O5 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O8 | unspecified | O5 | unspecified | 0 | `true` | must | 2 |
| computed dependency | address calculation | O8 | unspecified | O5 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O9 | unspecified | O5 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O10 | unspecified | O6 | unspecified | - | `true` | may | 2 |
| computed dependency | memory load | O5 | unspecified | O6 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O6 | unspecified | O7 | unspecified | - | `true` | may | 3 |
| computed dependency | computed | O12 | unspecified | O7 | unspecified | - | `true` | may | 3 |
| subobject / delta +8 bytes | address calculation | O8 | unspecified | O5 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O8 | unspecified | O5 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +8 bytes | address calculation | O8 | unspecified | O5 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O8 | unspecified | O5 | unspecified | 0 | `true` | must | 0 |
| exact bits | memory load | O11 | [0,32) | O6 | [0,32) | 0 | `true` | must | 2 |
| type assignability | unspecified | O11 | unspecified | O6 | unspecified | - | `true` | may | - |

## Independent machine oracle

### MUST

- The STORE source and subsequent LOAD result are related only because the current-memory resolver proves one exact full-width byte mapping.
- The FLOAT_MULT f32 upper requirement propagates backward from the LOAD result to the stored SSA value.

### MAY

- This test covers one same-function, full-width byte transfer with matching path context.

### MUST NOT

- Packed partial ranges and interprocedural memory routes remain in their canonical fact forms and are not claimed as full-width type identity by this projection.

## Unresolved frontiers

- **no_caller_for_implicit_entry** at `store_load_float_round_trip/O2` / context C0: Backward transparent value flow could not reach a complete source for the stored value.
