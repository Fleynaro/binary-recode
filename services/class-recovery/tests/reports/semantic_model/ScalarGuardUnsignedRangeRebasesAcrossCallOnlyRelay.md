# ScalarGuardUnsignedRangeRebasesAcrossCallOnlyRelay

The reader uses the unsigned selector range [0,7) to qualify a field load. A caller with selector < 6 passes selector + 1 through a call-only relay, so its range proves the leaf guard without modular wrap. A weaker selector < 7 caller passing selector + 2 and a near-UINT32_MAX caller passing selector + 1 remain unresolved. Only the proven route receives a MAY field type relation, with both call hops and the INT_ADD retained as provenance.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `scalar-guard-unsigned-range-rebase-v1` |
| Model identity | `psm-model-sha256-v24-fbf6759979ac96433d4de096ac19d191c592b98b33ab5c165427ba1a6d7f7ffc` |
| Rule set | `program-semantic-model.rules.v47` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 5 / 52 / 70 |
| Symbolic implicit-entry ports | 2 |
| Memory accesses / transparent queries | 8 / 3 |
| Current memory-state facts | 0 |
| Call input / return queries | 8 / 0 |
| Relations / fields / type uses / frontiers | 139 / 16 / 148 / 4 |
| Source instructions / exact encodings / observed bytes | 25 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `range_wrapping_affine_caller` | 0 / 6 | 0 B | partial | `unavailable` | 0 |
| `range_weak_affine_caller` | 0 / 6 | 0 B | partial | `unavailable` | 0 |
| `range_guard_relay` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `range_bounded_affine_caller` | 0 / 6 | 0 B | partial | `unavailable` | 0 |
| `range_guard_reader` | 0 / 5 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `range_wrapping_affine_caller` at `ram:0x848500` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `range_weak_affine_caller` at `ram:0x848400` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `range_guard_relay` at `ram:0x848200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `range_bounded_affine_caller` at `ram:0x848300` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `range_guard_reader` at `ram:0x848100` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function range_guard_reader

Entry: `ram:0x848100`; graph revision: 1; operations: 11; values: 16.

### Independent source-model oracle

```c
struct RangeRecord { unsigned long long id; unsigned int tag; unsigned int reserved_0c; unsigned int reserved_10; unsigned int range_value_14; };
unsigned int range_reader(RangeRecord *p, unsigned int selector) {
    if (p->tag == 1 && selector < 7) return p->range_value_14;
    return 0;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x848100 | 0 | INT_ADD | unique:0x848200:8 | register:0x8:8, const:0x8:8 |
| ram:0x848100 | 1 | LOAD | unique:0x848208:4 | const:0x1:8, unique:0x848200:8 |
| ram:0x848100 | 2 | INT_EQUAL | unique:0x848210:1 | unique:0x848208:4, const:0x1:4 |
| ram:0x848100 | 3 | CBRANCH | - | const:0x848102:8, unique:0x848210:1 |
| ram:0x848101 | 0 | RETURN | - | const:0x0:4 |
| ram:0x848102 | 0 | INT_LESS | unique:0x848218:1 | register:0x10:4, const:0x7:4 |
| ram:0x848102 | 1 | CBRANCH | - | const:0x848104:8, unique:0x848218:1 |
| ram:0x848103 | 0 | RETURN | - | const:0x0:4 |
| ram:0x848104 | 0 | INT_ADD | unique:0x848220:8 | register:0x8:8, const:0x14:8 |
| ram:0x848104 | 1 | LOAD | unique:0x848228:4 | const:0x1:8, unique:0x848220:8 |
| ram:0x848104 | 2 | RETURN | - | unique:0x848228:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  B_F0_5["block 5"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_3
  B_F0_1 -->|e3 / guarded| B_F0_2
  B_F0_3 -->|e4 / guarded| B_F0_5
  B_F0_3 -->|e5 / guarded| B_F0_4
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:8684040:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8684040:4] != const:1:4` | no |
| 4 | 3 | 5 | `register:16:4 <u const:7:4` | no |
| 5 | 3 | 4 | `register:16:4 >=u const:7:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 10 | 4 bytes | read | 20 | no |

## Function range_guard_relay

Entry: `ram:0x848200`; graph revision: 2; operations: 2; values: 2.

### Independent source-model oracle

```c
unsigned int range_reader(RangeRecord *, unsigned int);
unsigned int range_relay(RangeRecord *p, unsigned int selector) {
    return range_reader(p, selector);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x848200 | 0 | CALL | - | const:0x848100:8 |
| ram:0x848201 | 0 | RETURN | - | const:0x0:4 |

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

## Function range_bounded_affine_caller

Entry: `ram:0x848300`; graph revision: 3; operations: 13; values: 17.

### Independent source-model oracle

```c
void bounded_range_caller(RangeRecord *p, unsigned int selector) {
    if (p->tag == 1 && selector < 6) {
        p->range_value_14 = selector;
        range_relay(p, selector + 1);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x848300 | 0 | INT_ADD | unique:0x848400:8 | register:0x8:8, const:0x8:8 |
| ram:0x848300 | 1 | LOAD | unique:0x848408:4 | const:0x1:8, unique:0x848400:8 |
| ram:0x848300 | 2 | INT_EQUAL | unique:0x848410:1 | unique:0x848408:4, const:0x1:4 |
| ram:0x848300 | 3 | CBRANCH | - | const:0x848302:8, unique:0x848410:1 |
| ram:0x848301 | 0 | RETURN | - | const:0x0:4 |
| ram:0x848302 | 0 | INT_LESS | unique:0x848418:1 | register:0x10:4, const:0x6:4 |
| ram:0x848302 | 1 | CBRANCH | - | const:0x848304:8, unique:0x848418:1 |
| ram:0x848303 | 0 | RETURN | - | const:0x0:4 |
| ram:0x848304 | 0 | INT_ADD | unique:0x848420:8 | register:0x8:8, const:0x14:8 |
| ram:0x848304 | 1 | STORE | - | const:0x1:8, unique:0x848420:8, register:0x10:4 |
| ram:0x848304 | 2 | INT_ADD | register:0x10:4 | register:0x10:4, const:0x1:4 |
| ram:0x848304 | 3 | CALL | - | const:0x848200:8 |
| ram:0x848305 | 0 | RETURN | - | const:0x0:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  B_F2_2["block 2"]
  B_F2_3["block 3"]
  B_F2_4["block 4"]
  B_F2_5["block 5"]
  B_F2_6["block 6"]
  ENTRY_F2 -->|entry e1| B_F2_1
  B_F2_1 -->|e2 / guarded| B_F2_3
  B_F2_1 -->|e3 / guarded| B_F2_2
  B_F2_3 -->|e4 / guarded| B_F2_5
  B_F2_3 -->|e5 / guarded| B_F2_4
  B_F2_5 -->|e6 / unconditional| B_F2_6
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:8684552:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8684552:4] != const:1:4` | no |
| 4 | 3 | 5 | `register:16:4 <u const:6:4` | no |
| 5 | 3 | 4 | `register:16:4 >=u const:6:4` | no |
| 6 | 5 | 6 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 10 | 4 bytes | write | 20 | no |

## Function range_weak_affine_caller

Entry: `ram:0x848400`; graph revision: 4; operations: 13; values: 18.

### Independent source-model oracle

```c
void weak_bound_range_caller(RangeRecord *p, unsigned int selector) {
    if (p->tag == 1 && selector < 7) {
        p->range_value_14 = selector;
        range_relay(p, selector + 2);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x848400 | 0 | INT_ADD | unique:0x848500:8 | register:0x8:8, const:0x8:8 |
| ram:0x848400 | 1 | LOAD | unique:0x848508:4 | const:0x1:8, unique:0x848500:8 |
| ram:0x848400 | 2 | INT_EQUAL | unique:0x848510:1 | unique:0x848508:4, const:0x1:4 |
| ram:0x848400 | 3 | CBRANCH | - | const:0x848402:8, unique:0x848510:1 |
| ram:0x848401 | 0 | RETURN | - | const:0x0:4 |
| ram:0x848402 | 0 | INT_LESS | unique:0x848518:1 | register:0x10:4, const:0x7:4 |
| ram:0x848402 | 1 | CBRANCH | - | const:0x848404:8, unique:0x848518:1 |
| ram:0x848403 | 0 | RETURN | - | const:0x0:4 |
| ram:0x848404 | 0 | INT_ADD | unique:0x848520:8 | register:0x8:8, const:0x14:8 |
| ram:0x848404 | 1 | STORE | - | const:0x1:8, unique:0x848520:8, register:0x10:4 |
| ram:0x848404 | 2 | INT_ADD | register:0x10:4 | register:0x10:4, const:0x2:4 |
| ram:0x848404 | 3 | CALL | - | const:0x848200:8 |
| ram:0x848405 | 0 | RETURN | - | const:0x0:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F3([function entry])
  B_F3_1["block 1"]
  B_F3_2["block 2"]
  B_F3_3["block 3"]
  B_F3_4["block 4"]
  B_F3_5["block 5"]
  B_F3_6["block 6"]
  ENTRY_F3 -->|entry e1| B_F3_1
  B_F3_1 -->|e2 / guarded| B_F3_3
  B_F3_1 -->|e3 / guarded| B_F3_2
  B_F3_3 -->|e4 / guarded| B_F3_5
  B_F3_3 -->|e5 / guarded| B_F3_4
  B_F3_5 -->|e6 / unconditional| B_F3_6
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:8684808:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8684808:4] != const:1:4` | no |
| 4 | 3 | 5 | `register:16:4 <u const:7:4` | no |
| 5 | 3 | 4 | `register:16:4 >=u const:7:4` | no |
| 6 | 5 | 6 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 10 | 4 bytes | write | 20 | no |

## Function range_wrapping_affine_caller

Entry: `ram:0x848500`; graph revision: 5; operations: 13; values: 17.

### Independent source-model oracle

```c
void wrapping_range_caller(RangeRecord *p, unsigned int selector) {
    if (p->tag == 1 && selector > 0xfffffffdu) {
        p->range_value_14 = selector;
        range_relay(p, selector + 1);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x848500 | 0 | INT_ADD | unique:0x848600:8 | register:0x8:8, const:0x8:8 |
| ram:0x848500 | 1 | LOAD | unique:0x848608:4 | const:0x1:8, unique:0x848600:8 |
| ram:0x848500 | 2 | INT_EQUAL | unique:0x848610:1 | unique:0x848608:4, const:0x1:4 |
| ram:0x848500 | 3 | CBRANCH | - | const:0x848502:8, unique:0x848610:1 |
| ram:0x848501 | 0 | RETURN | - | const:0x0:4 |
| ram:0x848502 | 0 | INT_LESS | unique:0x848618:1 | const:0xfffffffd:4, register:0x10:4 |
| ram:0x848502 | 1 | CBRANCH | - | const:0x848504:8, unique:0x848618:1 |
| ram:0x848503 | 0 | RETURN | - | const:0x0:4 |
| ram:0x848504 | 0 | INT_ADD | unique:0x848620:8 | register:0x8:8, const:0x14:8 |
| ram:0x848504 | 1 | STORE | - | const:0x1:8, unique:0x848620:8, register:0x10:4 |
| ram:0x848504 | 2 | INT_ADD | register:0x10:4 | register:0x10:4, const:0x1:4 |
| ram:0x848504 | 3 | CALL | - | const:0x848200:8 |
| ram:0x848505 | 0 | RETURN | - | const:0x0:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F4([function entry])
  B_F4_1["block 1"]
  B_F4_2["block 2"]
  B_F4_3["block 3"]
  B_F4_4["block 4"]
  B_F4_5["block 5"]
  B_F4_6["block 6"]
  ENTRY_F4 -->|entry e1| B_F4_1
  B_F4_1 -->|e2 / guarded| B_F4_3
  B_F4_1 -->|e3 / guarded| B_F4_2
  B_F4_3 -->|e4 / guarded| B_F4_5
  B_F4_3 -->|e5 / guarded| B_F4_4
  B_F4_5 -->|e6 / unconditional| B_F4_6
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:8685064:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8685064:4] != const:1:4` | no |
| 4 | 3 | 5 | `const:4294967293:4 <u register:16:4` | no |
| 5 | 3 | 4 | `const:4294967293:4 >=u register:16:4` | no |
| 6 | 5 | 6 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 10 | 4 bytes | write | 20 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O18, O26 | `integer.constant.quantity_update.v1` |
| 1 | O48, O55 | `integer.constant.quantity_update.v1` |
| 2 | O83, O90 | `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G0 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(value:v2[unique:8685064:4] == const:1:4 && const:4294967293:4 <u register:16:4)` | may | prior row #8 / original machine field #6 / source guard context C6 `true` via call O12 / actual O7 / delta 0 |
| G0 | 20 | 4 bytes | whole access |  | read | unknown (no typed use) | `(value:v2[unique:8685064:4] == const:1:4 && const:4294967293:4 <u register:16:4)` | may | prior row #9 / original machine field #7 / source guard context C38 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` via call O12 / actual O7 / delta 0 |
| G0 | 20 | 4 bytes | whole access |  | write | integer (32 bits, must) | `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(value:v2[unique:8684808:4] == const:1:4 && register:16:4 <u const:7:4)` | may | prior row #8 / original machine field #6 / source guard context C6 `true` via call O12 / actual O7 / delta 0 |
| G1 | 20 | 4 bytes | whole access |  | read | unknown (no typed use) | `(value:v2[unique:8684808:4] == const:1:4 && register:16:4 <u const:7:4)` | may | prior row #9 / original machine field #7 / source guard context C38 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` via call O12 / actual O7 / delta 0 |
| G1 | 20 | 4 bytes | whole access |  | write | integer (32 bits, must) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | must | machine observation |
| G2 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G2 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(value:v2[unique:8684552:4] == const:1:4 && register:16:4 <u const:6:4)` | may | prior row #8 / original machine field #6 / source guard context C6 `true` via call O12 / actual O7 / delta 0 |
| G2 | 20 | 4 bytes | whole access |  | read | unknown (no typed use) | `(value:v2[unique:8684552:4] == const:1:4 && register:16:4 <u const:6:4)` | may | prior row #9 / original machine field #7 / source guard context C38 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` via call O12 / actual O7 / delta 0 |
| G2 | 20 | 4 bytes | whole access |  | write | integer (32 bits, must) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | must | machine observation |
| G3 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G3 | 20 | 4 bytes | whole access |  | read | unknown (no typed use) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | must | machine observation |
| G12 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | may | prior row #6 / original machine field #6 / source guard context C6 `true` via call O1 / actual O9223372036854775930 / delta 0 |
| G12 | 20 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #7 / original machine field #7 / source guard context C38 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` via call O1 / actual O9223372036854775930 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G1, G2 | 2 | yes | +0x8/4B / R / integer<br>+0x14/4B / RW / integer | F0, F1, F2, F3, F4, F5, F10, F11, F12, F13, F14, F15 |
| S1 | G3, G12 | 2 | yes | +0x8/4B / R / integer<br>+0x14/4B / R | F6, F7, F8, F9 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |
| G5 | unknown origin | - | - | unknown |
| G6 | unknown origin | - | - | unknown |
| G7 | unknown origin | - | - | unknown |
| G8 | unknown origin | - | - | unknown |
| G9 | unknown origin | - | - | unknown |
| G10 | unknown origin | - | - | unknown |
| G11 | unknown origin | - | - | unknown |
| G12 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|
| `O19 (range_wrapping_affine_caller / V7)` | data pointer | 64 bits | lower alternative | none | must | C0 / `true` | `O1 (range_wrapping_affine_caller / op2)` |
| `O19 (range_wrapping_affine_caller / V7)` | data pointer | 64 bits | upper requirement | none | must | C0 / `true` | `O1 (range_wrapping_affine_caller / op2)` |
| `O13 (range_wrapping_affine_caller / V1)` | data pointer | 64 bits | lower alternative | none | must | C0 / `true` | `O1 (range_wrapping_affine_caller / op2)` |
| `O13 (range_wrapping_affine_caller / V1)` | data pointer | 64 bits | upper requirement | none | must | C0 / `true` | `O1 (range_wrapping_affine_caller / op2)` |
| `O19 (range_wrapping_affine_caller / V7)` | data pointer | 64 bits | lower alternative | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | `O9 (range_wrapping_affine_caller / op10)` |
| `O19 (range_wrapping_affine_caller / V7)` | data pointer | 64 bits | upper requirement | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | `O9 (range_wrapping_affine_caller / op10)` |
| `O17 (range_wrapping_affine_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | `O9 (range_wrapping_affine_caller / op10)` |
| `O17 (range_wrapping_affine_caller / V5)` | data pointer | 64 bits | upper requirement | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | `O9 (range_wrapping_affine_caller / op10)` |
| `O49 (range_weak_affine_caller / V7)` | data pointer | 64 bits | lower alternative | none | must | C2 / `true` | `O31 (range_weak_affine_caller / op2)` |
| `O49 (range_weak_affine_caller / V7)` | data pointer | 64 bits | upper requirement | none | must | C2 / `true` | `O31 (range_weak_affine_caller / op2)` |
| `O43 (range_weak_affine_caller / V1)` | data pointer | 64 bits | lower alternative | none | must | C2 / `true` | `O31 (range_weak_affine_caller / op2)` |
| `O43 (range_weak_affine_caller / V1)` | data pointer | 64 bits | upper requirement | none | must | C2 / `true` | `O31 (range_weak_affine_caller / op2)` |
| `O49 (range_weak_affine_caller / V7)` | data pointer | 64 bits | lower alternative | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O39 (range_weak_affine_caller / op10)` |
| `O49 (range_weak_affine_caller / V7)` | data pointer | 64 bits | upper requirement | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O39 (range_weak_affine_caller / op10)` |
| `O47 (range_weak_affine_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O39 (range_weak_affine_caller / op10)` |
| `O47 (range_weak_affine_caller / V5)` | data pointer | 64 bits | upper requirement | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O39 (range_weak_affine_caller / op10)` |
| `O84 (range_bounded_affine_caller / V7)` | data pointer | 64 bits | lower alternative | none | must | C4 / `true` | `O66 (range_bounded_affine_caller / op2)` |
| `O84 (range_bounded_affine_caller / V7)` | data pointer | 64 bits | upper requirement | none | must | C4 / `true` | `O66 (range_bounded_affine_caller / op2)` |
| `O78 (range_bounded_affine_caller / V1)` | data pointer | 64 bits | lower alternative | none | must | C4 / `true` | `O66 (range_bounded_affine_caller / op2)` |
| `O78 (range_bounded_affine_caller / V1)` | data pointer | 64 bits | upper requirement | none | must | C4 / `true` | `O66 (range_bounded_affine_caller / op2)` |
| `O84 (range_bounded_affine_caller / V7)` | data pointer | 64 bits | lower alternative | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | `O74 (range_bounded_affine_caller / op10)` |
| `O84 (range_bounded_affine_caller / V7)` | data pointer | 64 bits | upper requirement | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | `O74 (range_bounded_affine_caller / op10)` |
| `O82 (range_bounded_affine_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | `O74 (range_bounded_affine_caller / op10)` |
| `O82 (range_bounded_affine_caller / V5)` | data pointer | 64 bits | upper requirement | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | `O74 (range_bounded_affine_caller / op10)` |
| `O112 (range_guard_reader / V7)` | data pointer | 64 bits | lower alternative | none | must | C6 / `true` | `O96 (range_guard_reader / op2)` |
| `O112 (range_guard_reader / V7)` | data pointer | 64 bits | upper requirement | none | must | C6 / `true` | `O96 (range_guard_reader / op2)` |
| `O106 (range_guard_reader / V1)` | data pointer | 64 bits | lower alternative | none | must | C6 / `true` | `O96 (range_guard_reader / op2)` |
| `O106 (range_guard_reader / V1)` | data pointer | 64 bits | upper requirement | none | must | C6 / `true` | `O96 (range_guard_reader / op2)` |
| `O112 (range_guard_reader / V7)` | data pointer | 64 bits | lower alternative | none | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O104 (range_guard_reader / op10)` |
| `O112 (range_guard_reader / V7)` | data pointer | 64 bits | upper requirement | none | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O104 (range_guard_reader / op10)` |
| `O110 (range_guard_reader / V5)` | data pointer | 64 bits | lower alternative | none | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O104 (range_guard_reader / op10)` |
| `O110 (range_guard_reader / V5)` | data pointer | 64 bits | upper requirement | none | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O104 (range_guard_reader / op10)` |
| `O15 (range_wrapping_affine_caller / V3)` | boolean | 8 bits | lower alternative | none | must | - | `O2 (range_wrapping_affine_caller / op3)` |
| `O14 (range_wrapping_affine_caller / V2)` | integer | 32 bits | upper requirement | none | must | - | `O2 (range_wrapping_affine_caller / op3)` |
| `O15 (range_wrapping_affine_caller / V3)` | boolean | 8 bits | upper requirement | none | must | - | `O3 (range_wrapping_affine_caller / op4)` |
| `O16 (range_wrapping_affine_caller / V4)` | boolean | 8 bits | lower alternative | none | must | - | `O5 (range_wrapping_affine_caller / op6)` |
| `O26 (range_wrapping_affine_caller / V14)` | integer | 32 bits | upper requirement | none | must | - | `O5 (range_wrapping_affine_caller / op6)` |
| `O16 (range_wrapping_affine_caller / V4)` | boolean | 8 bits | upper requirement | none | must | - | `O6 (range_wrapping_affine_caller / op7)` |
| `O18 (range_wrapping_affine_caller / V6)` | integer | 32 bits | lower alternative | none | must | - | `O10 (range_wrapping_affine_caller / op11)` |
| `O26 (range_wrapping_affine_caller / V14)` | integer | 32 bits | upper requirement | none | must | - | `O10 (range_wrapping_affine_caller / op11)` |
| `O45 (range_weak_affine_caller / V3)` | boolean | 8 bits | lower alternative | none | must | - | `O32 (range_weak_affine_caller / op3)` |
| `O44 (range_weak_affine_caller / V2)` | integer | 32 bits | upper requirement | none | must | - | `O32 (range_weak_affine_caller / op3)` |
| `O45 (range_weak_affine_caller / V3)` | boolean | 8 bits | upper requirement | none | must | - | `O33 (range_weak_affine_caller / op4)` |
| `O46 (range_weak_affine_caller / V4)` | boolean | 8 bits | lower alternative | none | must | - | `O35 (range_weak_affine_caller / op6)` |
| `O55 (range_weak_affine_caller / V13)` | integer | 32 bits | upper requirement | none | must | - | `O35 (range_weak_affine_caller / op6)` |
| `O46 (range_weak_affine_caller / V4)` | boolean | 8 bits | upper requirement | none | must | - | `O36 (range_weak_affine_caller / op7)` |
| `O48 (range_weak_affine_caller / V6)` | integer | 32 bits | lower alternative | none | must | - | `O40 (range_weak_affine_caller / op11)` |
| `O55 (range_weak_affine_caller / V13)` | integer | 32 bits | upper requirement | none | must | - | `O40 (range_weak_affine_caller / op11)` |
| `O80 (range_bounded_affine_caller / V3)` | boolean | 8 bits | lower alternative | none | must | - | `O67 (range_bounded_affine_caller / op3)` |
| `O79 (range_bounded_affine_caller / V2)` | integer | 32 bits | upper requirement | none | must | - | `O67 (range_bounded_affine_caller / op3)` |
| `O80 (range_bounded_affine_caller / V3)` | boolean | 8 bits | upper requirement | none | must | - | `O68 (range_bounded_affine_caller / op4)` |
| `O81 (range_bounded_affine_caller / V4)` | boolean | 8 bits | lower alternative | none | must | - | `O70 (range_bounded_affine_caller / op6)` |
| `O90 (range_bounded_affine_caller / V13)` | integer | 32 bits | upper requirement | none | must | - | `O70 (range_bounded_affine_caller / op6)` |
| `O81 (range_bounded_affine_caller / V4)` | boolean | 8 bits | upper requirement | none | must | - | `O71 (range_bounded_affine_caller / op7)` |
| `O83 (range_bounded_affine_caller / V6)` | integer | 32 bits | lower alternative | none | must | - | `O75 (range_bounded_affine_caller / op11)` |
| `O90 (range_bounded_affine_caller / V13)` | integer | 32 bits | upper requirement | none | must | - | `O75 (range_bounded_affine_caller / op11)` |
| `O108 (range_guard_reader / V3)` | boolean | 8 bits | lower alternative | none | must | - | `O97 (range_guard_reader / op3)` |
| `O107 (range_guard_reader / V2)` | integer | 32 bits | upper requirement | none | must | - | `O97 (range_guard_reader / op3)` |
| `O108 (range_guard_reader / V3)` | boolean | 8 bits | upper requirement | none | must | - | `O98 (range_guard_reader / op4)` |
| `O109 (range_guard_reader / V4)` | boolean | 8 bits | lower alternative | none | must | - | `O100 (range_guard_reader / op6)` |
| `O118 (range_guard_reader / V13)` | integer | 32 bits | upper requirement | none | must | - | `O100 (range_guard_reader / op6)` |
| `O109 (range_guard_reader / V4)` | boolean | 8 bits | upper requirement | none | must | - | `O101 (range_guard_reader / op7)` |
| `O13 (range_wrapping_affine_caller / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C0 / `true` | `O1 (range_wrapping_affine_caller / op2)` |
| `O17 (range_wrapping_affine_caller / V5)` | data pointer | 64 bits | upper requirement | write pointee | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | `O9 (range_wrapping_affine_caller / op10)` |
| `O29 (range_wrapping_affine_caller / V17)` | code pointer | unspecified | upper requirement | none | must | - | `O11 (range_wrapping_affine_caller / op12)` |
| `O43 (range_weak_affine_caller / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C2 / `true` | `O31 (range_weak_affine_caller / op2)` |
| `O47 (range_weak_affine_caller / V5)` | data pointer | 64 bits | upper requirement | write pointee | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O39 (range_weak_affine_caller / op10)` |
| `O60 (range_weak_affine_caller / V18)` | code pointer | unspecified | upper requirement | none | must | - | `O41 (range_weak_affine_caller / op12)` |
| `O63 (range_guard_relay / V1)` | code pointer | unspecified | upper requirement | none | must | - | `O61 (range_guard_relay / op1)` |
| `O78 (range_bounded_affine_caller / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C4 / `true` | `O66 (range_bounded_affine_caller / op2)` |
| `O82 (range_bounded_affine_caller / V5)` | data pointer | 64 bits | upper requirement | write pointee | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | `O74 (range_bounded_affine_caller / op10)` |
| `O94 (range_bounded_affine_caller / V17)` | code pointer | unspecified | upper requirement | none | must | - | `O76 (range_bounded_affine_caller / op12)` |
| `O106 (range_guard_reader / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C6 / `true` | `O96 (range_guard_reader / op2)` |
| `O110 (range_guard_reader / V5)` | data pointer | 64 bits | upper requirement | read pointee | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O104 (range_guard_reader / op10)` |
| `O122 (range_guard_relay / V9223372036854775930)` | data pointer | 64 bits | lower alternative | none | may | C8 / `callsite(psm-function-sha256-v1-157e10b180c330fff47c5a7abcef1aaa7672ff5822272e72c44113611637b785,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && const:4294967293:4 <u register:16:4))` | `O11 (range_wrapping_affine_caller / op12)` |
| `O122 (range_guard_relay / V9223372036854775930)` | data pointer | 64 bits | lower alternative | none | may | C10 / `callsite(psm-function-sha256-v1-1a134fb20a294bd55ccba3619a60e08bbff7e11bf7a3f034811d2bda64e10070,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:7:4))` | `O41 (range_weak_affine_caller / op12)` |
| `O122 (range_guard_relay / V9223372036854775930)` | data pointer | 64 bits | lower alternative | none | may | C13 / `callsite(psm-function-sha256-v1-a3fad3b788a109409f91253c2e9006d67a7a65d49e4d342c32e07289c480eeac,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:6:4))` | `O76 (range_bounded_affine_caller / op12)` |
| `O122 (range_guard_relay / V9223372036854775930)` | data pointer | 64 bits | upper requirement | none | may | C12 / `callsite(psm-function-sha256-v1-64e2ec4a6f8b1080a58c06f0b56a3704638fa714867abb26b21b6c89c8248bdd,op=1) && (true)` | `O61 (range_guard_relay / op1)` |
| `O19 (range_wrapping_affine_caller / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C0 / `true` | `O1 (range_wrapping_affine_caller / op2)` |
| `O19 (range_wrapping_affine_caller / V7)` | data pointer | 64 bits | upper requirement | write pointee | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | `O9 (range_wrapping_affine_caller / op10)` |
| `O49 (range_weak_affine_caller / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C2 / `true` | `O31 (range_weak_affine_caller / op2)` |
| `O49 (range_weak_affine_caller / V7)` | data pointer | 64 bits | upper requirement | write pointee | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O39 (range_weak_affine_caller / op10)` |
| `O84 (range_bounded_affine_caller / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C4 / `true` | `O66 (range_bounded_affine_caller / op2)` |
| `O84 (range_bounded_affine_caller / V7)` | data pointer | 64 bits | upper requirement | write pointee | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | `O74 (range_bounded_affine_caller / op10)` |
| `O112 (range_guard_reader / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C6 / `true` | `O96 (range_guard_reader / op2)` |
| `O112 (range_guard_reader / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O104 (range_guard_reader / op10)` |
| `O112 (range_guard_reader / V7)` | data pointer | 64 bits | lower alternative | none | may | C12 / `callsite(psm-function-sha256-v1-64e2ec4a6f8b1080a58c06f0b56a3704638fa714867abb26b21b6c89c8248bdd,op=1) && (true)` | `O61 (range_guard_relay / op1)` |
| `O19 (range_wrapping_affine_caller / V7)` | data pointer | 64 bits | upper requirement | none | may | C8 / `callsite(psm-function-sha256-v1-157e10b180c330fff47c5a7abcef1aaa7672ff5822272e72c44113611637b785,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && const:4294967293:4 <u register:16:4))` | `O11 (range_wrapping_affine_caller / op12)` |
| `O49 (range_weak_affine_caller / V7)` | data pointer | 64 bits | upper requirement | none | may | C10 / `callsite(psm-function-sha256-v1-1a134fb20a294bd55ccba3619a60e08bbff7e11bf7a3f034811d2bda64e10070,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:7:4))` | `O41 (range_weak_affine_caller / op12)` |
| `O84 (range_bounded_affine_caller / V7)` | data pointer | 64 bits | upper requirement | none | may | C13 / `callsite(psm-function-sha256-v1-a3fad3b788a109409f91253c2e9006d67a7a65d49e4d342c32e07289c480eeac,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:6:4))` | `O76 (range_bounded_affine_caller / op12)` |
| `O122 (range_guard_relay / V9223372036854775930)` | data pointer | 64 bits | upper requirement | read pointee | may | C12 / `callsite(psm-function-sha256-v1-64e2ec4a6f8b1080a58c06f0b56a3704638fa714867abb26b21b6c89c8248bdd,op=1) && (true)` | `O61 (range_guard_relay / op1)` |
| `O106 (range_guard_reader / V1)` | data pointer | 64 bits | lower alternative | none | may | C6 / `true` | `O96 (range_guard_reader / op2)` |
| `O110 (range_guard_reader / V5)` | data pointer | 64 bits | lower alternative | none | may | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O104 (range_guard_reader / op10)` |
| `O19 (range_wrapping_affine_caller / V7)` | data pointer | 64 bits | upper requirement | read pointee | may | C8 / `callsite(psm-function-sha256-v1-157e10b180c330fff47c5a7abcef1aaa7672ff5822272e72c44113611637b785,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && const:4294967293:4 <u register:16:4))` | `O11 (range_wrapping_affine_caller / op12)` |
| `O49 (range_weak_affine_caller / V7)` | data pointer | 64 bits | upper requirement | read pointee | may | C10 / `callsite(psm-function-sha256-v1-1a134fb20a294bd55ccba3619a60e08bbff7e11bf7a3f034811d2bda64e10070,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:7:4))` | `O41 (range_weak_affine_caller / op12)` |
| `O84 (range_bounded_affine_caller / V7)` | data pointer | 64 bits | upper requirement | read pointee | may | C13 / `callsite(psm-function-sha256-v1-a3fad3b788a109409f91253c2e9006d67a7a65d49e4d342c32e07289c480eeac,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:6:4))` | `O76 (range_bounded_affine_caller / op12)` |
| `O13 (range_wrapping_affine_caller / V1)` | data pointer | 64 bits | lower alternative | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | `O0 (range_wrapping_affine_caller / op1)` |
| `O13 (range_wrapping_affine_caller / V1)` | data pointer | 64 bits | lower alternative | none | may | C8 / `callsite(psm-function-sha256-v1-157e10b180c330fff47c5a7abcef1aaa7672ff5822272e72c44113611637b785,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && const:4294967293:4 <u register:16:4))` | `O0 (range_wrapping_affine_caller / op1)` |
| `O17 (range_wrapping_affine_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C17 / `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | `O8 (range_wrapping_affine_caller / op9)` |
| `O17 (range_wrapping_affine_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C18 / `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | `O8 (range_wrapping_affine_caller / op9)` |
| `O17 (range_wrapping_affine_caller / V5)` | data pointer | 64 bits | lower alternative | none | may | C19 / `(callsite(psm-function-sha256-v1-157e10b180c330fff47c5a7abcef1aaa7672ff5822272e72c44113611637b785,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && const:4294967293:4 <u register:16:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4))` | `O8 (range_wrapping_affine_caller / op9)` |
| `O19 (range_wrapping_affine_caller / V7)` | data pointer | 64 bits | upper requirement | none | must | C17 / `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | `O8 (range_wrapping_affine_caller / op9)` |
| `O19 (range_wrapping_affine_caller / V7)` | data pointer | 64 bits | upper requirement | none | must | C18 / `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | `O8 (range_wrapping_affine_caller / op9)` |
| `O19 (range_wrapping_affine_caller / V7)` | data pointer | 64 bits | upper requirement | none | may | C19 / `(callsite(psm-function-sha256-v1-157e10b180c330fff47c5a7abcef1aaa7672ff5822272e72c44113611637b785,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && const:4294967293:4 <u register:16:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4))` | `O8 (range_wrapping_affine_caller / op9)` |
| `O43 (range_weak_affine_caller / V1)` | data pointer | 64 bits | lower alternative | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O30 (range_weak_affine_caller / op1)` |
| `O43 (range_weak_affine_caller / V1)` | data pointer | 64 bits | lower alternative | none | may | C10 / `callsite(psm-function-sha256-v1-1a134fb20a294bd55ccba3619a60e08bbff7e11bf7a3f034811d2bda64e10070,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:7:4))` | `O30 (range_weak_affine_caller / op1)` |
| `O47 (range_weak_affine_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C22 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O38 (range_weak_affine_caller / op9)` |
| `O47 (range_weak_affine_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C23 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O38 (range_weak_affine_caller / op9)` |
| `O47 (range_weak_affine_caller / V5)` | data pointer | 64 bits | lower alternative | none | may | C24 / `(callsite(psm-function-sha256-v1-1a134fb20a294bd55ccba3619a60e08bbff7e11bf7a3f034811d2bda64e10070,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4))` | `O38 (range_weak_affine_caller / op9)` |
| `O49 (range_weak_affine_caller / V7)` | data pointer | 64 bits | upper requirement | none | must | C22 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O38 (range_weak_affine_caller / op9)` |
| `O49 (range_weak_affine_caller / V7)` | data pointer | 64 bits | upper requirement | none | must | C23 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O38 (range_weak_affine_caller / op9)` |
| `O49 (range_weak_affine_caller / V7)` | data pointer | 64 bits | upper requirement | none | may | C24 / `(callsite(psm-function-sha256-v1-1a134fb20a294bd55ccba3619a60e08bbff7e11bf7a3f034811d2bda64e10070,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4))` | `O38 (range_weak_affine_caller / op9)` |
| `O78 (range_bounded_affine_caller / V1)` | data pointer | 64 bits | lower alternative | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | `O65 (range_bounded_affine_caller / op1)` |
| `O78 (range_bounded_affine_caller / V1)` | data pointer | 64 bits | lower alternative | none | may | C13 / `callsite(psm-function-sha256-v1-a3fad3b788a109409f91253c2e9006d67a7a65d49e4d342c32e07289c480eeac,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:6:4))` | `O65 (range_bounded_affine_caller / op1)` |
| `O82 (range_bounded_affine_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C27 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | `O73 (range_bounded_affine_caller / op9)` |
| `O82 (range_bounded_affine_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C28 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | `O73 (range_bounded_affine_caller / op9)` |
| `O82 (range_bounded_affine_caller / V5)` | data pointer | 64 bits | lower alternative | none | may | C29 / `(callsite(psm-function-sha256-v1-a3fad3b788a109409f91253c2e9006d67a7a65d49e4d342c32e07289c480eeac,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4))` | `O73 (range_bounded_affine_caller / op9)` |
| `O84 (range_bounded_affine_caller / V7)` | data pointer | 64 bits | upper requirement | none | must | C27 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | `O73 (range_bounded_affine_caller / op9)` |
| `O84 (range_bounded_affine_caller / V7)` | data pointer | 64 bits | upper requirement | none | must | C28 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | `O73 (range_bounded_affine_caller / op9)` |
| `O84 (range_bounded_affine_caller / V7)` | data pointer | 64 bits | upper requirement | none | may | C29 / `(callsite(psm-function-sha256-v1-a3fad3b788a109409f91253c2e9006d67a7a65d49e4d342c32e07289c480eeac,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4))` | `O73 (range_bounded_affine_caller / op9)` |
| `O106 (range_guard_reader / V1)` | data pointer | 64 bits | lower alternative | none | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O95 (range_guard_reader / op1)` |
| `O106 (range_guard_reader / V1)` | data pointer | 64 bits | lower alternative | none | may | C12 / `callsite(psm-function-sha256-v1-64e2ec4a6f8b1080a58c06f0b56a3704638fa714867abb26b21b6c89c8248bdd,op=1) && (true)` | `O95 (range_guard_reader / op1)` |
| `O110 (range_guard_reader / V5)` | data pointer | 64 bits | lower alternative | none | must | C32 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O103 (range_guard_reader / op9)` |
| `O110 (range_guard_reader / V5)` | data pointer | 64 bits | lower alternative | none | must | C33 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O103 (range_guard_reader / op9)` |
| `O110 (range_guard_reader / V5)` | data pointer | 64 bits | lower alternative | none | may | C34 / `(callsite(psm-function-sha256-v1-64e2ec4a6f8b1080a58c06f0b56a3704638fa714867abb26b21b6c89c8248bdd,op=1) && (true)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4))` | `O103 (range_guard_reader / op9)` |
| `O112 (range_guard_reader / V7)` | data pointer | 64 bits | upper requirement | none | may | C12 / `callsite(psm-function-sha256-v1-64e2ec4a6f8b1080a58c06f0b56a3704638fa714867abb26b21b6c89c8248bdd,op=1) && (true)` | `O95 (range_guard_reader / op1)` |
| `O112 (range_guard_reader / V7)` | data pointer | 64 bits | upper requirement | none | must | C32 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O103 (range_guard_reader / op9)` |
| `O112 (range_guard_reader / V7)` | data pointer | 64 bits | upper requirement | none | must | C33 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O103 (range_guard_reader / op9)` |
| `O112 (range_guard_reader / V7)` | data pointer | 64 bits | upper requirement | none | may | C34 / `(callsite(psm-function-sha256-v1-64e2ec4a6f8b1080a58c06f0b56a3704638fa714867abb26b21b6c89c8248bdd,op=1) && (true)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4))` | `O103 (range_guard_reader / op9)` |
| `O19 (range_wrapping_affine_caller / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | `O0 (range_wrapping_affine_caller / op1)` |
| `O19 (range_wrapping_affine_caller / V7)` | data pointer | 64 bits | upper requirement | write pointee | must | C17 / `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | `O8 (range_wrapping_affine_caller / op9)` |
| `O19 (range_wrapping_affine_caller / V7)` | data pointer | 64 bits | upper requirement | write pointee | must | C18 / `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | `O8 (range_wrapping_affine_caller / op9)` |
| `O19 (range_wrapping_affine_caller / V7)` | data pointer | 64 bits | upper requirement | write pointee | may | C19 / `(callsite(psm-function-sha256-v1-157e10b180c330fff47c5a7abcef1aaa7672ff5822272e72c44113611637b785,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && const:4294967293:4 <u register:16:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4))` | `O8 (range_wrapping_affine_caller / op9)` |
| `O49 (range_weak_affine_caller / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O30 (range_weak_affine_caller / op1)` |
| `O49 (range_weak_affine_caller / V7)` | data pointer | 64 bits | upper requirement | write pointee | must | C22 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O38 (range_weak_affine_caller / op9)` |
| `O49 (range_weak_affine_caller / V7)` | data pointer | 64 bits | upper requirement | write pointee | must | C23 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O38 (range_weak_affine_caller / op9)` |
| `O49 (range_weak_affine_caller / V7)` | data pointer | 64 bits | upper requirement | write pointee | may | C24 / `(callsite(psm-function-sha256-v1-1a134fb20a294bd55ccba3619a60e08bbff7e11bf7a3f034811d2bda64e10070,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4))` | `O38 (range_weak_affine_caller / op9)` |
| `O84 (range_bounded_affine_caller / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | `O65 (range_bounded_affine_caller / op1)` |
| `O84 (range_bounded_affine_caller / V7)` | data pointer | 64 bits | upper requirement | write pointee | must | C27 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | `O73 (range_bounded_affine_caller / op9)` |
| `O84 (range_bounded_affine_caller / V7)` | data pointer | 64 bits | upper requirement | write pointee | must | C28 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | `O73 (range_bounded_affine_caller / op9)` |
| `O84 (range_bounded_affine_caller / V7)` | data pointer | 64 bits | upper requirement | write pointee | may | C29 / `(callsite(psm-function-sha256-v1-a3fad3b788a109409f91253c2e9006d67a7a65d49e4d342c32e07289c480eeac,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4))` | `O73 (range_bounded_affine_caller / op9)` |
| `O112 (range_guard_reader / V7)` | data pointer | 64 bits | upper requirement | read pointee | may | C12 / `callsite(psm-function-sha256-v1-64e2ec4a6f8b1080a58c06f0b56a3704638fa714867abb26b21b6c89c8248bdd,op=1) && (true)` | `O95 (range_guard_reader / op1)` |
| `O112 (range_guard_reader / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C32 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O103 (range_guard_reader / op9)` |
| `O112 (range_guard_reader / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C33 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O103 (range_guard_reader / op9)` |
| `O112 (range_guard_reader / V7)` | data pointer | 64 bits | upper requirement | read pointee | may | C34 / `(callsite(psm-function-sha256-v1-64e2ec4a6f8b1080a58c06f0b56a3704638fa714867abb26b21b6c89c8248bdd,op=1) && (true)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4))` | `O103 (range_guard_reader / op9)` |
| `O106 (range_guard_reader / V1)` | data pointer | 64 bits | lower alternative | none | may | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O95 (range_guard_reader / op1)` |
| `O110 (range_guard_reader / V5)` | data pointer | 64 bits | lower alternative | none | may | C32 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O103 (range_guard_reader / op9)` |
| `O110 (range_guard_reader / V5)` | data pointer | 64 bits | lower alternative | none | may | C33 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | `O103 (range_guard_reader / op9)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #6 / local observation / range_guard_reader / G3 +0x8 / 4 bytes / operation range_guard_reader O2 / constant address / original guard C6 `true` | field #8 / range_guard_relay / G12 +0x8 / 4 bytes (delta +0x0, may; constant address) | range_guard_relay O9223372036854775930 -> range_guard_reader O7 | C12 / range_guard_relay / `callsite(psm-function-sha256-v1-64e2ec4a6f8b1080a58c06f0b56a3704638fa714867abb26b21b6c89c8248bdd,op=1) && (true)` |
| field #7 / local observation / range_guard_reader / G3 +0x14 / 4 bytes / operation range_guard_reader O10 / constant address / original guard C38 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | field #9 / range_guard_relay / G12 +0x14 / 4 bytes (delta +0x0, may; constant address) | range_guard_relay O9223372036854775930 -> range_guard_reader O7 | C12 / range_guard_relay / `callsite(psm-function-sha256-v1-64e2ec4a6f8b1080a58c06f0b56a3704638fa714867abb26b21b6c89c8248bdd,op=1) && (true)` |
| field #8 / immediate parent #6 / range_guard_relay / G12 +0x8 / 4 bytes / operation range_guard_reader O2 / constant address / original guard C6 `true` | field #10 / range_wrapping_affine_caller / G0 +0x8 / 4 bytes (delta +0x0, may; constant address) | range_wrapping_affine_caller O7 -> range_guard_relay O9223372036854775930 | C8 / range_wrapping_affine_caller / `callsite(psm-function-sha256-v1-157e10b180c330fff47c5a7abcef1aaa7672ff5822272e72c44113611637b785,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && const:4294967293:4 <u register:16:4))` |
| field #8 / immediate parent #6 / range_guard_relay / G12 +0x8 / 4 bytes / operation range_guard_reader O2 / constant address / original guard C6 `true` | field #11 / range_weak_affine_caller / G1 +0x8 / 4 bytes (delta +0x0, may; constant address) | range_weak_affine_caller O7 -> range_guard_relay O9223372036854775930 | C10 / range_weak_affine_caller / `callsite(psm-function-sha256-v1-1a134fb20a294bd55ccba3619a60e08bbff7e11bf7a3f034811d2bda64e10070,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:7:4))` |
| field #8 / immediate parent #6 / range_guard_relay / G12 +0x8 / 4 bytes / operation range_guard_reader O2 / constant address / original guard C6 `true` | field #12 / range_bounded_affine_caller / G2 +0x8 / 4 bytes (delta +0x0, may; constant address) | range_bounded_affine_caller O7 -> range_guard_relay O9223372036854775930 | C13 / range_bounded_affine_caller / `callsite(psm-function-sha256-v1-a3fad3b788a109409f91253c2e9006d67a7a65d49e4d342c32e07289c480eeac,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:6:4))` |
| field #9 / immediate parent #7 / range_guard_relay / G12 +0x14 / 4 bytes / operation range_guard_reader O10 / constant address / original guard C38 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | field #13 / range_wrapping_affine_caller / G0 +0x14 / 4 bytes (delta +0x0, may; constant address) | range_wrapping_affine_caller O7 -> range_guard_relay O9223372036854775930 | C8 / range_wrapping_affine_caller / `callsite(psm-function-sha256-v1-157e10b180c330fff47c5a7abcef1aaa7672ff5822272e72c44113611637b785,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && const:4294967293:4 <u register:16:4))` |
| field #9 / immediate parent #7 / range_guard_relay / G12 +0x14 / 4 bytes / operation range_guard_reader O10 / constant address / original guard C38 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | field #14 / range_weak_affine_caller / G1 +0x14 / 4 bytes (delta +0x0, may; constant address) | range_weak_affine_caller O7 -> range_guard_relay O9223372036854775930 | C10 / range_weak_affine_caller / `callsite(psm-function-sha256-v1-1a134fb20a294bd55ccba3619a60e08bbff7e11bf7a3f034811d2bda64e10070,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:7:4))` |
| field #9 / immediate parent #7 / range_guard_relay / G12 +0x14 / 4 bytes / operation range_guard_reader O10 / constant address / original guard C38 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | field #15 / range_bounded_affine_caller / G2 +0x14 / 4 bytes (delta +0x0, may; constant address) | range_bounded_affine_caller O7 -> range_guard_relay O9223372036854775930 | C13 / range_bounded_affine_caller / `callsite(psm-function-sha256-v1-a3fad3b788a109409f91253c2e9006d67a7a65d49e4d342c32e07289c480eeac,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:6:4))` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e2 | `==` | O14 (32) | O22 (32) | O2 | may |
| C1 | 0 | yes | F0 | - | B3 | e4 | `< unsigned` | O25 (32) | O26 (32) | O5 | may |
| C3 | 0 | yes | F1 | - | B1 | e2 | `==` | O44 (32) | O52 (32) | O32 | may |
| C3 | 0 | yes | F1 | - | B3 | e4 | `< unsigned` | O55 (32) | O56 (32) | O35 | may |
| C5 | 0 | yes | F3 | - | B1 | e2 | `==` | O79 (32) | O87 (32) | O67 | may |
| C5 | 0 | yes | F3 | - | B3 | e4 | `< unsigned` | O90 (32) | O91 (32) | O70 | may |
| C7 | 0 | yes | F4 | - | B1 | e2 | `==` | O107 (32) | O115 (32) | O97 | may |
| C7 | 0 | yes | F4 | - | B3 | e4 | `< unsigned` | O118 (32) | O119 (32) | O100 | may |
| C8 | 0 | yes | F0 | O14 | B1 | e2 | `==` | O14 (32) | O22 (32) | O2 | may |
| C8 | 0 | yes | F0 | O14 | B3 | e4 | `< unsigned` | O25 (32) | O26 (32) | O5 | may |
| C9 | 0 | yes | F0 | O14 | B1 | e2 | `==` | O14 (32) | O22 (32) | O2 | may |
| C9 | 0 | yes | F0 | O14 | B3 | e4 | `< unsigned` | O25 (32) | O26 (32) | O5 | may |
| C10 | 0 | yes | F1 | O44 | B1 | e2 | `==` | O44 (32) | O52 (32) | O32 | may |
| C10 | 0 | yes | F1 | O44 | B3 | e4 | `< unsigned` | O55 (32) | O56 (32) | O35 | may |
| C11 | 0 | yes | F1 | O44 | B1 | e2 | `==` | O44 (32) | O52 (32) | O32 | may |
| C11 | 0 | yes | F1 | O44 | B3 | e4 | `< unsigned` | O55 (32) | O56 (32) | O35 | may |
| C12 | 0 | yes | F2 | O112 | - | - | No typed atoms | - | - | - | - |
| C13 | 0 | yes | F3 | O79 | B1 | e2 | `==` | O79 (32) | O87 (32) | O67 | may |
| C13 | 0 | yes | F3 | O79 | B3 | e4 | `< unsigned` | O90 (32) | O91 (32) | O70 | may |
| C14 | 0 | yes | F3 | O79 | B1 | e2 | `==` | O79 (32) | O87 (32) | O67 | may |
| C14 | 0 | yes | F3 | O79 | B3 | e4 | `< unsigned` | O90 (32) | O91 (32) | O70 | may |
| C16 | 0 | yes | F0 | - | B1 | e2 | `==` | O14 (32) | O22 (32) | O2 | may |
| C16 | 0 | yes | F0 | - | B3 | e4 | `< unsigned` | O25 (32) | O26 (32) | O5 | may |
| C17 | 0 | yes | F0 | - | B1 | e2 | `==` | O14 (32) | O22 (32) | O2 | may |
| C17 | 0 | yes | F0 | - | B3 | e4 | `< unsigned` | O25 (32) | O26 (32) | O5 | may |
| C18 | 0 | yes | F0 | - | B1 | e2 | `==` | O14 (32) | O22 (32) | O2 | may |
| C18 | 0 | yes | F0 | - | B3 | e4 | `< unsigned` | O25 (32) | O26 (32) | O5 | may |
| C19 | 0 | yes | F0 | - | B1 | e2 | `==` | O14 (32) | O22 (32) | O2 | may |
| C19 | 0 | yes | F0 | - | B3 | e4 | `< unsigned` | O25 (32) | O26 (32) | O5 | may |
| C21 | 0 | yes | F1 | - | B1 | e2 | `==` | O44 (32) | O52 (32) | O32 | may |
| C21 | 0 | yes | F1 | - | B3 | e4 | `< unsigned` | O55 (32) | O56 (32) | O35 | may |
| C22 | 0 | yes | F1 | - | B1 | e2 | `==` | O44 (32) | O52 (32) | O32 | may |
| C22 | 0 | yes | F1 | - | B3 | e4 | `< unsigned` | O55 (32) | O56 (32) | O35 | may |
| C23 | 0 | yes | F1 | - | B1 | e2 | `==` | O44 (32) | O52 (32) | O32 | may |
| C23 | 0 | yes | F1 | - | B3 | e4 | `< unsigned` | O55 (32) | O56 (32) | O35 | may |
| C24 | 0 | yes | F1 | - | B1 | e2 | `==` | O44 (32) | O52 (32) | O32 | may |
| C24 | 0 | yes | F1 | - | B3 | e4 | `< unsigned` | O55 (32) | O56 (32) | O35 | may |
| C26 | 0 | yes | F3 | - | B1 | e2 | `==` | O79 (32) | O87 (32) | O67 | may |
| C26 | 0 | yes | F3 | - | B3 | e4 | `< unsigned` | O90 (32) | O91 (32) | O70 | may |
| C27 | 0 | yes | F3 | - | B1 | e2 | `==` | O79 (32) | O87 (32) | O67 | may |
| C27 | 0 | yes | F3 | - | B3 | e4 | `< unsigned` | O90 (32) | O91 (32) | O70 | may |
| C28 | 0 | yes | F3 | - | B1 | e2 | `==` | O79 (32) | O87 (32) | O67 | may |
| C28 | 0 | yes | F3 | - | B3 | e4 | `< unsigned` | O90 (32) | O91 (32) | O70 | may |
| C29 | 0 | yes | F3 | - | B1 | e2 | `==` | O79 (32) | O87 (32) | O67 | may |
| C29 | 0 | yes | F3 | - | B3 | e4 | `< unsigned` | O90 (32) | O91 (32) | O70 | may |
| C31 | 0 | yes | F4 | - | B1 | e2 | `==` | O107 (32) | O115 (32) | O97 | may |
| C31 | 0 | yes | F4 | - | B3 | e4 | `< unsigned` | O118 (32) | O119 (32) | O100 | may |
| C32 | 0 | yes | F4 | - | B1 | e2 | `==` | O107 (32) | O115 (32) | O97 | may |
| C32 | 0 | yes | F4 | - | B3 | e4 | `< unsigned` | O118 (32) | O119 (32) | O100 | may |
| C33 | 0 | yes | F4 | - | B1 | e2 | `==` | O107 (32) | O115 (32) | O97 | may |
| C33 | 0 | yes | F4 | - | B3 | e4 | `< unsigned` | O118 (32) | O119 (32) | O100 | may |
| C34 | 0 | yes | F4 | - | B1 | e2 | `==` | O107 (32) | O115 (32) | O97 | may |
| C34 | 0 | yes | F4 | - | B3 | e4 | `< unsigned` | O118 (32) | O119 (32) | O100 | may |
| C35 | 0 | yes | F0 | O19 | B1 | e2 | `==` | O14 (32) | O22 (32) | O2 | may |
| C35 | 0 | yes | F0 | O19 | B3 | e4 | `< unsigned` | O25 (32) | O26 (32) | O5 | may |
| C36 | 0 | yes | F1 | O49 | B1 | e2 | `==` | O44 (32) | O52 (32) | O32 | may |
| C36 | 0 | yes | F1 | O49 | B3 | e4 | `< unsigned` | O55 (32) | O56 (32) | O35 | may |
| C37 | 0 | yes | F3 | O84 | B1 | e2 | `==` | O79 (32) | O87 (32) | O67 | may |
| C37 | 0 | yes | F3 | O84 | B3 | e4 | `< unsigned` | O90 (32) | O91 (32) | O70 | may |
| C38 | 0 | yes | F4 | O112 | B1 | e2 | `==` | O107 (32) | O115 (32) | O97 | may |
| C38 | 0 | yes | F4 | O112 | B3 | e4 | `< unsigned` | O118 (32) | O119 (32) | O100 | may |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O122 | F2 | `register:0x8:8` |
| O123 | F2 | `register:0x10:4` |
```mermaid
flowchart LR
  O13["F0 / V1"]
  O14["F0 / V2"]
  O15["F0 / V3"]
  O16["F0 / V4"]
  O17["F0 / V5"]
  O18["F0 / V6"]
  O19["F0 / V7"]
  O20["F0 / V8"]
  O21["F0 / V9"]
  O22["F0 / V10"]
  O25["F0 / V13"]
  O26["F0 / V14"]
  O28["F0 / V16"]
  O43["F1 / V1"]
  O44["F1 / V2"]
  O45["F1 / V3"]
  O46["F1 / V4"]
  O47["F1 / V5"]
  O48["F1 / V6"]
  O49["F1 / V7"]
  O50["F1 / V8"]
  O51["F1 / V9"]
  O52["F1 / V10"]
  O55["F1 / V13"]
  O56["F1 / V14"]
  O58["F1 / V16"]
  O59["F1 / V17"]
  O78["F3 / V1"]
  O79["F3 / V2"]
  O80["F3 / V3"]
  O81["F3 / V4"]
  O82["F3 / V5"]
  O83["F3 / V6"]
  O84["F3 / V7"]
  O85["F3 / V8"]
  O86["F3 / V9"]
  O87["F3 / V10"]
  O90["F3 / V13"]
  O91["F3 / V14"]
  O93["F3 / V16"]
  O106["F4 / V1"]
  O107["F4 / V2"]
  O108["F4 / V3"]
  O109["F4 / V4"]
  O110["F4 / V5"]
  O111["F4 / V6"]
  O112["F4 / V7"]
  O113["F4 / V8"]
  O114["F4 / V9"]
  O115["F4 / V10"]
  O118["F4 / V13"]
  O119["F4 / V14"]
  O121["F4 / V16"]
  O122["F2 / implicit input register:0x8:8"]
  O123["F2 / implicit input register:0x10:4"]
  O19 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O13
  O19 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O17
  O49 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O31| O43
  O49 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c3 / boundary O39| O47
  O84 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O66| O78
  O84 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c5 / boundary O74| O82
  O112 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O96| O106
  O112 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c7 / boundary O104| O110
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O13
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O13
  O21 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O14
  O13 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O14
  O14 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O15
  O22 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O15
  O25 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O16
  O26 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O16
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O17
  O28 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O17
  O26 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O10| O18
  O26 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O10| O18
  O22 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O10| O18
  O49 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O30| O43
  O50 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O30| O43
  O51 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O31| O44
  O43 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O31| O44
  O44 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O32| O45
  O52 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O32| O45
  O55 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O35| O46
  O56 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O35| O46
  O49 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O38| O47
  O58 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O38| O47
  O55 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O40| O48
  O55 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O40| O48
  O59 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O40| O48
  O84 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O65| O78
  O85 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O65| O78
  O86 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O66| O79
  O78 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O66| O79
  O79 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O67| O80
  O87 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O67| O80
  O90 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O70| O81
  O91 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O70| O81
  O84 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O73| O82
  O93 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O73| O82
  O90 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O75| O83
  O90 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O75| O83
  O87 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O75| O83
  O112 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O95| O106
  O113 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O95| O106
  O114 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O96| O107
  O106 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O96| O107
  O107 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O97| O108
  O115 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O97| O108
  O118 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O100| O109
  O119 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O100| O109
  O112 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O103| O110
  O121 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O103| O110
  O114 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O104| O111
  O110 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O104| O111
  O19 -.->|call argument / call argument transfer / 0..64 to 0..64 / c8 / boundary O11| O122
  O19 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c8 / boundary O11| O122
  O18 -.->|call argument / call argument transfer / 0..32 to 0..32 / c9 / boundary O11| O123
  O18 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c9 / boundary O11| O123
  O26 -.->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c9 / boundary O11| O18
  O49 -.->|call argument / call argument transfer / 0..64 to 0..64 / c10 / boundary O41| O122
  O49 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c10 / boundary O41| O122
  O48 -.->|call argument / call argument transfer / 0..32 to 0..32 / c11 / boundary O41| O123
  O48 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c11 / boundary O41| O123
  O55 -.->|address expression / delta +2 bytes / address calculation / unspecified to unspecified / c11 / boundary O41| O48
  O122 -.->|call argument / call argument transfer / 0..64 to 0..64 / c12 / boundary O61| O112
  O122 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c12 / boundary O61| O112
  O123 -.->|call argument / call argument transfer / 0..32 to 0..32 / c12 / boundary O61| O118
  O123 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c12 / boundary O61| O118
  O84 -.->|call argument / call argument transfer / 0..64 to 0..64 / c13 / boundary O76| O122
  O84 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c13 / boundary O76| O122
  O83 -.->|call argument / call argument transfer / 0..32 to 0..32 / c14 / boundary O76| O123
  O83 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c14 / boundary O76| O123
  O90 -.->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c14 / boundary O76| O83
  O19 -.->|same object / call argument transfer / 0..64 to 0..64 / c8 / boundary O11| O122
  O49 -.->|same object / call argument transfer / 0..64 to 0..64 / c10 / boundary O41| O122
  O122 -.->|same object / call argument transfer / 0..64 to 0..64 / c12 / boundary O61| O112
  O84 -.->|same object / call argument transfer / 0..64 to 0..64 / c13 / boundary O76| O122
  O19 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O13
  O19 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O17
  O49 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O31| O43
  O49 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c3 / boundary O39| O47
  O84 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O66| O78
  O84 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c5 / boundary O74| O82
  O112 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O96| O106
  O112 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c7 / boundary O104| O110
  O19 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O13
  O19 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O13
  O19 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O0| O13
  O19 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c17 / boundary O8| O17
  O19 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c18 / boundary O8| O17
  O19 -.->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c19 / boundary O8| O17
  O49 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O30| O43
  O49 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O30| O43
  O49 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c10 / boundary O30| O43
  O49 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c22 / boundary O38| O47
  O49 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c23 / boundary O38| O47
  O49 -.->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c24 / boundary O38| O47
  O84 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O65| O78
  O84 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O65| O78
  O84 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c13 / boundary O65| O78
  O84 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c27 / boundary O73| O82
  O84 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c28 / boundary O73| O82
  O84 -.->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c29 / boundary O73| O82
  O112 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O95| O106
  O112 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c7 / boundary O95| O106
  O112 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c12 / boundary O95| O106
  O112 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c32 / boundary O103| O110
  O112 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c33 / boundary O103| O110
  O112 -.->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c34 / boundary O103| O110
  O19 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O13
  O19 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O13
  O19 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O0| O13
  O19 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c17 / boundary O8| O17
  O19 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c18 / boundary O8| O17
  O19 -.->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c19 / boundary O8| O17
  O49 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O30| O43
  O49 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O30| O43
  O49 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c10 / boundary O30| O43
  O49 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c22 / boundary O38| O47
  O49 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c23 / boundary O38| O47
  O49 -.->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c24 / boundary O38| O47
  O84 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O65| O78
  O84 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O65| O78
  O84 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c13 / boundary O65| O78
  O84 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c27 / boundary O73| O82
  O84 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c28 / boundary O73| O82
  O84 -.->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c29 / boundary O73| O82
  O112 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O95| O106
  O112 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c7 / boundary O95| O106
  O112 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c12 / boundary O95| O106
  O112 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c32 / boundary O103| O110
  O112 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c33 / boundary O103| O110
  O112 -.->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c34 / boundary O103| O110
  O90 -.->|type assignability / unspecified / unspecified to unspecified / c37 / boundary none| O111
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O13 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +20 bytes | address calculation | O19 | unspecified | O17 | unspecified | 1 | `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | must | 9 |
| address expression / delta +8 bytes | address calculation | O49 | unspecified | O43 | unspecified | 2 | `true` | must | 31 |
| address expression / delta +20 bytes | address calculation | O49 | unspecified | O47 | unspecified | 3 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | must | 39 |
| address expression / delta +8 bytes | address calculation | O84 | unspecified | O78 | unspecified | 4 | `true` | must | 66 |
| address expression / delta +20 bytes | address calculation | O84 | unspecified | O82 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | must | 74 |
| address expression / delta +8 bytes | address calculation | O112 | unspecified | O106 | unspecified | 6 | `true` | must | 96 |
| address expression / delta +20 bytes | address calculation | O112 | unspecified | O110 | unspecified | 7 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | must | 104 |
| computed dependency | address calculation | O19 | unspecified | O13 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O20 | unspecified | O13 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O21 | unspecified | O14 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O13 | unspecified | O14 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O14 | unspecified | O15 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O22 | unspecified | O15 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O25 | unspecified | O16 | unspecified | - | `true` | may | 5 |
| computed dependency | computed | O26 | unspecified | O16 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O19 | unspecified | O17 | unspecified | - | `true` | may | 8 |
| computed dependency | address calculation | O28 | unspecified | O17 | unspecified | - | `true` | may | 8 |
| computed dependency | computed | O26 | unspecified | O18 | unspecified | - | `true` | may | 10 |
| semantic quantity | computed | O26 | unspecified | O18 | unspecified | - | `true` | hypothesis | 10 |
| computed dependency | computed | O22 | unspecified | O18 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O49 | unspecified | O43 | unspecified | - | `true` | may | 30 |
| computed dependency | address calculation | O50 | unspecified | O43 | unspecified | - | `true` | may | 30 |
| computed dependency | memory load | O51 | unspecified | O44 | unspecified | - | `true` | may | 31 |
| computed dependency | memory load | O43 | unspecified | O44 | unspecified | - | `true` | may | 31 |
| computed dependency | computed | O44 | unspecified | O45 | unspecified | - | `true` | may | 32 |
| computed dependency | computed | O52 | unspecified | O45 | unspecified | - | `true` | may | 32 |
| computed dependency | computed | O55 | unspecified | O46 | unspecified | - | `true` | may | 35 |
| computed dependency | computed | O56 | unspecified | O46 | unspecified | - | `true` | may | 35 |
| computed dependency | address calculation | O49 | unspecified | O47 | unspecified | - | `true` | may | 38 |
| computed dependency | address calculation | O58 | unspecified | O47 | unspecified | - | `true` | may | 38 |
| computed dependency | computed | O55 | unspecified | O48 | unspecified | - | `true` | may | 40 |
| semantic quantity | computed | O55 | unspecified | O48 | unspecified | - | `true` | hypothesis | 40 |
| computed dependency | computed | O59 | unspecified | O48 | unspecified | - | `true` | may | 40 |
| computed dependency | address calculation | O84 | unspecified | O78 | unspecified | - | `true` | may | 65 |
| computed dependency | address calculation | O85 | unspecified | O78 | unspecified | - | `true` | may | 65 |
| computed dependency | memory load | O86 | unspecified | O79 | unspecified | - | `true` | may | 66 |
| computed dependency | memory load | O78 | unspecified | O79 | unspecified | - | `true` | may | 66 |
| computed dependency | computed | O79 | unspecified | O80 | unspecified | - | `true` | may | 67 |
| computed dependency | computed | O87 | unspecified | O80 | unspecified | - | `true` | may | 67 |
| computed dependency | computed | O90 | unspecified | O81 | unspecified | - | `true` | may | 70 |
| computed dependency | computed | O91 | unspecified | O81 | unspecified | - | `true` | may | 70 |
| computed dependency | address calculation | O84 | unspecified | O82 | unspecified | - | `true` | may | 73 |
| computed dependency | address calculation | O93 | unspecified | O82 | unspecified | - | `true` | may | 73 |
| computed dependency | computed | O90 | unspecified | O83 | unspecified | - | `true` | may | 75 |
| semantic quantity | computed | O90 | unspecified | O83 | unspecified | - | `true` | hypothesis | 75 |
| computed dependency | computed | O87 | unspecified | O83 | unspecified | - | `true` | may | 75 |
| computed dependency | address calculation | O112 | unspecified | O106 | unspecified | - | `true` | may | 95 |
| computed dependency | address calculation | O113 | unspecified | O106 | unspecified | - | `true` | may | 95 |
| computed dependency | memory load | O114 | unspecified | O107 | unspecified | - | `true` | may | 96 |
| computed dependency | memory load | O106 | unspecified | O107 | unspecified | - | `true` | may | 96 |
| computed dependency | computed | O107 | unspecified | O108 | unspecified | - | `true` | may | 97 |
| computed dependency | computed | O115 | unspecified | O108 | unspecified | - | `true` | may | 97 |
| computed dependency | computed | O118 | unspecified | O109 | unspecified | - | `true` | may | 100 |
| computed dependency | computed | O119 | unspecified | O109 | unspecified | - | `true` | may | 100 |
| computed dependency | address calculation | O112 | unspecified | O110 | unspecified | - | `true` | may | 103 |
| computed dependency | address calculation | O121 | unspecified | O110 | unspecified | - | `true` | may | 103 |
| computed dependency | memory load | O114 | unspecified | O111 | unspecified | - | `true` | may | 104 |
| computed dependency | memory load | O110 | unspecified | O111 | unspecified | - | `true` | may | 104 |
| call argument | call argument transfer | O19 | [0,64) | O122 | [0,64) | 8 | `(value:v2[unique:slot1:4] == const:1:4 && const:4294967293:4 <u register:16:4)` | may | 11 |
| exact bits | call argument transfer | O19 | [0,64) | O122 | [0,64) | 8 | `(value:v2[unique:slot1:4] == const:1:4 && const:4294967293:4 <u register:16:4)` | may | 11 |
| call argument | call argument transfer | O18 | [0,32) | O123 | [0,32) | 9 | `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | may | 11 |
| exact bits | call argument transfer | O18 | [0,32) | O123 | [0,32) | 9 | `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | may | 11 |
| address expression / delta +1 bytes | address calculation | O26 | unspecified | O18 | unspecified | 9 | `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | may | 11 |
| call argument | call argument transfer | O49 | [0,64) | O122 | [0,64) | 10 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:7:4)` | may | 41 |
| exact bits | call argument transfer | O49 | [0,64) | O122 | [0,64) | 10 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:7:4)` | may | 41 |
| call argument | call argument transfer | O48 | [0,32) | O123 | [0,32) | 11 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | may | 41 |
| exact bits | call argument transfer | O48 | [0,32) | O123 | [0,32) | 11 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | may | 41 |
| address expression / delta +2 bytes | address calculation | O55 | unspecified | O48 | unspecified | 11 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | may | 41 |
| call argument | call argument transfer | O122 | [0,64) | O112 | [0,64) | 12 | `true` | may | 61 |
| exact bits | call argument transfer | O122 | [0,64) | O112 | [0,64) | 12 | `true` | may | 61 |
| call argument | call argument transfer | O123 | [0,32) | O118 | [0,32) | 12 | `true` | may | 61 |
| exact bits | call argument transfer | O123 | [0,32) | O118 | [0,32) | 12 | `true` | may | 61 |
| call argument | call argument transfer | O84 | [0,64) | O122 | [0,64) | 13 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:6:4)` | may | 76 |
| exact bits | call argument transfer | O84 | [0,64) | O122 | [0,64) | 13 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:6:4)` | may | 76 |
| call argument | call argument transfer | O83 | [0,32) | O123 | [0,32) | 14 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | may | 76 |
| exact bits | call argument transfer | O83 | [0,32) | O123 | [0,32) | 14 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | may | 76 |
| address expression / delta +1 bytes | address calculation | O90 | unspecified | O83 | unspecified | 14 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | may | 76 |
| same object | call argument transfer | O19 | [0,64) | O122 | [0,64) | 8 | `(value:v2[unique:slot1:4] == const:1:4 && const:4294967293:4 <u register:16:4)` | may | 11 |
| same object | call argument transfer | O49 | [0,64) | O122 | [0,64) | 10 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:7:4)` | may | 41 |
| same object | call argument transfer | O122 | [0,64) | O112 | [0,64) | 12 | `true` | may | 61 |
| same object | call argument transfer | O84 | [0,64) | O122 | [0,64) | 13 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:6:4)` | may | 76 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O13 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +20 bytes | address calculation | O19 | unspecified | O17 | unspecified | 1 | `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | must | 9 |
| subobject / delta +8 bytes | address calculation | O49 | unspecified | O43 | unspecified | 2 | `true` | must | 31 |
| subobject / delta +20 bytes | address calculation | O49 | unspecified | O47 | unspecified | 3 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | must | 39 |
| subobject / delta +8 bytes | address calculation | O84 | unspecified | O78 | unspecified | 4 | `true` | must | 66 |
| subobject / delta +20 bytes | address calculation | O84 | unspecified | O82 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | must | 74 |
| subobject / delta +8 bytes | address calculation | O112 | unspecified | O106 | unspecified | 6 | `true` | must | 96 |
| subobject / delta +20 bytes | address calculation | O112 | unspecified | O110 | unspecified | 7 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | must | 104 |
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O13 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O13 | unspecified | 1 | `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | must | 0 |
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O13 | unspecified | 8 | `callsite(psm-function-sha256-v1-157e10b180c330fff47c5a7abcef1aaa7672ff5822272e72c44113611637b785,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && const:4294967293:4 <u register:16:4))` | may | 0 |
| address expression / delta +20 bytes | address calculation | O19 | unspecified | O17 | unspecified | 17 | `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | must | 8 |
| address expression / delta +20 bytes | address calculation | O19 | unspecified | O17 | unspecified | 18 | `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | must | 8 |
| address expression / delta +20 bytes | address calculation | O19 | unspecified | O17 | unspecified | 19 | `(callsite(psm-function-sha256-v1-157e10b180c330fff47c5a7abcef1aaa7672ff5822272e72c44113611637b785,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && const:4294967293:4 <u register:16:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4))` | may | 8 |
| address expression / delta +8 bytes | address calculation | O49 | unspecified | O43 | unspecified | 2 | `true` | must | 30 |
| address expression / delta +8 bytes | address calculation | O49 | unspecified | O43 | unspecified | 3 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | must | 30 |
| address expression / delta +8 bytes | address calculation | O49 | unspecified | O43 | unspecified | 10 | `callsite(psm-function-sha256-v1-1a134fb20a294bd55ccba3619a60e08bbff7e11bf7a3f034811d2bda64e10070,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:7:4))` | may | 30 |
| address expression / delta +20 bytes | address calculation | O49 | unspecified | O47 | unspecified | 22 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | must | 38 |
| address expression / delta +20 bytes | address calculation | O49 | unspecified | O47 | unspecified | 23 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | must | 38 |
| address expression / delta +20 bytes | address calculation | O49 | unspecified | O47 | unspecified | 24 | `(callsite(psm-function-sha256-v1-1a134fb20a294bd55ccba3619a60e08bbff7e11bf7a3f034811d2bda64e10070,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4))` | may | 38 |
| address expression / delta +8 bytes | address calculation | O84 | unspecified | O78 | unspecified | 4 | `true` | must | 65 |
| address expression / delta +8 bytes | address calculation | O84 | unspecified | O78 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | must | 65 |
| address expression / delta +8 bytes | address calculation | O84 | unspecified | O78 | unspecified | 13 | `callsite(psm-function-sha256-v1-a3fad3b788a109409f91253c2e9006d67a7a65d49e4d342c32e07289c480eeac,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:6:4))` | may | 65 |
| address expression / delta +20 bytes | address calculation | O84 | unspecified | O82 | unspecified | 27 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | must | 73 |
| address expression / delta +20 bytes | address calculation | O84 | unspecified | O82 | unspecified | 28 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | must | 73 |
| address expression / delta +20 bytes | address calculation | O84 | unspecified | O82 | unspecified | 29 | `(callsite(psm-function-sha256-v1-a3fad3b788a109409f91253c2e9006d67a7a65d49e4d342c32e07289c480eeac,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4))` | may | 73 |
| address expression / delta +8 bytes | address calculation | O112 | unspecified | O106 | unspecified | 6 | `true` | must | 95 |
| address expression / delta +8 bytes | address calculation | O112 | unspecified | O106 | unspecified | 7 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | must | 95 |
| address expression / delta +8 bytes | address calculation | O112 | unspecified | O106 | unspecified | 12 | `callsite(psm-function-sha256-v1-64e2ec4a6f8b1080a58c06f0b56a3704638fa714867abb26b21b6c89c8248bdd,op=1) && (true)` | may | 95 |
| address expression / delta +20 bytes | address calculation | O112 | unspecified | O110 | unspecified | 32 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | must | 103 |
| address expression / delta +20 bytes | address calculation | O112 | unspecified | O110 | unspecified | 33 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | must | 103 |
| address expression / delta +20 bytes | address calculation | O112 | unspecified | O110 | unspecified | 34 | `(callsite(psm-function-sha256-v1-64e2ec4a6f8b1080a58c06f0b56a3704638fa714867abb26b21b6c89c8248bdd,op=1) && (true)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4))` | may | 103 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O13 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O13 | unspecified | 1 | `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | must | 0 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O13 | unspecified | 8 | `callsite(psm-function-sha256-v1-157e10b180c330fff47c5a7abcef1aaa7672ff5822272e72c44113611637b785,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && const:4294967293:4 <u register:16:4))` | may | 0 |
| subobject / delta +20 bytes | address calculation | O19 | unspecified | O17 | unspecified | 17 | `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | must | 8 |
| subobject / delta +20 bytes | address calculation | O19 | unspecified | O17 | unspecified | 18 | `((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4)` | must | 8 |
| subobject / delta +20 bytes | address calculation | O19 | unspecified | O17 | unspecified | 19 | `(callsite(psm-function-sha256-v1-157e10b180c330fff47c5a7abcef1aaa7672ff5822272e72c44113611637b785,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && const:4294967293:4 <u register:16:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && const:4294967293:4 <u register:16:4))` | may | 8 |
| subobject / delta +8 bytes | address calculation | O49 | unspecified | O43 | unspecified | 2 | `true` | must | 30 |
| subobject / delta +8 bytes | address calculation | O49 | unspecified | O43 | unspecified | 3 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | must | 30 |
| subobject / delta +8 bytes | address calculation | O49 | unspecified | O43 | unspecified | 10 | `callsite(psm-function-sha256-v1-1a134fb20a294bd55ccba3619a60e08bbff7e11bf7a3f034811d2bda64e10070,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:7:4))` | may | 30 |
| subobject / delta +20 bytes | address calculation | O49 | unspecified | O47 | unspecified | 22 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | must | 38 |
| subobject / delta +20 bytes | address calculation | O49 | unspecified | O47 | unspecified | 23 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | must | 38 |
| subobject / delta +20 bytes | address calculation | O49 | unspecified | O47 | unspecified | 24 | `(callsite(psm-function-sha256-v1-1a134fb20a294bd55ccba3619a60e08bbff7e11bf7a3f034811d2bda64e10070,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:7:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4))` | may | 38 |
| subobject / delta +8 bytes | address calculation | O84 | unspecified | O78 | unspecified | 4 | `true` | must | 65 |
| subobject / delta +8 bytes | address calculation | O84 | unspecified | O78 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | must | 65 |
| subobject / delta +8 bytes | address calculation | O84 | unspecified | O78 | unspecified | 13 | `callsite(psm-function-sha256-v1-a3fad3b788a109409f91253c2e9006d67a7a65d49e4d342c32e07289c480eeac,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:6:4))` | may | 65 |
| subobject / delta +20 bytes | address calculation | O84 | unspecified | O82 | unspecified | 27 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | must | 73 |
| subobject / delta +20 bytes | address calculation | O84 | unspecified | O82 | unspecified | 28 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | must | 73 |
| subobject / delta +20 bytes | address calculation | O84 | unspecified | O82 | unspecified | 29 | `(callsite(psm-function-sha256-v1-a3fad3b788a109409f91253c2e9006d67a7a65d49e4d342c32e07289c480eeac,op=12) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 <u const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4))` | may | 73 |
| subobject / delta +8 bytes | address calculation | O112 | unspecified | O106 | unspecified | 6 | `true` | must | 95 |
| subobject / delta +8 bytes | address calculation | O112 | unspecified | O106 | unspecified | 7 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | must | 95 |
| subobject / delta +8 bytes | address calculation | O112 | unspecified | O106 | unspecified | 12 | `callsite(psm-function-sha256-v1-64e2ec4a6f8b1080a58c06f0b56a3704638fa714867abb26b21b6c89c8248bdd,op=1) && (true)` | may | 95 |
| subobject / delta +20 bytes | address calculation | O112 | unspecified | O110 | unspecified | 32 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | must | 103 |
| subobject / delta +20 bytes | address calculation | O112 | unspecified | O110 | unspecified | 33 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4)` | must | 103 |
| subobject / delta +20 bytes | address calculation | O112 | unspecified | O110 | unspecified | 34 | `(callsite(psm-function-sha256-v1-64e2ec4a6f8b1080a58c06f0b56a3704638fa714867abb26b21b6c89c8248bdd,op=1) && (true)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:7:4))` | may | 103 |
| type assignability | unspecified | O90 | unspecified | O111 | unspecified | 37 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 <u const:6:4)` | may | - |

## Independent machine oracle

### MUST

- selector < 6 implies selector + 1 < 7 over the entire caller path; the normalized source guard is a sufficient no-wrap subset, not a claim that modular comparisons are globally equivalent.
- The positive field-slot relation is MAY and carries the computed operation and both callsite projections.
- The range analyzer does not rewrite computed values into exact aliases or SAME_TYPE facts.

### MAY

- selector < 7 does not imply selector + 2 < 7, so the weak-bound caller has no field-slot relation.
- The near-UINT32_MAX route may wrap selector + 1; this bounded rule declines that disjunction.

### MUST NOT

- The unsupported alternatives retain an aggregate guarded-projection frontier.

## Unresolved frontiers

- **no_caller_for_implicit_entry** at `range_wrapping_affine_caller/O10`: Backward transparent value flow could not reach a complete source for the stored value.
- **no_caller_for_implicit_entry** at `range_weak_affine_caller/O10`: Backward transparent value flow could not reach a complete source for the stored value.
- **no_caller_for_implicit_entry** at `range_bounded_affine_caller/O10`: Backward transparent value flow could not reach a complete source for the stored value.
- **guarded_interprocedural_field_slot_type_constraint_unsupported** at `range_guard_reader/V6` / G12: An exact projected field crosses a function-local guard that the complete typed caller context does not prove after rebasing exact field operands and full-width scalar ABI operands across every call hop. Scalar argument mappings must be unique for the exact callsite and invocation context. Field and call-boundary provenance remain available, but field-slot type compatibility is withheld.
