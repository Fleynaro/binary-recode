# StackActivationBindingComposesAcrossTwoCalls

A stack-owned object crosses two exact installed call frames. The root-to-relay and relay-to-leaf SP transforms must compose without merging either callee's local frame with the root object.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `stack-activation-two-hop-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 3 / 14 / 25 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 2 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 2 |
| Relations / fields / type uses / frontiers | 38 / 2 / 32 / 1 |
| Source instructions / exact encodings / observed bytes | 14 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `stack_activation_leaf` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `stack_activation_relay` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `stack_activation_root` | 0 / 7 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `stack_activation_leaf` at `ram:0xa21b00` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-s1-15-stack-frame-effects-v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `stack_activation_relay` at `ram:0xa21a00` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-s1-15-stack-frame-effects-v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `stack_activation_root` at `ram:0xa21900` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-s1-15-stack-frame-effects-v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function stack_activation_root

Entry: `ram:0xa21900`; graph revision: 1; operations: 7; values: 12.

### Independent source-model oracle

```c
void stack_activation_root(void) { unsigned long long local = 0x11; stack_activation_relay(); (void)local; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21900 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x40:8 |
| ram:0xa21901 | 0 | INT_ADD | unique:0xa21a00:8 | register:0x20:8, const:0x20:8 |
| ram:0xa21902 | 0 | STORE | - | const:0x1:8, unique:0xa21a00:8, const:0x11:8 |
| ram:0xa21903 | 0 | CALL | - | const:0xa21a00:8 |
| ram:0xa21904 | 0 | LOAD | unique:0xa21a08:8 | const:0x1:8, unique:0xa21a00:8 |
| ram:0xa21905 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x40:8 |
| ram:0xa21906 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / unconditional| B_F0_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 8 bytes | write | -32 | no |
| 2 | 5 | 8 bytes | read | -32 | yes |

## Function stack_activation_relay

Entry: `ram:0xa21a00`; graph revision: 2; operations: 4; values: 7.

### Independent source-model oracle

```c
void stack_activation_relay(void) { stack_activation_leaf(); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21a00 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x30:8 |
| ram:0xa21a01 | 0 | CALL | - | const:0xa21b00:8 |
| ram:0xa21a02 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x30:8 |
| ram:0xa21a03 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F1([function entry])
  B_F1_1["block 1"]
  B_F1_2["block 2"]
  ENTRY_F1 -->|entry e1| B_F1_1
  B_F1_1 -->|e2 / unconditional| B_F1_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Function stack_activation_leaf

Entry: `ram:0xa21b00`; graph revision: 3; operations: 3; values: 6.

### Independent source-model oracle

```c
void stack_activation_leaf(void) { *(unsigned long long *)(entry_rsp + 0x60) = 0x33; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21b00 | 0 | INT_ADD | unique:0xa21c00:8 | register:0x20:8, const:0x60:8 |
| ram:0xa21b01 | 0 | STORE | - | const:0x1:8, unique:0xa21c00:8, const:0x33:8 |
| ram:0xa21b02 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | write | 96 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O13, O15 | `integer.constant.quantity_update.v1` |
| 1 | O14, O16 | `integer.constant.quantity_update.v1` |
| 2 | O27, O31 | `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | -32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G0 | -32 | 8 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | -0x20/8B / RW | F0, F1 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | stack frame activation | - | F2 / stack_activation_root | must |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |
| G5 | unknown origin | - | - | unknown |
| G6 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O32 (stack_activation_root / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O22 (stack_activation_root / op3)` |
| `O32 (stack_activation_root / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O22 (stack_activation_root / op3)` |
| `O29 (stack_activation_root / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O22 (stack_activation_root / op3)` |
| `O29 (stack_activation_root / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O22 (stack_activation_root / op3)` |
| `O32 (stack_activation_root / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O24 (stack_activation_root / op5)` |
| `O32 (stack_activation_root / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O24 (stack_activation_root / op5)` |
| `O29 (stack_activation_root / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O24 (stack_activation_root / op5)` |
| `O29 (stack_activation_root / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O24 (stack_activation_root / op5)` |
| `O14 (stack_activation_relay / V2)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O9 (stack_activation_relay / op1)` |
| `O16 (stack_activation_relay / V4)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O9 (stack_activation_relay / op1)` |
| `O15 (stack_activation_relay / V3)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O11 (stack_activation_relay / op3)` |
| `O13 (stack_activation_relay / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O11 (stack_activation_relay / op3)` |
| `O31 (stack_activation_root / V5)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O25 (stack_activation_root / op6)` |
| `O27 (stack_activation_root / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O25 (stack_activation_root / op6)` |
| `O3 (stack_activation_leaf / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | - | `O1 (stack_activation_leaf / op2)` |
| `O18 (stack_activation_relay / V6)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O10 (stack_activation_relay / op2)` |
| `O29 (stack_activation_root / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O22 (stack_activation_root / op3)` |
| `O29 (stack_activation_root / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O24 (stack_activation_root / op5)` |
| `O37 (stack_activation_root / V11)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O23 (stack_activation_root / op4)` |
| `O28 (stack_activation_root / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O22 (stack_activation_root / op3)` |
| `O28 (stack_activation_root / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O22 (stack_activation_root / op3)` |
| `O28 (stack_activation_root / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O22 (stack_activation_root / op3)` |
| `O28 (stack_activation_root / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O22 (stack_activation_root / op3)` |
| `O27 (stack_activation_root / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-912be7f138444b929170629fb46dbfd84dbeadd3cc9fed63fb41c2ed81dd08bc,op=4) && (target(stack_activation_relay@ram:10623488) && true)` | `O23 (stack_activation_root / op4)` |
| `O32 (stack_activation_root / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O22 (stack_activation_root / op3)` |
| `O32 (stack_activation_root / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O22 (stack_activation_root / op3)` |
| `O14 (stack_activation_relay / V2)` | integer | 64 bits | whole value | upper requirement | none | may | C1 / `callsite(psm-function-sha256-v1-67ec31793d9ee91bd51998700ea00e0fd70cac3f67f74d6a5aa342df8041a669,op=2) && (target(stack_activation_leaf@ram:10623744) && true)` | `O10 (stack_activation_relay / op2)` |
| `O13 (stack_activation_relay / V1)` | integer | 64 bits | whole value | lower alternative | none | may | C1 / `callsite(psm-function-sha256-v1-67ec31793d9ee91bd51998700ea00e0fd70cac3f67f74d6a5aa342df8041a669,op=2) && (target(stack_activation_leaf@ram:10623744) && true)` | `O10 (stack_activation_relay / op2)` |
| `O28 (stack_activation_root / V2)` | integer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-912be7f138444b929170629fb46dbfd84dbeadd3cc9fed63fb41c2ed81dd08bc,op=4) && (target(stack_activation_relay@ram:10623488) && true)` | `O23 (stack_activation_root / op4)` |
| `O4 (stack_activation_leaf / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O0 (stack_activation_leaf / op1)` |
| `O4 (stack_activation_leaf / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C3 / `true` | `O0 (stack_activation_leaf / op1)` |
| `O31 (stack_activation_root / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-912be7f138444b929170629fb46dbfd84dbeadd3cc9fed63fb41c2ed81dd08bc,op=4) && (target(stack_activation_relay@ram:10623488) && true)` | `O25 (stack_activation_root / op6)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F1 | O13 | - | - | No typed atoms | - | - | - | - |
| C2 | 0 | yes | F2 | O27 | - | - | No typed atoms | - | - | - | - |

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
  O13["F1 / V1"]
  O14["F1 / V2"]
  O15["F1 / V3"]
  O16["F1 / V4"]
  O17["F1 / V5"]
  O27["F2 / V1"]
  O28["F2 / V2"]
  O29["F2 / V3"]
  O30["F2 / V4"]
  O31["F2 / V5"]
  O32["F2 / V6"]
  O33["F2 / V7"]
  O34["F2 / V8"]
  O35["F2 / V9"]
  O32 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c0 / boundary O22| O28
  O28 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O22| O29
  O32 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c0 / boundary O24| O28
  O28 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O24| O29
  O4 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O16 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O14
  O16 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O9| O14
  O17 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O14
  O13 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O11| O15
  O13 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O11| O15
  O17 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O11| O15
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O20| O28
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O20| O28
  O28 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O29
  O34 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O29
  O35 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O24| O30
  O29 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O24| O30
  O27 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O25| O31
  O27 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O25| O31
  O33 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O25| O31
  O14 -.->|call return / call return transfer / 0..64 to 0..64 / c1 / boundary O10| O13
  O14 -.->|exact bits / call return transfer / 0..64 to 0..64 / c1 / boundary O10| O13
  O28 -.->|call return / call return transfer / 0..64 to 0..64 / c2 / boundary O23| O27
  O28 -.->|exact bits / call return transfer / 0..64 to 0..64 / c2 / boundary O23| O27
  O28 -.->|same object / call return transfer / 0..64 to 0..64 / c2 / boundary O23| O27
  O28 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c0 / boundary O22| O32
  O28 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O22| O29
  O28 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c0 / boundary O24| O32
  O28 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O24| O29
  O4 -->|address expression / delta +96 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O3
  O32 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c0 / boundary O20| O28
  O28 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O21| O29
  O27 -.->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c2 / boundary O25| O31
  O4 -->|subobject / delta +96 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O3
  O28 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c0 / boundary O20| O32
  O28 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O21| O29
  O27 -.->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c2 / boundary O25| O31
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta -64 bytes | address calculation | O32 | unspecified | O28 | unspecified | 0 | `true` | must | 22 |
| address expression / delta +32 bytes | address calculation | O28 | unspecified | O29 | unspecified | 0 | `true` | must | 22 |
| address expression / delta -64 bytes | address calculation | O32 | unspecified | O28 | unspecified | 0 | `true` | must | 24 |
| address expression / delta +32 bytes | address calculation | O28 | unspecified | O29 | unspecified | 0 | `true` | must | 24 |
| computed dependency | address calculation | O4 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | computed | O16 | unspecified | O14 | unspecified | - | `true` | may | 9 |
| semantic quantity | computed | O16 | unspecified | O14 | unspecified | - | `true` | hypothesis | 9 |
| computed dependency | computed | O17 | unspecified | O14 | unspecified | - | `true` | may | 9 |
| computed dependency | computed | O13 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| semantic quantity | computed | O13 | unspecified | O15 | unspecified | - | `true` | hypothesis | 11 |
| computed dependency | computed | O17 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O32 | unspecified | O28 | unspecified | - | `true` | may | 20 |
| computed dependency | address calculation | O33 | unspecified | O28 | unspecified | - | `true` | may | 20 |
| computed dependency | address calculation | O28 | unspecified | O29 | unspecified | - | `true` | may | 21 |
| computed dependency | address calculation | O34 | unspecified | O29 | unspecified | - | `true` | may | 21 |
| computed dependency | memory load | O35 | unspecified | O30 | unspecified | - | `true` | may | 24 |
| computed dependency | memory load | O29 | unspecified | O30 | unspecified | - | `true` | may | 24 |
| computed dependency | computed | O27 | unspecified | O31 | unspecified | - | `true` | may | 25 |
| semantic quantity | computed | O27 | unspecified | O31 | unspecified | - | `true` | hypothesis | 25 |
| computed dependency | computed | O33 | unspecified | O31 | unspecified | - | `true` | may | 25 |
| call return | call return transfer | O14 | [0,64) | O13 | [0,64) | 1 | `target(stack_activation_leaf@ram:10623744) && true` | may | 10 |
| exact bits | call return transfer | O14 | [0,64) | O13 | [0,64) | 1 | `target(stack_activation_leaf@ram:10623744) && true` | may | 10 |
| call return | call return transfer | O28 | [0,64) | O27 | [0,64) | 2 | `target(stack_activation_relay@ram:10623488) && true` | may | 23 |
| exact bits | call return transfer | O28 | [0,64) | O27 | [0,64) | 2 | `target(stack_activation_relay@ram:10623488) && true` | may | 23 |
| same object | call return transfer | O28 | [0,64) | O27 | [0,64) | 2 | `target(stack_activation_relay@ram:10623488) && true` | may | 23 |
| subobject / delta +64 bytes | address calculation | O28 | unspecified | O32 | unspecified | 0 | `true` | must | 22 |
| subobject / delta +32 bytes | address calculation | O28 | unspecified | O29 | unspecified | 0 | `true` | must | 22 |
| subobject / delta +64 bytes | address calculation | O28 | unspecified | O32 | unspecified | 0 | `true` | must | 24 |
| subobject / delta +32 bytes | address calculation | O28 | unspecified | O29 | unspecified | 0 | `true` | must | 24 |
| address expression / delta +96 bytes | address calculation | O4 | unspecified | O3 | unspecified | 3 | `true` | must | 0 |
| address expression / delta -64 bytes | address calculation | O32 | unspecified | O28 | unspecified | 0 | `true` | must | 20 |
| address expression / delta +32 bytes | address calculation | O28 | unspecified | O29 | unspecified | 0 | `true` | must | 21 |
| address expression / delta +64 bytes | address calculation | O27 | unspecified | O31 | unspecified | 2 | `callsite(psm-function-sha256-v1-912be7f138444b929170629fb46dbfd84dbeadd3cc9fed63fb41c2ed81dd08bc,op=4) && (target(stack_activation_relay@ram:10623488) && true)` | may | 25 |
| subobject / delta +96 bytes | address calculation | O4 | unspecified | O3 | unspecified | 3 | `true` | must | 0 |
| subobject / delta +64 bytes | address calculation | O28 | unspecified | O32 | unspecified | 0 | `true` | must | 20 |
| subobject / delta +32 bytes | address calculation | O28 | unspecified | O29 | unspecified | 0 | `true` | must | 21 |
| subobject / delta +64 bytes | address calculation | O27 | unspecified | O31 | unspecified | 2 | `callsite(psm-function-sha256-v1-912be7f138444b929170629fb46dbfd84dbeadd3cc9fed63fb41c2ed81dd08bc,op=4) && (target(stack_activation_relay@ram:10623488) && true)` | may | 25 |

## Independent machine oracle

### MUST

- The exact point query returns Leaf's constant `0x33` with MUST certainty and no unresolved remainder.
- The first call translates it to Relay entry `RSP + 0x28`.
- The second call translates it to Leaf entry `RSP + 0x60`.
- The root coordinate is not confused with a same-relative-offset local in either callee.

### MAY

- No candidate projection expected.

### MUST NOT

- Equal numeric stack offsets in different dynamic activations identify one object.

## Unresolved frontiers

- **unknown_call_or_memory_history** at `stack_activation_root/O5` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.


## Two-hop stack activation translation

The generated model's unresolved-frontier list above describes its conservative build-time memory evidence. This explicit point query supplies the exact root-owned coordinate and follows the pinned direct-call targets; it closes to a MUST value when the full two-hop memory route is proven.

The root object is at `root entry RSP - 0x20`. Root's live RSP is `entry - 0x40`; its CALL pushes 8 bytes, so Relay sees the same address at `entry RSP + 0x28`. Relay then moves its RSP down by `0x30`; its CALL pushes another 8 bytes, so Leaf sees the address at `entry RSP + 0x60`. The query returned constant `0x33` with certainty **must**; unresolved remainder: **no** (`none`).

```mermaid
flowchart LR
    root["Root object<br/>root entry RSP - 0x20"] --> root_call["Root CALL<br/>live RSP -0x40; push 8"]
    root_call --> relay["Relay entry RSP +0x28"]
    relay --> relay_call["Relay CALL<br/>live RSP -0x30; push 8"]
    relay_call --> leaf["Leaf entry RSP +0x60"]
    leaf --> leaf_store["Leaf STORE<br/>constant 0x33"]
    leaf_store --> root_load["Root LOAD after Relay returns"]
```
