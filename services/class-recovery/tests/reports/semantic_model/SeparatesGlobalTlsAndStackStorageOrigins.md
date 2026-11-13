# SeparatesGlobalTlsAndStackStorageOrigins

The same numeric absolute address is accessed through process-wide memory and an explicit TLS address space; matching frame-relative slots are accessed by two independent stack activations, and another stack access follows a dynamically aligned temporary base. Exact nonrecursive frame coordinates permit a local stack query to resolve its STORE while cross-frame reuse and a same-function query across a nested call remain explicitly unresolved without a dynamic activation token. A direct call writes the TLS template before its caller reads a four-byte subrange through an exported synthetic region coordinate. Storage-space and frame evidence control aggregation; source sketches are explanatory oracles only.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `stress-static-tls-stack-origins-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 9 / 35 / 63 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 10 / 8 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 1 |
| Relations / fields / type uses / frontiers | 84 / 10 / 51 / 5 |
| Source instructions / exact encodings / observed bytes | 33 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `absolute_global_slot_writer` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `stack_frame_flags_writer` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `tls_template_call_reader` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `tls_slot_reader` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `stack_frame_call_boundary_reader` | 0 / 7 | 0 B | partial | `unavailable` | 0 |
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
| `tls_template_call_reader` at `ram:0xa20700` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `tls_slot_reader` at `ram:0xa20200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `stack_frame_call_boundary_reader` at `ram:0xa20800` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | class-recovery-stack-origin-fixture; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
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

## Function tls_template_call_reader

Entry: `ram:0xa20700`; graph revision: 8; operations: 3; values: 5.

### Independent source-model oracle

