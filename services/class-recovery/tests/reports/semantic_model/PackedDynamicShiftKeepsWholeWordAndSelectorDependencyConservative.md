# PackedDynamicShiftKeepsWholeWordAndSelectorDependencyConservative

A runtime shift selector can choose different source bits on different executions. The model retains the whole physical word and displays separate conservative payload and selector routes, without inventing a fixed packed-member boundary.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `dynamic-shift-packed-reader-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 1 / 6 / 10 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 1 / 1 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 16 / 1 / 15 / 0 |
| Source instructions / exact encodings / observed bytes | 1 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `dynamic_shift_packed_reader` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `dynamic_shift_packed_reader` at `ram:0x821a00` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function dynamic_shift_packed_reader

Entry: `ram:0x821a00`; graph revision: 1; operations: 6; values: 10.

### Independent source-model oracle

```c
unsigned long long read_selected_bits(const unsigned long long *p, unsigned long long shift) {
    unsigned long long raw = *(const unsigned long long *)((const char *)p + 0x30);
    return (raw >> shift) & 0x1f;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x821a00 | 0 | INT_ADD | unique:0x821b00:8 | register:0x8:8, const:0x30:8 |
| ram:0x821a00 | 1 | LOAD | unique:0x821b08:8 | const:0x1:8, unique:0x821b00:8 |
| ram:0x821a00 | 2 | INT_RIGHT | unique:0x821b10:8 | unique:0x821b08:8, register:0x10:8 |
| ram:0x821a00 | 3 | INT_AND | unique:0x821b18:8 | unique:0x821b10:8, const:0x1f:8 |
| ram:0x821a00 | 4 | COPY | register:0x0:8 | unique:0x821b18:8 |
| ram:0x821a00 | 5 | RETURN | - | register:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 48 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O9 (F0/V4), O10 (F0/V5) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O9, O10 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 48 | 8 bytes | whole access |  | read | integer (64 bits, must) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x30/8B / R / integer | F0 |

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
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O11 (dynamic_shift_packed_reader / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (dynamic_shift_packed_reader / op2)` |
| `O11 (dynamic_shift_packed_reader / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (dynamic_shift_packed_reader / op2)` |
| `O6 (dynamic_shift_packed_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (dynamic_shift_packed_reader / op2)` |
| `O6 (dynamic_shift_packed_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (dynamic_shift_packed_reader / op2)` |
| `O8 (dynamic_shift_packed_reader / V3)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O2 (dynamic_shift_packed_reader / op3)` |
| `O7 (dynamic_shift_packed_reader / V2)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O2 (dynamic_shift_packed_reader / op3)` |
| `O14 (dynamic_shift_packed_reader / V9)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O2 (dynamic_shift_packed_reader / op3)` |
| `O9 (dynamic_shift_packed_reader / V4)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O3 (dynamic_shift_packed_reader / op4)` |
| `O8 (dynamic_shift_packed_reader / V3)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O3 (dynamic_shift_packed_reader / op4)` |
| `O6 (dynamic_shift_packed_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (dynamic_shift_packed_reader / op2)` |
| `O11 (dynamic_shift_packed_reader / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (dynamic_shift_packed_reader / op2)` |
| `O9 (dynamic_shift_packed_reader / V4)` | integer | 64 bits | [0,5); logical view `O8 (dynamic_shift_packed_reader / V3)` [0,5) | lower alternative | none | must | - | `O3 (dynamic_shift_packed_reader / op4)` |
| `O10 (dynamic_shift_packed_reader / V5)` | integer | 64 bits | [0,5); logical view `O9 (dynamic_shift_packed_reader / V4)` [0,5) | lower alternative | none | must | - | `O4 (dynamic_shift_packed_reader / op5)` |
| `O10 (dynamic_shift_packed_reader / V5)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O4 (dynamic_shift_packed_reader / op5)` |
| `O10 (dynamic_shift_packed_reader / V5)` | integer | 64 bits | [0,5); logical view `O8 (dynamic_shift_packed_reader / V3)` [0,5) | lower alternative | none | must | - | `O4 (dynamic_shift_packed_reader / op5)` |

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
  O6["F0 / V1"]
  O7["F0 / V2"]
  O8["F0 / V3"]
  O9["F0 / V4"]
  O10["F0 / V5"]
  O11["F0 / V6"]
  O12["F0 / V7"]
  O13["F0 / V8"]
  O14["F0 / V9"]
  O15["F0 / V10"]
  O11 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O6
  O7 -.->|computed dependency / computed / 0..64 to 0..64 / c- / boundary O2| O8
  O8 -->|exact bits / mask / 0..5 to 0..5 / c- / boundary O3| O9
  O9 -->|exact bits / exact identity / 0..5 to 0..5 / c- / boundary O4| O10
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O6
  O12 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O6
  O13 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O7
  O6 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O7
  O7 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O8
  O14 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O8
  O8 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O3| O9
  O15 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O3| O9
  O9 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O4| O10
  O11 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O6
  O11 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O6
  O11 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O6
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +48 bytes | address calculation | O11 | unspecified | O6 | unspecified | 0 | `true` | must | 1 |
| computed dependency | computed | O7 | [0,64) | O8 | [0,64) | - | `true` | must | 2 |
| exact bits | mask | O8 | [0,5) | O9 | [0,5) | - | `true` | must | 3 |
| exact bits | exact identity | O9 | [0,5) | O10 | [0,5) | - | `true` | must | 4 |
| computed dependency | address calculation | O11 | unspecified | O6 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O12 | unspecified | O6 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O13 | unspecified | O7 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O6 | unspecified | O7 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O7 | unspecified | O8 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O14 | unspecified | O8 | unspecified | - | `true` | may | 2 |
| computed dependency | mask | O8 | unspecified | O9 | unspecified | - | `true` | may | 3 |
| computed dependency | mask | O15 | unspecified | O9 | unspecified | - | `true` | may | 3 |
| exact bits | exact identity | O9 | [0,64) | O10 | [0,64) | - | `true` | must | 4 |
| subobject / delta +48 bytes | address calculation | O11 | unspecified | O6 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +48 bytes | address calculation | O11 | unspecified | O6 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +48 bytes | address calculation | O11 | unspecified | O6 | unspecified | 0 | `true` | must | 0 |

## Independent machine oracle

### MUST

- The data operand and the runtime selector both reach the INT_RIGHT result.
- The dynamic-shift value flow is conservative support, not an exact range mapping.
- The semantic model retains one whole-word read and no fixed subrange projection.

### MAY

- The masked result remains an integer use of the dynamic-shift result.

### MUST NOT

- The runtime selector is classified as memory payload.
- A dynamic shift is rendered as an exact source-to-destination bit copy.

## Unresolved frontiers

No unresolved frontiers were returned.
