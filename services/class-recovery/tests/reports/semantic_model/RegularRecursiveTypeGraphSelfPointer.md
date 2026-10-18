# RegularRecursiveTypeGraphSelfPointer

An input object pointer is stored into its own pointer field, then the resulting link is dereferenced. The regular type-shape query must terminate with a finite reference cycle and preserve exact field and field and unresolved points-to provenance.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `regular-recursive-self-linked-node-v1` |
| Model identity | `psm-model-sha256-v20-c0e2836d81c0d673bffd49c3ee55ec3b1961688f9a1e86643bfc226da3cfc181` |
| Rule set | `program-semantic-model.rules.v21` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 6 / 9 |
| Memory accesses / transparent queries | 3 / 1 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 18 / 3 / 20 / 1 |
| Source instructions / exact encodings / observed bytes | 6 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `self_linked_stack_node` | 0 / 6 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `self_linked_stack_node` at `ram:0x9c0000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function self_linked_stack_node

Entry: `ram:0x9c0000`; graph revision: 1; operations: 6; values: 9.

### Independent source-model oracle

```c
struct Node { Node *next; unsigned long long value; };
void initialize(Node *p) { p->next = p; observe(p->next->value); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9c0000 | 0 | INT_ADD | unique:0x9c0108:8 | register:0x8:8, const:0x8:8 |
| ram:0x9c0001 | 0 | STORE | - | const:0x1:8, unique:0x9c0108:8, register:0x8:8 |
| ram:0x9c0002 | 0 | LOAD | unique:0x9c0110:8 | const:0x1:8, unique:0x9c0108:8 |
| ram:0x9c0003 | 0 | INT_ADD | unique:0x9c0118:8 | unique:0x9c0110:8, const:0x10:8 |
| ram:0x9c0004 | 0 | LOAD | unique:0x9c0120:8 | const:0x1:8, unique:0x9c0118:8 |
| ram:0x9c0005 | 0 | RETURN | - | const:0x0:8 |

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

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Logical bits | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G0 | 8 | 8 bytes | whole access |  | write | data pointer (64 bits, must, C0: true) | `true` | must | machine observation |
| G1 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x8/8B / RW / data pointer | F0, F1 |
| S1 | G1 | 1 | yes | +0x10/8B / R | F2 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path agreed on the current value, while each alternative still preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|
| `O10 (self_linked_stack_node / V5)` | data pointer | 64 bits | lower alternative | none | must | C0 / `true` | `O1 (self_linked_stack_node / op2)` |
| `O10 (self_linked_stack_node / V5)` | data pointer | 64 bits | upper requirement | none | must | C0 / `true` | `O1 (self_linked_stack_node / op2)` |
| `O6 (self_linked_stack_node / V1)` | data pointer | 64 bits | lower alternative | none | must | C0 / `true` | `O1 (self_linked_stack_node / op2)` |
| `O6 (self_linked_stack_node / V1)` | data pointer | 64 bits | upper requirement | none | must | C0 / `true` | `O1 (self_linked_stack_node / op2)` |
| `O10 (self_linked_stack_node / V5)` | data pointer | 64 bits | lower alternative | none | must | C0 / `true` | `O2 (self_linked_stack_node / op3)` |
| `O10 (self_linked_stack_node / V5)` | data pointer | 64 bits | upper requirement | none | must | C0 / `true` | `O2 (self_linked_stack_node / op3)` |
| `O6 (self_linked_stack_node / V1)` | data pointer | 64 bits | lower alternative | none | must | C0 / `true` | `O2 (self_linked_stack_node / op3)` |
| `O6 (self_linked_stack_node / V1)` | data pointer | 64 bits | upper requirement | none | must | C0 / `true` | `O2 (self_linked_stack_node / op3)` |
| `O7 (self_linked_stack_node / V2)` | data pointer | 64 bits | lower alternative | none | must | C0 / `true` | `O4 (self_linked_stack_node / op5)` |
| `O7 (self_linked_stack_node / V2)` | data pointer | 64 bits | upper requirement | none | must | C0 / `true` | `O4 (self_linked_stack_node / op5)` |
| `O8 (self_linked_stack_node / V3)` | data pointer | 64 bits | lower alternative | none | must | C0 / `true` | `O4 (self_linked_stack_node / op5)` |
| `O8 (self_linked_stack_node / V3)` | data pointer | 64 bits | upper requirement | none | must | C0 / `true` | `O4 (self_linked_stack_node / op5)` |
| `O6 (self_linked_stack_node / V1)` | data pointer | 64 bits | upper requirement | write pointee | must | C0 / `true` | `O1 (self_linked_stack_node / op2)` |
| `O6 (self_linked_stack_node / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C0 / `true` | `O2 (self_linked_stack_node / op3)` |
| `O8 (self_linked_stack_node / V3)` | data pointer | 64 bits | upper requirement | read pointee | must | C0 / `true` | `O4 (self_linked_stack_node / op5)` |
| `O10 (self_linked_stack_node / V5)` | data pointer | 64 bits | upper requirement | write pointee | must | C0 / `true` | `O1 (self_linked_stack_node / op2)` |
| `O10 (self_linked_stack_node / V5)` | data pointer | 64 bits | upper requirement | read pointee | must | C0 / `true` | `O1 (self_linked_stack_node / op2)` |
| `O7 (self_linked_stack_node / V2)` | data pointer | 64 bits | upper requirement | read pointee | must | C0 / `true` | `O4 (self_linked_stack_node / op5)` |
| `O7 (self_linked_stack_node / V2)` | data pointer | unspecified | lower alternative | none | must | C0 / `true` | `O2 (self_linked_stack_node / op3)` |
| `O7 (self_linked_stack_node / V2)` | data pointer | unspecified | upper requirement | none | must | C0 / `true` | `O2 (self_linked_stack_node / op3)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| - | - | - | - | - | - | - | No typed edge atoms | - | - | - | unknown |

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
  O10 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O6
  O10 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O6
  O7 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O8
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O6
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O6
  O12 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O7
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O7
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O8
  O13 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O8
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O9
  O8 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O9
  O10 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O6
  O10 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O6
  O7 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O8
  O10 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O6
  O7 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O8
  O10 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O6
  O7 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O8
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +16 bytes | address calculation | O7 | unspecified | O8 | unspecified | 0 | `true` | must | 4 |
| computed dependency | address calculation | O10 | unspecified | O6 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O11 | unspecified | O6 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O12 | unspecified | O7 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O6 | unspecified | O7 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O7 | unspecified | O8 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O13 | unspecified | O8 | unspecified | - | `true` | may | 3 |
| computed dependency | memory load | O12 | unspecified | O9 | unspecified | - | `true` | may | 4 |
| computed dependency | memory load | O8 | unspecified | O9 | unspecified | - | `true` | may | 4 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +16 bytes | address calculation | O7 | unspecified | O8 | unspecified | 0 | `true` | must | 4 |
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +16 bytes | address calculation | O7 | unspecified | O8 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +16 bytes | address calculation | O7 | unspecified | O8 | unspecified | 0 | `true` | must | 3 |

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

## Finite recursive type-shape graph

Each box is a candidate object view, not a nominal type declaration. Field nodes retain the exact memory observation; value nodes retain the stored or loaded contents; points-to arrows refer to candidate views without merging their identity. A cycle is represented by a reference to an already drawn node, so recursive shapes remain finite.

Graph status: **partial evidence slice**; nodes: 2; field routes: 10; recursive components: 1; frontier: source_model_partial.

```mermaid
graph TD
  G0["candidate object view G0<br/>context any"]
  G1["candidate object view G0<br/>context C0<br/>recursive component R0"]
  F0["field +8 B / 8 B access<br/>WRITE / occurrence O1 / function F0 / local O2<br/>context C0 / must"]
  G0 -->|owns| F0
  V10["contents occurrence O10 / function F0 / local V5"]
  F0 -->|contents| V10
  V10 -->|same owner-root pointer value| G1
  F1["field +8 B / 8 B access<br/>WRITE / occurrence O1 / function F0 / local O2<br/>context C0 / unknown"]
  G0 -->|owns| F1
  V10["contents occurrence O10 / function F0 / local V5"]
  F1 -->|contents| V10
  R0[target region 0 not expanded as an object view]
  V10 -.->|open or unresolved target| R0
  F2["field +8 B / 8 B access<br/>WRITE / occurrence O1 / function F0 / local O2<br/>context C0 / unknown"]
  G0 -->|owns| F2
  V10["contents occurrence O10 / function F0 / local V5"]
  F2 -->|contents| V10
  R0[target region 0 not expanded as an object view]
  V10 -.->|open or unresolved target| R0
  F3["field +8 B / 8 B access<br/>READ / occurrence O2 / function F0 / local O3<br/>context C0 / unknown"]
  G0 -->|owns| F3
  V7["contents occurrence O7 / function F0 / local V2"]
  F3 -->|contents| V7
  R0[target region 0 not expanded as an object view]
  V7 -.->|open or unresolved target| R0
  F4["field +8 B / 8 B access<br/>READ / occurrence O2 / function F0 / local O3<br/>context C0 / unknown"]
  G0 -->|owns| F4
  V7["contents occurrence O7 / function F0 / local V2"]
  F4 -->|contents| V7
  R0[target region 0 not expanded as an object view]
  V7 -.->|open or unresolved target| R0
  F5["field +8 B / 8 B access<br/>WRITE / occurrence O1 / function F0 / local O2<br/>context C0 / must"]
  G1 -->|owns| F5
  V10["contents occurrence O10 / function F0 / local V5"]
  F5 -->|contents| V10
  V10 -->|same owner-root pointer value| G1
  F6["field +8 B / 8 B access<br/>WRITE / occurrence O1 / function F0 / local O2<br/>context C0 / unknown"]
  G1 -->|owns| F6
  V10["contents occurrence O10 / function F0 / local V5"]
  F6 -->|contents| V10
  R0[target region 0 not expanded as an object view]
  V10 -.->|open or unresolved target| R0
  F7["field +8 B / 8 B access<br/>WRITE / occurrence O1 / function F0 / local O2<br/>context C0 / unknown"]
  G1 -->|owns| F7
  V10["contents occurrence O10 / function F0 / local V5"]
  F7 -->|contents| V10
  R0[target region 0 not expanded as an object view]
  V10 -.->|open or unresolved target| R0
  F8["field +8 B / 8 B access<br/>READ / occurrence O2 / function F0 / local O3<br/>context C0 / unknown"]
  G1 -->|owns| F8
  V7["contents occurrence O7 / function F0 / local V2"]
  F8 -->|contents| V7
  R0[target region 0 not expanded as an object view]
  V7 -.->|open or unresolved target| R0
  F9["field +8 B / 8 B access<br/>READ / occurrence O2 / function F0 / local O3<br/>context C0 / unknown"]
  G1 -->|owns| F9
  V7["contents occurrence O7 / function F0 / local V2"]
  F9 -->|contents| V7
  R0[target region 0 not expanded as an object view]
  V7 -.->|open or unresolved target| R0
```

Repeated field routes retain separate operation and context provenance; they are not silently collapsed into one declaration. The graph is a finite representation of observed shape and inclusion evidence. Recursive edges do not by themselves prove that every object in the candidate views has one source-language class type.
