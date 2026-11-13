# RegularRecursiveTypeGraphSelfPointer

An input object pointer is stored into its own pointer field, then the resulting link is dereferenced. The regular type-shape query must terminate with a finite reference cycle and preserve exact field and field and unresolved points-to provenance.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `regular-recursive-self-linked-node-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 9 / 11 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 4 / 4 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 30 / 4 / 27 / 4 |
| Source instructions / exact encodings / observed bytes | 9 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `self_linked_stack_node` | 0 / 9 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `self_linked_stack_node` at `ram:0x9c0000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function self_linked_stack_node

Entry: `ram:0x9c0000`; graph revision: 1; operations: 9; values: 11.

### Independent source-model oracle

```c
struct Node { Node *next; unsigned long long value; unsigned long long adjusted; };
unsigned long long read_next_value(Node *p) { p->next = p; p->adjusted = p->next->value + 1; return p->adjusted; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9c0000 | 0 | INT_ADD | unique:0x9c0108:8 | register:0x8:8, const:0x8:8 |
| ram:0x9c0001 | 0 | STORE | - | const:0x1:8, unique:0x9c0108:8, register:0x8:8 |
| ram:0x9c0002 | 0 | LOAD | unique:0x9c0110:8 | const:0x1:8, unique:0x9c0108:8 |
| ram:0x9c0003 | 0 | INT_ADD | unique:0x9c0118:8 | unique:0x9c0110:8, const:0x10:8 |
| ram:0x9c0004 | 0 | LOAD | unique:0x9c0120:8 | const:0x1:8, unique:0x9c0118:8 |
| ram:0x9c0005 | 0 | INT_ADD | unique:0x9c0128:8 | unique:0x9c0120:8, const:0x1:8 |
| ram:0x9c0006 | 0 | INT_ADD | unique:0x9c0130:8 | register:0x8:8, const:0x20:8 |
| ram:0x9c0007 | 0 | STORE | - | const:0x1:8, unique:0x9c0130:8, unique:0x9c0128:8 |
| ram:0x9c0008 | 0 | RETURN | - | unique:0x9c0128:8 |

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
| 1 | 2 | 8 bytes | write | 8 | no |
| 2 | 3 | 8 bytes | read | 8 | no |
| 3 | 5 | 8 bytes | read | 16 | no |
| 4 | 8 | 8 bytes | write | 32 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O12, O13 | `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G0 | 8 | 8 bytes | whole access |  | write | data pointer (64 bits, must, C0: true) | `true` | must | machine observation |
| G0 | 32 | 8 bytes | whole access |  | write | integer (64 bits, must) | `true` | must | machine observation |
| G1 | 16 | 8 bytes | whole access |  | read | integer (64 bits, must) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 2 | yes | +0x8/8B / RW / data pointer<br>+0x20/8B / W / integer | F0, F1, F3 |
| S1 | G1 | 1 | yes | +0x10/8B / R / integer | F2 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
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
| `O15 (self_linked_stack_node / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (self_linked_stack_node / op2)` |
| `O15 (self_linked_stack_node / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (self_linked_stack_node / op2)` |
| `O9 (self_linked_stack_node / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (self_linked_stack_node / op2)` |
| `O9 (self_linked_stack_node / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (self_linked_stack_node / op2)` |
| `O15 (self_linked_stack_node / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (self_linked_stack_node / op3)` |
| `O15 (self_linked_stack_node / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (self_linked_stack_node / op3)` |
| `O9 (self_linked_stack_node / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (self_linked_stack_node / op3)` |
| `O9 (self_linked_stack_node / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (self_linked_stack_node / op3)` |
| `O10 (self_linked_stack_node / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O4 (self_linked_stack_node / op5)` |
| `O10 (self_linked_stack_node / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O4 (self_linked_stack_node / op5)` |
| `O11 (self_linked_stack_node / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O4 (self_linked_stack_node / op5)` |
| `O11 (self_linked_stack_node / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O4 (self_linked_stack_node / op5)` |
| `O15 (self_linked_stack_node / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O7 (self_linked_stack_node / op8)` |
| `O15 (self_linked_stack_node / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O7 (self_linked_stack_node / op8)` |
| `O14 (self_linked_stack_node / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O7 (self_linked_stack_node / op8)` |
| `O14 (self_linked_stack_node / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O7 (self_linked_stack_node / op8)` |
| `O13 (self_linked_stack_node / V5)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O5 (self_linked_stack_node / op6)` |
| `O12 (self_linked_stack_node / V4)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O5 (self_linked_stack_node / op6)` |
| `O9 (self_linked_stack_node / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (self_linked_stack_node / op2)` |
| `O9 (self_linked_stack_node / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (self_linked_stack_node / op3)` |
| `O11 (self_linked_stack_node / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O4 (self_linked_stack_node / op5)` |
| `O14 (self_linked_stack_node / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O7 (self_linked_stack_node / op8)` |
| `O15 (self_linked_stack_node / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (self_linked_stack_node / op2)` |
| `O15 (self_linked_stack_node / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (self_linked_stack_node / op2)` |
| `O10 (self_linked_stack_node / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O4 (self_linked_stack_node / op5)` |
| `O10 (self_linked_stack_node / V2)` | data pointer | unspecified | whole value | lower alternative | none | must | C0 / `true` | `O2 (self_linked_stack_node / op3)` |
| `O10 (self_linked_stack_node / V2)` | data pointer | unspecified | whole value | upper requirement | none | must | C0 / `true` | `O2 (self_linked_stack_node / op3)` |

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
  O19["F0 / V11"]
  O15 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O9
  O15 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O9
  O10 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O11
  O15 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O7| O14
  O12 -.->|computed dependency / computed / 0..64 to 0..64 / c- / boundary O5| O13
  O17 -.->|computed dependency / computed / 0..64 to 0..64 / c- / boundary O5| O13
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O9
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O9
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O10
  O9 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O10
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O11
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O11
  O17 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O12
  O11 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O12
  O12 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O13
  O12 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O5| O13
  O17 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O13
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O14
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O14
  O15 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O9
  O15 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O9
  O10 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O11
  O15 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O7| O14
  O15 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O9
  O10 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O11
  O15 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O14
  O15 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O9
  O10 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O11
  O15 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O14
  O15 -.->|type assignability / unspecified / unspecified to unspecified / c- / boundary none| O10
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O15 | unspecified | O9 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O15 | unspecified | O9 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +16 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 4 |
| address expression / delta +32 bytes | address calculation | O15 | unspecified | O14 | unspecified | 0 | `true` | must | 7 |
| computed dependency | computed | O12 | [0,64) | O13 | [0,64) | - | `true` | must | 5 |
| computed dependency | computed | O17 | [0,64) | O13 | [0,64) | - | `true` | must | 5 |
| computed dependency | address calculation | O15 | unspecified | O9 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O16 | unspecified | O9 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O17 | unspecified | O10 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O9 | unspecified | O10 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O10 | unspecified | O11 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O18 | unspecified | O11 | unspecified | - | `true` | may | 3 |
| computed dependency | memory load | O17 | unspecified | O12 | unspecified | - | `true` | may | 4 |
| computed dependency | memory load | O11 | unspecified | O12 | unspecified | - | `true` | may | 4 |
| computed dependency | computed | O12 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| semantic quantity | computed | O12 | unspecified | O13 | unspecified | - | `true` | hypothesis | 5 |
| computed dependency | computed | O17 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O15 | unspecified | O14 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O19 | unspecified | O14 | unspecified | - | `true` | may | 6 |
| subobject / delta +8 bytes | address calculation | O15 | unspecified | O9 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O15 | unspecified | O9 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +16 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 4 |
| subobject / delta +32 bytes | address calculation | O15 | unspecified | O14 | unspecified | 0 | `true` | must | 7 |
| address expression / delta +8 bytes | address calculation | O15 | unspecified | O9 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +16 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +32 bytes | address calculation | O15 | unspecified | O14 | unspecified | 0 | `true` | must | 6 |
| subobject / delta +8 bytes | address calculation | O15 | unspecified | O9 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +16 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +32 bytes | address calculation | O15 | unspecified | O14 | unspecified | 0 | `true` | must | 6 |
| type assignability | unspecified | O15 | unspecified | O10 | unspecified | - | `true` | may | - |

