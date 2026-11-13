# GlobalSlotWriterAlternativesRemainMayAndSeparate

Two unrelated functions may store distinct object pointers into one global slot; a third function reads the slot and then reads a field from whichever object was stored.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `stress-global-slot-alternatives-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 3 / 8 / 15 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 4 / 4 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 19 / 4 / 12 / 4 |
| Source instructions / exact encodings / observed bytes | 3 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `global_slot_writer_A` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `global_slot_reader` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `global_slot_writer_B` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `global_slot_writer_A` at `ram:0x950000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `global_slot_reader` at `ram:0x952000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `global_slot_writer_B` at `ram:0x951000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function global_slot_writer_A

Entry: `ram:0x950000`; graph revision: 1; operations: 2; values: 4.

### Independent source-model oracle

```c
struct FxTargetA { unsigned int value_0x08; };
void publish_A(FxTargetA *p) { shared_target = p; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x950000 | 0 | STORE | - | const:0x1:8, const:0xa10000:8, register:0x8:8 |
| ram:0x950000 | 1 | RETURN | - | const:0x0:8 |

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

## Function global_slot_writer_B

Entry: `ram:0x951000`; graph revision: 2; operations: 2; values: 4.

### Independent source-model oracle

```c
struct FxTargetB { unsigned int value_0x08; };
void publish_B(FxTargetB *p) { shared_target = p; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x951000 | 0 | STORE | - | const:0x1:8, const:0xa10000:8, register:0x10:8 |
| ram:0x951000 | 1 | RETURN | - | const:0x0:8 |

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
| 1 | 1 | 8 bytes | write | 0 | no |

## Function global_slot_reader

Entry: `ram:0x952000`; graph revision: 3; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned int consume(void) { return shared_target->value_0x08; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x952000 | 0 | LOAD | unique:0x952100:8 | const:0x1:8, const:0xa10000:8 |
| ram:0x952000 | 1 | INT_ADD | unique:0x952108:8 | unique:0x952100:8, const:0x8:8 |
| ram:0x952000 | 2 | LOAD | unique:0x952110:4 | const:0x1:8, unique:0x952108:8 |
| ram:0x952000 | 3 | RETURN | - | const:0x0:8 |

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
| G0 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C1: true)<br/>data pointer (unspecified width, must, C1: true) | `true` | must | machine observation |
| G0 | 0 | 8 bytes | whole access |  | write | data pointer (64 bits, may, C1: true) | `true` | must | machine observation |
| G0 | 0 | 8 bytes | whole access |  | write | data pointer (64 bits, may, C1: true) | `true` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x0/8B / RW / data pointer | F0, F1, F3 |
| S1 | G1 | 1 | yes | +0x8/4B / R | F2 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | absolute addressed storage | ram:0xa10000 | - | must |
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
| `O10 (global_slot_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O8 (global_slot_reader / op3)` |
| `O10 (global_slot_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O8 (global_slot_reader / op3)` |
| `O11 (global_slot_reader / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O8 (global_slot_reader / op3)` |
| `O11 (global_slot_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O8 (global_slot_reader / op3)` |
| `O11 (global_slot_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O8 (global_slot_reader / op3)` |
| `O4 (global_slot_writer_A / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `true` | `O6 (global_slot_reader / op1)` |
| `O21 (global_slot_writer_B / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `true` | `O6 (global_slot_reader / op1)` |
| `O10 (global_slot_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O8 (global_slot_reader / op3)` |
| `O4 (global_slot_writer_A / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `true` | `O6 (global_slot_reader / op1)` |
| `O21 (global_slot_writer_B / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `true` | `O6 (global_slot_reader / op1)` |
| `O10 (global_slot_reader / V1)` | data pointer | unspecified | whole value | lower alternative | none | must | C1 / `true` | `O6 (global_slot_reader / op1)` |
| `O10 (global_slot_reader / V1)` | data pointer | unspecified | whole value | upper requirement | none | must | C1 / `true` | `O6 (global_slot_reader / op1)` |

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
  O3["F0 / V2"]
  O4["F0 / V3"]
  O10["F1 / V1"]
  O11["F1 / V2"]
  O12["F1 / V3"]
  O13["F1 / V4"]
  O14["F1 / V5"]
  O15["F1 / V6"]
  O20["F2 / V2"]
  O21["F2 / V3"]
  O3 -.->|same object / unspecified / unspecified to unspecified / c- / boundary none| O14
  O10 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O11
  O3 -.->|same object / unspecified / unspecified to unspecified / c- / boundary none| O20
  O14 -.->|same object / unspecified / unspecified to unspecified / c- / boundary none| O20
  O4 -.->|exact bits / memory load / 0..64 to 0..64 / c- / boundary O6| O10
  O21 -.->|exact bits / memory load / 0..64 to 0..64 / c- / boundary O6| O10
  O13 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O10
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O10
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O11
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O11
  O13 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O12
  O11 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O12
  O4 -.->|same object / memory load / 0..64 to 0..64 / c- / boundary O6| O10
  O21 -.->|same object / memory load / 0..64 to 0..64 / c- / boundary O6| O10
  O10 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O11
  O10 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O7| O11
  O10 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O7| O11
  O4 -.->|type assignability / unspecified / unspecified to unspecified / c- / boundary none| O10
  O4 -.->|compatible type / unspecified / unspecified to unspecified / c- / boundary none| O21
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| same object | unspecified | O3 | unspecified | O14 | unspecified | - | `true` | must | - |
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O11 | unspecified | 1 | `true` | must | 8 |
| same object | unspecified | O3 | unspecified | O20 | unspecified | - | `true` | must | - |
| same object | unspecified | O14 | unspecified | O20 | unspecified | - | `true` | must | - |
| exact bits | memory load | O4 | [0,64) | O10 | [0,64) | - | `unknown(global_memory_execution_context)` | may | 6 |
| exact bits | memory load | O21 | [0,64) | O10 | [0,64) | - | `unknown(global_memory_execution_context)` | may | 6 |
| computed dependency | address calculation | O13 | unspecified | O10 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O14 | unspecified | O10 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O10 | unspecified | O11 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O15 | unspecified | O11 | unspecified | - | `true` | may | 7 |
| computed dependency | memory load | O13 | unspecified | O12 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O11 | unspecified | O12 | unspecified | - | `true` | may | 8 |
| same object | memory load | O4 | [0,64) | O10 | [0,64) | - | `unknown(global_memory_execution_context)` | may | 6 |
| same object | memory load | O21 | [0,64) | O10 | [0,64) | - | `unknown(global_memory_execution_context)` | may | 6 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O11 | unspecified | 1 | `true` | must | 8 |
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O11 | unspecified | 1 | `true` | must | 7 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O11 | unspecified | 1 | `true` | must | 7 |
| type assignability | unspecified | O4 | unspecified | O10 | unspecified | - | `true` | may | - |
| compatible type | unspecified | O4 | unspecified | O21 | unspecified | - | `true` | may | - |

## Independent machine oracle

### MUST

- Both writer inputs reach the reader LOAD through separate may memory routes.
- The reader retains the +0x08 four-byte field observation.

### MAY

- The current global slot value may point to either writer's object.

### MUST NOT

- The two writer inputs are one proven object or one proven type.
- Either writer is the uniquely last write at the reader.

## Unresolved frontiers

- **no_caller_for_implicit_entry** at `global_slot_writer_A/O1` / context C0: Backward transparent value flow could not reach a complete source for the stored value.
- **no_caller_for_implicit_entry** at `global_slot_writer_B/O1` / context C2: Backward transparent value flow could not reach a complete source for the stored value.
- **global_memory_order_unknown** at `global_slot_writer_A/O1` / context C0: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **global_memory_order_unknown** at `global_slot_writer_B/O1` / context C2: Shared absolute-memory routes were retained, but their execution order or alias set is open.
