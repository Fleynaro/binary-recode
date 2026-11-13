# GlobalPointerSlotTransfersObjectProvenanceAcrossFunctions

One function stores an object pointer into an absolute global slot; another loads that pointer and reads a field from its pointee.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `stress-global-pointer-slot-v1` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 2 / 6 / 11 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 2 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 14 / 3 / 10 / 2 |
| Source instructions / exact encodings / observed bytes | 2 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `global_pointer_reader` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `global_pointer_writer` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `global_pointer_reader` at `ram:0x941000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `global_pointer_writer` at `ram:0x940000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function global_pointer_writer

Entry: `ram:0x940000`; graph revision: 1; operations: 2; values: 4.

### Independent source-model oracle

```c
struct FxTarget { unsigned int value_0x08; };
FxTarget *shared_target;
void publish(FxTarget *p) { shared_target = p; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x940000 | 0 | STORE | - | const:0x1:8, const:0xa00000:8, register:0x8:8 |
| ram:0x940000 | 1 | RETURN | - | const:0x0:8 |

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
| 1 | 1 | 8 bytes | write | 0 | no |

## Function global_pointer_reader

Entry: `ram:0x941000`; graph revision: 2; operations: 4; values: 7.

### Independent source-model oracle

```c
struct FxTarget { unsigned int value_0x08; };
extern FxTarget *shared_target;
unsigned int consume(void) { return shared_target->value_0x08; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x941000 | 0 | LOAD | unique:0x941100:8 | const:0x1:8, const:0xa00000:8 |
| ram:0x941000 | 1 | INT_ADD | unique:0x941108:8 | unique:0x941100:8, const:0x8:8 |
| ram:0x941000 | 2 | LOAD | unique:0x941110:4 | const:0x1:8, unique:0x941108:8 |
| ram:0x941000 | 3 | RETURN | - | const:0x0:8 |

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
| 1 | 1 | 8 bytes | read | 0 | no |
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
| G0 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G0 | 0 | 8 bytes | whole access |  | write | data pointer (64 bits, may, C0: true) | `true` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x0/8B / RW / data pointer | F0, F2 |
| S1 | G1 | 1 | yes | +0x8/4B / R | F1 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | absolute addressed storage | ram:0xa00000 | - | must |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O4 (global_pointer_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (global_pointer_reader / op3)` |
| `O4 (global_pointer_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (global_pointer_reader / op3)` |
| `O5 (global_pointer_reader / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (global_pointer_reader / op3)` |
| `O5 (global_pointer_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (global_pointer_reader / op3)` |
| `O5 (global_pointer_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (global_pointer_reader / op3)` |
| `O15 (global_pointer_writer / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C0 / `true` | `O0 (global_pointer_reader / op1)` |
| `O4 (global_pointer_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (global_pointer_reader / op3)` |
| `O15 (global_pointer_writer / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C0 / `true` | `O0 (global_pointer_reader / op1)` |
| `O4 (global_pointer_reader / V1)` | data pointer | unspecified | whole value | lower alternative | none | must | C0 / `true` | `O0 (global_pointer_reader / op1)` |
| `O4 (global_pointer_reader / V1)` | data pointer | unspecified | whole value | upper requirement | none | must | C0 / `true` | `O0 (global_pointer_reader / op1)` |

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
  O14["F1 / V2"]
  O15["F1 / V3"]
  O4 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O5
  O8 -.->|same object / unspecified / unspecified to unspecified / c- / boundary none| O14
  O15 -.->|exact bits / memory load / 0..64 to 0..64 / c- / boundary O0| O4
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O4 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O5
  O9 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O5
  O7 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2| O6
  O5 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2| O6
  O15 -.->|same object / memory load / 0..64 to 0..64 / c- / boundary O0| O4
  O4 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O5
  O4 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O5
  O4 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O5
  O15 -.->|type assignability / unspecified / unspecified to unspecified / c- / boundary none| O4
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O4 | unspecified | O5 | unspecified | 0 | `true` | must | 2 |
| same object | unspecified | O8 | unspecified | O14 | unspecified | - | `true` | must | - |
| exact bits | memory load | O15 | [0,64) | O4 | [0,64) | - | `unknown(global_memory_execution_context)` | may | 0 |
| computed dependency | address calculation | O7 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O8 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O4 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O9 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O7 | unspecified | O6 | unspecified | - | `true` | may | 2 |
| computed dependency | memory load | O5 | unspecified | O6 | unspecified | - | `true` | may | 2 |
| same object | memory load | O15 | [0,64) | O4 | [0,64) | - | `unknown(global_memory_execution_context)` | may | 0 |
| subobject / delta +8 bytes | address calculation | O4 | unspecified | O5 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +8 bytes | address calculation | O4 | unspecified | O5 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O4 | unspecified | O5 | unspecified | 0 | `true` | must | 1 |
| type assignability | unspecified | O15 | unspecified | O4 | unspecified | - | `true` | may | - |

## Independent machine oracle

### MUST

- Global DFG value flow connects the writer's pointer input to the reader's global LOAD.
- The reader field is observed at +0x08 with a four-byte access width.
- Pointer identity propagates through the shared global slot with its may certainty.

### MAY

- The global slot stores a pointer compatible with FxTarget.

### MUST NOT

- The global address is a storage slot and is not the identity of the pointed-to object.

## Unresolved frontiers

- **no_caller_for_implicit_entry** at `global_pointer_writer/O1` / context C1: Backward transparent value flow could not reach a complete source for the stored value.
- **global_memory_order_unknown** at `global_pointer_writer/O1` / context C1: Shared absolute-memory routes were retained, but their execution order or alias set is open.