## Independent machine oracle

### MUST

- The +8-byte pointer field records a STORE whose value is the same input pointer used by the field.
- The query materializes that exact root-value reference as a finite back-edge and keeps the open target set as a separate unresolved points-to route.

### MAY

- The cycle is a recursive candidate shape; it is not an unconditional nominal-class or layout-equality claim.

### MUST NOT

- The graph expansion does not clone nodes indefinitely while following the self-pointer.

## Unresolved frontiers

- **no_caller_for_implicit_entry** at `self_linked_stack_node/O2` / context C0: Backward transparent value flow could not reach a complete source for the stored value.
- **pointer_value_not_constant** at `self_linked_stack_node/O8` / context C0: Backward transparent value flow could not reach a complete source for the stored value.
- **unknown_memory_endianness** at `self_linked_stack_node/O3` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **pointer_value_not_constant** at `self_linked_stack_node/O5` / G1 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.

## Finite recursive type-shape graph

Each box is a candidate object view, not a nominal type declaration. Field nodes retain the exact memory observation; value nodes retain the stored or loaded contents; points-to arrows refer to candidate views without merging their identity. Dashed type-use arrows are annotations on a value, not value transfers; the connected field route supplies their context and certainty. Projected routes display caller and callee source contexts separately because their predicates belong to different function scopes. An annotation may use a different context ID when it duplicates the source field's exact local CFG route; it is never joined by display text alone. A cycle is represented by a reference to an already drawn node, so recursive shapes remain finite.

