# RecursiveStackFramesKeepAliasCertaintyOpen

A self-recursive function and a mutually recursive pair each access function-relative stack slots. The same static offset and distinct offsets across recursive activations cannot prove must-alias or no-alias because the dynamic stack-frame bases are not identified. An acyclic control retains exact results.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `recursive-stack-alias-certainty-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 4 / 36 / 59 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 12 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 3 |
| Relations / fields / type uses / frontiers | 161 / 12 / 96 / 3 |
| Source instructions / exact encodings / observed bytes | 36 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `mutual_stack_B` | 0 / 9 | 0 B | partial | `unavailable` | 0 |
| `mutual_stack_A` | 0 / 9 | 0 B | partial | `unavailable` | 0 |
| `acyclic_stack` | 0 / 9 | 0 B | partial | `unavailable` | 0 |
| `self_recursive_stack` | 0 / 9 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `mutual_stack_B` at `ram:0xa21600` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-s1-15-stack-frame-effects-v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `mutual_stack_A` at `ram:0xa21500` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-s1-15-stack-frame-effects-v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `acyclic_stack` at `ram:0xa21700` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-s1-15-stack-frame-effects-v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `self_recursive_stack` at `ram:0xa21400` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-s1-15-stack-frame-effects-v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function self_recursive_stack

Entry: `ram:0xa21400`; graph revision: 1; operations: 9; values: 15.

### Independent source-model oracle

```c
struct Frame { unsigned long long slot; unsigned long long adjacent; };
void self_recursive_stack(void) { Frame local; observe(local.slot); self_recursive_stack(); observe(local.slot); observe(local.adjacent); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21400 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x40:8 |
| ram:0xa21401 | 0 | INT_ADD | unique:0xa21500:8 | register:0x20:8, const:0x20:8 |
| ram:0xa21402 | 0 | LOAD | unique:0xa21510:8 | const:0x1:8, unique:0xa21500:8 |
| ram:0xa21403 | 0 | CALL | - | const:0xa21400:8 |
| ram:0xa21404 | 0 | LOAD | unique:0xa21518:8 | const:0x1:8, unique:0xa21500:8 |
| ram:0xa21405 | 0 | INT_ADD | unique:0xa21508:8 | unique:0xa21500:8, const:0x8:8 |
| ram:0xa21406 | 0 | LOAD | unique:0xa21520:8 | const:0x1:8, unique:0xa21508:8 |
| ram:0xa21407 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x40:8 |
| ram:0xa21408 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 3 | 8 bytes | read | -32 | no |
| 2 | 5 | 8 bytes | read | -32 | yes |
| 3 | 7 | 8 bytes | read | -24 | yes |

## Function mutual_stack_A

Entry: `ram:0xa21500`; graph revision: 2; operations: 9; values: 15.

### Independent source-model oracle

```c
struct FrameA { unsigned long long slot; unsigned long long adjacent; };
void mutual_stack_A(void); void mutual_stack_B(void);
void mutual_stack_A(void) { FrameA local; observe(local.slot); mutual_stack_B(); observe(local.slot); observe(local.adjacent); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21500 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x40:8 |
| ram:0xa21501 | 0 | INT_ADD | unique:0xa21600:8 | register:0x20:8, const:0x20:8 |
| ram:0xa21502 | 0 | LOAD | unique:0xa21610:8 | const:0x1:8, unique:0xa21600:8 |
| ram:0xa21503 | 0 | CALL | - | const:0xa21600:8 |
| ram:0xa21504 | 0 | LOAD | unique:0xa21618:8 | const:0x1:8, unique:0xa21600:8 |
| ram:0xa21505 | 0 | INT_ADD | unique:0xa21608:8 | unique:0xa21600:8, const:0x8:8 |
| ram:0xa21506 | 0 | LOAD | unique:0xa21620:8 | const:0x1:8, unique:0xa21608:8 |
| ram:0xa21507 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x40:8 |
| ram:0xa21508 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 3 | 8 bytes | read | -32 | no |
| 2 | 5 | 8 bytes | read | -32 | yes |
| 3 | 7 | 8 bytes | read | -24 | yes |

## Function mutual_stack_B

Entry: `ram:0xa21600`; graph revision: 3; operations: 9; values: 15.

### Independent source-model oracle

```c
struct FrameB { unsigned long long slot; unsigned long long adjacent; };
void mutual_stack_A(void); void mutual_stack_B(void);
void mutual_stack_B(void) { FrameB local; observe(local.slot); mutual_stack_A(); observe(local.slot); observe(local.adjacent); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21600 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x40:8 |
| ram:0xa21601 | 0 | INT_ADD | unique:0xa21700:8 | register:0x20:8, const:0x20:8 |
| ram:0xa21602 | 0 | LOAD | unique:0xa21710:8 | const:0x1:8, unique:0xa21700:8 |
| ram:0xa21603 | 0 | CALL | - | const:0xa21500:8 |
| ram:0xa21604 | 0 | LOAD | unique:0xa21718:8 | const:0x1:8, unique:0xa21700:8 |
| ram:0xa21605 | 0 | INT_ADD | unique:0xa21708:8 | unique:0xa21700:8, const:0x8:8 |
| ram:0xa21606 | 0 | LOAD | unique:0xa21720:8 | const:0x1:8, unique:0xa21708:8 |
| ram:0xa21607 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x40:8 |
| ram:0xa21608 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  B_F2_2["block 2"]
  ENTRY_F2 -->|entry e1| B_F2_1
  B_F2_1 -->|e2 / unconditional| B_F2_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 8 bytes | read | -32 | no |
| 2 | 5 | 8 bytes | read | -32 | yes |
| 3 | 7 | 8 bytes | read | -24 | yes |

## Function acyclic_stack

Entry: `ram:0xa21700`; graph revision: 4; operations: 9; values: 14.

### Independent source-model oracle

```c
struct Frame { unsigned long long slot; unsigned long long adjacent; };
void acyclic_stack(void) { Frame local; observe(local.slot); observe(local.slot); observe(local.adjacent); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21700 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x40:8 |
| ram:0xa21701 | 0 | INT_ADD | unique:0xa21800:8 | register:0x20:8, const:0x20:8 |
| ram:0xa21702 | 0 | LOAD | unique:0xa21810:8 | const:0x1:8, unique:0xa21800:8 |
| ram:0xa21703 | 0 | COPY | unique:0xa21828:8 | const:0x0:8 |
| ram:0xa21704 | 0 | LOAD | unique:0xa21818:8 | const:0x1:8, unique:0xa21800:8 |
| ram:0xa21705 | 0 | INT_ADD | unique:0xa21808:8 | unique:0xa21800:8, const:0x8:8 |
| ram:0xa21706 | 0 | LOAD | unique:0xa21820:8 | const:0x1:8, unique:0xa21808:8 |
| ram:0xa21707 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x40:8 |
| ram:0xa21708 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F3([function entry])
  B_F3_1["block 1"]
  ENTRY_F3 -->|entry e1| B_F3_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 8 bytes | read | -32 | no |
| 2 | 5 | 8 bytes | read | -32 | no |
| 3 | 7 | 8 bytes | read | -24 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O60 (F2/V4), O69 (F2/V13) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O9, O16 | `integer.constant.quantity_update.v1` |
| 1 | O33, O40 | `integer.constant.quantity_update.v1` |
| 2 | O60, O69 | `copy.same-width.bits.v1` |
| 3 | O80, O87 | `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | -32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G0 | -32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G0 | -24 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | -32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | -32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | -24 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | -32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | -32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | -24 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G3 | -32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G3 | -32 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G3 | -24 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G1, G2, G3 | 2 | no | -0x20/8B / R<br>-0x18/8B / R | F0, F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | stack frame activation | - | F0 / mutual_stack_B | must |
| G1 | stack frame activation | - | F1 / mutual_stack_A | must |
| G2 | stack frame activation | - | F2 / acyclic_stack | must |
| G3 | stack frame activation | - | F3 / self_recursive_stack | must |
| G4 | unknown origin | - | - | unknown |
| G5 | unknown origin | - | - | unknown |
| G6 | unknown origin | - | - | unknown |
| G7 | unknown origin | - | - | unknown |
| G8 | unknown origin | - | - | unknown |
| G9 | unknown origin | - | - | unknown |
| G10 | unknown origin | - | - | unknown |
| G11 | unknown origin | - | - | unknown |
| G12 | unknown origin | - | - | unknown |
| G13 | unknown origin | - | - | unknown |
| G14 | unknown origin | - | - | unknown |
| G15 | unknown origin | - | - | unknown |
| G16 | unknown origin | - | - | unknown |
| G17 | unknown origin | - | - | unknown |
| G18 | unknown origin | - | - | unknown |
| G19 | unknown origin | - | - | unknown |
| G20 | unknown origin | - | - | unknown |
| G21 | unknown origin | - | - | unknown |
| G22 | unknown origin | - | - | unknown |

## Recursive stack activation uncertainty

A function-relative stack view in a recursive call component does not identify one runtime frame. Its observed fields remain useful layout evidence, but equal relative offsets across accesses do not prove exact alias or disjointness without an activation identity.

| Object view | Function scope | Observed fields | Alias certainty |
|---:|---|---:|---|
| G0 | F0 / mutual_stack_B | 3 | MAY / activation unresolved |
| G1 | F1 / mutual_stack_A | 3 | MAY / activation unresolved |
| G3 | F3 / self_recursive_stack | 3 | MAY / activation unresolved |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O17 (mutual_stack_B / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (mutual_stack_B / op3)` |
| `O17 (mutual_stack_B / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (mutual_stack_B / op3)` |
| `O11 (mutual_stack_B / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (mutual_stack_B / op3)` |
| `O11 (mutual_stack_B / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (mutual_stack_B / op3)` |
| `O17 (mutual_stack_B / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O4 (mutual_stack_B / op5)` |
| `O17 (mutual_stack_B / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O4 (mutual_stack_B / op5)` |
| `O11 (mutual_stack_B / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O4 (mutual_stack_B / op5)` |
| `O11 (mutual_stack_B / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O4 (mutual_stack_B / op5)` |
| `O17 (mutual_stack_B / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (mutual_stack_B / op7)` |
| `O17 (mutual_stack_B / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (mutual_stack_B / op7)` |
| `O14 (mutual_stack_B / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (mutual_stack_B / op7)` |
| `O14 (mutual_stack_B / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (mutual_stack_B / op7)` |
| `O41 (mutual_stack_A / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O26 (mutual_stack_A / op3)` |
| `O41 (mutual_stack_A / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O26 (mutual_stack_A / op3)` |
| `O35 (mutual_stack_A / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O26 (mutual_stack_A / op3)` |
| `O35 (mutual_stack_A / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O26 (mutual_stack_A / op3)` |
| `O41 (mutual_stack_A / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O28 (mutual_stack_A / op5)` |
| `O41 (mutual_stack_A / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O28 (mutual_stack_A / op5)` |
| `O35 (mutual_stack_A / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O28 (mutual_stack_A / op5)` |
| `O35 (mutual_stack_A / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O28 (mutual_stack_A / op5)` |
| `O41 (mutual_stack_A / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O30 (mutual_stack_A / op7)` |
| `O41 (mutual_stack_A / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O30 (mutual_stack_A / op7)` |
| `O38 (mutual_stack_A / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O30 (mutual_stack_A / op7)` |
| `O38 (mutual_stack_A / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O30 (mutual_stack_A / op7)` |
| `O65 (acyclic_stack / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O50 (acyclic_stack / op3)` |
| `O65 (acyclic_stack / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O50 (acyclic_stack / op3)` |
| `O58 (acyclic_stack / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O50 (acyclic_stack / op3)` |
| `O58 (acyclic_stack / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O50 (acyclic_stack / op3)` |
| `O65 (acyclic_stack / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O52 (acyclic_stack / op5)` |
| `O65 (acyclic_stack / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O52 (acyclic_stack / op5)` |
| `O58 (acyclic_stack / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O52 (acyclic_stack / op5)` |
| `O58 (acyclic_stack / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O52 (acyclic_stack / op5)` |
| `O65 (acyclic_stack / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O54 (acyclic_stack / op7)` |
| `O65 (acyclic_stack / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O54 (acyclic_stack / op7)` |
| `O62 (acyclic_stack / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O54 (acyclic_stack / op7)` |
| `O62 (acyclic_stack / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O54 (acyclic_stack / op7)` |
| `O88 (self_recursive_stack / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O73 (self_recursive_stack / op3)` |
| `O88 (self_recursive_stack / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O73 (self_recursive_stack / op3)` |
| `O82 (self_recursive_stack / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O73 (self_recursive_stack / op3)` |
| `O82 (self_recursive_stack / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O73 (self_recursive_stack / op3)` |
| `O88 (self_recursive_stack / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O75 (self_recursive_stack / op5)` |
| `O88 (self_recursive_stack / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O75 (self_recursive_stack / op5)` |
| `O82 (self_recursive_stack / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O75 (self_recursive_stack / op5)` |
| `O82 (self_recursive_stack / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O75 (self_recursive_stack / op5)` |
| `O88 (self_recursive_stack / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O77 (self_recursive_stack / op7)` |
| `O88 (self_recursive_stack / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O77 (self_recursive_stack / op7)` |
| `O85 (self_recursive_stack / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O77 (self_recursive_stack / op7)` |
| `O85 (self_recursive_stack / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O77 (self_recursive_stack / op7)` |
| `O16 (mutual_stack_B / V8)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O7 (mutual_stack_B / op8)` |
| `O9 (mutual_stack_B / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O7 (mutual_stack_B / op8)` |
| `O40 (mutual_stack_A / V8)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O31 (mutual_stack_A / op8)` |
| `O33 (mutual_stack_A / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O31 (mutual_stack_A / op8)` |
| `O64 (acyclic_stack / V8)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O55 (acyclic_stack / op8)` |
| `O87 (self_recursive_stack / V8)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O78 (self_recursive_stack / op8)` |
| `O80 (self_recursive_stack / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O78 (self_recursive_stack / op8)` |
| `O11 (mutual_stack_B / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (mutual_stack_B / op3)` |
| `O11 (mutual_stack_B / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O4 (mutual_stack_B / op5)` |
| `O14 (mutual_stack_B / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O6 (mutual_stack_B / op7)` |
| `O21 (mutual_stack_B / V13)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O3 (mutual_stack_B / op4)` |
| `O35 (mutual_stack_A / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O26 (mutual_stack_A / op3)` |
| `O35 (mutual_stack_A / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O28 (mutual_stack_A / op5)` |
| `O38 (mutual_stack_A / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O30 (mutual_stack_A / op7)` |
| `O45 (mutual_stack_A / V13)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O27 (mutual_stack_A / op4)` |
| `O58 (acyclic_stack / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O50 (acyclic_stack / op3)` |
| `O58 (acyclic_stack / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O52 (acyclic_stack / op5)` |
| `O62 (acyclic_stack / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O54 (acyclic_stack / op7)` |
| `O82 (self_recursive_stack / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O73 (self_recursive_stack / op3)` |
| `O82 (self_recursive_stack / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O75 (self_recursive_stack / op5)` |
| `O85 (self_recursive_stack / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O77 (self_recursive_stack / op7)` |
| `O92 (self_recursive_stack / V13)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O74 (self_recursive_stack / op4)` |
| `O10 (mutual_stack_B / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (mutual_stack_B / op3)` |
| `O10 (mutual_stack_B / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (mutual_stack_B / op3)` |
| `O34 (mutual_stack_A / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O26 (mutual_stack_A / op3)` |
| `O34 (mutual_stack_A / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O26 (mutual_stack_A / op3)` |
| `O57 (acyclic_stack / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O50 (acyclic_stack / op3)` |
| `O57 (acyclic_stack / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O50 (acyclic_stack / op3)` |
| `O81 (self_recursive_stack / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O73 (self_recursive_stack / op3)` |
| `O81 (self_recursive_stack / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O73 (self_recursive_stack / op3)` |
| `O10 (mutual_stack_B / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (mutual_stack_B / op3)` |
| `O34 (mutual_stack_A / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O26 (mutual_stack_A / op3)` |
| `O57 (acyclic_stack / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O50 (acyclic_stack / op3)` |
| `O81 (self_recursive_stack / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O73 (self_recursive_stack / op3)` |
| `O9 (mutual_stack_B / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-bd30a2b89142412f89e0546c81e1d85423122c936f42af6d3e4ed952f55fa0de,op=4) && (target(mutual_stack_A@ram:10622208) && true)` | `O3 (mutual_stack_B / op4)` |
| `O33 (mutual_stack_A / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-dcfe0ca4dd838cb118bca7e35135f26d847a0f5258088557e8ba0a3c7ddb5c9f,op=4) && (target(mutual_stack_B@ram:10622464) && true)` | `O27 (mutual_stack_A / op4)` |
| `O80 (self_recursive_stack / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-e6a37a9dbc9b4e2e7803733a44f58628cb5046c8094ae468699e0be50a24a116,op=4) && (target(self_recursive_stack@ram:10621952) && true)` | `O74 (self_recursive_stack / op4)` |
| `O17 (mutual_stack_B / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (mutual_stack_B / op3)` |
| `O41 (mutual_stack_A / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O26 (mutual_stack_A / op3)` |
| `O65 (acyclic_stack / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O50 (acyclic_stack / op3)` |
| `O88 (self_recursive_stack / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O73 (self_recursive_stack / op3)` |
| `O10 (mutual_stack_B / V2)` | integer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-bd30a2b89142412f89e0546c81e1d85423122c936f42af6d3e4ed952f55fa0de,op=4) && (target(mutual_stack_A@ram:10622208) && true)` | `O3 (mutual_stack_B / op4)` |
| `O34 (mutual_stack_A / V2)` | integer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-dcfe0ca4dd838cb118bca7e35135f26d847a0f5258088557e8ba0a3c7ddb5c9f,op=4) && (target(mutual_stack_B@ram:10622464) && true)` | `O27 (mutual_stack_A / op4)` |
| `O81 (self_recursive_stack / V2)` | integer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-e6a37a9dbc9b4e2e7803733a44f58628cb5046c8094ae468699e0be50a24a116,op=4) && (target(self_recursive_stack@ram:10621952) && true)` | `O74 (self_recursive_stack / op4)` |
| `O64 (acyclic_stack / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O55 (acyclic_stack / op8)` |
| `O16 (mutual_stack_B / V8)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-bd30a2b89142412f89e0546c81e1d85423122c936f42af6d3e4ed952f55fa0de,op=4) && (target(mutual_stack_A@ram:10622208) && true)` | `O7 (mutual_stack_B / op8)` |
| `O40 (mutual_stack_A / V8)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-dcfe0ca4dd838cb118bca7e35135f26d847a0f5258088557e8ba0a3c7ddb5c9f,op=4) && (target(mutual_stack_B@ram:10622464) && true)` | `O31 (mutual_stack_A / op8)` |
| `O87 (self_recursive_stack / V8)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-e6a37a9dbc9b4e2e7803733a44f58628cb5046c8094ae468699e0be50a24a116,op=4) && (target(self_recursive_stack@ram:10621952) && true)` | `O78 (self_recursive_stack / op8)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C4 | 0 | yes | F0 | O9 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F1 | O33 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | yes | F3 | O80 | - | - | No typed atoms | - | - | - | - |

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
  O20["F0 / V12"]
  O22["F0 / V14"]
  O33["F1 / V1"]
  O34["F1 / V2"]
  O35["F1 / V3"]
  O36["F1 / V4"]
  O37["F1 / V5"]
  O38["F1 / V6"]
  O39["F1 / V7"]
  O40["F1 / V8"]
  O41["F1 / V9"]
  O42["F1 / V10"]
  O43["F1 / V11"]
  O44["F1 / V12"]
  O46["F1 / V14"]
  O57["F2 / V1"]
  O58["F2 / V2"]
  O59["F2 / V3"]
  O60["F2 / V4"]
  O61["F2 / V5"]
  O62["F2 / V6"]
  O63["F2 / V7"]
  O64["F2 / V8"]
  O65["F2 / V9"]
  O66["F2 / V10"]
  O67["F2 / V11"]
  O68["F2 / V12"]
  O69["F2 / V13"]
  O70["F2 / V14"]
  O80["F3 / V1"]
  O81["F3 / V2"]
  O82["F3 / V3"]
  O83["F3 / V4"]
  O84["F3 / V5"]
  O85["F3 / V6"]
  O86["F3 / V7"]
  O87["F3 / V8"]
  O88["F3 / V9"]
  O89["F3 / V10"]
  O90["F3 / V11"]
  O91["F3 / V12"]
  O93["F3 / V14"]
  O17 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O10
  O10 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O11
  O17 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O10
  O10 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O11
  O17 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O10
  O10 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O11
  O11 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O14
  O41 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c1 / boundary O26| O34
  O34 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O26| O35
  O41 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c1 / boundary O28| O34
  O34 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O28| O35
  O41 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c1 / boundary O30| O34
  O34 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O30| O35
  O35 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O30| O38
  O65 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c2 / boundary O50| O57
  O57 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O50| O58
  O65 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c2 / boundary O52| O57
  O57 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O52| O58
  O65 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c2 / boundary O54| O57
  O57 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O54| O58
  O58 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O54| O62
  O88 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c3 / boundary O73| O81
  O81 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O73| O82
  O88 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c3 / boundary O75| O81
  O81 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O75| O82
  O88 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c3 / boundary O77| O81
  O81 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O77| O82
  O82 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O77| O85
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O10
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O10
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O11
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O11
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2| O12
  O11 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2| O12
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O13
  O11 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O13
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O14
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O14
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O15
  O14 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O15
  O9 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O7| O16
  O9 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O7| O16
  O18 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O7| O16
  O41 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O24| O34
  O42 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O24| O34
  O34 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O35
  O43 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O35
  O44 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O26| O36
  O35 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O26| O36
  O44 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O28| O37
  O35 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O28| O37
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O38
  O46 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O38
  O44 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O30| O39
  O38 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O30| O39
  O33 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O31| O40
  O33 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O31| O40
  O42 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O31| O40
  O65 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O48| O57
  O66 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O48| O57
  O57 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O49| O58
  O67 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O49| O58
  O68 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O50| O59
  O58 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O50| O59
  O69 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O51| O60
  O68 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O52| O61
  O58 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O52| O61
  O58 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O53| O62
  O70 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O53| O62
  O68 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O54| O63
  O62 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O54| O63
  O57 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O55| O64
  O66 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O55| O64
  O88 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O71| O81
  O89 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O71| O81
  O81 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O72| O82
  O90 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O72| O82
  O91 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O73| O83
  O82 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O73| O83
  O91 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O75| O84
  O82 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O75| O84
  O82 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O76| O85
  O93 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O76| O85
  O91 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O77| O86
  O85 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O77| O86
  O80 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O78| O87
  O80 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O78| O87
  O89 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O78| O87
  O10 -.->|call return / call return transfer / 0..64 to 0..64 / c4 / boundary O3| O9
  O10 -.->|exact bits / call return transfer / 0..64 to 0..64 / c4 / boundary O3| O9
  O34 -.->|call return / call return transfer / 0..64 to 0..64 / c5 / boundary O27| O33
  O34 -.->|exact bits / call return transfer / 0..64 to 0..64 / c5 / boundary O27| O33
  O81 -.->|call return / call return transfer / 0..64 to 0..64 / c6 / boundary O74| O80
  O81 -.->|exact bits / call return transfer / 0..64 to 0..64 / c6 / boundary O74| O80
  O10 -.->|same object / call return transfer / 0..64 to 0..64 / c4 / boundary O3| O9
  O34 -.->|same object / call return transfer / 0..64 to 0..64 / c5 / boundary O27| O33
  O81 -.->|same object / call return transfer / 0..64 to 0..64 / c6 / boundary O74| O80
  O10 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O17
  O10 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O11
  O10 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O17
  O10 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O11
  O10 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O17
  O10 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O11
  O11 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O14
  O34 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c1 / boundary O26| O41
  O34 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O26| O35
  O34 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c1 / boundary O28| O41
  O34 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O28| O35
  O34 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c1 / boundary O30| O41
  O34 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O30| O35
  O35 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O30| O38
  O57 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c2 / boundary O50| O65
  O57 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O50| O58
  O57 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c2 / boundary O52| O65
  O57 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O52| O58
  O57 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c2 / boundary O54| O65
  O57 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O54| O58
  O58 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O54| O62
  O81 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c3 / boundary O73| O88
  O81 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O73| O82
  O81 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c3 / boundary O75| O88
  O81 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O75| O82
  O81 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c3 / boundary O77| O88
  O81 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O77| O82
  O82 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O77| O85
  O17 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O10
  O10 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O11
  O11 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O14
  O9 -.->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c4 / boundary O7| O16
  O41 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c1 / boundary O24| O34
  O34 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O25| O35
  O35 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O29| O38
  O33 -.->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c5 / boundary O31| O40
  O65 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c2 / boundary O48| O57
  O57 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O49| O58
  O58 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O53| O62
  O57 -->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c2 / boundary O55| O64
  O88 -->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c3 / boundary O71| O81
  O81 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O72| O82
  O82 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O76| O85
  O80 -.->|address expression / delta +64 bytes / address calculation / unspecified to unspecified / c6 / boundary O78| O87
  O10 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O17
  O10 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O11
  O11 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O14
  O9 -.->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c4 / boundary O7| O16
  O34 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c1 / boundary O24| O41
  O34 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O25| O35
  O35 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O29| O38
  O33 -.->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c5 / boundary O31| O40
  O57 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c2 / boundary O48| O65
  O57 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O49| O58
  O58 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O53| O62
  O57 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c2 / boundary O55| O64
  O81 -->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c3 / boundary O71| O88
  O81 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O72| O82
  O82 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O76| O85
  O80 -.->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c6 / boundary O78| O87
  O12 -.->|compatible type / unspecified / unspecified to unspecified / c- / boundary none| O13
  O36 -.->|compatible type / unspecified / unspecified to unspecified / c- / boundary none| O37
  O59 -.->|compatible type / unspecified / unspecified to unspecified / c- / boundary none| O61
  O83 -.->|compatible type / unspecified / unspecified to unspecified / c- / boundary none| O84
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta -64 bytes | address calculation | O17 | unspecified | O10 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +32 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 2 |
| address expression / delta -64 bytes | address calculation | O17 | unspecified | O10 | unspecified | 0 | `true` | must | 4 |
| address expression / delta +32 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 4 |
| address expression / delta -64 bytes | address calculation | O17 | unspecified | O10 | unspecified | 0 | `true` | must | 6 |
| address expression / delta +32 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 6 |
| address expression / delta +8 bytes | address calculation | O11 | unspecified | O14 | unspecified | 0 | `true` | must | 6 |
| address expression / delta -64 bytes | address calculation | O41 | unspecified | O34 | unspecified | 1 | `true` | must | 26 |
| address expression / delta +32 bytes | address calculation | O34 | unspecified | O35 | unspecified | 1 | `true` | must | 26 |
| address expression / delta -64 bytes | address calculation | O41 | unspecified | O34 | unspecified | 1 | `true` | must | 28 |
| address expression / delta +32 bytes | address calculation | O34 | unspecified | O35 | unspecified | 1 | `true` | must | 28 |
| address expression / delta -64 bytes | address calculation | O41 | unspecified | O34 | unspecified | 1 | `true` | must | 30 |
| address expression / delta +32 bytes | address calculation | O34 | unspecified | O35 | unspecified | 1 | `true` | must | 30 |
| address expression / delta +8 bytes | address calculation | O35 | unspecified | O38 | unspecified | 1 | `true` | must | 30 |
| address expression / delta -64 bytes | address calculation | O65 | unspecified | O57 | unspecified | 2 | `true` | must | 50 |
| address expression / delta +32 bytes | address calculation | O57 | unspecified | O58 | unspecified | 2 | `true` | must | 50 |
| address expression / delta -64 bytes | address calculation | O65 | unspecified | O57 | unspecified | 2 | `true` | must | 52 |
| address expression / delta +32 bytes | address calculation | O57 | unspecified | O58 | unspecified | 2 | `true` | must | 52 |
| address expression / delta -64 bytes | address calculation | O65 | unspecified | O57 | unspecified | 2 | `true` | must | 54 |
| address expression / delta +32 bytes | address calculation | O57 | unspecified | O58 | unspecified | 2 | `true` | must | 54 |
| address expression / delta +8 bytes | address calculation | O58 | unspecified | O62 | unspecified | 2 | `true` | must | 54 |
| address expression / delta -64 bytes | address calculation | O88 | unspecified | O81 | unspecified | 3 | `true` | must | 73 |
| address expression / delta +32 bytes | address calculation | O81 | unspecified | O82 | unspecified | 3 | `true` | must | 73 |
| address expression / delta -64 bytes | address calculation | O88 | unspecified | O81 | unspecified | 3 | `true` | must | 75 |
| address expression / delta +32 bytes | address calculation | O81 | unspecified | O82 | unspecified | 3 | `true` | must | 75 |
| address expression / delta -64 bytes | address calculation | O88 | unspecified | O81 | unspecified | 3 | `true` | must | 77 |
| address expression / delta +32 bytes | address calculation | O81 | unspecified | O82 | unspecified | 3 | `true` | must | 77 |
| address expression / delta +8 bytes | address calculation | O82 | unspecified | O85 | unspecified | 3 | `true` | must | 77 |
| computed dependency | address calculation | O17 | unspecified | O10 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O18 | unspecified | O10 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O10 | unspecified | O11 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O19 | unspecified | O11 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O20 | unspecified | O12 | unspecified | - | `true` | may | 2 |
| computed dependency | memory load | O11 | unspecified | O12 | unspecified | - | `true` | may | 2 |
| computed dependency | memory load | O20 | unspecified | O13 | unspecified | - | `true` | may | 4 |
| computed dependency | memory load | O11 | unspecified | O13 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O11 | unspecified | O14 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O22 | unspecified | O14 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O20 | unspecified | O15 | unspecified | - | `true` | may | 6 |
| computed dependency | memory load | O14 | unspecified | O15 | unspecified | - | `true` | may | 6 |
| computed dependency | computed | O9 | unspecified | O16 | unspecified | - | `true` | may | 7 |
| semantic quantity | computed | O9 | unspecified | O16 | unspecified | - | `true` | hypothesis | 7 |
| computed dependency | computed | O18 | unspecified | O16 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O41 | unspecified | O34 | unspecified | - | `true` | may | 24 |
| computed dependency | address calculation | O42 | unspecified | O34 | unspecified | - | `true` | may | 24 |
| computed dependency | address calculation | O34 | unspecified | O35 | unspecified | - | `true` | may | 25 |
| computed dependency | address calculation | O43 | unspecified | O35 | unspecified | - | `true` | may | 25 |
| computed dependency | memory load | O44 | unspecified | O36 | unspecified | - | `true` | may | 26 |
| computed dependency | memory load | O35 | unspecified | O36 | unspecified | - | `true` | may | 26 |
| computed dependency | memory load | O44 | unspecified | O37 | unspecified | - | `true` | may | 28 |
| computed dependency | memory load | O35 | unspecified | O37 | unspecified | - | `true` | may | 28 |
| computed dependency | address calculation | O35 | unspecified | O38 | unspecified | - | `true` | may | 29 |
| computed dependency | address calculation | O46 | unspecified | O38 | unspecified | - | `true` | may | 29 |
| computed dependency | memory load | O44 | unspecified | O39 | unspecified | - | `true` | may | 30 |
| computed dependency | memory load | O38 | unspecified | O39 | unspecified | - | `true` | may | 30 |
| computed dependency | computed | O33 | unspecified | O40 | unspecified | - | `true` | may | 31 |
| semantic quantity | computed | O33 | unspecified | O40 | unspecified | - | `true` | hypothesis | 31 |
| computed dependency | computed | O42 | unspecified | O40 | unspecified | - | `true` | may | 31 |
| computed dependency | address calculation | O65 | unspecified | O57 | unspecified | - | `true` | may | 48 |
| computed dependency | address calculation | O66 | unspecified | O57 | unspecified | - | `true` | may | 48 |
| computed dependency | address calculation | O57 | unspecified | O58 | unspecified | - | `true` | may | 49 |
| computed dependency | address calculation | O67 | unspecified | O58 | unspecified | - | `true` | may | 49 |
| computed dependency | memory load | O68 | unspecified | O59 | unspecified | - | `true` | may | 50 |
| computed dependency | memory load | O58 | unspecified | O59 | unspecified | - | `true` | may | 50 |
| exact bits | exact identity | O69 | [0,64) | O60 | [0,64) | - | `true` | must | 51 |
| computed dependency | memory load | O68 | unspecified | O61 | unspecified | - | `true` | may | 52 |
| computed dependency | memory load | O58 | unspecified | O61 | unspecified | - | `true` | may | 52 |
| computed dependency | address calculation | O58 | unspecified | O62 | unspecified | - | `true` | may | 53 |
| computed dependency | address calculation | O70 | unspecified | O62 | unspecified | - | `true` | may | 53 |
| computed dependency | memory load | O68 | unspecified | O63 | unspecified | - | `true` | may | 54 |
| computed dependency | memory load | O62 | unspecified | O63 | unspecified | - | `true` | may | 54 |
| computed dependency | computed | O57 | unspecified | O64 | unspecified | - | `true` | may | 55 |
| computed dependency | computed | O66 | unspecified | O64 | unspecified | - | `true` | may | 55 |
| computed dependency | address calculation | O88 | unspecified | O81 | unspecified | - | `true` | may | 71 |
| computed dependency | address calculation | O89 | unspecified | O81 | unspecified | - | `true` | may | 71 |
| computed dependency | address calculation | O81 | unspecified | O82 | unspecified | - | `true` | may | 72 |
| computed dependency | address calculation | O90 | unspecified | O82 | unspecified | - | `true` | may | 72 |
| computed dependency | memory load | O91 | unspecified | O83 | unspecified | - | `true` | may | 73 |
| computed dependency | memory load | O82 | unspecified | O83 | unspecified | - | `true` | may | 73 |
| computed dependency | memory load | O91 | unspecified | O84 | unspecified | - | `true` | may | 75 |
| computed dependency | memory load | O82 | unspecified | O84 | unspecified | - | `true` | may | 75 |
| computed dependency | address calculation | O82 | unspecified | O85 | unspecified | - | `true` | may | 76 |
| computed dependency | address calculation | O93 | unspecified | O85 | unspecified | - | `true` | may | 76 |
| computed dependency | memory load | O91 | unspecified | O86 | unspecified | - | `true` | may | 77 |
| computed dependency | memory load | O85 | unspecified | O86 | unspecified | - | `true` | may | 77 |
| computed dependency | computed | O80 | unspecified | O87 | unspecified | - | `true` | may | 78 |
| semantic quantity | computed | O80 | unspecified | O87 | unspecified | - | `true` | hypothesis | 78 |
| computed dependency | computed | O89 | unspecified | O87 | unspecified | - | `true` | may | 78 |
| call return | call return transfer | O10 | [0,64) | O9 | [0,64) | 4 | `target(mutual_stack_A@ram:10622208) && true` | may | 3 |
| exact bits | call return transfer | O10 | [0,64) | O9 | [0,64) | 4 | `target(mutual_stack_A@ram:10622208) && true` | may | 3 |
| call return | call return transfer | O34 | [0,64) | O33 | [0,64) | 5 | `target(mutual_stack_B@ram:10622464) && true` | may | 27 |
| exact bits | call return transfer | O34 | [0,64) | O33 | [0,64) | 5 | `target(mutual_stack_B@ram:10622464) && true` | may | 27 |
| call return | call return transfer | O81 | [0,64) | O80 | [0,64) | 6 | `target(self_recursive_stack@ram:10621952) && true` | may | 74 |
| exact bits | call return transfer | O81 | [0,64) | O80 | [0,64) | 6 | `target(self_recursive_stack@ram:10621952) && true` | may | 74 |
| same object | call return transfer | O10 | [0,64) | O9 | [0,64) | 4 | `target(mutual_stack_A@ram:10622208) && true` | may | 3 |
| same object | call return transfer | O34 | [0,64) | O33 | [0,64) | 5 | `target(mutual_stack_B@ram:10622464) && true` | may | 27 |
| same object | call return transfer | O81 | [0,64) | O80 | [0,64) | 6 | `target(self_recursive_stack@ram:10621952) && true` | may | 74 |
| subobject / delta +64 bytes | address calculation | O10 | unspecified | O17 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +32 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +64 bytes | address calculation | O10 | unspecified | O17 | unspecified | 0 | `true` | must | 4 |
| subobject / delta +32 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 4 |
| subobject / delta +64 bytes | address calculation | O10 | unspecified | O17 | unspecified | 0 | `true` | must | 6 |
| subobject / delta +32 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 6 |
| subobject / delta +8 bytes | address calculation | O11 | unspecified | O14 | unspecified | 0 | `true` | must | 6 |
| subobject / delta +64 bytes | address calculation | O34 | unspecified | O41 | unspecified | 1 | `true` | must | 26 |
| subobject / delta +32 bytes | address calculation | O34 | unspecified | O35 | unspecified | 1 | `true` | must | 26 |
| subobject / delta +64 bytes | address calculation | O34 | unspecified | O41 | unspecified | 1 | `true` | must | 28 |
| subobject / delta +32 bytes | address calculation | O34 | unspecified | O35 | unspecified | 1 | `true` | must | 28 |
| subobject / delta +64 bytes | address calculation | O34 | unspecified | O41 | unspecified | 1 | `true` | must | 30 |
| subobject / delta +32 bytes | address calculation | O34 | unspecified | O35 | unspecified | 1 | `true` | must | 30 |
| subobject / delta +8 bytes | address calculation | O35 | unspecified | O38 | unspecified | 1 | `true` | must | 30 |
| subobject / delta +64 bytes | address calculation | O57 | unspecified | O65 | unspecified | 2 | `true` | must | 50 |
| subobject / delta +32 bytes | address calculation | O57 | unspecified | O58 | unspecified | 2 | `true` | must | 50 |
| subobject / delta +64 bytes | address calculation | O57 | unspecified | O65 | unspecified | 2 | `true` | must | 52 |
| subobject / delta +32 bytes | address calculation | O57 | unspecified | O58 | unspecified | 2 | `true` | must | 52 |
| subobject / delta +64 bytes | address calculation | O57 | unspecified | O65 | unspecified | 2 | `true` | must | 54 |
| subobject / delta +32 bytes | address calculation | O57 | unspecified | O58 | unspecified | 2 | `true` | must | 54 |
| subobject / delta +8 bytes | address calculation | O58 | unspecified | O62 | unspecified | 2 | `true` | must | 54 |
| subobject / delta +64 bytes | address calculation | O81 | unspecified | O88 | unspecified | 3 | `true` | must | 73 |
| subobject / delta +32 bytes | address calculation | O81 | unspecified | O82 | unspecified | 3 | `true` | must | 73 |
| subobject / delta +64 bytes | address calculation | O81 | unspecified | O88 | unspecified | 3 | `true` | must | 75 |
| subobject / delta +32 bytes | address calculation | O81 | unspecified | O82 | unspecified | 3 | `true` | must | 75 |
| subobject / delta +64 bytes | address calculation | O81 | unspecified | O88 | unspecified | 3 | `true` | must | 77 |
| subobject / delta +32 bytes | address calculation | O81 | unspecified | O82 | unspecified | 3 | `true` | must | 77 |
| subobject / delta +8 bytes | address calculation | O82 | unspecified | O85 | unspecified | 3 | `true` | must | 77 |
| address expression / delta -64 bytes | address calculation | O17 | unspecified | O10 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +32 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O11 | unspecified | O14 | unspecified | 0 | `true` | must | 5 |
| address expression / delta +64 bytes | address calculation | O9 | unspecified | O16 | unspecified | 4 | `callsite(psm-function-sha256-v1-bd30a2b89142412f89e0546c81e1d85423122c936f42af6d3e4ed952f55fa0de,op=4) && (target(mutual_stack_A@ram:10622208) && true)` | may | 7 |
| address expression / delta -64 bytes | address calculation | O41 | unspecified | O34 | unspecified | 1 | `true` | must | 24 |
| address expression / delta +32 bytes | address calculation | O34 | unspecified | O35 | unspecified | 1 | `true` | must | 25 |
| address expression / delta +8 bytes | address calculation | O35 | unspecified | O38 | unspecified | 1 | `true` | must | 29 |
| address expression / delta +64 bytes | address calculation | O33 | unspecified | O40 | unspecified | 5 | `callsite(psm-function-sha256-v1-dcfe0ca4dd838cb118bca7e35135f26d847a0f5258088557e8ba0a3c7ddb5c9f,op=4) && (target(mutual_stack_B@ram:10622464) && true)` | may | 31 |
| address expression / delta -64 bytes | address calculation | O65 | unspecified | O57 | unspecified | 2 | `true` | must | 48 |
| address expression / delta +32 bytes | address calculation | O57 | unspecified | O58 | unspecified | 2 | `true` | must | 49 |
| address expression / delta +8 bytes | address calculation | O58 | unspecified | O62 | unspecified | 2 | `true` | must | 53 |
| address expression / delta +64 bytes | address calculation | O57 | unspecified | O64 | unspecified | 2 | `true` | must | 55 |
| address expression / delta -64 bytes | address calculation | O88 | unspecified | O81 | unspecified | 3 | `true` | must | 71 |
| address expression / delta +32 bytes | address calculation | O81 | unspecified | O82 | unspecified | 3 | `true` | must | 72 |
| address expression / delta +8 bytes | address calculation | O82 | unspecified | O85 | unspecified | 3 | `true` | must | 76 |
| address expression / delta +64 bytes | address calculation | O80 | unspecified | O87 | unspecified | 6 | `callsite(psm-function-sha256-v1-e6a37a9dbc9b4e2e7803733a44f58628cb5046c8094ae468699e0be50a24a116,op=4) && (target(self_recursive_stack@ram:10621952) && true)` | may | 78 |
| subobject / delta +64 bytes | address calculation | O10 | unspecified | O17 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +32 bytes | address calculation | O10 | unspecified | O11 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O11 | unspecified | O14 | unspecified | 0 | `true` | must | 5 |
| subobject / delta +64 bytes | address calculation | O9 | unspecified | O16 | unspecified | 4 | `callsite(psm-function-sha256-v1-bd30a2b89142412f89e0546c81e1d85423122c936f42af6d3e4ed952f55fa0de,op=4) && (target(mutual_stack_A@ram:10622208) && true)` | may | 7 |
| subobject / delta +64 bytes | address calculation | O34 | unspecified | O41 | unspecified | 1 | `true` | must | 24 |
| subobject / delta +32 bytes | address calculation | O34 | unspecified | O35 | unspecified | 1 | `true` | must | 25 |
| subobject / delta +8 bytes | address calculation | O35 | unspecified | O38 | unspecified | 1 | `true` | must | 29 |
| subobject / delta +64 bytes | address calculation | O33 | unspecified | O40 | unspecified | 5 | `callsite(psm-function-sha256-v1-dcfe0ca4dd838cb118bca7e35135f26d847a0f5258088557e8ba0a3c7ddb5c9f,op=4) && (target(mutual_stack_B@ram:10622464) && true)` | may | 31 |
| subobject / delta +64 bytes | address calculation | O57 | unspecified | O65 | unspecified | 2 | `true` | must | 48 |
| subobject / delta +32 bytes | address calculation | O57 | unspecified | O58 | unspecified | 2 | `true` | must | 49 |
| subobject / delta +8 bytes | address calculation | O58 | unspecified | O62 | unspecified | 2 | `true` | must | 53 |
| subobject / delta +64 bytes | address calculation | O57 | unspecified | O64 | unspecified | 2 | `true` | must | 55 |
| subobject / delta +64 bytes | address calculation | O81 | unspecified | O88 | unspecified | 3 | `true` | must | 71 |
| subobject / delta +32 bytes | address calculation | O81 | unspecified | O82 | unspecified | 3 | `true` | must | 72 |
| subobject / delta +8 bytes | address calculation | O82 | unspecified | O85 | unspecified | 3 | `true` | must | 76 |
| subobject / delta +64 bytes | address calculation | O80 | unspecified | O87 | unspecified | 6 | `callsite(psm-function-sha256-v1-e6a37a9dbc9b4e2e7803733a44f58628cb5046c8094ae468699e0be50a24a116,op=4) && (target(self_recursive_stack@ram:10621952) && true)` | may | 78 |
| compatible type | unspecified | O12 | unspecified | O13 | unspecified | - | `true` | may | - |
| compatible type | unspecified | O36 | unspecified | O37 | unspecified | - | `true` | may | - |
| compatible type | unspecified | O59 | unspecified | O61 | unspecified | - | `true` | may | - |
| compatible type | unspecified | O83 | unspecified | O84 | unspecified | - | `true` | may | - |

## Independent machine oracle

### MUST

- The call-graph SCC analysis marks self and mutual recursion without host-stack recursion.
- Recursive stack views retain their field evidence and an explicit activation-identity frontier.
- The acyclic frame still proves equal-slot alias and adjacent-slot disjointness.

### MAY

- Recursive field-relative offsets remain queryable and can support layout analysis.

### MUST NOT

- Recursive activation-relative coordinates prove must_alias across invocations.
- Different relative offsets in distinct recursive activations prove no_alias.
- The ambiguity marker is applied to acyclic stack frames.

## Unresolved frontiers

- **recursive_stack_activation_identity_unknown** at `mutual_stack_B/O3` / G0 / context C0: This stack view belongs to a recursive call-graph component. Its function-relative frame coordinates are reusable evidence, but the model does not identify one dynamic activation.
- **recursive_stack_activation_identity_unknown** at `mutual_stack_A/O3` / G1 / context C1: This stack view belongs to a recursive call-graph component. Its function-relative frame coordinates are reusable evidence, but the model does not identify one dynamic activation.
- **recursive_stack_activation_identity_unknown** at `self_recursive_stack/O3` / G3 / context C3: This stack view belongs to a recursive call-graph component. Its function-relative frame coordinates are reusable evidence, but the model does not identify one dynamic activation.


## Stack alias query outcomes

These results come from the public alias query over field rows in this persisted model. Recursive frame coordinates remain useful layout evidence, but are not dynamic activation identities.

| Comparison | Result | Complete | Reason |
|---|---|---|---|
| self-recursive: same slot before/after recursive call | may_alias | no | `recursive_stack_activation_identity_unknown` |
| self-recursive: slot versus adjacent slot | may_alias | no | `recursive_stack_activation_identity_unknown` |
| acyclic: same slot across reads | must_alias | yes | `same_owner_exact_range` |
| acyclic: slot versus adjacent slot | no_alias | yes | `same_owner_disjoint_ranges` |

## Local stack overlay boundary

The Global DFG memory overlay contains **12** exact stack-frame access rows and omits **0** eligible rows at its 65,536-row cap. Each row retains its owning function, including the self-recursive and mutually recursive fixtures. A root query may use its owner's coordinate; that static frame offset does not identify a deeper runtime activation, and the alias queries remain conservative.
