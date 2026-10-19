# SeparatesGlobalTlsAndStackStorageOrigins

The same numeric absolute address is accessed through process-wide memory and an explicit TLS address space; matching frame-relative slots are accessed by two independent stack activations, and another stack access follows a dynamically aligned temporary base. Storage-space and frame evidence control aggregation; source sketches are explanatory oracles only.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `stress-static-tls-stack-origins-v1` |
| Model identity | `psm-model-sha256-v20-bd47e10bd94faa7f3f402a369c3be8f773b3784c5b85af738e130e17f3d39401` |
| Rule set | `program-semantic-model.rules.v22` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 7 / 25 / 46 |
| Memory accesses / transparent queries | 7 / 5 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 55 / 7 / 28 / 3 |
| Source instructions / exact encodings / observed bytes | 25 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `absolute_global_slot_writer` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `stack_frame_flags_writer` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `tls_slot_reader` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `stack_frame_flags_reader` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `absolute_global_slot_reader` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `dynamically_realigned_stack_reader` | 0 / 7 | 0 B | partial | `unavailable` | 0 |
| `tls_slot_writer` | 0 / 2 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `absolute_global_slot_writer` at `ram:0xa20100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `stack_frame_flags_writer` at `ram:0xa20400` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `tls_slot_reader` at `ram:0xa20200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `stack_frame_flags_reader` at `ram:0xa20500` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `absolute_global_slot_reader` at `ram:0xa20000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `dynamically_realigned_stack_reader` at `ram:0xa20600` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `tls_slot_writer` at `ram:0xa20300` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function absolute_global_slot_reader

Entry: `ram:0xa20000`; graph revision: 1; operations: 2; values: 4.

### Independent source-model oracle

```c
struct GlobalSlot { unsigned long long bits; };
unsigned long long read_global_slot(void) { return global_slot.bits; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20000 | 0 | LOAD | unique:0xa20108:8 | const:0x1:8, const:0xb00000:8 |
| ram:0xa20001 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 1 | 8 bytes | read | 0 | no |

## Function absolute_global_slot_writer

Entry: `ram:0xa20100`; graph revision: 2; operations: 2; values: 4.

### Independent source-model oracle

```c
struct GlobalSlot { unsigned long long bits; };
void write_global_slot(void) { global_slot.bits = 0x2a; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20100 | 0 | STORE | - | const:0x1:8, const:0xb00000:8, const:0x2a:4 |
| ram:0xa20101 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 1 | 4 bytes | write | 0 | no |

## Function tls_slot_reader

Entry: `ram:0xa20200`; graph revision: 3; operations: 2; values: 4.

### Independent source-model oracle

```c
struct ThreadSlot { unsigned long long bits; };
unsigned long long read_tls_slot(void) { return tls_slot.bits; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20200 | 0 | LOAD | unique:0xa20308:8 | const:0x1:8, const:0xb00000:8 |
| ram:0xa20201 | 0 | RETURN | - | const:0x0:8 |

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

## Function tls_slot_writer

Entry: `ram:0xa20300`; graph revision: 4; operations: 2; values: 4.

### Independent source-model oracle

```c
struct ThreadSlot { unsigned long long bits; };
void write_tls_slot(void) { tls_slot.bits = 0x2a; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20300 | 0 | STORE | - | const:0x1:8, const:0xb00000:8, const:0x2a:4 |
| ram:0xa20301 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 1 | 4 bytes | write | 0 | no |

## Function stack_frame_flags_writer

Entry: `ram:0xa20400`; graph revision: 5; operations: 5; values: 9.

### Independent source-model oracle

```c
void write_stack_local(void) { unsigned int local_flags = 0x2a; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20400 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa20401 | 0 | INT_ADD | unique:0xa20500:8 | register:0x20:8, const:0x18:8 |
| ram:0xa20402 | 0 | STORE | - | const:0x1:8, unique:0xa20500:8, const:0x2a:4 |
| ram:0xa20403 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa20404 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F4([function entry])
  B_F4_1["block 1"]
  ENTRY_F4 -->|entry e1| B_F4_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 4 bytes | write | -32 | no |

## Function stack_frame_flags_reader

Entry: `ram:0xa20500`; graph revision: 6; operations: 5; values: 9.

### Independent source-model oracle

```c
unsigned int read_another_stack_activation(void) { unsigned int local_flags = 0; return local_flags; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20500 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa20501 | 0 | INT_ADD | unique:0xa20600:8 | register:0x20:8, const:0x18:8 |
| ram:0xa20502 | 0 | LOAD | unique:0xa20608:4 | const:0x1:8, unique:0xa20600:8 |
| ram:0xa20503 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa20504 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F5([function entry])
  B_F5_1["block 1"]
  ENTRY_F5 -->|entry e1| B_F5_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 4 bytes | read | -32 | no |

## Function dynamically_realigned_stack_reader

Entry: `ram:0xa20600`; graph revision: 7; operations: 7; values: 12.

### Independent source-model oracle

```c
unsigned int read_realigned_stack_field(void) { uintptr_t aligned = align_down(current_rsp - 0x38, 16); return *(unsigned int *)(aligned + 0x20); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20600 | 0 | COPY | unique:0xa20700:8 | register:0x20:8 |
| ram:0xa20601 | 0 | INT_SUB | unique:0xa20708:8 | unique:0xa20700:8, const:0x38:8 |
| ram:0xa20602 | 0 | INT_AND | unique:0xa20710:8 | unique:0xa20708:8, const:0xfffffffffffffff0:8 |
| ram:0xa20603 | 0 | INT_ADD | unique:0xa20718:8 | unique:0xa20710:8, const:0x20:8 |
| ram:0xa20604 | 0 | LOAD | unique:0xa20720:4 | const:0x1:8, unique:0xa20718:8 |
| ram:0xa20605 | 0 | COPY | register:0x20:8 | unique:0xa20700:8 |
| ram:0xa20606 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F6([function entry])
  B_F6_1["block 1"]
  ENTRY_F6 -->|entry e1| B_F6_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 5 | 4 bytes | read | 32 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O53 (F5/V1), O58 (F5/V6), O59 (F5/V7) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O53, O58, O59 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 0 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G0 | 0 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G1 | -32 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G2 | 0 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 0 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G3 | -32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G4 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G2 | 2 | yes | +0x0/4B / W<br>+0x0/8B / R | F0, F2, F4, F6 |
| S1 | G1 | 1 | yes | -0x20/4B / W | F1 |
| S2 | G3 | 1 | yes | -0x20/4B / R | F3 |
| S3 | G4 | 1 | no | +0x20/4B / R | F5 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | absolute addressed storage | ram:0xb00000 | - | must |
| G1 | stack frame activation | - | F1 / stack_frame_flags_writer | must |
| G2 | TLS storage template | tls:0xb00000 | - | must |
| G3 | stack frame activation | - | F3 / stack_frame_flags_reader | must |
| G4 | unknown origin | - | - | unknown |
| G5 | unknown origin | - | - | unknown |
| G6 | unknown origin | - | - | unknown |
| G7 | unknown origin | - | - | unknown |
| G8 | unknown origin | - | - | unknown |
| G9 | unknown origin | - | - | unknown |
| G10 | unknown origin | - | - | unknown |
| G11 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path agreed on the current value, while each alternative still preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|
| `O14 (stack_frame_flags_writer / V4)` | data pointer | 64 bits | lower alternative | none | must | C1 / `true` | `O8 (stack_frame_flags_writer / op3)` |
| `O14 (stack_frame_flags_writer / V4)` | data pointer | 64 bits | upper requirement | none | must | C1 / `true` | `O8 (stack_frame_flags_writer / op3)` |
| `O12 (stack_frame_flags_writer / V2)` | data pointer | 64 bits | lower alternative | none | must | C1 / `true` | `O8 (stack_frame_flags_writer / op3)` |
| `O12 (stack_frame_flags_writer / V2)` | data pointer | 64 bits | upper requirement | none | must | C1 / `true` | `O8 (stack_frame_flags_writer / op3)` |
| `O35 (stack_frame_flags_reader / V5)` | data pointer | 64 bits | lower alternative | none | must | C3 / `true` | `O28 (stack_frame_flags_reader / op3)` |
| `O35 (stack_frame_flags_reader / V5)` | data pointer | 64 bits | upper requirement | none | must | C3 / `true` | `O28 (stack_frame_flags_reader / op3)` |
| `O32 (stack_frame_flags_reader / V2)` | data pointer | 64 bits | lower alternative | none | must | C3 / `true` | `O28 (stack_frame_flags_reader / op3)` |
| `O32 (stack_frame_flags_reader / V2)` | data pointer | 64 bits | upper requirement | none | must | C3 / `true` | `O28 (stack_frame_flags_reader / op3)` |
| `O55 (dynamically_realigned_stack_reader / V3)` | data pointer | 64 bits | lower alternative | none | must | C5 / `true` | `O50 (dynamically_realigned_stack_reader / op5)` |
| `O55 (dynamically_realigned_stack_reader / V3)` | data pointer | 64 bits | upper requirement | none | must | C5 / `true` | `O50 (dynamically_realigned_stack_reader / op5)` |
| `O56 (dynamically_realigned_stack_reader / V4)` | data pointer | 64 bits | lower alternative | none | must | C5 / `true` | `O50 (dynamically_realigned_stack_reader / op5)` |
| `O56 (dynamically_realigned_stack_reader / V4)` | data pointer | 64 bits | upper requirement | none | must | C5 / `true` | `O50 (dynamically_realigned_stack_reader / op5)` |
| `O13 (stack_frame_flags_writer / V3)` | integer | 64 bits | lower alternative | none | must | - | `O9 (stack_frame_flags_writer / op4)` |
| `O12 (stack_frame_flags_writer / V2)` | data pointer | 64 bits | upper requirement | write pointee | must | C1 / `true` | `O8 (stack_frame_flags_writer / op3)` |
| `O34 (stack_frame_flags_reader / V4)` | integer | 64 bits | lower alternative | none | must | - | `O29 (stack_frame_flags_reader / op4)` |
| `O32 (stack_frame_flags_reader / V2)` | data pointer | 64 bits | upper requirement | read pointee | must | C3 / `true` | `O28 (stack_frame_flags_reader / op3)` |
| `O56 (dynamically_realigned_stack_reader / V4)` | data pointer | 64 bits | upper requirement | read pointee | must | C5 / `true` | `O50 (dynamically_realigned_stack_reader / op5)` |
| `O11 (stack_frame_flags_writer / V1)` | data pointer | 64 bits | lower alternative | none | must | C1 / `true` | `O8 (stack_frame_flags_writer / op3)` |
| `O11 (stack_frame_flags_writer / V1)` | data pointer | 64 bits | upper requirement | none | must | C1 / `true` | `O8 (stack_frame_flags_writer / op3)` |
| `O31 (stack_frame_flags_reader / V1)` | data pointer | 64 bits | lower alternative | none | must | C3 / `true` | `O28 (stack_frame_flags_reader / op3)` |
| `O31 (stack_frame_flags_reader / V1)` | data pointer | 64 bits | upper requirement | none | must | C3 / `true` | `O28 (stack_frame_flags_reader / op3)` |
| `O11 (stack_frame_flags_writer / V1)` | data pointer | 64 bits | upper requirement | write pointee | must | C1 / `true` | `O8 (stack_frame_flags_writer / op3)` |
| `O31 (stack_frame_flags_reader / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C3 / `true` | `O28 (stack_frame_flags_reader / op3)` |
| `O55 (dynamically_realigned_stack_reader / V3)` | data pointer | 64 bits | upper requirement | read pointee | must | C5 / `true` | `O50 (dynamically_realigned_stack_reader / op5)` |
| `O14 (stack_frame_flags_writer / V4)` | data pointer | 64 bits | upper requirement | write pointee | must | C1 / `true` | `O8 (stack_frame_flags_writer / op3)` |
| `O35 (stack_frame_flags_reader / V5)` | data pointer | 64 bits | upper requirement | read pointee | must | C3 / `true` | `O28 (stack_frame_flags_reader / op3)` |
| `O13 (stack_frame_flags_writer / V3)` | data pointer | 64 bits | lower alternative | none | must | C1 / `true` | `O9 (stack_frame_flags_writer / op4)` |
| `O34 (stack_frame_flags_reader / V4)` | data pointer | 64 bits | lower alternative | none | must | C3 / `true` | `O29 (stack_frame_flags_reader / op4)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| - | - | - | - | - | - | - | No typed edge atoms | - | - | - | unknown |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O3["F0 / V2"]
  O4["F0 / V3"]
  O11["F1 / V1"]
  O12["F1 / V2"]
  O13["F1 / V3"]
  O14["F1 / V4"]
  O15["F1 / V5"]
  O16["F1 / V6"]
  O22["F2 / V1"]
  O23["F2 / V2"]
  O24["F2 / V3"]
  O31["F3 / V1"]
  O32["F3 / V2"]
  O33["F3 / V3"]
  O34["F3 / V4"]
  O35["F3 / V5"]
  O36["F3 / V6"]
  O37["F3 / V7"]
  O38["F3 / V8"]
  O42["F4 / V1"]
  O43["F4 / V2"]
  O44["F4 / V3"]
  O53["F5 / V1"]
  O54["F5 / V2"]
  O55["F5 / V3"]
  O56["F5 / V4"]
  O57["F5 / V5"]
  O58["F5 / V6"]
  O59["F5 / V7"]
  O60["F5 / V8"]
  O61["F5 / V9"]
  O62["F5 / V10"]
  O63["F5 / V11"]
  O69["F6 / V3"]
  O14 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O11
  O11 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O12
  O35 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c3 / boundary O28| O31
  O31 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O28| O32
  O3 -.->|same object / unspecified / unspecified to unspecified / c- / boundary none| O44
  O55 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O50| O56
  O4 -.->|exact bits / memory load / 0..32 to 0..32 / c- / boundary O40| O42
  O69 -.->|exact bits / memory load / 0..32 to 0..32 / c- / boundary O20| O22
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O11
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O11
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O12
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O12
  O11 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O13
  O15 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O13
  O23 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O20| O22
  O24 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O20| O22
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O26| O31
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O26| O31
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O32
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O32
  O38 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O28| O33
  O32 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O28| O33
  O31 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O29| O34
  O36 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O29| O34
  O43 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O40| O42
  O44 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O40| O42
  O59 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O46| O53
  O53 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O47| O54
  O60 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O47| O54
  O54 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O48| O55
  O61 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O48| O55
  O55 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O49| O56
  O62 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O49| O56
  O63 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O50| O57
  O56 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O50| O57
  O53 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O51| O58
  O11 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O14
  O11 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O12
  O31 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c3 / boundary O28| O35
  O31 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O28| O32
  O55 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O50| O56
  O14 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O11
  O11 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O7| O12
  O11 -->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O13
  O35 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c3 / boundary O26| O31
  O31 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O27| O32
  O31 -->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c3 / boundary O29| O34
  O55 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O49| O56
  O11 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O14
  O11 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O7| O12
  O11 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O13
  O31 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c3 / boundary O26| O35
  O31 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O27| O32
  O31 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c3 / boundary O29| O34
  O55 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O49| O56
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta -56 bytes | address calculation | O14 | unspecified | O11 | unspecified | 1 | `true` | must | 8 |
| address expression / delta +24 bytes | address calculation | O11 | unspecified | O12 | unspecified | 1 | `true` | must | 8 |
| address expression / delta -56 bytes | address calculation | O35 | unspecified | O31 | unspecified | 3 | `true` | must | 28 |
| address expression / delta +24 bytes | address calculation | O31 | unspecified | O32 | unspecified | 3 | `true` | must | 28 |
| same object | unspecified | O3 | unspecified | O44 | unspecified | - | `true` | must | - |
| address expression / delta +32 bytes | address calculation | O55 | unspecified | O56 | unspecified | 5 | `true` | must | 50 |
| exact bits | memory load | O4 | [0,32) | O42 | [0,32) | - | `unknown(global_memory_execution_context)` | may | 40 |
| exact bits | memory load | O69 | [0,32) | O22 | [0,32) | - | `unknown(global_memory_execution_context)` | may | 20 |
| computed dependency | address calculation | O14 | unspecified | O11 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O15 | unspecified | O11 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O11 | unspecified | O12 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O16 | unspecified | O12 | unspecified | - | `true` | may | 7 |
| computed dependency | computed | O11 | unspecified | O13 | unspecified | - | `true` | may | 9 |
| computed dependency | computed | O15 | unspecified | O13 | unspecified | - | `true` | may | 9 |
| computed dependency | memory load | O23 | unspecified | O22 | unspecified | - | `true` | may | 20 |
| computed dependency | memory load | O24 | unspecified | O22 | unspecified | - | `true` | may | 20 |
| computed dependency | address calculation | O35 | unspecified | O31 | unspecified | - | `true` | may | 26 |
| computed dependency | address calculation | O36 | unspecified | O31 | unspecified | - | `true` | may | 26 |
| computed dependency | address calculation | O31 | unspecified | O32 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O37 | unspecified | O32 | unspecified | - | `true` | may | 27 |
| computed dependency | memory load | O38 | unspecified | O33 | unspecified | - | `true` | may | 28 |
| computed dependency | memory load | O32 | unspecified | O33 | unspecified | - | `true` | may | 28 |
| computed dependency | computed | O31 | unspecified | O34 | unspecified | - | `true` | may | 29 |
| computed dependency | computed | O36 | unspecified | O34 | unspecified | - | `true` | may | 29 |
| computed dependency | memory load | O43 | unspecified | O42 | unspecified | - | `true` | may | 40 |
| computed dependency | memory load | O44 | unspecified | O42 | unspecified | - | `true` | may | 40 |
| exact bits | exact identity | O59 | [0,64) | O53 | [0,64) | - | `true` | must | 46 |
| computed dependency | address calculation | O53 | unspecified | O54 | unspecified | - | `true` | may | 47 |
| computed dependency | address calculation | O60 | unspecified | O54 | unspecified | - | `true` | may | 47 |
| computed dependency | address calculation | O54 | unspecified | O55 | unspecified | - | `true` | may | 48 |
| computed dependency | address calculation | O61 | unspecified | O55 | unspecified | - | `true` | may | 48 |
| computed dependency | address calculation | O55 | unspecified | O56 | unspecified | - | `true` | may | 49 |
| computed dependency | address calculation | O62 | unspecified | O56 | unspecified | - | `true` | may | 49 |
| computed dependency | memory load | O63 | unspecified | O57 | unspecified | - | `true` | may | 50 |
| computed dependency | memory load | O56 | unspecified | O57 | unspecified | - | `true` | may | 50 |
| exact bits | exact identity | O53 | [0,64) | O58 | [0,64) | - | `true` | must | 51 |
| subobject / delta +56 bytes | address calculation | O11 | unspecified | O14 | unspecified | 1 | `true` | must | 8 |
| subobject / delta +24 bytes | address calculation | O11 | unspecified | O12 | unspecified | 1 | `true` | must | 8 |
| subobject / delta +56 bytes | address calculation | O31 | unspecified | O35 | unspecified | 3 | `true` | must | 28 |
| subobject / delta +24 bytes | address calculation | O31 | unspecified | O32 | unspecified | 3 | `true` | must | 28 |
| subobject / delta +32 bytes | address calculation | O55 | unspecified | O56 | unspecified | 5 | `true` | must | 50 |
| address expression / delta -56 bytes | address calculation | O14 | unspecified | O11 | unspecified | 1 | `true` | must | 6 |
| address expression / delta +24 bytes | address calculation | O11 | unspecified | O12 | unspecified | 1 | `true` | must | 7 |
| address expression / delta +56 bytes | address calculation | O11 | unspecified | O13 | unspecified | 1 | `true` | must | 9 |
| address expression / delta -56 bytes | address calculation | O35 | unspecified | O31 | unspecified | 3 | `true` | must | 26 |
| address expression / delta +24 bytes | address calculation | O31 | unspecified | O32 | unspecified | 3 | `true` | must | 27 |
| address expression / delta +56 bytes | address calculation | O31 | unspecified | O34 | unspecified | 3 | `true` | must | 29 |
| address expression / delta +32 bytes | address calculation | O55 | unspecified | O56 | unspecified | 5 | `true` | must | 49 |
| subobject / delta +56 bytes | address calculation | O11 | unspecified | O14 | unspecified | 1 | `true` | must | 6 |
| subobject / delta +24 bytes | address calculation | O11 | unspecified | O12 | unspecified | 1 | `true` | must | 7 |
| subobject / delta +56 bytes | address calculation | O11 | unspecified | O13 | unspecified | 1 | `true` | must | 9 |
| subobject / delta +56 bytes | address calculation | O31 | unspecified | O35 | unspecified | 3 | `true` | must | 26 |
| subobject / delta +24 bytes | address calculation | O31 | unspecified | O32 | unspecified | 3 | `true` | must | 27 |
| subobject / delta +56 bytes | address calculation | O31 | unspecified | O34 | unspecified | 3 | `true` | must | 29 |
| subobject / delta +32 bytes | address calculation | O55 | unspecified | O56 | unspecified | 5 | `true` | must | 49 |

## Independent machine oracle

### MUST

- A process-global slot read and write share one static storage owner across functions.
- A TLS slot read and write share one per-thread storage view, separate from process-global RAM.
- Stack accesses retain entry-SP-relative provenance and remain separated across function activations.
- A dynamically realigned stack read retains its +0x20 local view and an explicit opaque-origin frontier.

### MAY

- The global and TLS views have compatible field offsets, but no source-level SameType or class relation is proved from matching shapes.

### MUST NOT

- Equal numeric global/TLS addresses are not the same storage origin.
- A frame-relative stack slot is not a heap object or the process-global configuration.
- TLS layout aggregation does not prove one concrete object across threads.
- Dynamic stack alignment is not an exact entry-SP-relative address and cannot be merged with other frames.

## Unresolved frontiers

- **opaque_address_root** at `dynamically_realigned_stack_reader/O5` / G4 / context C5: The field is anchored at a computed pointer view; its relationship to an earlier object remains unresolved.
- **global_memory_order_unknown** at `absolute_global_slot_writer/O1` / context C0: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **global_memory_order_unknown** at `tls_slot_writer/O1` / context C6: Shared absolute-memory routes were retained, but their execution order or alias set is open.
