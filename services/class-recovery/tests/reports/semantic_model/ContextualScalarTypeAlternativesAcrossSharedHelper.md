# ContextualScalarTypeAlternativesAcrossSharedHelper

Two callers transfer integer and floating-point bit patterns through one helper whose body also requires integer arithmetic. Lower alternatives flow into the formal; the upper use requirement flows back to each actual with its own invocation context.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `contextual-scalar-type-alternatives-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 3 / 8 / 13 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 0 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 0 |
| Relations / fields / type uses / frontiers | 15 / 0 / 18 / 0 |
| Source instructions / exact encodings / observed bytes | 3 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `integer_type_caller` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `typed_requirement_relay` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `floating_type_caller` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `integer_type_caller` at `ram:0x842000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `typed_requirement_relay` at `ram:0x842100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `floating_type_caller` at `ram:0x842200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function typed_requirement_relay

Entry: `ram:0x842100`; graph revision: 1; operations: 2; values: 4.

### Independent source-model oracle

```c
uint64_t typed_requirement_relay(uint64_t bits) {
    uint64_t ignored = bits + 1;
    return bits;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x842100 | 0 | COPY | register:0x0:8 | register:0x8:8 |
| ram:0x842100 | 1 | INT_ADD | unique:0x842200:8 | register:0x8:8, const:0x1:8 |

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

## Function integer_type_caller

Entry: `ram:0x842000`; graph revision: 2; operations: 3; values: 5.

### Independent source-model oracle

```c
uint64_t integer_type_caller(uint64_t x) {
    uint64_t bits = x + 1;
    return typed_requirement_relay(bits);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x842000 | 0 | INT_ADD | unique:0x842100:8 | register:0x10:8, const:0x1:8 |
| ram:0x842000 | 1 | COPY | register:0x8:8 | unique:0x842100:8 |
| ram:0x842000 | 2 | CALL | - | const:0x842100:8 |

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

## Function floating_type_caller

Entry: `ram:0x842200`; graph revision: 3; operations: 3; values: 4.

### Independent source-model oracle

```c
uint64_t floating_type_caller(double x) {
    double bits = x + x;
    return typed_requirement_relay(bits);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x842200 | 0 | FLOAT_ADD | unique:0x842300:8 | register:0x100:8, register:0x100:8 |
| ram:0x842200 | 1 | COPY | register:0x8:8 | unique:0x842300:8 |
| ram:0x842200 | 2 | CALL | - | const:0x842100:8 |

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

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O3 (F0/V1), O4 (F0/V2) |
| 1 | O10 (F1/V1), O12 (F1/V3) |
| 2 | O17 (F2/V1), O18 (F2/V2) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O3, O4, O5 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 1 | O10, O11, O12 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 2 | O17, O18 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| - | No observed-layout signatures | 0 | - | - | - |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| - | No candidate object views | - | - | - |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O3 (integer_type_caller / V1)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O0 (integer_type_caller / op1)` |
| `O5 (integer_type_caller / V3)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O0 (integer_type_caller / op1)` |
| `O11 (typed_requirement_relay / V2)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O9 (typed_requirement_relay / op2)` |
| `O12 (typed_requirement_relay / V3)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O9 (typed_requirement_relay / op2)` |
| `O17 (floating_type_caller / V1)` | floating point | 64 bits | whole value | lower alternative | none | must | - | `O14 (floating_type_caller / op1)` |
| `O19 (floating_type_caller / V3)` | floating point | 64 bits | whole value | upper requirement | none | must | - | `O14 (floating_type_caller / op1)` |
| `O7 (integer_type_caller / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O2 (integer_type_caller / op3)` |
| `O20 (floating_type_caller / V4)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O16 (floating_type_caller / op3)` |
| `O4 (integer_type_caller / V2)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O1 (integer_type_caller / op2)` |
| `O4 (integer_type_caller / V2)` | integer | 64 bits | whole value | upper requirement | none | may | C0 / `callsite(psm-function-sha256-v1-184a0832ac5fb06d76c2aff01dcc9a422a357dc9baf85bacff44b61c5d50a0a1,op=3) && (true)` | `O2 (integer_type_caller / op3)` |
| `O18 (floating_type_caller / V2)` | integer | 64 bits | whole value | upper requirement | none | may | C1 / `callsite(psm-function-sha256-v1-8b3c4b2ab1a53fa3d53231550167d7379c0c30a633da28483641e41ccf4b7522,op=3) && (true)` | `O16 (floating_type_caller / op3)` |
| `O18 (floating_type_caller / V2)` | floating point | 64 bits | whole value | lower alternative | none | must | - | `O15 (floating_type_caller / op2)` |
| `O12 (typed_requirement_relay / V3)` | integer | 64 bits | whole value | lower alternative | none | may | C0 / `callsite(psm-function-sha256-v1-184a0832ac5fb06d76c2aff01dcc9a422a357dc9baf85bacff44b61c5d50a0a1,op=3) && (true)` | `O2 (integer_type_caller / op3)` |
| `O3 (integer_type_caller / V1)` | integer | 64 bits | whole value | upper requirement | none | may | C0 / `callsite(psm-function-sha256-v1-184a0832ac5fb06d76c2aff01dcc9a422a357dc9baf85bacff44b61c5d50a0a1,op=3) && (true)` | `O1 (integer_type_caller / op2)` |
| `O17 (floating_type_caller / V1)` | integer | 64 bits | whole value | upper requirement | none | may | C1 / `callsite(psm-function-sha256-v1-8b3c4b2ab1a53fa3d53231550167d7379c0c30a633da28483641e41ccf4b7522,op=3) && (true)` | `O15 (floating_type_caller / op2)` |
| `O12 (typed_requirement_relay / V3)` | floating point | 64 bits | whole value | lower alternative | none | may | C1 / `callsite(psm-function-sha256-v1-8b3c4b2ab1a53fa3d53231550167d7379c0c30a633da28483641e41ccf4b7522,op=3) && (true)` | `O16 (floating_type_caller / op3)` |
| `O10 (typed_requirement_relay / V1)` | integer | 64 bits | whole value | lower alternative | none | may | C0 / `callsite(psm-function-sha256-v1-184a0832ac5fb06d76c2aff01dcc9a422a357dc9baf85bacff44b61c5d50a0a1,op=3) && (true)` | `O8 (typed_requirement_relay / op1)` |
| `O10 (typed_requirement_relay / V1)` | floating point | 64 bits | whole value | lower alternative | none | may | C1 / `callsite(psm-function-sha256-v1-8b3c4b2ab1a53fa3d53231550167d7379c0c30a633da28483641e41ccf4b7522,op=3) && (true)` | `O8 (typed_requirement_relay / op1)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C0 | 0 | yes | F0 | O12 | - | - | No typed atoms | - | - | - | - |
| C1 | 0 | yes | F2 | O12 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O6["F0 / V4"]
  O10["F1 / V1"]
  O11["F1 / V2"]
  O12["F1 / V3"]
  O13["F1 / V4"]
  O17["F2 / V1"]
  O18["F2 / V2"]
  O19["F2 / V3"]
  O5 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O0| O3
  O5 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O0| O3
  O6 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O0| O3
  O3 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O1| O4
  O12 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O8| O10
  O12 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O11
  O12 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O9| O11
  O13 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O11
  O19 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O14| O17
  O17 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O15| O18
  O4 -.->|call argument / call argument transfer / 0..64 to 0..64 / c0 / boundary O2| O12
  O4 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c0 / boundary O2| O12
  O5 -.->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O3
  O18 -.->|call argument / call argument transfer / 0..64 to 0..64 / c1 / boundary O16| O12
  O18 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c1 / boundary O16| O12
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| computed dependency | computed | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| semantic quantity | computed | O5 | unspecified | O3 | unspecified | - | `true` | hypothesis | 0 |
| computed dependency | computed | O6 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| exact bits | exact identity | O3 | [0,64) | O4 | [0,64) | - | `true` | must | 1 |
| exact bits | exact identity | O12 | [0,64) | O10 | [0,64) | - | `true` | must | 8 |
| computed dependency | computed | O12 | unspecified | O11 | unspecified | - | `true` | may | 9 |
| semantic quantity | computed | O12 | unspecified | O11 | unspecified | - | `true` | hypothesis | 9 |
| computed dependency | computed | O13 | unspecified | O11 | unspecified | - | `true` | may | 9 |
| computed dependency | computed | O19 | unspecified | O17 | unspecified | - | `true` | may | 14 |
| exact bits | exact identity | O17 | [0,64) | O18 | [0,64) | - | `true` | must | 15 |
| call argument | call argument transfer | O4 | [0,64) | O12 | [0,64) | 0 | `true` | may | 2 |
| exact bits | call argument transfer | O4 | [0,64) | O12 | [0,64) | 0 | `true` | may | 2 |
| address expression / delta +1 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | may | 2 |
| call argument | call argument transfer | O18 | [0,64) | O12 | [0,64) | 1 | `true` | may | 16 |
| exact bits | call argument transfer | O18 | [0,64) | O12 | [0,64) | 1 | `true` | may | 16 |

## Independent machine oracle

### MUST

- The shared RCX formal receives an integer interpretation from one caller and a floating interpretation from the other.
- The two alternatives remain context-qualified and do not establish source-level type equality.

### MAY

- The report distinguishes lower alternatives from upper requirements on the shared formal and its callers.

### MUST NOT

- A type bound observed on one caller route is not propagated into the sibling invocation context.

## Unresolved frontiers

No unresolved frontiers were returned.