```c
struct ThreadSlot { unsigned int bits; };
void tls_slot_writer(void) { tls_slot.bits = 0x2a; }
unsigned int tls_template_call_reader(void) {
    tls_slot_writer();
    return tls_slot.bits;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20700 | 0 | CALL | - | const:0xa20300:8 |
| ram:0xa20700 | 1 | LOAD | unique:0xa20800:8 | const:0x1:8, const:0xb00000:8 |
| ram:0xa20700 | 2 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F7([function entry])
  B_F7_1["block 1"]
  ENTRY_F7 -->|entry e1| B_F7_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 8 bytes | read | 0 | yes |

## Function stack_frame_call_boundary_reader

Entry: `ram:0xa20800`; graph revision: 9; operations: 7; values: 12.

### Independent source-model oracle

```c
unsigned int stack_frame_call_boundary_reader(void) {
    unsigned int local_flags = 0x33;
    stack_frame_flags_writer();
    return local_flags; // The owner-local value remains unresolved across the call.
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20800 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa20801 | 0 | INT_ADD | unique:0xa20900:8 | register:0x20:8, const:0x18:8 |
| ram:0xa20802 | 0 | STORE | - | const:0x1:8, unique:0xa20900:8, const:0x33:4 |
| ram:0xa20803 | 0 | CALL | - | const:0xa20400:8 |
| ram:0xa20804 | 0 | LOAD | unique:0xa20908:4 | const:0x1:8, unique:0xa20900:8 |
| ram:0xa20805 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x38:8 |
| ram:0xa20806 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F8([function entry])
  B_F8_1["block 1"]
  B_F8_2["block 2"]
  ENTRY_F8 -->|entry e1| B_F8_1
  B_F8_1 -->|e2 / unconditional| B_F8_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 4 bytes | write | -32 | no |
| 2 | 5 | 4 bytes | read | -32 | yes |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O80 (F7/V1), O85 (F7/V6), O86 (F7/V7) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O41, O45 | `integer.constant.quantity_update.v1` |
| 1 | O80, O85, O86 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 0 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G0 | 0 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G1 | -32 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G2 | 0 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 0 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 0 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G3 | -32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G3 | -32 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G4 | -32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G5 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G2 | 2 | yes | +0x0/4B / W<br>+0x0/8B / R | F0, F2, F3, F7, F9 |
| S1 | G1 | 1 | yes | -0x20/4B / W | F1 |
| S2 | G3 | 1 | yes | -0x20/4B / RW | F4, F5 |
| S3 | G4 | 1 | yes | -0x20/4B / R | F6 |
| S4 | G5 | 1 | no | +0x20/4B / R | F8 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | absolute addressed storage | ram:0xb00000 | - | must |
| G1 | stack frame activation | - | F1 / stack_frame_flags_writer | must |
| G2 | TLS storage template | tls:0xb00000 | - | must |
| G3 | stack frame activation | - | F4 / stack_frame_call_boundary_reader | must |
| G4 | stack frame activation | - | F5 / stack_frame_flags_reader | must |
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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O14 (stack_frame_flags_writer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O8 (stack_frame_flags_writer / op3)` |
| `O14 (stack_frame_flags_writer / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O8 (stack_frame_flags_writer / op3)` |
| `O12 (stack_frame_flags_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O8 (stack_frame_flags_writer / op3)` |
| `O12 (stack_frame_flags_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O8 (stack_frame_flags_writer / op3)` |
| `O46 (stack_frame_call_boundary_reader / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O36 (stack_frame_call_boundary_reader / op3)` |
| `O46 (stack_frame_call_boundary_reader / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O36 (stack_frame_call_boundary_reader / op3)` |
| `O43 (stack_frame_call_boundary_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O36 (stack_frame_call_boundary_reader / op3)` |
| `O43 (stack_frame_call_boundary_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O36 (stack_frame_call_boundary_reader / op3)` |
| `O46 (stack_frame_call_boundary_reader / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O38 (stack_frame_call_boundary_reader / op5)` |
| `O46 (stack_frame_call_boundary_reader / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O38 (stack_frame_call_boundary_reader / op5)` |
| `O43 (stack_frame_call_boundary_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O38 (stack_frame_call_boundary_reader / op5)` |
| `O43 (stack_frame_call_boundary_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O38 (stack_frame_call_boundary_reader / op5)` |
| `O62 (stack_frame_flags_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `true` | `O55 (stack_frame_flags_reader / op3)` |
| `O62 (stack_frame_flags_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `true` | `O55 (stack_frame_flags_reader / op3)` |
| `O59 (stack_frame_flags_reader / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `true` | `O55 (stack_frame_flags_reader / op3)` |
| `O59 (stack_frame_flags_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `true` | `O55 (stack_frame_flags_reader / op3)` |
| `O82 (dynamically_realigned_stack_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `true` | `O77 (dynamically_realigned_stack_reader / op5)` |
| `O82 (dynamically_realigned_stack_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `true` | `O77 (dynamically_realigned_stack_reader / op5)` |
| `O83 (dynamically_realigned_stack_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `true` | `O77 (dynamically_realigned_stack_reader / op5)` |
| `O83 (dynamically_realigned_stack_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `true` | `O77 (dynamically_realigned_stack_reader / op5)` |
| `O13 (stack_frame_flags_writer / V3)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O9 (stack_frame_flags_writer / op4)` |
| `O45 (stack_frame_call_boundary_reader / V5)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O39 (stack_frame_call_boundary_reader / op6)` |
| `O41 (stack_frame_call_boundary_reader / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O39 (stack_frame_call_boundary_reader / op6)` |
| `O61 (stack_frame_flags_reader / V4)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O56 (stack_frame_flags_reader / op4)` |
| `O12 (stack_frame_flags_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O8 (stack_frame_flags_writer / op3)` |
| `O24 (tls_template_call_reader / V2)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O20 (tls_template_call_reader / op1)` |
| `O43 (stack_frame_call_boundary_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C4 / `true` | `O36 (stack_frame_call_boundary_reader / op3)` |
| `O43 (stack_frame_call_boundary_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O38 (stack_frame_call_boundary_reader / op5)` |
| `O51 (stack_frame_call_boundary_reader / V11)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O37 (stack_frame_call_boundary_reader / op4)` |
| `O59 (stack_frame_flags_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `true` | `O55 (stack_frame_flags_reader / op3)` |
| `O83 (dynamically_realigned_stack_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C7 / `true` | `O77 (dynamically_realigned_stack_reader / op5)` |
| `O11 (stack_frame_flags_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O8 (stack_frame_flags_writer / op3)` |
| `O11 (stack_frame_flags_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O8 (stack_frame_flags_writer / op3)` |
| `O42 (stack_frame_call_boundary_reader / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O36 (stack_frame_call_boundary_reader / op3)` |
| `O42 (stack_frame_call_boundary_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O36 (stack_frame_call_boundary_reader / op3)` |
| `O58 (stack_frame_flags_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `true` | `O55 (stack_frame_flags_reader / op3)` |
| `O58 (stack_frame_flags_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `true` | `O55 (stack_frame_flags_reader / op3)` |
| `O11 (stack_frame_flags_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O8 (stack_frame_flags_writer / op3)` |
| `O42 (stack_frame_call_boundary_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C4 / `true` | `O36 (stack_frame_call_boundary_reader / op3)` |
| `O42 (stack_frame_call_boundary_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O36 (stack_frame_call_boundary_reader / op3)` |
| `O58 (stack_frame_flags_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `true` | `O55 (stack_frame_flags_reader / op3)` |
| `O82 (dynamically_realigned_stack_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C7 / `true` | `O77 (dynamically_realigned_stack_reader / op5)` |
| `O41 (stack_frame_call_boundary_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C9 / `callsite(psm-function-sha256-v1-4e55c31cb6f4e62c846823595c3b4ba429b8f46f085f9fcb80145fab9490ff5c,op=4) && (target(stack_frame_flags_writer@ram:10617856) && true)` | `O37 (stack_frame_call_boundary_reader / op4)` |
| `O14 (stack_frame_flags_writer / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O8 (stack_frame_flags_writer / op3)` |
| `O46 (stack_frame_call_boundary_reader / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C4 / `true` | `O36 (stack_frame_call_boundary_reader / op3)` |
| `O46 (stack_frame_call_boundary_reader / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O36 (stack_frame_call_boundary_reader / op3)` |
| `O62 (stack_frame_flags_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `true` | `O55 (stack_frame_flags_reader / op3)` |
| `O42 (stack_frame_call_boundary_reader / V2)` | integer | 64 bits | whole value | upper requirement | none | may | C9 / `callsite(psm-function-sha256-v1-4e55c31cb6f4e62c846823595c3b4ba429b8f46f085f9fcb80145fab9490ff5c,op=4) && (target(stack_frame_flags_writer@ram:10617856) && true)` | `O37 (stack_frame_call_boundary_reader / op4)` |
| `O13 (stack_frame_flags_writer / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O9 (stack_frame_flags_writer / op4)` |
| `O61 (stack_frame_flags_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `true` | `O56 (stack_frame_flags_reader / op4)` |
| `O45 (stack_frame_call_boundary_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C9 / `callsite(psm-function-sha256-v1-4e55c31cb6f4e62c846823595c3b4ba429b8f46f085f9fcb80145fab9490ff5c,op=4) && (target(stack_frame_flags_writer@ram:10617856) && true)` | `O39 (stack_frame_call_boundary_reader / op6)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C9 | 0 | yes | F4 | O41 | - | - | No typed atoms | - | - | - | - |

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
  O11["F1 / V1"]
  O12["F1 / V2"]
  O13["F1 / V3"]
  O14["F1 / V4"]
  O15["F1 / V5"]
  O16["F1 / V6"]
  O23["F2 / V1"]
  O25["F2 / V3"]
  O26["F2 / V4"]
  O30["F3 / V1"]
  O31["F3 / V2"]
  O32["F3 / V3"]
  O41["F4 / V1"]
  O42["F4 / V2"]
  O43["F4 / V3"]
  O44["F4 / V4"]
  O45["F4 / V5"]
  O46["F4 / V6"]
  O47["F4 / V7"]
  O48["F4 / V8"]
  O49["F4 / V9"]
  O58["F5 / V1"]
  O59["F5 / V2"]
  O60["F5 / V3"]
  O61["F5 / V4"]
  O62["F5 / V5"]
  O63["F5 / V6"]
  O64["F5 / V7"]
  O65["F5 / V8"]
  O69["F6 / V1"]
  O70["F6 / V2"]
  O71["F6 / V3"]
  O80["F7 / V1"]
  O81["F7 / V2"]
  O82["F7 / V3"]
  O83["F7 / V4"]
  O84["F7 / V5"]
  O85["F7 / V6"]
  O86["F7 / V7"]
  O87["F7 / V8"]
  O88["F7 / V9"]
  O89["F7 / V10"]
  O90["F7 / V11"]
  O96["F8 / V3"]
  O14 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O11
  O11 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O12
  O46 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c4 / boundary O36| O42
  O42 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O36| O43
  O46 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c4 / boundary O38| O42
  O42 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O38| O43
  O62 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c5 / boundary O55| O58
  O58 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c5 / boundary O55| O59
  O3 -.->|same object / unspecified / unspecified to unspecified / c- / boundary none| O71
  O82 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c7 / boundary O77| O83
  O4 -.->|exact bits / memory load / 0..32 to 0..32 / c- / boundary O67| O69
  O96 -.->|exact bits / memory load / 0..32 to 0..32 / c- / boundary O28| O30
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O11
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O11
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O12
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O12
  O11 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O13
  O15 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O13
  O25 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O21| O23
  O26 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O21| O23
  O31 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O28| O30
  O32 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O28| O30
  O46 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O34| O42
  O47 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O34| O42
  O42 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O35| O43
  O48 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O35| O43
  O49 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O38| O44
  O43 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O38| O44
  O41 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O39| O45
  O41 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O39| O45
  O47 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O39| O45
  O62 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O53| O58
  O63 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O53| O58
  O58 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O54| O59
  O64 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O54| O59
  O65 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O55| O60
  O59 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O55| O60
  O58 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O56| O61
  O63 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O56| O61
  O70 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O67| O69
  O71 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O67| O69
  O86 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O73| O80
  O80 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O74| O81
  O87 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O74| O81
  O81 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O75| O82
  O88 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O75| O82
  O82 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O76| O83
  O89 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O76| O83
  O90 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O77| O84
  O83 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O77| O84
  O80 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O78| O85
  O42 -.->|call return / call return transfer / 0..64 to 0..64 / c9 / boundary O37| O41
  O42 -.->|exact bits / call return transfer / 0..64 to 0..64 / c9 / boundary O37| O41
  O42 -.->|same object / call return transfer / 0..64 to 0..64 / c9 / boundary O37| O41
  O11 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O14
  O11 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O12
  O42 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c4 / boundary O36| O46
  O42 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O36| O43
  O42 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c4 / boundary O38| O46
  O42 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O38| O43
  O58 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c5 / boundary O55| O62
  O58 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c5 / boundary O55| O59
  O82 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c7 / boundary O77| O83
  O14 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O11
  O11 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O7| O12
  O11 -->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O13
  O46 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c4 / boundary O34| O42
  O42 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O35| O43
  O41 -.->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c9 / boundary O39| O45
  O62 -->|address expression / delta -56 bytes / address calculation / unspecified to unspecified / c5 / boundary O53| O58
  O58 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c5 / boundary O54| O59
  O58 -->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c5 / boundary O56| O61
  O82 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c7 / boundary O76| O83
  O11 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O14
  O11 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O7| O12
  O11 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O13
  O42 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c4 / boundary O34| O46
  O42 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c4 / boundary O35| O43
  O41 -.->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c9 / boundary O39| O45
  O58 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c5 / boundary O53| O62
  O58 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c5 / boundary O54| O59
  O58 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c5 / boundary O56| O61
  O82 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c7 / boundary O76| O83
  O23 -.->|compatible type / unspecified / unspecified to unspecified / c- / boundary none| O30
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta -56 bytes | address calculation | O14 | unspecified | O11 | unspecified | 1 | `true` | must | 8 |
| address expression / delta +24 bytes | address calculation | O11 | unspecified | O12 | unspecified | 1 | `true` | must | 8 |
| address expression / delta -56 bytes | address calculation | O46 | unspecified | O42 | unspecified | 4 | `true` | must | 36 |
| address expression / delta +24 bytes | address calculation | O42 | unspecified | O43 | unspecified | 4 | `true` | must | 36 |
| address expression / delta -56 bytes | address calculation | O46 | unspecified | O42 | unspecified | 4 | `true` | must | 38 |
| address expression / delta +24 bytes | address calculation | O42 | unspecified | O43 | unspecified | 4 | `true` | must | 38 |
| address expression / delta -56 bytes | address calculation | O62 | unspecified | O58 | unspecified | 5 | `true` | must | 55 |
| address expression / delta +24 bytes | address calculation | O58 | unspecified | O59 | unspecified | 5 | `true` | must | 55 |
| same object | unspecified | O3 | unspecified | O71 | unspecified | - | `true` | must | - |
| address expression / delta +32 bytes | address calculation | O82 | unspecified | O83 | unspecified | 7 | `true` | must | 77 |
| exact bits | memory load | O4 | [0,32) | O69 | [0,32) | - | `unknown(global_memory_execution_context)` | may | 67 |
| exact bits | memory load | O96 | [0,32) | O30 | [0,32) | - | `unknown(global_memory_execution_context)` | may | 28 |
| computed dependency | address calculation | O14 | unspecified | O11 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O15 | unspecified | O11 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O11 | unspecified | O12 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O16 | unspecified | O12 | unspecified | - | `true` | may | 7 |
| computed dependency | computed | O11 | unspecified | O13 | unspecified | - | `true` | may | 9 |
| computed dependency | computed | O15 | unspecified | O13 | unspecified | - | `true` | may | 9 |
| computed dependency | memory load | O25 | unspecified | O23 | unspecified | - | `true` | may | 21 |
| computed dependency | memory load | O26 | unspecified | O23 | unspecified | - | `true` | may | 21 |
| computed dependency | memory load | O31 | unspecified | O30 | unspecified | - | `true` | may | 28 |
| computed dependency | memory load | O32 | unspecified | O30 | unspecified | - | `true` | may | 28 |
| computed dependency | address calculation | O46 | unspecified | O42 | unspecified | - | `true` | may | 34 |
| computed dependency | address calculation | O47 | unspecified | O42 | unspecified | - | `true` | may | 34 |
| computed dependency | address calculation | O42 | unspecified | O43 | unspecified | - | `true` | may | 35 |
| computed dependency | address calculation | O48 | unspecified | O43 | unspecified | - | `true` | may | 35 |
| computed dependency | memory load | O49 | unspecified | O44 | unspecified | - | `true` | may | 38 |
| computed dependency | memory load | O43 | unspecified | O44 | unspecified | - | `true` | may | 38 |
| computed dependency | computed | O41 | unspecified | O45 | unspecified | - | `true` | may | 39 |
| semantic quantity | computed | O41 | unspecified | O45 | unspecified | - | `true` | hypothesis | 39 |
| computed dependency | computed | O47 | unspecified | O45 | unspecified | - | `true` | may | 39 |
| computed dependency | address calculation | O62 | unspecified | O58 | unspecified | - | `true` | may | 53 |
| computed dependency | address calculation | O63 | unspecified | O58 | unspecified | - | `true` | may | 53 |
| computed dependency | address calculation | O58 | unspecified | O59 | unspecified | - | `true` | may | 54 |
| computed dependency | address calculation | O64 | unspecified | O59 | unspecified | - | `true` | may | 54 |
| computed dependency | memory load | O65 | unspecified | O60 | unspecified | - | `true` | may | 55 |
| computed dependency | memory load | O59 | unspecified | O60 | unspecified | - | `true` | may | 55 |
| computed dependency | computed | O58 | unspecified | O61 | unspecified | - | `true` | may | 56 |
| computed dependency | computed | O63 | unspecified | O61 | unspecified | - | `true` | may | 56 |
| computed dependency | memory load | O70 | unspecified | O69 | unspecified | - | `true` | may | 67 |
| computed dependency | memory load | O71 | unspecified | O69 | unspecified | - | `true` | may | 67 |
| exact bits | exact identity | O86 | [0,64) | O80 | [0,64) | - | `true` | must | 73 |
| computed dependency | address calculation | O80 | unspecified | O81 | unspecified | - | `true` | may | 74 |
| computed dependency | address calculation | O87 | unspecified | O81 | unspecified | - | `true` | may | 74 |
| computed dependency | address calculation | O81 | unspecified | O82 | unspecified | - | `true` | may | 75 |
| computed dependency | address calculation | O88 | unspecified | O82 | unspecified | - | `true` | may | 75 |
| computed dependency | address calculation | O82 | unspecified | O83 | unspecified | - | `true` | may | 76 |
| computed dependency | address calculation | O89 | unspecified | O83 | unspecified | - | `true` | may | 76 |
| computed dependency | memory load | O90 | unspecified | O84 | unspecified | - | `true` | may | 77 |
| computed dependency | memory load | O83 | unspecified | O84 | unspecified | - | `true` | may | 77 |
| exact bits | exact identity | O80 | [0,64) | O85 | [0,64) | - | `true` | must | 78 |
| call return | call return transfer | O42 | [0,64) | O41 | [0,64) | 9 | `target(stack_frame_flags_writer@ram:10617856) && true` | may | 37 |
| exact bits | call return transfer | O42 | [0,64) | O41 | [0,64) | 9 | `target(stack_frame_flags_writer@ram:10617856) && true` | may | 37 |
| same object | call return transfer | O42 | [0,64) | O41 | [0,64) | 9 | `target(stack_frame_flags_writer@ram:10617856) && true` | may | 37 |
| subobject / delta +56 bytes | address calculation | O11 | unspecified | O14 | unspecified | 1 | `true` | must | 8 |
| subobject / delta +24 bytes | address calculation | O11 | unspecified | O12 | unspecified | 1 | `true` | must | 8 |
| subobject / delta +56 bytes | address calculation | O42 | unspecified | O46 | unspecified | 4 | `true` | must | 36 |
| subobject / delta +24 bytes | address calculation | O42 | unspecified | O43 | unspecified | 4 | `true` | must | 36 |
| subobject / delta +56 bytes | address calculation | O42 | unspecified | O46 | unspecified | 4 | `true` | must | 38 |
| subobject / delta +24 bytes | address calculation | O42 | unspecified | O43 | unspecified | 4 | `true` | must | 38 |
| subobject / delta +56 bytes | address calculation | O58 | unspecified | O62 | unspecified | 5 | `true` | must | 55 |
| subobject / delta +24 bytes | address calculation | O58 | unspecified | O59 | unspecified | 5 | `true` | must | 55 |
| subobject / delta +32 bytes | address calculation | O82 | unspecified | O83 | unspecified | 7 | `true` | must | 77 |
| address expression / delta -56 bytes | address calculation | O14 | unspecified | O11 | unspecified | 1 | `true` | must | 6 |
| address expression / delta +24 bytes | address calculation | O11 | unspecified | O12 | unspecified | 1 | `true` | must | 7 |
| address expression / delta +56 bytes | address calculation | O11 | unspecified | O13 | unspecified | 1 | `true` | must | 9 |
| address expression / delta -56 bytes | address calculation | O46 | unspecified | O42 | unspecified | 4 | `true` | must | 34 |
| address expression / delta +24 bytes | address calculation | O42 | unspecified | O43 | unspecified | 4 | `true` | must | 35 |
| address expression / delta +56 bytes | address calculation | O41 | unspecified | O45 | unspecified | 9 | `callsite(psm-function-sha256-v1-4e55c31cb6f4e62c846823595c3b4ba429b8f46f085f9fcb80145fab9490ff5c,op=4) && (target(stack_frame_flags_writer@ram:10617856) && true)` | may | 39 |
| address expression / delta -56 bytes | address calculation | O62 | unspecified | O58 | unspecified | 5 | `true` | must | 53 |
| address expression / delta +24 bytes | address calculation | O58 | unspecified | O59 | unspecified | 5 | `true` | must | 54 |
| address expression / delta +56 bytes | address calculation | O58 | unspecified | O61 | unspecified | 5 | `true` | must | 56 |
| address expression / delta +32 bytes | address calculation | O82 | unspecified | O83 | unspecified | 7 | `true` | must | 76 |
| subobject / delta +56 bytes | address calculation | O11 | unspecified | O14 | unspecified | 1 | `true` | must | 6 |
| subobject / delta +24 bytes | address calculation | O11 | unspecified | O12 | unspecified | 1 | `true` | must | 7 |
| subobject / delta +56 bytes | address calculation | O11 | unspecified | O13 | unspecified | 1 | `true` | must | 9 |
| subobject / delta +56 bytes | address calculation | O42 | unspecified | O46 | unspecified | 4 | `true` | must | 34 |
| subobject / delta +24 bytes | address calculation | O42 | unspecified | O43 | unspecified | 4 | `true` | must | 35 |
| subobject / delta +56 bytes | address calculation | O41 | unspecified | O45 | unspecified | 9 | `callsite(psm-function-sha256-v1-4e55c31cb6f4e62c846823595c3b4ba429b8f46f085f9fcb80145fab9490ff5c,op=4) && (target(stack_frame_flags_writer@ram:10617856) && true)` | may | 39 |
| subobject / delta +56 bytes | address calculation | O58 | unspecified | O62 | unspecified | 5 | `true` | must | 53 |
| subobject / delta +24 bytes | address calculation | O58 | unspecified | O59 | unspecified | 5 | `true` | must | 54 |
| subobject / delta +56 bytes | address calculation | O58 | unspecified | O61 | unspecified | 5 | `true` | must | 56 |
| subobject / delta +32 bytes | address calculation | O82 | unspecified | O83 | unspecified | 7 | `true` | must | 76 |
| compatible type | unspecified | O23 | unspecified | O30 | unspecified | - | `true` | may | - |

## Independent machine oracle

### MUST

- A process-global slot read and write share one static storage owner across functions.
- A TLS slot read and write share one per-thread storage view, separate from process-global RAM.
- Three exact TLS access rows share the template region; the direct call's synthetic four-byte query resolves the callee STORE value and retains its source operation provenance.
- Exact nonrecursive stack rows are queryable only in their owner functions; same-offset slots in different function activations remain separate. A caller-local query that crosses a nested call keeps an explicit activation-context frontier.
- A dynamically realigned stack read retains its +0x20 local view and an explicit opaque-origin frontier.

### MAY

- The global and TLS views have compatible field offsets, but no source-level SameType or class relation is proved from matching shapes.

### MUST NOT

- Equal numeric global/TLS addresses are not the same storage origin.
- A frame-relative stack slot is not a heap object or the process-global configuration.
- TLS layout aggregation and template-region bindings do not prove one concrete object across threads.
- Dynamic stack alignment is not an exact entry-SP-relative address and cannot be merged with other frames.

## Unresolved frontiers

- **opaque_address_root** at `dynamically_realigned_stack_reader/O5` / G5 / context C7: The field is anchored at a computed pointer view; its relationship to an earlier object remains unresolved.
- **global_memory_order_unknown** at `absolute_global_slot_writer/O1` / context C0: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **global_memory_order_unknown** at `tls_slot_writer/O1` / context C8: Shared absolute-memory routes were retained, but their execution order or alias set is open.
- **unknown_call_or_memory_history** at `tls_template_call_reader/O2` / G2 / context C2: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_memory_endianness** at `stack_frame_call_boundary_reader/O5` / G3 / context C4: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.


## Stack-frame memory overlay

The local frame coordinate is explicitly tied to its owning function. The bounded overlay retained **4** stack rows (limit **65,536**, omitted **0**). A query in the writer resolves its exact STORE; reusing that coordinate in another function is rejected, and a same-function query that reaches a nested call remains Unknown because no dynamic activation token is available.

| Query | Coordinate owner | Result | Certainty | Status |
|---|---|---|---|---|
| Writer frame before return | `stack_frame_flags_writer` | `0x2a` | MUST | complete |
| Reader frame using writer coordinate | `stack_frame_flags_writer` | unknown | — | `stack_frame_activation_context_unavailable` |
| Caller frame after nested call | `stack_frame_call_boundary_reader` | unknown | — | `stack_frame_activation_context_unavailable` |
