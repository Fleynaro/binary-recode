# PointerPropagationDepthLimitProducesFrontier

A configured pointer-transfer cap preserves local field evidence while explicitly marking the semantic pointer closure partial.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `stress-pointer-depth-limit-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 7 / 10 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 1 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 16 / 1 / 18 / 7 |
| Source instructions / exact encodings / observed bytes | 1 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `bounded_pointer_transfer` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `bounded_pointer_transfer` at `ram:0x960000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function bounded_pointer_transfer

Entry: `ram:0x960000`; graph revision: 1; operations: 7; values: 10.

### Independent source-model oracle

```c
struct Node { unsigned int value_0x08; };
unsigned int read_bounded(Node *node) { return node->value_0x08; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x960000 | 0 | COPY | unique:0x960100:8 | register:0x8:8 |
| ram:0x960000 | 1 | COPY | unique:0x960108:8 | unique:0x960100:8 |
| ram:0x960000 | 2 | COPY | unique:0x960110:8 | unique:0x960108:8 |
| ram:0x960000 | 3 | COPY | unique:0x960118:8 | unique:0x960110:8 |
| ram:0x960000 | 4 | INT_ADD | unique:0x960120:8 | unique:0x960118:8, const:0x8:8 |
| ram:0x960000 | 5 | LOAD | unique:0x960128:4 | const:0x1:8, unique:0x960120:8 |
| ram:0x960000 | 6 | RETURN | - | const:0x0:8 |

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
| 1 | 6 | 4 bytes | read | 8 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O7 (F0/V1), O8 (F0/V2), O9 (F0/V3), O10 (F0/V4), O13 (F0/V7) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O7, O8, O9, O10, O13 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x8/4B / R | F0 |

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
| `O13 (bounded_pointer_transfer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O5 (bounded_pointer_transfer / op6)` |
| `O13 (bounded_pointer_transfer / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O5 (bounded_pointer_transfer / op6)` |
| `O11 (bounded_pointer_transfer / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O5 (bounded_pointer_transfer / op6)` |
| `O11 (bounded_pointer_transfer / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O5 (bounded_pointer_transfer / op6)` |
| `O11 (bounded_pointer_transfer / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O5 (bounded_pointer_transfer / op6)` |
| `O7 (bounded_pointer_transfer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O0 (bounded_pointer_transfer / op1)` |
| `O10 (bounded_pointer_transfer / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O5 (bounded_pointer_transfer / op6)` |
| `O10 (bounded_pointer_transfer / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O5 (bounded_pointer_transfer / op6)` |
| `O8 (bounded_pointer_transfer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (bounded_pointer_transfer / op2)` |
| `O9 (bounded_pointer_transfer / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (bounded_pointer_transfer / op4)` |
| `O9 (bounded_pointer_transfer / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (bounded_pointer_transfer / op4)` |
| `O9 (bounded_pointer_transfer / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (bounded_pointer_transfer / op3)` |
| `O8 (bounded_pointer_transfer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (bounded_pointer_transfer / op3)` |
| `O8 (bounded_pointer_transfer / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (bounded_pointer_transfer / op3)` |
| `O10 (bounded_pointer_transfer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (bounded_pointer_transfer / op4)` |
| `O7 (bounded_pointer_transfer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (bounded_pointer_transfer / op2)` |
| `O7 (bounded_pointer_transfer / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (bounded_pointer_transfer / op2)` |
| `O13 (bounded_pointer_transfer / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O0 (bounded_pointer_transfer / op1)` |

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
  O7["F0 / V1"]
  O8["F0 / V2"]
  O9["F0 / V3"]
  O10["F0 / V4"]
  O11["F0 / V5"]
  O12["F0 / V6"]
  O13["F0 / V7"]
  O14["F0 / V8"]
  O15["F0 / V9"]
  O10 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O11
  O13 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O7
  O7 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O1| O8
  O8 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O2| O9
  O9 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O3| O10
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O11
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O11
  O15 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O5| O12
  O11 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O5| O12
  O13 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O0| O7
  O10 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O11
  O7 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O1| O8
  O8 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O2| O9
  O9 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O3| O10
  O10 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O11
  O10 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O11
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 5 |
| exact bits | exact identity | O13 | [0,64) | O7 | [0,64) | - | `true` | must | 0 |
| exact bits | exact identity | O7 | [0,64) | O8 | [0,64) | - | `true` | must | 1 |
| exact bits | exact identity | O8 | [0,64) | O9 | [0,64) | - | `true` | must | 2 |
| exact bits | exact identity | O9 | [0,64) | O10 | [0,64) | - | `true` | must | 3 |
| computed dependency | address calculation | O10 | unspecified | O11 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O14 | unspecified | O11 | unspecified | - | `true` | may | 4 |
| computed dependency | memory load | O15 | unspecified | O12 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O11 | unspecified | O12 | unspecified | - | `true` | may | 5 |
| same object | exact identity | O13 | [0,64) | O7 | [0,64) | - | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 5 |
| same object | exact identity | O7 | [0,64) | O8 | [0,64) | - | `true` | must | 1 |
| same object | exact identity | O8 | [0,64) | O9 | [0,64) | - | `true` | must | 2 |
| same object | exact identity | O9 | [0,64) | O10 | [0,64) | - | `true` | must | 3 |
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 4 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 4 |

## Independent machine oracle

### MUST

- The raw +0x08 four-byte field access remains indexed.

### MAY

- No candidate projection expected.

### MUST NOT

- Pointer interpretations continue past the configured one-transfer limit.

## Unresolved frontiers

- **pointer_transfer_depth** at `bounded_pointer_transfer/V2` / context C0 / bits [0,64): Pointer interpretation propagation reached the configured transfer-depth limit.
- **pointer_transfer_depth** at `bounded_pointer_transfer/V3` / context C0 / bits [0,64): Pointer interpretation propagation reached the configured transfer-depth limit.
- **type_transfer_depth** at `bounded_pointer_transfer/V3` / context C0 / bits [0,64): Type-use propagation reached the configured exact-transfer depth limit.
- **type_transfer_depth** at `bounded_pointer_transfer/V2` / context C0 / bits [0,64): Type-use propagation reached the configured exact-transfer depth limit.
- **pointer_transfer_depth** at `bounded_pointer_transfer/V4` / context C0 / bits [0,64): Pointer interpretation propagation reached the configured transfer-depth limit.
- **pointer_transfer_depth** at `bounded_pointer_transfer/V1` / context C0 / bits [0,64): Pointer interpretation propagation reached the configured transfer-depth limit.
- **pointer_transfer_depth** at `bounded_pointer_transfer/V7` / context C0 / bits [0,64): Pointer interpretation propagation reached the configured transfer-depth limit.
