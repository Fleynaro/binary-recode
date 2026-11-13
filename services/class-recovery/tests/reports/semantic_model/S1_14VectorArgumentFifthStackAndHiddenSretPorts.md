# S1_14VectorArgumentFifthStackAndHiddenSretPorts

A custom, explicit machine profile carries a whole XMM0 vector argument and its scalar lanes. The standard Win64 profile separately maps caller RSP+0x20 to callee entry RSP+0x28, while RCX hidden-result storage and RDX's explicit receiver remain distinct. A use of preserved R12 does not create a formal argument.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `s1_14_explicit_abi_ports_v1` |
| Global DFG target epoch | 8 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 8 / 39 / 66 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 6 / 3 |
| Current memory-state facts | 0 |
| Call input / return queries | 4 / 1 |
| Relations / fields / type uses / frontiers | 92 / 8 / 69 / 1 |
| Source instructions / exact encodings / observed bytes | 16 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `s1_14_unassigned_register_callee` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `s1_14_hidden_sret_callee` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `s1_14_vector_argument_caller` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `s1_14_unassigned_register_caller` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `s1_14_fifth_stack_caller` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `s1_14_hidden_sret_and_receiver_caller` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `s1_14_vector_argument_callee` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `s1_14_fifth_stack_callee` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `s1_14_unassigned_register_callee` at `ram:0xa52700` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | s1_14.unassigned-register-frame.v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `s1_14_hidden_sret_callee` at `ram:0xa52500` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | s1_14.sret-callee-frame.v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `s1_14_vector_argument_caller` at `ram:0xa52000` | unknown | fixture-windows-x64-explicit-xmm-vector.v1 (fixture-windows-x64-explicit-xmm-vector)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8, 0:vector@register:0x100:16, 1:vector@register:0x108:16<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `s1_14_unassigned_register_caller` at `ram:0xa52600` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `s1_14_fifth_stack_caller` at `ram:0xa52200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | s1_14.stack-caller-frame.v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `s1_14_hidden_sret_and_receiver_caller` at `ram:0xa52400` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | s1_14.sret-caller-frame.v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |
| `s1_14_vector_argument_callee` at `ram:0xa52100` | unknown | fixture-windows-x64-explicit-xmm-vector.v1 (fixture-windows-x64-explicit-xmm-vector)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8, 0:vector@register:0x100:16, 1:vector@register:0x108:16<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `s1_14_fifth_stack_callee` at `ram:0xa52300` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | s1_14.stack-callee-frame.v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16; volatile: none; register writes: none |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function s1_14_vector_argument_caller

Entry: `ram:0xa52000`; graph revision: 1; operations: 3; values: 4.

### Independent source-model oracle

```c
void s1_14_vector_argument_caller(vector_bits_128 source) {
    s1_14_vector_argument_callee(source);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa52000 | 0 | COPY | register:0x100:16 | register:0x108:16 |
| ram:0xa52001 | 0 | CALL | - | const:0xa52100:8 |
| ram:0xa52002 | 0 | RETURN | - | const:0x0:8 |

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

## Function s1_14_vector_argument_callee

Entry: `ram:0xa52100`; graph revision: 2; operations: 6; values: 11.

### Independent source-model oracle

```c
void s1_14_vector_argument_callee(vector_bits_128 input) {
    float lane0 = bit_cast<float>(input.low32) * 2.0f;
    unsigned int lane1 = input.bits32_63 + 1;
    observe(lane0, lane1);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa52100 | 0 | COPY | unique:0xa52200:16 | register:0x100:16 |
| ram:0xa52100 | 1 | SUBPIECE | unique:0xa52210:4 | unique:0xa52200:16, const:0x0:4 |
| ram:0xa52100 | 2 | SUBPIECE | unique:0xa52218:4 | unique:0xa52200:16, const:0x4:4 |
| ram:0xa52100 | 3 | FLOAT_MULT | unique:0xa52220:4 | unique:0xa52210:4, const:0x40000000:4 |
| ram:0xa52100 | 4 | INT_ADD | unique:0xa52228:4 | unique:0xa52218:4, const:0x1:4 |
| ram:0xa52100 | 5 | RETURN | - | const:0x0:8 |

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

## Function s1_14_fifth_stack_caller

Entry: `ram:0xa52200`; graph revision: 3; operations: 5; values: 8.

### Independent source-model oracle

```c
void s1_14_fifth_stack_caller(void) {
    Object *fifth = (Object *)0xA53000;
    s1_14_fifth_stack_callee(1, 2, 3, 4, fifth);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa52200 | 0 | COPY | unique:0xa52300:8 | const:0xa53000:8 |
| ram:0xa52200 | 1 | INT_ADD | unique:0xa52308:8 | register:0x20:8, const:0x20:8 |
| ram:0xa52200 | 2 | STORE | - | const:0x1:8, unique:0xa52308:8, unique:0xa52300:8 |
| ram:0xa52201 | 0 | CALL | - | const:0xa52300:8 |
| ram:0xa52202 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 3 | 8 bytes | write | 32 | no |

## Function s1_14_fifth_stack_callee

Entry: `ram:0xa52300`; graph revision: 4; operations: 5; values: 9.

### Independent source-model oracle

```c
void s1_14_fifth_stack_callee(uint64_t a, uint64_t b, uint64_t c, uint64_t d, Object *fifth) {
    observe(fifth->payload);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa52300 | 0 | INT_ADD | unique:0xa52400:8 | register:0x20:8, const:0x28:8 |
| ram:0xa52300 | 1 | LOAD | unique:0xa52408:8 | const:0x1:8, unique:0xa52400:8 |
| ram:0xa52300 | 2 | INT_ADD | unique:0xa52410:8 | unique:0xa52408:8, const:0x10:8 |
| ram:0xa52300 | 3 | LOAD | unique:0xa52418:4 | const:0x1:8, unique:0xa52410:8 |
| ram:0xa52300 | 4 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 40 | no |
| 2 | 4 | 4 bytes | read | 16 | no |

## Function s1_14_hidden_sret_and_receiver_caller

Entry: `ram:0xa52400`; graph revision: 5; operations: 8; values: 13.

### Independent source-model oracle

```c
Result s1_14_hidden_sret_and_receiver_caller(Owner *owner) {
    Result result;
    // RCX carries the hidden result buffer and RDX carries the explicit Owner receiver.
    s1_14_hidden_sret_callee(&result, owner);
    return result;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa52400 | 0 | INT_SUB | register:0x20:8 | register:0x20:8, const:0x40:8 |
| ram:0xa52400 | 1 | INT_ADD | unique:0xa52500:8 | register:0x20:8, const:0x20:8 |
| ram:0xa52400 | 2 | COPY | unique:0xa52508:8 | register:0x8:8 |
| ram:0xa52400 | 3 | COPY | register:0x10:8 | unique:0xa52508:8 |
| ram:0xa52400 | 4 | COPY | register:0x8:8 | unique:0xa52500:8 |
| ram:0xa52401 | 0 | CALL | - | const:0xa52500:8 |
| ram:0xa52402 | 0 | INT_ADD | register:0x20:8 | register:0x20:8, const:0x40:8 |
| ram:0xa52402 | 1 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F4([function entry])
  B_F4_1["block 1"]
  B_F4_2["block 2"]
  ENTRY_F4 -->|entry e1| B_F4_1
  B_F4_1 -->|e2 / unconditional| B_F4_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Function s1_14_hidden_sret_callee

Entry: `ram:0xa52500`; graph revision: 6; operations: 6; values: 11.

### Independent source-model oracle

```c
Result *s1_14_hidden_sret_callee(Result *hidden_result, Owner *owner) {
    hidden_result->payload = 0x2a;
    observe(owner->field_0x20);
    return hidden_result;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa52500 | 0 | INT_ADD | unique:0xa52600:8 | register:0x8:8, const:0x8:8 |
| ram:0xa52500 | 1 | STORE | - | const:0x1:8, unique:0xa52600:8, const:0x2a:4 |
| ram:0xa52500 | 2 | INT_ADD | unique:0xa52608:8 | register:0x10:8, const:0x20:8 |
| ram:0xa52500 | 3 | LOAD | unique:0xa52610:4 | const:0x1:8, unique:0xa52608:8 |
| ram:0xa52500 | 4 | COPY | register:0x0:8 | register:0x8:8 |
| ram:0xa52500 | 5 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | write | 8 | no |
| 2 | 4 | 4 bytes | read | 32 | no |

## Function s1_14_unassigned_register_caller

Entry: `ram:0xa52600`; graph revision: 7; operations: 3; values: 4.

### Independent source-model oracle

```c
void s1_14_unassigned_register_caller(void) {
    // R12 is machine state here; the standard profile does not assign it as an argument port.
    R12 = 0xA54000; s1_14_unassigned_register_callee();
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa52600 | 0 | COPY | register:0x60:8 | const:0xa54000:8 |
| ram:0xa52601 | 0 | CALL | - | const:0xa52700:8 |
| ram:0xa52602 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F6([function entry])
  B_F6_1["block 1"]
  B_F6_2["block 2"]
  ENTRY_F6 -->|entry e1| B_F6_1
  B_F6_1 -->|e2 / unconditional| B_F6_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Function s1_14_unassigned_register_callee

Entry: `ram:0xa52700`; graph revision: 8; operations: 3; values: 6.

### Independent source-model oracle

```c
void s1_14_unassigned_register_callee(void) {
    observe(*(uint32_t *)(R12 + 0x10));
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa52700 | 0 | INT_ADD | unique:0xa52800:8 | register:0x60:8, const:0x10:8 |
| ram:0xa52700 | 1 | LOAD | unique:0xa52808:4 | const:0x1:8, unique:0xa52800:8 |
| ram:0xa52700 | 2 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 16 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O18 (F1/V4), O19 (F1/V5) |
| 1 | O29 (F2/V1), O30 (F2/V2) |
| 2 | O36 (F3/V1), O37 (F3/V2) |
| 3 | O45 (F4/V1), O47 (F4/V3) |
| 4 | O63 (F5/V3), O66 (F5/V6) |
| 5 | O64 (F5/V4), O65 (F5/V5), O71 (F5/V11) |
| 6 | O80 (F6/V1), O85 (F6/V6) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O18, O19 | `copy.same-width.bits.v1` |
| 1 | O29, O30 | `copy.same-width.bits.v1` |
| 2 | O36, O37 | `copy.same-width.bits.v1` |
| 3 | O45, O47 | `copy.same-width.bits.v1` |
| 4 | O61, O67 | `integer.constant.quantity_update.v1` |
| 5 | O63, O66 | `copy.same-width.bits.v1` |
| 6 | O64, O65, O71 | `copy.same-width.bits.v1` |
| 7 | O80, O85 | `copy.same-width.bits.v1` |
| 8 | O82, O84 | `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G2 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G3 | 32 | 8 bytes | whole access |  | write | data pointer (64 bits, must, C5: callsite(psm-function-sha256-v1-99d03bef8df250dbea8f580a33adfe10f2c9d62b8b4bc6f6e8f6d3c56b30df0b,op=4) && (true)) | `true` | must | machine observation |
| G4 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G11 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | prior row #4 / original machine field #4 / source guard context C3 `true` via call O4 / actual O1 / delta 0 |
| G17 | -24 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O6 / actual O6 / delta -32 |
| G18 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2 / original machine field #2 / source guard context C1 `true` via call O6 / actual O5 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G4, G11 | 1 | yes | +0x10/4B / R | F0, F4, F7 |
| S1 | G1 | 1 | yes | +0x8/4B / W | F1 |
| S2 | G2, G18 | 1 | yes | +0x20/4B / R | F2, F6 |
| S3 | G3 | 1 | yes | +0x20/8B / W / data pointer | F3 |
| S4 | G17 | 1 | yes | -0x18/4B / W | F5 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | stack frame activation | - | F4 / s1_14_fifth_stack_caller | must |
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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O5 (s1_14_unassigned_register_callee / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (s1_14_unassigned_register_callee / op2)` |
| `O5 (s1_14_unassigned_register_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (s1_14_unassigned_register_callee / op2)` |
| `O3 (s1_14_unassigned_register_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (s1_14_unassigned_register_callee / op2)` |
| `O3 (s1_14_unassigned_register_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (s1_14_unassigned_register_callee / op2)` |
| `O19 (s1_14_hidden_sret_callee / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O10 (s1_14_hidden_sret_callee / op2)` |
| `O19 (s1_14_hidden_sret_callee / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O10 (s1_14_hidden_sret_callee / op2)` |
| `O15 (s1_14_hidden_sret_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O10 (s1_14_hidden_sret_callee / op2)` |
| `O15 (s1_14_hidden_sret_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O10 (s1_14_hidden_sret_callee / op2)` |
| `O23 (s1_14_hidden_sret_callee / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (s1_14_hidden_sret_callee / op4)` |
| `O23 (s1_14_hidden_sret_callee / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (s1_14_hidden_sret_callee / op4)` |
| `O16 (s1_14_hidden_sret_callee / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (s1_14_hidden_sret_callee / op4)` |
| `O16 (s1_14_hidden_sret_callee / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (s1_14_hidden_sret_callee / op4)` |
| `O48 (s1_14_fifth_stack_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O42 (s1_14_fifth_stack_caller / op3)` |
| `O48 (s1_14_fifth_stack_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O42 (s1_14_fifth_stack_caller / op3)` |
| `O46 (s1_14_fifth_stack_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O42 (s1_14_fifth_stack_caller / op3)` |
| `O46 (s1_14_fifth_stack_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O42 (s1_14_fifth_stack_caller / op3)` |
| `O97 (s1_14_fifth_stack_callee / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O94 (s1_14_fifth_stack_callee / op4)` |
| `O97 (s1_14_fifth_stack_callee / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O94 (s1_14_fifth_stack_callee / op4)` |
| `O98 (s1_14_fifth_stack_callee / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O94 (s1_14_fifth_stack_callee / op4)` |
| `O98 (s1_14_fifth_stack_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O94 (s1_14_fifth_stack_callee / op4)` |
| `O67 (s1_14_hidden_sret_and_receiver_caller / V7)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O59 (s1_14_hidden_sret_and_receiver_caller / op7)` |
| `O61 (s1_14_hidden_sret_and_receiver_caller / V1)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O59 (s1_14_hidden_sret_and_receiver_caller / op7)` |
| `O83 (s1_14_vector_argument_callee / V4)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O77 (s1_14_vector_argument_callee / op4)` |
| `O81 (s1_14_vector_argument_callee / V2)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O77 (s1_14_vector_argument_callee / op4)` |
| `O84 (s1_14_vector_argument_callee / V5)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O78 (s1_14_vector_argument_callee / op5)` |
| `O82 (s1_14_vector_argument_callee / V3)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O78 (s1_14_vector_argument_callee / op5)` |
| `O3 (s1_14_unassigned_register_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (s1_14_unassigned_register_callee / op2)` |
| `O15 (s1_14_hidden_sret_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O10 (s1_14_hidden_sret_callee / op2)` |
| `O16 (s1_14_hidden_sret_callee / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O12 (s1_14_hidden_sret_callee / op4)` |
| `O31 (s1_14_vector_argument_caller / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O27 (s1_14_vector_argument_caller / op2)` |
| `O38 (s1_14_unassigned_register_caller / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O34 (s1_14_unassigned_register_caller / op2)` |
| `O46 (s1_14_fifth_stack_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O42 (s1_14_fifth_stack_caller / op3)` |
| `O51 (s1_14_fifth_stack_caller / V7)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O43 (s1_14_fifth_stack_caller / op4)` |
| `O72 (s1_14_hidden_sret_and_receiver_caller / V12)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O58 (s1_14_hidden_sret_and_receiver_caller / op6)` |
| `O96 (s1_14_fifth_stack_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | - | `O92 (s1_14_fifth_stack_callee / op2)` |
| `O98 (s1_14_fifth_stack_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O94 (s1_14_fifth_stack_callee / op4)` |
| `O29 (s1_14_vector_argument_caller / V1)` | vector value | 128 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-63203c2962642a262d40f2c121f5c9d3d77453e47744c76873f83f662217de49,op=2) && (true)` | `O27 (s1_14_vector_argument_caller / op2)` |
| `O85 (s1_14_vector_argument_callee / V6)` | vector value | 128 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-63203c2962642a262d40f2c121f5c9d3d77453e47744c76873f83f662217de49,op=2) && (true)` | `O27 (s1_14_vector_argument_caller / op2)` |
| `O18 (s1_14_hidden_sret_callee / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O13 (s1_14_hidden_sret_callee / op5)` |
| `O66 (s1_14_hidden_sret_and_receiver_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (true)` | `O58 (s1_14_hidden_sret_and_receiver_caller / op6)` |
| `O65 (s1_14_hidden_sret_and_receiver_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (true)` | `O58 (s1_14_hidden_sret_and_receiver_caller / op6)` |
| `O45 (s1_14_fifth_stack_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `callsite(psm-function-sha256-v1-99d03bef8df250dbea8f580a33adfe10f2c9d62b8b4bc6f6e8f6d3c56b30df0b,op=4) && (true)` | `O43 (s1_14_fifth_stack_caller / op4)` |
| `O5 (s1_14_unassigned_register_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (s1_14_unassigned_register_callee / op2)` |
| `O19 (s1_14_hidden_sret_callee / V5)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O10 (s1_14_hidden_sret_callee / op2)` |
| `O23 (s1_14_hidden_sret_callee / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O12 (s1_14_hidden_sret_callee / op4)` |
| `O48 (s1_14_fifth_stack_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O42 (s1_14_fifth_stack_caller / op3)` |
| `O97 (s1_14_fifth_stack_callee / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O94 (s1_14_fifth_stack_callee / op4)` |
| `O63 (s1_14_hidden_sret_and_receiver_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (true)` | `O57 (s1_14_hidden_sret_and_receiver_caller / op5)` |
| `O64 (s1_14_hidden_sret_and_receiver_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (true)` | `O56 (s1_14_hidden_sret_and_receiver_caller / op4)` |
| `O47 (s1_14_fifth_stack_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `callsite(psm-function-sha256-v1-99d03bef8df250dbea8f580a33adfe10f2c9d62b8b4bc6f6e8f6d3c56b30df0b,op=4) && (true)` | `O40 (s1_14_fifth_stack_caller / op1)` |
| `O66 (s1_14_hidden_sret_and_receiver_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C6 / `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (true)` | `O58 (s1_14_hidden_sret_and_receiver_caller / op6)` |
| `O65 (s1_14_hidden_sret_and_receiver_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (true)` | `O58 (s1_14_hidden_sret_and_receiver_caller / op6)` |
| `O45 (s1_14_fifth_stack_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `callsite(psm-function-sha256-v1-99d03bef8df250dbea8f580a33adfe10f2c9d62b8b4bc6f6e8f6d3c56b30df0b,op=4) && (true)` | `O43 (s1_14_fifth_stack_caller / op4)` |
| `O62 (s1_14_hidden_sret_and_receiver_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (true)` | `O58 (s1_14_hidden_sret_and_receiver_caller / op6)` |
| `O71 (s1_14_hidden_sret_and_receiver_caller / V11)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (true)` | `O55 (s1_14_hidden_sret_and_receiver_caller / op3)` |
| `O63 (s1_14_hidden_sret_and_receiver_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C6 / `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (true)` | `O57 (s1_14_hidden_sret_and_receiver_caller / op5)` |
| `O64 (s1_14_hidden_sret_and_receiver_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (true)` | `O56 (s1_14_hidden_sret_and_receiver_caller / op4)` |
| `O47 (s1_14_fifth_stack_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `callsite(psm-function-sha256-v1-99d03bef8df250dbea8f580a33adfe10f2c9d62b8b4bc6f6e8f6d3c56b30df0b,op=4) && (true)` | `O40 (s1_14_fifth_stack_caller / op1)` |
| `O68 (s1_14_hidden_sret_and_receiver_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (true)` | `O58 (s1_14_hidden_sret_and_receiver_caller / op6)` |
| `O62 (s1_14_hidden_sret_and_receiver_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C6 / `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (true)` | `O58 (s1_14_hidden_sret_and_receiver_caller / op6)` |
| `O71 (s1_14_hidden_sret_and_receiver_caller / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (true)` | `O55 (s1_14_hidden_sret_and_receiver_caller / op3)` |
| `O68 (s1_14_hidden_sret_and_receiver_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C6 / `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (true)` | `O58 (s1_14_hidden_sret_and_receiver_caller / op6)` |
| `O85 (s1_14_vector_argument_callee / V6)` | vector value | 128 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-63203c2962642a262d40f2c121f5c9d3d77453e47744c76873f83f662217de49,op=2) && (true)` | `O27 (s1_14_vector_argument_caller / op2)` |
| `O62 (s1_14_hidden_sret_and_receiver_caller / V2)` | integer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (target(s1_14_hidden_sret_callee@ram:10822912) && true)` | `O58 (s1_14_hidden_sret_and_receiver_caller / op6)` |
| `O29 (s1_14_vector_argument_caller / V1)` | vector value | 128 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-63203c2962642a262d40f2c121f5c9d3d77453e47744c76873f83f662217de49,op=2) && (true)` | `O27 (s1_14_vector_argument_caller / op2)` |
| `O80 (s1_14_vector_argument_callee / V1)` | vector value | 128 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-63203c2962642a262d40f2c121f5c9d3d77453e47744c76873f83f662217de49,op=2) && (true)` | `O74 (s1_14_vector_argument_callee / op1)` |
| `O30 (s1_14_vector_argument_caller / V2)` | vector value | 128 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-63203c2962642a262d40f2c121f5c9d3d77453e47744c76873f83f662217de49,op=2) && (true)` | `O26 (s1_14_vector_argument_caller / op1)` |
| `O100 (s1_14_fifth_stack_callee / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C14 / `true` | `O91 (s1_14_fifth_stack_callee / op1)` |
| `O100 (s1_14_fifth_stack_callee / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C14 / `true` | `O91 (s1_14_fifth_stack_callee / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #1 / local observation / s1_14_hidden_sret_callee / G1 +0x8 / 4 bytes / operation s1_14_hidden_sret_callee O2 / constant address / original guard C1 `true` | field #5 / s1_14_hidden_sret_and_receiver_caller / G17 -0x18 / 4 bytes (delta -0x20, may; constant address; context C16: true) | s1_14_hidden_sret_and_receiver_caller O6 -> s1_14_hidden_sret_callee O5 | C6 / s1_14_hidden_sret_and_receiver_caller / `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (true)` |
| field #2 / local observation / s1_14_hidden_sret_callee / G2 +0x20 / 4 bytes / operation s1_14_hidden_sret_callee O4 / constant address / original guard C1 `true` | field #6 / s1_14_hidden_sret_and_receiver_caller / G18 +0x20 / 4 bytes (delta +0x0, may; constant address; context C16: true) | s1_14_hidden_sret_and_receiver_caller O5 -> s1_14_hidden_sret_callee O9 | C6 / s1_14_hidden_sret_and_receiver_caller / `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (true)` |
| field #4 / local observation / s1_14_fifth_stack_callee / G4 +0x10 / 4 bytes / operation s1_14_fifth_stack_callee O4 / constant address / original guard C3 `true` | field #7 / s1_14_fifth_stack_caller / G11 +0x10 / 4 bytes (delta +0x0, must; constant address; context C17: true) | s1_14_fifth_stack_caller O1 -> s1_14_fifth_stack_callee O2 | C5 / s1_14_fifth_stack_caller / `callsite(psm-function-sha256-v1-99d03bef8df250dbea8f580a33adfe10f2c9d62b8b4bc6f6e8f6d3c56b30df0b,op=4) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C4 | 0 | yes | F2 | O85 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F4 | O97 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | yes | F5 | O19 | - | - | No typed atoms | - | - | - | - |
| C7 | 0 | yes | F5 | O61 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C16 | C1 | s1_14_hidden_sret_callee / F1 | `true` |
| C16 | C6 | s1_14_hidden_sret_and_receiver_caller / F5 | `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (true)` |
| C17 | C3 | s1_14_fifth_stack_callee / F7 | `true` |
| C17 | C5 | s1_14_fifth_stack_caller / F4 | `callsite(psm-function-sha256-v1-99d03bef8df250dbea8f580a33adfe10f2c9d62b8b4bc6f6e8f6d3c56b30df0b,op=4) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O6["F0 / V4"]
  O7["F0 / V5"]
  O15["F1 / V1"]
  O16["F1 / V2"]
  O17["F1 / V3"]
  O18["F1 / V4"]
  O19["F1 / V5"]
  O20["F1 / V6"]
  O21["F1 / V7"]
  O23["F1 / V9"]
  O24["F1 / V10"]
  O29["F2 / V1"]
  O30["F2 / V2"]
  O36["F3 / V1"]
  O37["F3 / V2"]
  O45["F4 / V1"]
  O46["F4 / V2"]
  O47["F4 / V3"]
  O48["F4 / V4"]
  O49["F4 / V5"]
  O61["F5 / V1"]
  O62["F5 / V2"]
  O63["F5 / V3"]
  O64["F5 / V4"]
  O65["F5 / V5"]
  O66["F5 / V6"]
  O67["F5 / V7"]
  O68["F5 / V8"]
  O69["F5 / V9"]
  O70["F5 / V10"]
  O71["F5 / V11"]
  O80["F6 / V1"]
  O81["F6 / V2"]
  O82["F6 / V3"]
  O83["F6 / V4"]
  O84["F6 / V5"]
  O85["F6 / V6"]
  O86["F6 / V7"]
  O87["F6 / V8"]
  O88["F6 / V9"]
  O89["F6 / V10"]
  O96["F7 / V1"]
  O97["F7 / V2"]
  O98["F7 / V3"]
  O99["F7 / V4"]
  O100["F7 / V5"]
  O101["F7 / V6"]
  O102["F7 / V7"]
  O103["F7 / V8"]
  O5 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O19 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O15
  O23 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O16
  O48 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O42| O46
  O97 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O94| O98
  O47 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O40| O45
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O7 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O4
  O3 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O4
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O15
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O15
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O16
  O24 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O16
  O21 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O17
  O16 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O17
  O19 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O13| O18
  O30 -->|exact bits / exact identity / 0..128 to 0..128 / c- / boundary O26| O29
  O37 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O33| O36
  O48 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O41| O46
  O49 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O41| O46
  O68 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O53| O62
  O69 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O53| O62
  O62 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O54| O63
  O70 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O54| O63
  O71 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O55| O64
  O64 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O56| O65
  O63 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O57| O66
  O61 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O59| O67
  O61 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O59| O67
  O69 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O59| O67
  O85 -->|exact bits / exact identity / 0..128 to 0..128 / c- / boundary O74| O80
  O80 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O75| O81
  O86 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O75| O81
  O80 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O76| O82
  O87 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O76| O82
  O81 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O77| O83
  O88 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O77| O83
  O82 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O78| O84
  O82 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O78| O84
  O89 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O78| O84
  O100 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O91| O96
  O101 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O91| O96
  O102 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O92| O97
  O96 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O92| O97
  O97 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O93| O98
  O103 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O93| O98
  O102 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O94| O99
  O98 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O94| O99
  O29 -.->|call argument / call argument transfer / 0..128 to 0..128 / c4 / boundary O27| O85
  O29 -.->|exact bits / call argument transfer / 0..128 to 0..128 / c4 / boundary O27| O85
  O45 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5 / boundary O43| O97
  O45 -->|exact bits / call argument transfer / 0..64 to 0..64 / c5 / boundary O43| O97
  O66 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6 / boundary O58| O19
  O66 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6 / boundary O58| O19
  O68 -.->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c6 / boundary O58| O62
  O62 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c6 / boundary O58| O63
  O65 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6 / boundary O58| O23
  O65 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6 / boundary O58| O23
  O62 -.->|call return / call return transfer / 0..64 to 0..64 / c7 / boundary O58| O61
  O62 -.->|exact bits / call return transfer / 0..64 to 0..64 / c7 / boundary O58| O61
  O47 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O40| O45
  O19 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O13| O18
  O71 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O55| O64
  O64 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O56| O65
  O63 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O57| O66
  O45 -.->|same object / call argument transfer / 0..64 to 0..64 / c5 / boundary O43| O97
  O66 -.->|same object / call argument transfer / 0..64 to 0..64 / c6 / boundary O58| O19
  O65 -.->|same object / call argument transfer / 0..64 to 0..64 / c6 / boundary O58| O23
  O5 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O19 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O15
  O23 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O16
  O48 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O42| O46
  O97 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O94| O98
  O62 -.->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c6 / boundary O58| O68
  O62 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c6 / boundary O58| O63
  O5 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O19 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O15
  O23 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O16
  O48 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O41| O46
  O68 -.->|address expression / delta -64 bytes / address calculation / unspecified to unspecified / c6 / boundary O53| O62
  O62 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c6 / boundary O54| O63
  O100 -->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c14 / boundary O91| O96
  O97 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O93| O98
  O5 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O19 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O15
  O23 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O16
  O48 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O41| O46
  O62 -.->|subobject / delta +64 bytes / address calculation / unspecified to unspecified / c6 / boundary O53| O68
  O62 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c6 / boundary O54| O63
  O100 -->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c14 / boundary O91| O96
  O97 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O93| O98
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O15 | unspecified | 1 | `true` | must | 10 |
| address expression / delta +32 bytes | address calculation | O23 | unspecified | O16 | unspecified | 1 | `true` | must | 12 |
| address expression / delta +32 bytes | address calculation | O48 | unspecified | O46 | unspecified | 2 | `true` | must | 42 |
| address expression / delta +16 bytes | address calculation | O97 | unspecified | O98 | unspecified | 3 | `true` | must | 94 |
| exact bits | exact identity | O47 | [0,64) | O45 | [0,64) | - | `true` | must | 40 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O6 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O7 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O3 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O19 | unspecified | O15 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O20 | unspecified | O15 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O23 | unspecified | O16 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O24 | unspecified | O16 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O21 | unspecified | O17 | unspecified | - | `true` | may | 12 |
| computed dependency | memory load | O16 | unspecified | O17 | unspecified | - | `true` | may | 12 |
| exact bits | exact identity | O19 | [0,64) | O18 | [0,64) | - | `true` | must | 13 |
| exact bits | exact identity | O30 | [0,128) | O29 | [0,128) | - | `true` | must | 26 |
| exact bits | exact identity | O37 | [0,64) | O36 | [0,64) | - | `true` | must | 33 |
| computed dependency | address calculation | O48 | unspecified | O46 | unspecified | - | `true` | may | 41 |
| computed dependency | address calculation | O49 | unspecified | O46 | unspecified | - | `true` | may | 41 |
| computed dependency | address calculation | O68 | unspecified | O62 | unspecified | - | `true` | may | 53 |
| computed dependency | address calculation | O69 | unspecified | O62 | unspecified | - | `true` | may | 53 |
| computed dependency | address calculation | O62 | unspecified | O63 | unspecified | - | `true` | may | 54 |
| computed dependency | address calculation | O70 | unspecified | O63 | unspecified | - | `true` | may | 54 |
| exact bits | exact identity | O71 | [0,64) | O64 | [0,64) | - | `true` | must | 55 |
| exact bits | exact identity | O64 | [0,64) | O65 | [0,64) | - | `true` | must | 56 |
| exact bits | exact identity | O63 | [0,64) | O66 | [0,64) | - | `true` | must | 57 |
| computed dependency | computed | O61 | unspecified | O67 | unspecified | - | `true` | may | 59 |
| semantic quantity | computed | O61 | unspecified | O67 | unspecified | - | `true` | hypothesis | 59 |
| computed dependency | computed | O69 | unspecified | O67 | unspecified | - | `true` | may | 59 |
| exact bits | exact identity | O85 | [0,128) | O80 | [0,128) | - | `true` | must | 74 |
| computed dependency | extraction | O80 | unspecified | O81 | unspecified | - | `true` | may | 75 |
| computed dependency | extraction | O86 | unspecified | O81 | unspecified | - | `true` | may | 75 |
| computed dependency | extraction | O80 | unspecified | O82 | unspecified | - | `true` | may | 76 |
| computed dependency | extraction | O87 | unspecified | O82 | unspecified | - | `true` | may | 76 |
| computed dependency | computed | O81 | unspecified | O83 | unspecified | - | `true` | may | 77 |
| computed dependency | computed | O88 | unspecified | O83 | unspecified | - | `true` | may | 77 |
| computed dependency | computed | O82 | unspecified | O84 | unspecified | - | `true` | may | 78 |
| semantic quantity | computed | O82 | unspecified | O84 | unspecified | - | `true` | hypothesis | 78 |
| computed dependency | computed | O89 | unspecified | O84 | unspecified | - | `true` | may | 78 |
| computed dependency | address calculation | O100 | unspecified | O96 | unspecified | - | `true` | may | 91 |
| computed dependency | address calculation | O101 | unspecified | O96 | unspecified | - | `true` | may | 91 |
| computed dependency | address calculation | O102 | unspecified | O97 | unspecified | - | `true` | may | 92 |
| computed dependency | address calculation | O96 | unspecified | O97 | unspecified | - | `true` | may | 92 |
| computed dependency | address calculation | O97 | unspecified | O98 | unspecified | - | `true` | may | 93 |
| computed dependency | address calculation | O103 | unspecified | O98 | unspecified | - | `true` | may | 93 |
| computed dependency | memory load | O102 | unspecified | O99 | unspecified | - | `true` | may | 94 |
| computed dependency | memory load | O98 | unspecified | O99 | unspecified | - | `true` | may | 94 |
| call argument | call argument transfer | O29 | [0,128) | O85 | [0,128) | 4 | `true` | may | 27 |
| exact bits | call argument transfer | O29 | [0,128) | O85 | [0,128) | 4 | `true` | may | 27 |
| call argument | call argument transfer | O45 | [0,64) | O97 | [0,64) | 5 | `true` | must | 43 |
| exact bits | call argument transfer | O45 | [0,64) | O97 | [0,64) | 5 | `true` | must | 43 |
| call argument | call argument transfer | O66 | [0,64) | O19 | [0,64) | 6 | `true` | may | 58 |
| exact bits | call argument transfer | O66 | [0,64) | O19 | [0,64) | 6 | `true` | may | 58 |
| address expression / delta -64 bytes | address calculation | O68 | unspecified | O62 | unspecified | 6 | `true` | may | 58 |
| address expression / delta +32 bytes | address calculation | O62 | unspecified | O63 | unspecified | 6 | `true` | may | 58 |
| call argument | call argument transfer | O65 | [0,64) | O23 | [0,64) | 6 | `true` | may | 58 |
| exact bits | call argument transfer | O65 | [0,64) | O23 | [0,64) | 6 | `true` | may | 58 |
| call return | call return transfer | O62 | [0,64) | O61 | [0,64) | 7 | `target(s1_14_hidden_sret_callee@ram:10822912) && true` | may | 58 |
| exact bits | call return transfer | O62 | [0,64) | O61 | [0,64) | 7 | `target(s1_14_hidden_sret_callee@ram:10822912) && true` | may | 58 |
| same object | exact identity | O47 | [0,64) | O45 | [0,64) | - | `true` | must | 40 |
| same object | exact identity | O19 | [0,64) | O18 | [0,64) | - | `true` | must | 13 |
| same object | exact identity | O71 | [0,64) | O64 | [0,64) | - | `true` | must | 55 |
| same object | exact identity | O64 | [0,64) | O65 | [0,64) | - | `true` | must | 56 |
| same object | exact identity | O63 | [0,64) | O66 | [0,64) | - | `true` | must | 57 |
| same object | call argument transfer | O45 | [0,64) | O97 | [0,64) | 5 | `true` | must | 43 |
| same object | call argument transfer | O66 | [0,64) | O19 | [0,64) | 6 | `true` | may | 58 |
| same object | call argument transfer | O65 | [0,64) | O23 | [0,64) | 6 | `true` | may | 58 |
| subobject / delta +16 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O15 | unspecified | 1 | `true` | must | 10 |
| subobject / delta +32 bytes | address calculation | O23 | unspecified | O16 | unspecified | 1 | `true` | must | 12 |
| subobject / delta +32 bytes | address calculation | O48 | unspecified | O46 | unspecified | 2 | `true` | must | 42 |
| subobject / delta +16 bytes | address calculation | O97 | unspecified | O98 | unspecified | 3 | `true` | must | 94 |
| subobject / delta +64 bytes | address calculation | O62 | unspecified | O68 | unspecified | 6 | `true` | may | 58 |
| subobject / delta +32 bytes | address calculation | O62 | unspecified | O63 | unspecified | 6 | `true` | may | 58 |
| address expression / delta +16 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O15 | unspecified | 1 | `true` | must | 9 |
| address expression / delta +32 bytes | address calculation | O23 | unspecified | O16 | unspecified | 1 | `true` | must | 11 |
| address expression / delta +32 bytes | address calculation | O48 | unspecified | O46 | unspecified | 2 | `true` | must | 41 |
| address expression / delta -64 bytes | address calculation | O68 | unspecified | O62 | unspecified | 6 | `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (true)` | may | 53 |
| address expression / delta +32 bytes | address calculation | O62 | unspecified | O63 | unspecified | 6 | `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (true)` | may | 54 |
| address expression / delta +40 bytes | address calculation | O100 | unspecified | O96 | unspecified | 14 | `true` | must | 91 |
| address expression / delta +16 bytes | address calculation | O97 | unspecified | O98 | unspecified | 3 | `true` | must | 93 |
| subobject / delta +16 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O15 | unspecified | 1 | `true` | must | 9 |
| subobject / delta +32 bytes | address calculation | O23 | unspecified | O16 | unspecified | 1 | `true` | must | 11 |
| subobject / delta +32 bytes | address calculation | O48 | unspecified | O46 | unspecified | 2 | `true` | must | 41 |
| subobject / delta +64 bytes | address calculation | O62 | unspecified | O68 | unspecified | 6 | `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (true)` | may | 53 |
| subobject / delta +32 bytes | address calculation | O62 | unspecified | O63 | unspecified | 6 | `callsite(psm-function-sha256-v1-c938f7e0eb4cad46d1b8b84fb185674f4dc4402df3166dc0e002625e35bf8a3b,op=6) && (true)` | may | 54 |
| subobject / delta +40 bytes | address calculation | O100 | unspecified | O96 | unspecified | 14 | `true` | must | 91 |
| subobject / delta +16 bytes | address calculation | O97 | unspecified | O98 | unspecified | 3 | `true` | must | 93 |

## Independent machine oracle

### MUST

- The declared vector-class XMM0 port carries an exact 128-bit call-argument relation and vector-use evidence.
- The caller outgoing STORE at entry-SP+0x20 binds to the callee fifth-argument LOAD at entry-SP+0x28.
- The hidden result pointer in RCX and explicit receiver in RDX remain separate exact call inputs and field owners.
- The standard ABI profile does not turn a demanded R12 read into a formal argument.

### MAY

- The XMM argument's low 32 bits are used as floating-point and bits [32,64) as integer; the full input still has vector-class ABI evidence.

### MUST NOT

- Every 16-byte XMM-looking value is a vector argument without a matching direct vector-class profile slot.
- RCX is always `this` when a method also has a hidden result buffer.
- A preserved or scratch register becomes a formal parameter merely because the callee reads it.

## Unresolved frontiers

- **local_store_not_proven_reaching** at `s1_14_hidden_sret_callee/O4` / G2 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