Graph status: **partial evidence slice**; nodes: 2; field routes: 12; type-use fact links: 70; recursive components: 1; frontier: source_model_partial.

```mermaid
graph TD
  G0["candidate object view G0<br/>context any"]
  G1["candidate object view G0<br/>context C0<br/>recursive component R0"]
  F0["field +8 B / 8 B access<br/>WRITE / occurrence O1 / function F0 / local O2<br/>context C0 / must"]
  G0 -->|owns| F0
  V15["contents occurrence O15 / function F0 / local V7"]
  F0 -->|contents| V15
  TE0["machine type-use evidence, not a source declaration<br/>data pointer use / 64 bits<br/>lower alternative / no pointee effect / must<br/>provenance occurrence O1 / function F0 / local O2 / context C0"]
  V15 -.->|type-use evidence| TE0
  TE1["machine type-use evidence, not a source declaration<br/>data pointer use / 64 bits<br/>upper requirement / no pointee effect / must<br/>provenance occurrence O1 / function F0 / local O2 / context C0"]
  V15 -.->|type-use evidence| TE1
  TE4["machine type-use evidence, not a source declaration<br/>data pointer use / 64 bits<br/>lower alternative / no pointee effect / must<br/>provenance occurrence O2 / function F0 / local O3 / context C0"]
  V15 -.->|type-use evidence| TE4
  TE5["machine type-use evidence, not a source declaration<br/>data pointer use / 64 bits<br/>upper requirement / no pointee effect / must<br/>provenance occurrence O2 / function F0 / local O3 / context C0"]
  V15 -.->|type-use evidence| TE5
  TE12["machine type-use evidence, not a source declaration<br/>data pointer use / 64 bits<br/>lower alternative / no pointee effect / must<br/>provenance occurrence O7 / function F0 / local O8 / context C0"]
  V15 -.->|type-use evidence| TE12
  TE13["machine type-use evidence, not a source declaration<br/>data pointer use / 64 bits<br/>upper requirement / no pointee effect / must<br/>provenance occurrence O7 / function F0 / local O8 / context C0"]
  V15 -.->|type-use evidence| TE13
  TE22["machine type-use evidence, not a source declaration<br/>data pointer use / 64 bits<br/>upper requirement / writes pointee / must<br/>provenance occurrence O1 / function F0 / local O2 / context C0"]
  V15 -.->|type-use evidence| TE22
  TE23["machine type-use evidence, not a source declaration<br/>data pointer use / 64 bits<br/>upper requirement / reads pointee / must<br/>provenance occurrence O1 / function F0 / local O2 / context C0"]
  V15 -.->|type-use evidence| TE23
  V15 -->|same owner-root pointer value| G1
  F1["field +8 B / 8 B access<br/>WRITE / occurrence O1 / function F0 / local O2<br/>context C0 / unknown"]
  G0 -->|owns| F1
  V15["contents occurrence O15 / function F0 / local V7"]
  F1 -->|contents| V15
  V15 -.->|type-use evidence| TE0
  V15 -.->|type-use evidence| TE1
  V15 -.->|type-use evidence| TE4
  V15 -.->|type-use evidence| TE5
  V15 -.->|type-use evidence| TE12
  V15 -.->|type-use evidence| TE13
  V15 -.->|type-use evidence| TE22
  V15 -.->|type-use evidence| TE23
  R0[target region 0 not expanded as an object view]
  V15 -.->|open or unresolved target| R0
  F2["field +8 B / 8 B access<br/>WRITE / occurrence O1 / function F0 / local O2<br/>context C0 / unknown"]
  G0 -->|owns| F2
  V15["contents occurrence O15 / function F0 / local V7"]
  F2 -->|contents| V15
  V15 -.->|type-use evidence| TE0
  V15 -.->|type-use evidence| TE1
  V15 -.->|type-use evidence| TE4
  V15 -.->|type-use evidence| TE5
  V15 -.->|type-use evidence| TE12
  V15 -.->|type-use evidence| TE13
  V15 -.->|type-use evidence| TE22
  V15 -.->|type-use evidence| TE23
  R0[target region 0 not expanded as an object view]
  V15 -.->|open or unresolved target| R0
  F3["field +8 B / 8 B access<br/>READ / occurrence O2 / function F0 / local O3<br/>context C0 / unknown"]
  G0 -->|owns| F3
  V10["contents occurrence O10 / function F0 / local V2"]
  F3 -->|contents| V10
  TE8["machine type-use evidence, not a source declaration<br/>data pointer use / 64 bits<br/>lower alternative / no pointee effect / must<br/>provenance occurrence O4 / function F0 / local O5 / context C0"]
  V10 -.->|type-use evidence| TE8
  TE9["machine type-use evidence, not a source declaration<br/>data pointer use / 64 bits<br/>upper requirement / no pointee effect / must<br/>provenance occurrence O4 / function F0 / local O5 / context C0"]
  V10 -.->|type-use evidence| TE9
  TE24["machine type-use evidence, not a source declaration<br/>data pointer use / 64 bits<br/>upper requirement / reads pointee / must<br/>provenance occurrence O4 / function F0 / local O5 / context C0"]
  V10 -.->|type-use evidence| TE24
  TE25["machine type-use evidence, not a source declaration<br/>data pointer use / width unknown<br/>lower alternative / no pointee effect / must<br/>provenance occurrence O2 / function F0 / local O3 / context C0"]
  V10 -.->|type-use evidence| TE25
  TE26["machine type-use evidence, not a source declaration<br/>data pointer use / width unknown<br/>upper requirement / no pointee effect / must<br/>provenance occurrence O2 / function F0 / local O3 / context C0"]
  V10 -.->|type-use evidence| TE26
  R0[target region 0 not expanded as an object view]
  V10 -.->|open or unresolved target| R0
  F4["field +8 B / 8 B access<br/>READ / occurrence O2 / function F0 / local O3<br/>context C0 / unknown"]
  G0 -->|owns| F4
  V10["contents occurrence O10 / function F0 / local V2"]
  F4 -->|contents| V10
  V10 -.->|type-use evidence| TE8
  V10 -.->|type-use evidence| TE9
  V10 -.->|type-use evidence| TE24
  V10 -.->|type-use evidence| TE25
  V10 -.->|type-use evidence| TE26
  R0[target region 0 not expanded as an object view]
  V10 -.->|open or unresolved target| R0
  F5["field +32 B / 8 B access<br/>WRITE / occurrence O7 / function F0 / local O8<br/>context C0 / must"]
  G0 -->|owns| F5
  V13["contents occurrence O13 / function F0 / local V5"]
  F5 -->|contents| V13
  TE16["machine type-use evidence, not a source declaration<br/>integer use / 64 bits<br/>lower alternative / no pointee effect / must<br/>provenance occurrence O5 / function F0 / local O6 / context any"]
  V13 -.->|type-use evidence| TE16
  F6["field +8 B / 8 B access<br/>WRITE / occurrence O1 / function F0 / local O2<br/>context C0 / must"]
  G1 -->|owns| F6
  V15["contents occurrence O15 / function F0 / local V7"]
  F6 -->|contents| V15
  V15 -.->|type-use evidence| TE0
  V15 -.->|type-use evidence| TE1
  V15 -.->|type-use evidence| TE4
  V15 -.->|type-use evidence| TE5
  V15 -.->|type-use evidence| TE12
  V15 -.->|type-use evidence| TE13
  V15 -.->|type-use evidence| TE22
  V15 -.->|type-use evidence| TE23
  V15 -->|same owner-root pointer value| G1
  F7["field +8 B / 8 B access<br/>WRITE / occurrence O1 / function F0 / local O2<br/>context C0 / unknown"]
  G1 -->|owns| F7
  V15["contents occurrence O15 / function F0 / local V7"]
  F7 -->|contents| V15
  V15 -.->|type-use evidence| TE0
  V15 -.->|type-use evidence| TE1
  V15 -.->|type-use evidence| TE4
  V15 -.->|type-use evidence| TE5
  V15 -.->|type-use evidence| TE12
  V15 -.->|type-use evidence| TE13
  V15 -.->|type-use evidence| TE22
  V15 -.->|type-use evidence| TE23
  R0[target region 0 not expanded as an object view]
  V15 -.->|open or unresolved target| R0
  F8["field +8 B / 8 B access<br/>WRITE / occurrence O1 / function F0 / local O2<br/>context C0 / unknown"]
  G1 -->|owns| F8
  V15["contents occurrence O15 / function F0 / local V7"]
  F8 -->|contents| V15
  V15 -.->|type-use evidence| TE0
  V15 -.->|type-use evidence| TE1
  V15 -.->|type-use evidence| TE4
  V15 -.->|type-use evidence| TE5
  V15 -.->|type-use evidence| TE12
  V15 -.->|type-use evidence| TE13
  V15 -.->|type-use evidence| TE22
  V15 -.->|type-use evidence| TE23
  R0[target region 0 not expanded as an object view]
  V15 -.->|open or unresolved target| R0
  F9["field +8 B / 8 B access<br/>READ / occurrence O2 / function F0 / local O3<br/>context C0 / unknown"]
  G1 -->|owns| F9
  V10["contents occurrence O10 / function F0 / local V2"]
  F9 -->|contents| V10
  V10 -.->|type-use evidence| TE8
  V10 -.->|type-use evidence| TE9
  V10 -.->|type-use evidence| TE24
  V10 -.->|type-use evidence| TE25
  V10 -.->|type-use evidence| TE26
  R0[target region 0 not expanded as an object view]
  V10 -.->|open or unresolved target| R0
  F10["field +8 B / 8 B access<br/>READ / occurrence O2 / function F0 / local O3<br/>context C0 / unknown"]
  G1 -->|owns| F10
  V10["contents occurrence O10 / function F0 / local V2"]
  F10 -->|contents| V10
  V10 -.->|type-use evidence| TE8
  V10 -.->|type-use evidence| TE9
  V10 -.->|type-use evidence| TE24
  V10 -.->|type-use evidence| TE25
  V10 -.->|type-use evidence| TE26
  R0[target region 0 not expanded as an object view]
  V10 -.->|open or unresolved target| R0
  F11["field +32 B / 8 B access<br/>WRITE / occurrence O7 / function F0 / local O8<br/>context C0 / must"]
  G1 -->|owns| F11
  V13["contents occurrence O13 / function F0 / local V5"]
  F11 -->|contents| V13
  V13 -.->|type-use evidence| TE16
```

Repeated field routes retain separate operation and context provenance; they are not silently collapsed into one declaration. The graph is a finite representation of observed shape and inclusion evidence. Recursive edges do not by themselves prove that every object in the candidate views has one source-language class type.
