# SubtractiveScalarGuardNoUnderflowRebasesAcrossCallOnlyRelay

The reader requires an unsigned selector >= 5. A caller guarded by selector >= 6 passes selector - 1 through a call-only relay, proving the reader guard on a no-underflow subset. A stricter selector > 6 caller also proves it through unsigned interval inclusion. The weaker selector >= 5 caller remains unresolved. Proven routes receive MAY field type relations, and each computed INT_SUB plus both call hops remain in provenance.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `scalar-guard-subtractive-range-rebase-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 5 / 49 / 69 |
| Symbolic implicit-entry ports | 2 |
| Memory accesses / transparent queries | 8 / 3 |
| Current memory-state facts | 0 |
| Call input / return queries | 8 / 0 |
| Relations / fields / type uses / frontiers | 140 / 16 / 148 / 4 |
| Source instructions / exact encodings / observed bytes | 22 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `stronger_subtractive_range_caller` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `weak_subtractive_range_caller` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `subtract_range_relay` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `bounded_subtractive_range_caller` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `subtract_range_reader` | 0 / 5 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `stronger_subtractive_range_caller` at `ram:0x849500` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `weak_subtractive_range_caller` at `ram:0x849400` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `subtract_range_relay` at `ram:0x849200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `bounded_subtractive_range_caller` at `ram:0x849300` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `subtract_range_reader` at `ram:0x849100` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function subtract_range_reader

Entry: `ram:0x849100`; graph revision: 1; operations: 11; values: 16.

### Independent source-model oracle

```c
struct RangeRecord { unsigned long long id; unsigned int tag; unsigned int reserved_0c; unsigned int reserved_10; unsigned int range_value_14; };
unsigned int subtract_reader(RangeRecord *p, unsigned int selector) {
    if (p->tag != 1 || selector < 5) return 0;
    return p->range_value_14;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x849100 | 0 | INT_ADD | unique:0x849200:8 | register:0x8:8, const:0x8:8 |
| ram:0x849100 | 1 | LOAD | unique:0x849208:4 | const:0x1:8, unique:0x849200:8 |
| ram:0x849100 | 2 | INT_EQUAL | unique:0x849210:1 | unique:0x849208:4, const:0x1:4 |
| ram:0x849100 | 3 | CBRANCH | - | const:0x849102:8, unique:0x849210:1 |
| ram:0x849101 | 0 | RETURN | - | const:0x0:4 |
| ram:0x849102 | 0 | INT_LESS | unique:0x849218:1 | register:0x10:4, const:0x5:4 |
| ram:0x849102 | 1 | CBRANCH | - | const:0x849104:8, unique:0x849218:1 |
| ram:0x849103 | 0 | INT_ADD | unique:0x849220:8 | register:0x8:8, const:0x14:8 |
| ram:0x849103 | 1 | LOAD | unique:0x849228:4 | const:0x1:8, unique:0x849220:8 |
| ram:0x849103 | 2 | RETURN | - | unique:0x849228:4 |
| ram:0x849104 | 0 | RETURN | - | const:0x0:4 |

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
| 2 | 1 | 3 | `value:v2[unique:8688136:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8688136:4] != const:1:4` | no |
| 4 | 3 | 5 | `register:16:4 <u const:5:4` | no |
| 5 | 3 | 4 | `register:16:4 >=u const:5:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 9 | 4 bytes | read | 20 | no |

## Function subtract_range_relay

Entry: `ram:0x849200`; graph revision: 2; operations: 2; values: 2.

### Independent source-model oracle

```c
unsigned int subtract_reader(RangeRecord *, unsigned int);
unsigned int subtract_relay(RangeRecord *p, unsigned int selector) {
    return subtract_reader(p, selector);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x849200 | 0 | CALL | - | const:0x849100:8 |
| ram:0x849201 | 0 | RETURN | - | const:0x0:4 |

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

## Function bounded_subtractive_range_caller

Entry: `ram:0x849300`; graph revision: 3; operations: 12; values: 17.

### Independent source-model oracle

```c
void bounded_subtractive_caller(RangeRecord *p, unsigned int selector) {
    if (p->tag != 1 || selector < 6) return;
    p->range_value_14 = selector;
    subtract_relay(p, selector - 1);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x849300 | 0 | INT_ADD | unique:0x849400:8 | register:0x8:8, const:0x8:8 |
| ram:0x849300 | 1 | LOAD | unique:0x849408:4 | const:0x1:8, unique:0x849400:8 |
| ram:0x849300 | 2 | INT_EQUAL | unique:0x849410:1 | unique:0x849408:4, const:0x1:4 |
| ram:0x849300 | 3 | CBRANCH | - | const:0x849302:8, unique:0x849410:1 |
| ram:0x849301 | 0 | RETURN | - | const:0x0:4 |
| ram:0x849302 | 0 | INT_LESS | unique:0x849418:1 | register:0x10:4, const:0x6:4 |
| ram:0x849302 | 1 | CBRANCH | - | const:0x849304:8, unique:0x849418:1 |
| ram:0x849303 | 0 | INT_ADD | unique:0x849420:8 | register:0x8:8, const:0x14:8 |
| ram:0x849303 | 1 | STORE | - | const:0x1:8, unique:0x849420:8, register:0x10:4 |
| ram:0x849303 | 2 | INT_SUB | register:0x10:4 | register:0x10:4, const:0x1:4 |
| ram:0x849303 | 3 | CALL | - | const:0x849200:8 |
| ram:0x849304 | 0 | RETURN | - | const:0x0:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  B_F2_2["block 2"]
  B_F2_3["block 3"]
  B_F2_4["block 4"]
  B_F2_5["block 5"]
  ENTRY_F2 -->|entry e1| B_F2_1
  B_F2_1 -->|e2 / guarded| B_F2_3
  B_F2_1 -->|e3 / guarded| B_F2_2
  B_F2_3 -->|e4 / guarded| B_F2_5
  B_F2_3 -->|e5 / guarded| B_F2_4
  B_F2_4 -->|e6 / unconditional| B_F2_5
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:8688648:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8688648:4] != const:1:4` | no |
| 4 | 3 | 5 | `register:16:4 <u const:6:4` | no |
| 5 | 3 | 4 | `register:16:4 >=u const:6:4` | no |
| 6 | 4 | 5 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 9 | 4 bytes | write | 20 | no |

## Function weak_subtractive_range_caller

Entry: `ram:0x849400`; graph revision: 4; operations: 12; values: 17.

### Independent source-model oracle

```c
void weak_subtractive_caller(RangeRecord *p, unsigned int selector) {
    if (p->tag != 1 || selector < 5) return;
    p->range_value_14 = selector;
    subtract_relay(p, selector - 1);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x849400 | 0 | INT_ADD | unique:0x849500:8 | register:0x8:8, const:0x8:8 |
| ram:0x849400 | 1 | LOAD | unique:0x849508:4 | const:0x1:8, unique:0x849500:8 |
| ram:0x849400 | 2 | INT_EQUAL | unique:0x849510:1 | unique:0x849508:4, const:0x1:4 |
| ram:0x849400 | 3 | CBRANCH | - | const:0x849402:8, unique:0x849510:1 |
| ram:0x849401 | 0 | RETURN | - | const:0x0:4 |
| ram:0x849402 | 0 | INT_LESS | unique:0x849518:1 | register:0x10:4, const:0x5:4 |
| ram:0x849402 | 1 | CBRANCH | - | const:0x849404:8, unique:0x849518:1 |
| ram:0x849403 | 0 | INT_ADD | unique:0x849520:8 | register:0x8:8, const:0x14:8 |
| ram:0x849403 | 1 | STORE | - | const:0x1:8, unique:0x849520:8, register:0x10:4 |
| ram:0x849403 | 2 | INT_SUB | register:0x10:4 | register:0x10:4, const:0x1:4 |
| ram:0x849403 | 3 | CALL | - | const:0x849200:8 |
| ram:0x849404 | 0 | RETURN | - | const:0x0:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F3([function entry])
  B_F3_1["block 1"]
  B_F3_2["block 2"]
  B_F3_3["block 3"]
  B_F3_4["block 4"]
  B_F3_5["block 5"]
  ENTRY_F3 -->|entry e1| B_F3_1
  B_F3_1 -->|e2 / guarded| B_F3_3
  B_F3_1 -->|e3 / guarded| B_F3_2
  B_F3_3 -->|e4 / guarded| B_F3_5
  B_F3_3 -->|e5 / guarded| B_F3_4
  B_F3_4 -->|e6 / unconditional| B_F3_5
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:8688904:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8688904:4] != const:1:4` | no |
| 4 | 3 | 5 | `register:16:4 <u const:5:4` | no |
| 5 | 3 | 4 | `register:16:4 >=u const:5:4` | no |
| 6 | 4 | 5 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 9 | 4 bytes | write | 20 | no |

## Function stronger_subtractive_range_caller

Entry: `ram:0x849500`; graph revision: 5; operations: 12; values: 17.

### Independent source-model oracle

```c
void stronger_subtractive_caller(RangeRecord *p, unsigned int selector) {
    if (p->tag != 1 || selector <= 6) return;
    p->range_value_14 = selector;
    subtract_relay(p, selector - 1);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x849500 | 0 | INT_ADD | unique:0x849600:8 | register:0x8:8, const:0x8:8 |
| ram:0x849500 | 1 | LOAD | unique:0x849608:4 | const:0x1:8, unique:0x849600:8 |
| ram:0x849500 | 2 | INT_EQUAL | unique:0x849610:1 | unique:0x849608:4, const:0x1:4 |
| ram:0x849500 | 3 | CBRANCH | - | const:0x849502:8, unique:0x849610:1 |
| ram:0x849501 | 0 | RETURN | - | const:0x0:4 |
| ram:0x849502 | 0 | INT_LESSEQUAL | unique:0x849618:1 | register:0x10:4, const:0x6:4 |
| ram:0x849502 | 1 | CBRANCH | - | const:0x849504:8, unique:0x849618:1 |
| ram:0x849503 | 0 | INT_ADD | unique:0x849620:8 | register:0x8:8, const:0x14:8 |
| ram:0x849503 | 1 | STORE | - | const:0x1:8, unique:0x849620:8, register:0x10:4 |
| ram:0x849503 | 2 | INT_SUB | register:0x10:4 | register:0x10:4, const:0x1:4 |
| ram:0x849503 | 3 | CALL | - | const:0x849200:8 |
| ram:0x849504 | 0 | RETURN | - | const:0x0:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F4([function entry])
  B_F4_1["block 1"]
  B_F4_2["block 2"]
  B_F4_3["block 3"]
  B_F4_4["block 4"]
  B_F4_5["block 5"]
  ENTRY_F4 -->|entry e1| B_F4_1
  B_F4_1 -->|e2 / guarded| B_F4_3
  B_F4_1 -->|e3 / guarded| B_F4_2
  B_F4_3 -->|e4 / guarded| B_F4_5
  B_F4_3 -->|e5 / guarded| B_F4_4
  B_F4_4 -->|e6 / unconditional| B_F4_5
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:8689160:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:8689160:4] != const:1:4` | no |
| 4 | 3 | 5 | `register:16:4 <=u const:6:4` | no |
| 5 | 3 | 4 | `register:16:4 >u const:6:4` | no |
| 6 | 4 | 5 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 9 | 4 bytes | write | 20 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O17, O24 | `integer.constant.quantity_update.v1` |
| 1 | O46, O53 | `integer.constant.quantity_update.v1` |
| 2 | O79, O86 | `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G0 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(value:v2[unique:8689160:4] == const:1:4 && register:16:4 >u const:6:4)` | may | prior row #8 / original machine field #6 / source guard context C6 `true` via call O11 / actual O7 / delta 0 |
| G0 | 20 | 4 bytes | whole access |  | read | unknown (no typed use) | `((value:v2[unique:8689160:4] == const:1:4 && register:16:4 >u const:6:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))` | may | prior row #9 / original machine field #7 / source guard context C38 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` via call O11 / actual O7 / delta 0 |
| G0 | 20 | 4 bytes | whole access |  | write | integer (32 bits, must) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(value:v2[unique:8688904:4] == const:1:4 && register:16:4 >=u const:5:4)` | may | prior row #8 / original machine field #6 / source guard context C6 `true` via call O11 / actual O7 / delta 0 |
| G1 | 20 | 4 bytes | whole access |  | read | unknown (no typed use) | `((value:v2[unique:8688904:4] == const:1:4 && register:16:4 >=u const:5:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))` | may | prior row #9 / original machine field #7 / source guard context C38 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` via call O11 / actual O7 / delta 0 |
| G1 | 20 | 4 bytes | whole access |  | write | integer (32 bits, must) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | machine observation |
| G2 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G2 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(value:v2[unique:8688648:4] == const:1:4 && register:16:4 >=u const:6:4)` | may | prior row #8 / original machine field #6 / source guard context C6 `true` via call O11 / actual O7 / delta 0 |
| G2 | 20 | 4 bytes | whole access |  | read | unknown (no typed use) | `((value:v2[unique:8688648:4] == const:1:4 && register:16:4 >=u const:6:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))` | may | prior row #9 / original machine field #7 / source guard context C38 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` via call O11 / actual O7 / delta 0 |
| G2 | 20 | 4 bytes | whole access |  | write | integer (32 bits, must) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | must | machine observation |
| G3 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G3 | 20 | 4 bytes | whole access |  | read | unknown (no typed use) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | machine observation |
| G12 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | may | prior row #6 / original machine field #6 / source guard context C6 `true` via call O1 / actual O9223372036854775926 / delta 0 |
| G12 | 20 | 4 bytes | whole access |  | read | unknown (no typed use) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | may | prior row #7 / original machine field #7 / source guard context C38 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` via call O1 / actual O9223372036854775926 / delta 0 |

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

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O18 (stronger_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (stronger_subtractive_range_caller / op2)` |
| `O18 (stronger_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (stronger_subtractive_range_caller / op2)` |
| `O12 (stronger_subtractive_range_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (stronger_subtractive_range_caller / op2)` |
| `O12 (stronger_subtractive_range_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (stronger_subtractive_range_caller / op2)` |
| `O18 (stronger_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | `O8 (stronger_subtractive_range_caller / op9)` |
| `O18 (stronger_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | `O8 (stronger_subtractive_range_caller / op9)` |
| `O16 (stronger_subtractive_range_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | `O8 (stronger_subtractive_range_caller / op9)` |
| `O16 (stronger_subtractive_range_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | `O8 (stronger_subtractive_range_caller / op9)` |
| `O47 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O30 (weak_subtractive_range_caller / op2)` |
| `O47 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O30 (weak_subtractive_range_caller / op2)` |
| `O41 (weak_subtractive_range_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O30 (weak_subtractive_range_caller / op2)` |
| `O41 (weak_subtractive_range_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O30 (weak_subtractive_range_caller / op2)` |
| `O47 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O37 (weak_subtractive_range_caller / op9)` |
| `O47 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O37 (weak_subtractive_range_caller / op9)` |
| `O45 (weak_subtractive_range_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O37 (weak_subtractive_range_caller / op9)` |
| `O45 (weak_subtractive_range_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O37 (weak_subtractive_range_caller / op9)` |
| `O80 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O63 (bounded_subtractive_range_caller / op2)` |
| `O80 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O63 (bounded_subtractive_range_caller / op2)` |
| `O74 (bounded_subtractive_range_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O63 (bounded_subtractive_range_caller / op2)` |
| `O74 (bounded_subtractive_range_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O63 (bounded_subtractive_range_caller / op2)` |
| `O80 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O70 (bounded_subtractive_range_caller / op9)` |
| `O80 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O70 (bounded_subtractive_range_caller / op9)` |
| `O78 (bounded_subtractive_range_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O70 (bounded_subtractive_range_caller / op9)` |
| `O78 (bounded_subtractive_range_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O70 (bounded_subtractive_range_caller / op9)` |
| `O108 (subtract_range_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C6 / `true` | `O92 (subtract_range_reader / op2)` |
| `O108 (subtract_range_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C6 / `true` | `O92 (subtract_range_reader / op2)` |
| `O102 (subtract_range_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C6 / `true` | `O92 (subtract_range_reader / op2)` |
| `O102 (subtract_range_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C6 / `true` | `O92 (subtract_range_reader / op2)` |
| `O108 (subtract_range_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O99 (subtract_range_reader / op9)` |
| `O108 (subtract_range_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O99 (subtract_range_reader / op9)` |
| `O106 (subtract_range_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O99 (subtract_range_reader / op9)` |
| `O106 (subtract_range_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O99 (subtract_range_reader / op9)` |
| `O14 (stronger_subtractive_range_caller / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O2 (stronger_subtractive_range_caller / op3)` |
| `O13 (stronger_subtractive_range_caller / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O2 (stronger_subtractive_range_caller / op3)` |
| `O14 (stronger_subtractive_range_caller / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O3 (stronger_subtractive_range_caller / op4)` |
| `O15 (stronger_subtractive_range_caller / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O5 (stronger_subtractive_range_caller / op6)` |
| `O24 (stronger_subtractive_range_caller / V13)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O5 (stronger_subtractive_range_caller / op6)` |
| `O15 (stronger_subtractive_range_caller / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O6 (stronger_subtractive_range_caller / op7)` |
| `O17 (stronger_subtractive_range_caller / V6)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O9 (stronger_subtractive_range_caller / op10)` |
| `O24 (stronger_subtractive_range_caller / V13)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O9 (stronger_subtractive_range_caller / op10)` |
| `O43 (weak_subtractive_range_caller / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O31 (weak_subtractive_range_caller / op3)` |
| `O42 (weak_subtractive_range_caller / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O31 (weak_subtractive_range_caller / op3)` |
| `O43 (weak_subtractive_range_caller / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O32 (weak_subtractive_range_caller / op4)` |
| `O44 (weak_subtractive_range_caller / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O34 (weak_subtractive_range_caller / op6)` |
| `O53 (weak_subtractive_range_caller / V13)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O34 (weak_subtractive_range_caller / op6)` |
| `O44 (weak_subtractive_range_caller / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O35 (weak_subtractive_range_caller / op7)` |
| `O46 (weak_subtractive_range_caller / V6)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O38 (weak_subtractive_range_caller / op10)` |
| `O53 (weak_subtractive_range_caller / V13)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O38 (weak_subtractive_range_caller / op10)` |
| `O76 (bounded_subtractive_range_caller / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O64 (bounded_subtractive_range_caller / op3)` |
| `O75 (bounded_subtractive_range_caller / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O64 (bounded_subtractive_range_caller / op3)` |
| `O76 (bounded_subtractive_range_caller / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O65 (bounded_subtractive_range_caller / op4)` |
| `O77 (bounded_subtractive_range_caller / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O67 (bounded_subtractive_range_caller / op6)` |
| `O86 (bounded_subtractive_range_caller / V13)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O67 (bounded_subtractive_range_caller / op6)` |
| `O77 (bounded_subtractive_range_caller / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O68 (bounded_subtractive_range_caller / op7)` |
| `O79 (bounded_subtractive_range_caller / V6)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O71 (bounded_subtractive_range_caller / op10)` |
| `O86 (bounded_subtractive_range_caller / V13)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O71 (bounded_subtractive_range_caller / op10)` |
| `O104 (subtract_range_reader / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O93 (subtract_range_reader / op3)` |
| `O103 (subtract_range_reader / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O93 (subtract_range_reader / op3)` |
| `O104 (subtract_range_reader / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O94 (subtract_range_reader / op4)` |
| `O105 (subtract_range_reader / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O96 (subtract_range_reader / op6)` |
| `O114 (subtract_range_reader / V13)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O96 (subtract_range_reader / op6)` |
| `O105 (subtract_range_reader / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O97 (subtract_range_reader / op7)` |
| `O12 (stronger_subtractive_range_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (stronger_subtractive_range_caller / op2)` |
| `O16 (stronger_subtractive_range_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | `O8 (stronger_subtractive_range_caller / op9)` |
| `O28 (stronger_subtractive_range_caller / V17)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O10 (stronger_subtractive_range_caller / op11)` |
| `O41 (weak_subtractive_range_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O30 (weak_subtractive_range_caller / op2)` |
| `O45 (weak_subtractive_range_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O37 (weak_subtractive_range_caller / op9)` |
| `O57 (weak_subtractive_range_caller / V17)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O39 (weak_subtractive_range_caller / op11)` |
| `O60 (subtract_range_relay / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O58 (subtract_range_relay / op1)` |
| `O74 (bounded_subtractive_range_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O63 (bounded_subtractive_range_caller / op2)` |
| `O78 (bounded_subtractive_range_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O70 (bounded_subtractive_range_caller / op9)` |
| `O90 (bounded_subtractive_range_caller / V17)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O72 (bounded_subtractive_range_caller / op11)` |
| `O102 (subtract_range_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C6 / `true` | `O92 (subtract_range_reader / op2)` |
| `O106 (subtract_range_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O99 (subtract_range_reader / op9)` |
| `O118 (subtract_range_relay / V9223372036854775926)` | data pointer | 64 bits | whole value | lower alternative | none | may | C8 / `callsite(psm-function-sha256-v1-2d63137de0a1175c5fe9808b33b2fc7ad9e3cd53d25f5826f2d61e08c2ddb7ed,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >u const:6:4))` | `O10 (stronger_subtractive_range_caller / op11)` |
| `O118 (subtract_range_relay / V9223372036854775926)` | data pointer | 64 bits | whole value | lower alternative | none | may | C10 / `callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))` | `O39 (weak_subtractive_range_caller / op11)` |
| `O118 (subtract_range_relay / V9223372036854775926)` | data pointer | 64 bits | whole value | lower alternative | none | may | C13 / `callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))` | `O72 (bounded_subtractive_range_caller / op11)` |
| `O118 (subtract_range_relay / V9223372036854775926)` | data pointer | 64 bits | whole value | upper requirement | none | may | C12 / `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` | `O58 (subtract_range_relay / op1)` |
| `O18 (stronger_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (stronger_subtractive_range_caller / op2)` |
| `O18 (stronger_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | `O8 (stronger_subtractive_range_caller / op9)` |
| `O47 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O30 (weak_subtractive_range_caller / op2)` |
| `O47 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O37 (weak_subtractive_range_caller / op9)` |
| `O80 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O63 (bounded_subtractive_range_caller / op2)` |
| `O80 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O70 (bounded_subtractive_range_caller / op9)` |
| `O108 (subtract_range_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C6 / `true` | `O92 (subtract_range_reader / op2)` |
| `O108 (subtract_range_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O99 (subtract_range_reader / op9)` |
| `O108 (subtract_range_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C12 / `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` | `O58 (subtract_range_relay / op1)` |
| `O18 (stronger_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C8 / `callsite(psm-function-sha256-v1-2d63137de0a1175c5fe9808b33b2fc7ad9e3cd53d25f5826f2d61e08c2ddb7ed,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >u const:6:4))` | `O10 (stronger_subtractive_range_caller / op11)` |
| `O47 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C10 / `callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))` | `O39 (weak_subtractive_range_caller / op11)` |
| `O80 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C13 / `callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))` | `O72 (bounded_subtractive_range_caller / op11)` |
| `O118 (subtract_range_relay / V9223372036854775926)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C12 / `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` | `O58 (subtract_range_relay / op1)` |
| `O102 (subtract_range_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `true` | `O92 (subtract_range_reader / op2)` |
| `O106 (subtract_range_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O99 (subtract_range_reader / op9)` |
| `O18 (stronger_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C8 / `callsite(psm-function-sha256-v1-2d63137de0a1175c5fe9808b33b2fc7ad9e3cd53d25f5826f2d61e08c2ddb7ed,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >u const:6:4))` | `O10 (stronger_subtractive_range_caller / op11)` |
| `O47 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C10 / `callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))` | `O39 (weak_subtractive_range_caller / op11)` |
| `O80 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C13 / `callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))` | `O72 (bounded_subtractive_range_caller / op11)` |
| `O12 (stronger_subtractive_range_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | `O0 (stronger_subtractive_range_caller / op1)` |
| `O12 (stronger_subtractive_range_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C8 / `callsite(psm-function-sha256-v1-2d63137de0a1175c5fe9808b33b2fc7ad9e3cd53d25f5826f2d61e08c2ddb7ed,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >u const:6:4))` | `O0 (stronger_subtractive_range_caller / op1)` |
| `O16 (stronger_subtractive_range_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C17 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | `O7 (stronger_subtractive_range_caller / op8)` |
| `O16 (stronger_subtractive_range_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C18 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | `O7 (stronger_subtractive_range_caller / op8)` |
| `O16 (stronger_subtractive_range_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C19 / `(callsite(psm-function-sha256-v1-2d63137de0a1175c5fe9808b33b2fc7ad9e3cd53d25f5826f2d61e08c2ddb7ed,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >u const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4))` | `O7 (stronger_subtractive_range_caller / op8)` |
| `O18 (stronger_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C17 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | `O7 (stronger_subtractive_range_caller / op8)` |
| `O18 (stronger_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C18 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | `O7 (stronger_subtractive_range_caller / op8)` |
| `O18 (stronger_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C19 / `(callsite(psm-function-sha256-v1-2d63137de0a1175c5fe9808b33b2fc7ad9e3cd53d25f5826f2d61e08c2ddb7ed,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >u const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4))` | `O7 (stronger_subtractive_range_caller / op8)` |
| `O41 (weak_subtractive_range_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O29 (weak_subtractive_range_caller / op1)` |
| `O41 (weak_subtractive_range_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C10 / `callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))` | `O29 (weak_subtractive_range_caller / op1)` |
| `O45 (weak_subtractive_range_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C22 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O36 (weak_subtractive_range_caller / op8)` |
| `O45 (weak_subtractive_range_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C23 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O36 (weak_subtractive_range_caller / op8)` |
| `O45 (weak_subtractive_range_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C24 / `(callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))` | `O36 (weak_subtractive_range_caller / op8)` |
| `O47 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C22 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O36 (weak_subtractive_range_caller / op8)` |
| `O47 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C23 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O36 (weak_subtractive_range_caller / op8)` |
| `O47 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C24 / `(callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))` | `O36 (weak_subtractive_range_caller / op8)` |
| `O74 (bounded_subtractive_range_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O62 (bounded_subtractive_range_caller / op1)` |
| `O74 (bounded_subtractive_range_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C13 / `callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))` | `O62 (bounded_subtractive_range_caller / op1)` |
| `O78 (bounded_subtractive_range_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C27 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O69 (bounded_subtractive_range_caller / op8)` |
| `O78 (bounded_subtractive_range_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C28 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O69 (bounded_subtractive_range_caller / op8)` |
| `O78 (bounded_subtractive_range_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C29 / `(callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4))` | `O69 (bounded_subtractive_range_caller / op8)` |
| `O80 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C27 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O69 (bounded_subtractive_range_caller / op8)` |
| `O80 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C28 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O69 (bounded_subtractive_range_caller / op8)` |
| `O80 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C29 / `(callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4))` | `O69 (bounded_subtractive_range_caller / op8)` |
| `O102 (subtract_range_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O91 (subtract_range_reader / op1)` |
| `O102 (subtract_range_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C12 / `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` | `O91 (subtract_range_reader / op1)` |
| `O106 (subtract_range_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C32 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O98 (subtract_range_reader / op8)` |
| `O106 (subtract_range_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C33 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O98 (subtract_range_reader / op8)` |
| `O106 (subtract_range_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C34 / `(callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)) && (((true && value:v2[unique:8688136:4] == const:1:4) && register:16:4 >=u const:5:4))` | `O98 (subtract_range_reader / op8)` |
| `O108 (subtract_range_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C12 / `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` | `O91 (subtract_range_reader / op1)` |
| `O108 (subtract_range_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C32 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O98 (subtract_range_reader / op8)` |
| `O108 (subtract_range_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C33 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O98 (subtract_range_reader / op8)` |
| `O108 (subtract_range_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C34 / `(callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)) && (((true && value:v2[unique:8688136:4] == const:1:4) && register:16:4 >=u const:5:4))` | `O98 (subtract_range_reader / op8)` |
| `O18 (stronger_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | `O0 (stronger_subtractive_range_caller / op1)` |
| `O18 (stronger_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C17 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | `O7 (stronger_subtractive_range_caller / op8)` |
| `O18 (stronger_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C18 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | `O7 (stronger_subtractive_range_caller / op8)` |
| `O18 (stronger_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C19 / `(callsite(psm-function-sha256-v1-2d63137de0a1175c5fe9808b33b2fc7ad9e3cd53d25f5826f2d61e08c2ddb7ed,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >u const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4))` | `O7 (stronger_subtractive_range_caller / op8)` |
| `O47 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O29 (weak_subtractive_range_caller / op1)` |
| `O47 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C22 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O36 (weak_subtractive_range_caller / op8)` |
| `O47 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C23 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O36 (weak_subtractive_range_caller / op8)` |
| `O47 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C24 / `(callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))` | `O36 (weak_subtractive_range_caller / op8)` |
| `O80 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O62 (bounded_subtractive_range_caller / op1)` |
| `O80 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C27 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O69 (bounded_subtractive_range_caller / op8)` |
| `O80 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C28 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O69 (bounded_subtractive_range_caller / op8)` |
| `O80 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C29 / `(callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4))` | `O69 (bounded_subtractive_range_caller / op8)` |
| `O108 (subtract_range_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C12 / `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` | `O91 (subtract_range_reader / op1)` |
| `O108 (subtract_range_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C32 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O98 (subtract_range_reader / op8)` |
| `O108 (subtract_range_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C33 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O98 (subtract_range_reader / op8)` |
| `O108 (subtract_range_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C34 / `(callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)) && (((true && value:v2[unique:8688136:4] == const:1:4) && register:16:4 >=u const:5:4))` | `O98 (subtract_range_reader / op8)` |
| `O102 (subtract_range_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C7 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O91 (subtract_range_reader / op1)` |
| `O106 (subtract_range_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C32 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O98 (subtract_range_reader / op8)` |
| `O106 (subtract_range_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | may | C33 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O98 (subtract_range_reader / op8)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #6 / local observation / subtract_range_reader / G3 +0x8 / 4 bytes / operation subtract_range_reader O2 / constant address / original guard C6 `true` | field #8 / subtract_range_relay / G12 +0x8 / 4 bytes (delta +0x0, may; constant address; context C39: true) | subtract_range_relay O9223372036854775926 -> subtract_range_reader O7 | C12 / subtract_range_relay / `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` |
| field #7 / local observation / subtract_range_reader / G3 +0x14 / 4 bytes / operation subtract_range_reader O9 / constant address / original guard C38 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | field #9 / subtract_range_relay / G12 +0x14 / 4 bytes (delta +0x0, may; constant address; context C40: ((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)) | subtract_range_relay O9223372036854775926 -> subtract_range_reader O7 | C12 / subtract_range_relay / `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` |
| field #8 / immediate parent #6 / subtract_range_relay / G12 +0x8 / 4 bytes / operation subtract_range_reader O2 / constant address / original guard C6 `true` | field #10 / stronger_subtractive_range_caller / G0 +0x8 / 4 bytes (delta +0x0, may; constant address; context C41: (value:v2[unique:8689160:4] == const:1:4 && register:16:4 >u const:6:4)) | stronger_subtractive_range_caller O7 -> subtract_range_relay O9223372036854775926 | C8 / stronger_subtractive_range_caller / `callsite(psm-function-sha256-v1-2d63137de0a1175c5fe9808b33b2fc7ad9e3cd53d25f5826f2d61e08c2ddb7ed,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >u const:6:4))` |
| field #8 / immediate parent #6 / subtract_range_relay / G12 +0x8 / 4 bytes / operation subtract_range_reader O2 / constant address / original guard C6 `true` | field #11 / weak_subtractive_range_caller / G1 +0x8 / 4 bytes (delta +0x0, may; constant address; context C42: (value:v2[unique:8688904:4] == const:1:4 && register:16:4 >=u const:5:4)) | weak_subtractive_range_caller O7 -> subtract_range_relay O9223372036854775926 | C10 / weak_subtractive_range_caller / `callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))` |
| field #8 / immediate parent #6 / subtract_range_relay / G12 +0x8 / 4 bytes / operation subtract_range_reader O2 / constant address / original guard C6 `true` | field #12 / bounded_subtractive_range_caller / G2 +0x8 / 4 bytes (delta +0x0, may; constant address; context C43: (value:v2[unique:8688648:4] == const:1:4 && register:16:4 >=u const:6:4)) | bounded_subtractive_range_caller O7 -> subtract_range_relay O9223372036854775926 | C13 / bounded_subtractive_range_caller / `callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))` |
| field #9 / immediate parent #7 / subtract_range_relay / G12 +0x14 / 4 bytes / operation subtract_range_reader O9 / constant address / original guard C38 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | field #13 / stronger_subtractive_range_caller / G0 +0x14 / 4 bytes (delta +0x0, may; constant address; context C44: ((value:v2[unique:8689160:4] == const:1:4 && register:16:4 >u const:6:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))) | stronger_subtractive_range_caller O7 -> subtract_range_relay O9223372036854775926 | C8 / stronger_subtractive_range_caller / `callsite(psm-function-sha256-v1-2d63137de0a1175c5fe9808b33b2fc7ad9e3cd53d25f5826f2d61e08c2ddb7ed,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >u const:6:4))` |
| field #9 / immediate parent #7 / subtract_range_relay / G12 +0x14 / 4 bytes / operation subtract_range_reader O9 / constant address / original guard C38 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | field #14 / weak_subtractive_range_caller / G1 +0x14 / 4 bytes (delta +0x0, may; constant address; context C45: ((value:v2[unique:8688904:4] == const:1:4 && register:16:4 >=u const:5:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))) | weak_subtractive_range_caller O7 -> subtract_range_relay O9223372036854775926 | C10 / weak_subtractive_range_caller / `callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))` |
| field #9 / immediate parent #7 / subtract_range_relay / G12 +0x14 / 4 bytes / operation subtract_range_reader O9 / constant address / original guard C38 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | field #15 / bounded_subtractive_range_caller / G2 +0x14 / 4 bytes (delta +0x0, may; constant address; context C46: ((value:v2[unique:8688648:4] == const:1:4 && register:16:4 >=u const:6:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))) | bounded_subtractive_range_caller O7 -> subtract_range_relay O9223372036854775926 | C13 / bounded_subtractive_range_caller / `callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e2 | `==` | O13 (32) | O21 (32) | O2 | may |
| C1 | 0 | yes | F0 | - | B3 | e5 | `> unsigned` | O24 (32) | O25 (32) | O5 | may |
| C3 | 0 | yes | F1 | - | B1 | e2 | `==` | O42 (32) | O50 (32) | O31 | may |
| C3 | 0 | yes | F1 | - | B3 | e5 | `>= unsigned` | O53 (32) | O54 (32) | O34 | may |
| C5 | 0 | yes | F3 | - | B1 | e2 | `==` | O75 (32) | O83 (32) | O64 | may |
| C5 | 0 | yes | F3 | - | B3 | e5 | `>= unsigned` | O86 (32) | O87 (32) | O67 | may |
| C7 | 0 | yes | F4 | - | B1 | e2 | `==` | O103 (32) | O111 (32) | O93 | may |
| C7 | 0 | yes | F4 | - | B3 | e5 | `>= unsigned` | O114 (32) | O115 (32) | O96 | may |
| C8 | 0 | yes | F0 | O13 | B1 | e2 | `==` | O13 (32) | O21 (32) | O2 | may |
| C8 | 0 | yes | F0 | O13 | B3 | e5 | `> unsigned` | O24 (32) | O25 (32) | O5 | may |
| C9 | 0 | yes | F0 | O13 | B1 | e2 | `==` | O13 (32) | O21 (32) | O2 | may |
| C9 | 0 | yes | F0 | O13 | B3 | e5 | `> unsigned` | O24 (32) | O25 (32) | O5 | may |
| C10 | 0 | yes | F1 | O42 | B1 | e2 | `==` | O42 (32) | O50 (32) | O31 | may |
| C10 | 0 | yes | F1 | O42 | B3 | e5 | `>= unsigned` | O53 (32) | O54 (32) | O34 | may |
| C11 | 0 | yes | F1 | O42 | B1 | e2 | `==` | O42 (32) | O50 (32) | O31 | may |
| C11 | 0 | yes | F1 | O42 | B3 | e5 | `>= unsigned` | O53 (32) | O54 (32) | O34 | may |
| C12 | 0 | yes | F2 | O108 | - | - | No typed atoms | - | - | - | - |
| C13 | 0 | yes | F3 | O75 | B1 | e2 | `==` | O75 (32) | O83 (32) | O64 | may |
| C13 | 0 | yes | F3 | O75 | B3 | e5 | `>= unsigned` | O86 (32) | O87 (32) | O67 | may |
| C14 | 0 | yes | F3 | O75 | B1 | e2 | `==` | O75 (32) | O83 (32) | O64 | may |
| C14 | 0 | yes | F3 | O75 | B3 | e5 | `>= unsigned` | O86 (32) | O87 (32) | O67 | may |
| C16 | 0 | yes | F0 | - | B1 | e2 | `==` | O13 (32) | O21 (32) | O2 | may |
| C16 | 0 | yes | F0 | - | B3 | e5 | `> unsigned` | O24 (32) | O25 (32) | O5 | may |
| C17 | 0 | yes | F0 | - | B1 | e2 | `==` | O13 (32) | O21 (32) | O2 | may |
| C17 | 0 | yes | F0 | - | B3 | e5 | `> unsigned` | O24 (32) | O25 (32) | O5 | may |
| C18 | 0 | yes | F0 | - | B1 | e2 | `==` | O13 (32) | O21 (32) | O2 | may |
| C18 | 0 | yes | F0 | - | B3 | e5 | `> unsigned` | O24 (32) | O25 (32) | O5 | may |
| C19 | 0 | yes | F0 | - | B1 | e2 | `==` | O13 (32) | O21 (32) | O2 | may |
| C19 | 0 | yes | F0 | - | B3 | e5 | `> unsigned` | O24 (32) | O25 (32) | O5 | may |
| C21 | 0 | yes | F1 | - | B1 | e2 | `==` | O42 (32) | O50 (32) | O31 | may |
| C21 | 0 | yes | F1 | - | B3 | e5 | `>= unsigned` | O53 (32) | O54 (32) | O34 | may |
| C22 | 0 | yes | F1 | - | B1 | e2 | `==` | O42 (32) | O50 (32) | O31 | may |
| C22 | 0 | yes | F1 | - | B3 | e5 | `>= unsigned` | O53 (32) | O54 (32) | O34 | may |
| C23 | 0 | yes | F1 | - | B1 | e2 | `==` | O42 (32) | O50 (32) | O31 | may |
| C23 | 0 | yes | F1 | - | B3 | e5 | `>= unsigned` | O53 (32) | O54 (32) | O34 | may |
| C24 | 0 | yes | F1 | - | B1 | e2 | `==` | O42 (32) | O50 (32) | O31 | may |
| C24 | 0 | yes | F1 | - | B3 | e5 | `>= unsigned` | O53 (32) | O54 (32) | O34 | may |
| C26 | 0 | yes | F3 | - | B1 | e2 | `==` | O75 (32) | O83 (32) | O64 | may |
| C26 | 0 | yes | F3 | - | B3 | e5 | `>= unsigned` | O86 (32) | O87 (32) | O67 | may |
| C27 | 0 | yes | F3 | - | B1 | e2 | `==` | O75 (32) | O83 (32) | O64 | may |
| C27 | 0 | yes | F3 | - | B3 | e5 | `>= unsigned` | O86 (32) | O87 (32) | O67 | may |
| C28 | 0 | yes | F3 | - | B1 | e2 | `==` | O75 (32) | O83 (32) | O64 | may |
| C28 | 0 | yes | F3 | - | B3 | e5 | `>= unsigned` | O86 (32) | O87 (32) | O67 | may |
| C29 | 0 | yes | F3 | - | B1 | e2 | `==` | O75 (32) | O83 (32) | O64 | may |
| C29 | 0 | yes | F3 | - | B3 | e5 | `>= unsigned` | O86 (32) | O87 (32) | O67 | may |
| C31 | 0 | yes | F4 | - | B1 | e2 | `==` | O103 (32) | O111 (32) | O93 | may |
| C31 | 0 | yes | F4 | - | B3 | e5 | `>= unsigned` | O114 (32) | O115 (32) | O96 | may |
| C32 | 0 | yes | F4 | - | B1 | e2 | `==` | O103 (32) | O111 (32) | O93 | may |
| C32 | 0 | yes | F4 | - | B3 | e5 | `>= unsigned` | O114 (32) | O115 (32) | O96 | may |
| C33 | 0 | yes | F4 | - | B1 | e2 | `==` | O103 (32) | O111 (32) | O93 | may |
| C33 | 0 | yes | F4 | - | B3 | e5 | `>= unsigned` | O114 (32) | O115 (32) | O96 | may |
| C35 | 0 | yes | F0 | O18 | B1 | e2 | `==` | O13 (32) | O21 (32) | O2 | may |
| C35 | 0 | yes | F0 | O18 | B3 | e5 | `> unsigned` | O24 (32) | O25 (32) | O5 | may |
| C36 | 0 | yes | F1 | O47 | B1 | e2 | `==` | O42 (32) | O50 (32) | O31 | may |
| C36 | 0 | yes | F1 | O47 | B3 | e5 | `>= unsigned` | O53 (32) | O54 (32) | O34 | may |
| C37 | 0 | yes | F3 | O80 | B1 | e2 | `==` | O75 (32) | O83 (32) | O64 | may |
| C37 | 0 | yes | F3 | O80 | B3 | e5 | `>= unsigned` | O86 (32) | O87 (32) | O67 | may |
| C38 | 0 | yes | F4 | O108 | B1 | e2 | `==` | O103 (32) | O111 (32) | O93 | may |
| C38 | 0 | yes | F4 | O108 | B3 | e5 | `>= unsigned` | O114 (32) | O115 (32) | O96 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C34 | C12 | subtract_range_relay / F2 | `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` |
| C34 | C31 | subtract_range_reader / F4 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` |
| C39 | C6 | subtract_range_reader / F4 | `true` |
| C39 | C12 | subtract_range_relay / F2 | `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` |
| C40 | C12 | subtract_range_relay / F2 | `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` |
| C40 | C38 | subtract_range_reader / F4 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` |
| C41 | C8 | stronger_subtractive_range_caller / F0 | `callsite(psm-function-sha256-v1-2d63137de0a1175c5fe9808b33b2fc7ad9e3cd53d25f5826f2d61e08c2ddb7ed,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >u const:6:4))` |
| C41 | C39 | function-neutral | `projected F2 AND(context#12, context#6)` |
| C42 | C10 | weak_subtractive_range_caller / F1 | `callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))` |
| C42 | C39 | function-neutral | `projected F2 AND(context#12, context#6)` |
| C43 | C13 | bounded_subtractive_range_caller / F3 | `callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))` |
| C43 | C39 | function-neutral | `projected F2 AND(context#12, context#6)` |
| C44 | C8 | stronger_subtractive_range_caller / F0 | `callsite(psm-function-sha256-v1-2d63137de0a1175c5fe9808b33b2fc7ad9e3cd53d25f5826f2d61e08c2ddb7ed,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >u const:6:4))` |
| C44 | C40 | function-neutral | `projected F2 AND(context#12, context#38)` |
| C45 | C10 | weak_subtractive_range_caller / F1 | `callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))` |
| C45 | C40 | function-neutral | `projected F2 AND(context#12, context#38)` |
| C46 | C13 | bounded_subtractive_range_caller / F3 | `callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))` |
| C46 | C40 | function-neutral | `projected F2 AND(context#12, context#38)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O118 | F2 | `register:0x8:8` |
| O119 | F2 | `register:0x10:4` |
```mermaid
flowchart LR
  O12["F0 / V1"]
  O13["F0 / V2"]
  O14["F0 / V3"]
  O15["F0 / V4"]
  O16["F0 / V5"]
  O17["F0 / V6"]
  O18["F0 / V7"]
  O19["F0 / V8"]
  O20["F0 / V9"]
  O21["F0 / V10"]
  O24["F0 / V13"]
  O25["F0 / V14"]
  O27["F0 / V16"]
  O41["F1 / V1"]
  O42["F1 / V2"]
  O43["F1 / V3"]
  O44["F1 / V4"]
  O45["F1 / V5"]
  O46["F1 / V6"]
  O47["F1 / V7"]
  O48["F1 / V8"]
  O49["F1 / V9"]
  O50["F1 / V10"]
  O53["F1 / V13"]
  O54["F1 / V14"]
  O56["F1 / V16"]
  O74["F3 / V1"]
  O75["F3 / V2"]
  O76["F3 / V3"]
  O77["F3 / V4"]
  O78["F3 / V5"]
  O79["F3 / V6"]
  O80["F3 / V7"]
  O81["F3 / V8"]
  O82["F3 / V9"]
  O83["F3 / V10"]
  O86["F3 / V13"]
  O87["F3 / V14"]
  O89["F3 / V16"]
  O102["F4 / V1"]
  O103["F4 / V2"]
  O104["F4 / V3"]
  O105["F4 / V4"]
  O106["F4 / V5"]
  O107["F4 / V6"]
  O108["F4 / V7"]
  O109["F4 / V8"]
  O110["F4 / V9"]
  O111["F4 / V10"]
  O114["F4 / V13"]
  O115["F4 / V14"]
  O117["F4 / V16"]
  O118["F2 / implicit input register:0x8:8"]
  O119["F2 / implicit input register:0x10:4"]
  O18 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O12
  O18 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O16
  O47 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O30| O41
  O47 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c3 / boundary O37| O45
  O80 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O63| O74
  O80 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c5 / boundary O70| O78
  O108 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O92| O102
  O108 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c7 / boundary O99| O106
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O12
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O12
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O13
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O13
  O13 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O14
  O21 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O14
  O24 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O15
  O25 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O15
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O16
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O16
  O24 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O17
  O24 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O9| O17
  O21 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O17
  O47 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O41
  O48 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O41
  O49 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O30| O42
  O41 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O30| O42
  O42 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O31| O43
  O50 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O31| O43
  O53 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O34| O44
  O54 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O34| O44
  O47 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O36| O45
  O56 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O36| O45
  O53 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O38| O46
  O53 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O38| O46
  O50 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O38| O46
  O80 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O62| O74
  O81 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O62| O74
  O82 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O63| O75
  O74 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O63| O75
  O75 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O64| O76
  O83 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O64| O76
  O86 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O67| O77
  O87 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O67| O77
  O80 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O69| O78
  O89 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O69| O78
  O86 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O71| O79
  O86 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O71| O79
  O83 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O71| O79
  O108 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O91| O102
  O109 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O91| O102
  O110 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O92| O103
  O102 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O92| O103
  O103 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O93| O104
  O111 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O93| O104
  O114 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O96| O105
  O115 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O96| O105
  O108 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O98| O106
  O117 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O98| O106
  O110 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O99| O107
  O106 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O99| O107
  O18 -.->|call argument / call argument transfer / 0..64 to 0..64 / c8 / boundary O10| O118
  O18 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c8 / boundary O10| O118
  O17 -.->|call argument / call argument transfer / 0..32 to 0..32 / c9 / boundary O10| O119
  O17 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c9 / boundary O10| O119
  O24 -.->|address expression / delta -1 bytes / address calculation / unspecified to unspecified / c9 / boundary O10| O17
  O47 -.->|call argument / call argument transfer / 0..64 to 0..64 / c10 / boundary O39| O118
  O47 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c10 / boundary O39| O118
  O46 -.->|call argument / call argument transfer / 0..32 to 0..32 / c11 / boundary O39| O119
  O46 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c11 / boundary O39| O119
  O53 -.->|address expression / delta -1 bytes / address calculation / unspecified to unspecified / c11 / boundary O39| O46
  O118 -.->|call argument / call argument transfer / 0..64 to 0..64 / c12 / boundary O58| O108
  O118 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c12 / boundary O58| O108
  O119 -.->|call argument / call argument transfer / 0..32 to 0..32 / c12 / boundary O58| O114
  O119 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c12 / boundary O58| O114
  O80 -.->|call argument / call argument transfer / 0..64 to 0..64 / c13 / boundary O72| O118
  O80 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c13 / boundary O72| O118
  O79 -.->|call argument / call argument transfer / 0..32 to 0..32 / c14 / boundary O72| O119
  O79 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c14 / boundary O72| O119
  O86 -.->|address expression / delta -1 bytes / address calculation / unspecified to unspecified / c14 / boundary O72| O79
  O18 -.->|same object / call argument transfer / 0..64 to 0..64 / c8 / boundary O10| O118
  O47 -.->|same object / call argument transfer / 0..64 to 0..64 / c10 / boundary O39| O118
  O118 -.->|same object / call argument transfer / 0..64 to 0..64 / c12 / boundary O58| O108
  O80 -.->|same object / call argument transfer / 0..64 to 0..64 / c13 / boundary O72| O118
  O18 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O12
  O18 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O16
  O47 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O30| O41
  O47 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c3 / boundary O37| O45
  O80 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O63| O74
  O80 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c5 / boundary O70| O78
  O108 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O92| O102
  O108 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c7 / boundary O99| O106
  O18 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O12
  O18 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O12
  O18 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O0| O12
  O18 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c17 / boundary O7| O16
  O18 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c18 / boundary O7| O16
  O18 -.->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c19 / boundary O7| O16
  O47 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O29| O41
  O47 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O29| O41
  O47 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c10 / boundary O29| O41
  O47 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c22 / boundary O36| O45
  O47 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c23 / boundary O36| O45
  O47 -.->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c24 / boundary O36| O45
  O80 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O62| O74
  O80 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O62| O74
  O80 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c13 / boundary O62| O74
  O80 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c27 / boundary O69| O78
  O80 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c28 / boundary O69| O78
  O80 -.->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c29 / boundary O69| O78
  O108 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O91| O102
  O108 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c7 / boundary O91| O102
  O108 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c12 / boundary O91| O102
  O108 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c32 / boundary O98| O106
  O108 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c33 / boundary O98| O106
  O108 -.->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c34 / boundary O98| O106
  O18 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O12
  O18 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O12
  O18 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O0| O12
  O18 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c17 / boundary O7| O16
  O18 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c18 / boundary O7| O16
  O18 -.->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c19 / boundary O7| O16
  O47 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O29| O41
  O47 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O29| O41
  O47 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c10 / boundary O29| O41
  O47 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c22 / boundary O36| O45
  O47 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c23 / boundary O36| O45
  O47 -.->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c24 / boundary O36| O45
  O80 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O62| O74
  O80 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O62| O74
  O80 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c13 / boundary O62| O74
  O80 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c27 / boundary O69| O78
  O80 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c28 / boundary O69| O78
  O80 -.->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c29 / boundary O69| O78
  O108 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O91| O102
  O108 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c7 / boundary O91| O102
  O108 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c12 / boundary O91| O102
  O108 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c32 / boundary O98| O106
  O108 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c33 / boundary O98| O106
  O108 -.->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c34 / boundary O98| O106
  O24 -.->|type assignability / unspecified / unspecified to unspecified / c35 / boundary none| O107
  O86 -.->|type assignability / unspecified / unspecified to unspecified / c37 / boundary none| O107
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O18 | unspecified | O12 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +20 bytes | address calculation | O18 | unspecified | O16 | unspecified | 1 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | must | 8 |
| address expression / delta +8 bytes | address calculation | O47 | unspecified | O41 | unspecified | 2 | `true` | must | 30 |
| address expression / delta +20 bytes | address calculation | O47 | unspecified | O45 | unspecified | 3 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 37 |
| address expression / delta +8 bytes | address calculation | O80 | unspecified | O74 | unspecified | 4 | `true` | must | 63 |
| address expression / delta +20 bytes | address calculation | O80 | unspecified | O78 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | must | 70 |
| address expression / delta +8 bytes | address calculation | O108 | unspecified | O102 | unspecified | 6 | `true` | must | 92 |
| address expression / delta +20 bytes | address calculation | O108 | unspecified | O106 | unspecified | 7 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 99 |
| computed dependency | address calculation | O18 | unspecified | O12 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O19 | unspecified | O12 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O20 | unspecified | O13 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O12 | unspecified | O13 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O13 | unspecified | O14 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O21 | unspecified | O14 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O24 | unspecified | O15 | unspecified | - | `true` | may | 5 |
| computed dependency | computed | O25 | unspecified | O15 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O18 | unspecified | O16 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O27 | unspecified | O16 | unspecified | - | `true` | may | 7 |
| computed dependency | computed | O24 | unspecified | O17 | unspecified | - | `true` | may | 9 |
| semantic quantity | computed | O24 | unspecified | O17 | unspecified | - | `true` | hypothesis | 9 |
| computed dependency | computed | O21 | unspecified | O17 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O47 | unspecified | O41 | unspecified | - | `true` | may | 29 |
| computed dependency | address calculation | O48 | unspecified | O41 | unspecified | - | `true` | may | 29 |
| computed dependency | memory load | O49 | unspecified | O42 | unspecified | - | `true` | may | 30 |
| computed dependency | memory load | O41 | unspecified | O42 | unspecified | - | `true` | may | 30 |
| computed dependency | computed | O42 | unspecified | O43 | unspecified | - | `true` | may | 31 |
| computed dependency | computed | O50 | unspecified | O43 | unspecified | - | `true` | may | 31 |
| computed dependency | computed | O53 | unspecified | O44 | unspecified | - | `true` | may | 34 |
| computed dependency | computed | O54 | unspecified | O44 | unspecified | - | `true` | may | 34 |
| computed dependency | address calculation | O47 | unspecified | O45 | unspecified | - | `true` | may | 36 |
| computed dependency | address calculation | O56 | unspecified | O45 | unspecified | - | `true` | may | 36 |
| computed dependency | computed | O53 | unspecified | O46 | unspecified | - | `true` | may | 38 |
| semantic quantity | computed | O53 | unspecified | O46 | unspecified | - | `true` | hypothesis | 38 |
| computed dependency | computed | O50 | unspecified | O46 | unspecified | - | `true` | may | 38 |
| computed dependency | address calculation | O80 | unspecified | O74 | unspecified | - | `true` | may | 62 |
| computed dependency | address calculation | O81 | unspecified | O74 | unspecified | - | `true` | may | 62 |
| computed dependency | memory load | O82 | unspecified | O75 | unspecified | - | `true` | may | 63 |
| computed dependency | memory load | O74 | unspecified | O75 | unspecified | - | `true` | may | 63 |
| computed dependency | computed | O75 | unspecified | O76 | unspecified | - | `true` | may | 64 |
| computed dependency | computed | O83 | unspecified | O76 | unspecified | - | `true` | may | 64 |
| computed dependency | computed | O86 | unspecified | O77 | unspecified | - | `true` | may | 67 |
| computed dependency | computed | O87 | unspecified | O77 | unspecified | - | `true` | may | 67 |
| computed dependency | address calculation | O80 | unspecified | O78 | unspecified | - | `true` | may | 69 |
| computed dependency | address calculation | O89 | unspecified | O78 | unspecified | - | `true` | may | 69 |
| computed dependency | computed | O86 | unspecified | O79 | unspecified | - | `true` | may | 71 |
| semantic quantity | computed | O86 | unspecified | O79 | unspecified | - | `true` | hypothesis | 71 |
| computed dependency | computed | O83 | unspecified | O79 | unspecified | - | `true` | may | 71 |
| computed dependency | address calculation | O108 | unspecified | O102 | unspecified | - | `true` | may | 91 |
| computed dependency | address calculation | O109 | unspecified | O102 | unspecified | - | `true` | may | 91 |
| computed dependency | memory load | O110 | unspecified | O103 | unspecified | - | `true` | may | 92 |
| computed dependency | memory load | O102 | unspecified | O103 | unspecified | - | `true` | may | 92 |
| computed dependency | computed | O103 | unspecified | O104 | unspecified | - | `true` | may | 93 |
| computed dependency | computed | O111 | unspecified | O104 | unspecified | - | `true` | may | 93 |
| computed dependency | computed | O114 | unspecified | O105 | unspecified | - | `true` | may | 96 |
| computed dependency | computed | O115 | unspecified | O105 | unspecified | - | `true` | may | 96 |
| computed dependency | address calculation | O108 | unspecified | O106 | unspecified | - | `true` | may | 98 |
| computed dependency | address calculation | O117 | unspecified | O106 | unspecified | - | `true` | may | 98 |
| computed dependency | memory load | O110 | unspecified | O107 | unspecified | - | `true` | may | 99 |
| computed dependency | memory load | O106 | unspecified | O107 | unspecified | - | `true` | may | 99 |
| call argument | call argument transfer | O18 | [0,64) | O118 | [0,64) | 8 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 >u const:6:4)` | may | 10 |
| exact bits | call argument transfer | O18 | [0,64) | O118 | [0,64) | 8 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 >u const:6:4)` | may | 10 |
| call argument | call argument transfer | O17 | [0,32) | O119 | [0,32) | 9 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | may | 10 |
| exact bits | call argument transfer | O17 | [0,32) | O119 | [0,32) | 9 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | may | 10 |
| address expression / delta -1 bytes | address calculation | O24 | unspecified | O17 | unspecified | 9 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | may | 10 |
| call argument | call argument transfer | O47 | [0,64) | O118 | [0,64) | 10 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4)` | may | 39 |
| exact bits | call argument transfer | O47 | [0,64) | O118 | [0,64) | 10 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4)` | may | 39 |
| call argument | call argument transfer | O46 | [0,32) | O119 | [0,32) | 11 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | may | 39 |
| exact bits | call argument transfer | O46 | [0,32) | O119 | [0,32) | 11 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | may | 39 |
| address expression / delta -1 bytes | address calculation | O53 | unspecified | O46 | unspecified | 11 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | may | 39 |
| call argument | call argument transfer | O118 | [0,64) | O108 | [0,64) | 12 | `true` | may | 58 |
| exact bits | call argument transfer | O118 | [0,64) | O108 | [0,64) | 12 | `true` | may | 58 |
| call argument | call argument transfer | O119 | [0,32) | O114 | [0,32) | 12 | `true` | may | 58 |
| exact bits | call argument transfer | O119 | [0,32) | O114 | [0,32) | 12 | `true` | may | 58 |
| call argument | call argument transfer | O80 | [0,64) | O118 | [0,64) | 13 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4)` | may | 72 |
| exact bits | call argument transfer | O80 | [0,64) | O118 | [0,64) | 13 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4)` | may | 72 |
| call argument | call argument transfer | O79 | [0,32) | O119 | [0,32) | 14 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | may | 72 |
| exact bits | call argument transfer | O79 | [0,32) | O119 | [0,32) | 14 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | may | 72 |
| address expression / delta -1 bytes | address calculation | O86 | unspecified | O79 | unspecified | 14 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | may | 72 |
| same object | call argument transfer | O18 | [0,64) | O118 | [0,64) | 8 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 >u const:6:4)` | may | 10 |
| same object | call argument transfer | O47 | [0,64) | O118 | [0,64) | 10 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4)` | may | 39 |
| same object | call argument transfer | O118 | [0,64) | O108 | [0,64) | 12 | `true` | may | 58 |
| same object | call argument transfer | O80 | [0,64) | O118 | [0,64) | 13 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4)` | may | 72 |
| subobject / delta +8 bytes | address calculation | O18 | unspecified | O12 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +20 bytes | address calculation | O18 | unspecified | O16 | unspecified | 1 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | must | 8 |
| subobject / delta +8 bytes | address calculation | O47 | unspecified | O41 | unspecified | 2 | `true` | must | 30 |
| subobject / delta +20 bytes | address calculation | O47 | unspecified | O45 | unspecified | 3 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 37 |
| subobject / delta +8 bytes | address calculation | O80 | unspecified | O74 | unspecified | 4 | `true` | must | 63 |
| subobject / delta +20 bytes | address calculation | O80 | unspecified | O78 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | must | 70 |
| subobject / delta +8 bytes | address calculation | O108 | unspecified | O102 | unspecified | 6 | `true` | must | 92 |
| subobject / delta +20 bytes | address calculation | O108 | unspecified | O106 | unspecified | 7 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 99 |
| address expression / delta +8 bytes | address calculation | O18 | unspecified | O12 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O18 | unspecified | O12 | unspecified | 1 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | must | 0 |
| address expression / delta +8 bytes | address calculation | O18 | unspecified | O12 | unspecified | 8 | `callsite(psm-function-sha256-v1-2d63137de0a1175c5fe9808b33b2fc7ad9e3cd53d25f5826f2d61e08c2ddb7ed,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >u const:6:4))` | may | 0 |
| address expression / delta +20 bytes | address calculation | O18 | unspecified | O16 | unspecified | 17 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | must | 7 |
| address expression / delta +20 bytes | address calculation | O18 | unspecified | O16 | unspecified | 18 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | must | 7 |
| address expression / delta +20 bytes | address calculation | O18 | unspecified | O16 | unspecified | 19 | `(callsite(psm-function-sha256-v1-2d63137de0a1175c5fe9808b33b2fc7ad9e3cd53d25f5826f2d61e08c2ddb7ed,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >u const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4))` | may | 7 |
| address expression / delta +8 bytes | address calculation | O47 | unspecified | O41 | unspecified | 2 | `true` | must | 29 |
| address expression / delta +8 bytes | address calculation | O47 | unspecified | O41 | unspecified | 3 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 29 |
| address expression / delta +8 bytes | address calculation | O47 | unspecified | O41 | unspecified | 10 | `callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))` | may | 29 |
| address expression / delta +20 bytes | address calculation | O47 | unspecified | O45 | unspecified | 22 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 36 |
| address expression / delta +20 bytes | address calculation | O47 | unspecified | O45 | unspecified | 23 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 36 |
| address expression / delta +20 bytes | address calculation | O47 | unspecified | O45 | unspecified | 24 | `(callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))` | may | 36 |
| address expression / delta +8 bytes | address calculation | O80 | unspecified | O74 | unspecified | 4 | `true` | must | 62 |
| address expression / delta +8 bytes | address calculation | O80 | unspecified | O74 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | must | 62 |
| address expression / delta +8 bytes | address calculation | O80 | unspecified | O74 | unspecified | 13 | `callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))` | may | 62 |
| address expression / delta +20 bytes | address calculation | O80 | unspecified | O78 | unspecified | 27 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | must | 69 |
| address expression / delta +20 bytes | address calculation | O80 | unspecified | O78 | unspecified | 28 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | must | 69 |
| address expression / delta +20 bytes | address calculation | O80 | unspecified | O78 | unspecified | 29 | `(callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4))` | may | 69 |
| address expression / delta +8 bytes | address calculation | O108 | unspecified | O102 | unspecified | 6 | `true` | must | 91 |
| address expression / delta +8 bytes | address calculation | O108 | unspecified | O102 | unspecified | 7 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 91 |
| address expression / delta +8 bytes | address calculation | O108 | unspecified | O102 | unspecified | 12 | `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` | may | 91 |
| address expression / delta +20 bytes | address calculation | O108 | unspecified | O106 | unspecified | 32 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 98 |
| address expression / delta +20 bytes | address calculation | O108 | unspecified | O106 | unspecified | 33 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 98 |
| address expression / delta +20 bytes | address calculation | O108 | unspecified | O106 | unspecified | 34 | `(callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))` | may | 98 |
| subobject / delta +8 bytes | address calculation | O18 | unspecified | O12 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O18 | unspecified | O12 | unspecified | 1 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | must | 0 |
| subobject / delta +8 bytes | address calculation | O18 | unspecified | O12 | unspecified | 8 | `callsite(psm-function-sha256-v1-2d63137de0a1175c5fe9808b33b2fc7ad9e3cd53d25f5826f2d61e08c2ddb7ed,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >u const:6:4))` | may | 0 |
| subobject / delta +20 bytes | address calculation | O18 | unspecified | O16 | unspecified | 17 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | must | 7 |
| subobject / delta +20 bytes | address calculation | O18 | unspecified | O16 | unspecified | 18 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | must | 7 |
| subobject / delta +20 bytes | address calculation | O18 | unspecified | O16 | unspecified | 19 | `(callsite(psm-function-sha256-v1-2d63137de0a1175c5fe9808b33b2fc7ad9e3cd53d25f5826f2d61e08c2ddb7ed,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >u const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4))` | may | 7 |
| subobject / delta +8 bytes | address calculation | O47 | unspecified | O41 | unspecified | 2 | `true` | must | 29 |
| subobject / delta +8 bytes | address calculation | O47 | unspecified | O41 | unspecified | 3 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 29 |
| subobject / delta +8 bytes | address calculation | O47 | unspecified | O41 | unspecified | 10 | `callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))` | may | 29 |
| subobject / delta +20 bytes | address calculation | O47 | unspecified | O45 | unspecified | 22 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 36 |
| subobject / delta +20 bytes | address calculation | O47 | unspecified | O45 | unspecified | 23 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 36 |
| subobject / delta +20 bytes | address calculation | O47 | unspecified | O45 | unspecified | 24 | `(callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))` | may | 36 |
| subobject / delta +8 bytes | address calculation | O80 | unspecified | O74 | unspecified | 4 | `true` | must | 62 |
| subobject / delta +8 bytes | address calculation | O80 | unspecified | O74 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | must | 62 |
| subobject / delta +8 bytes | address calculation | O80 | unspecified | O74 | unspecified | 13 | `callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))` | may | 62 |
| subobject / delta +20 bytes | address calculation | O80 | unspecified | O78 | unspecified | 27 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | must | 69 |
| subobject / delta +20 bytes | address calculation | O80 | unspecified | O78 | unspecified | 28 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | must | 69 |
| subobject / delta +20 bytes | address calculation | O80 | unspecified | O78 | unspecified | 29 | `(callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4))` | may | 69 |
| subobject / delta +8 bytes | address calculation | O108 | unspecified | O102 | unspecified | 6 | `true` | must | 91 |
| subobject / delta +8 bytes | address calculation | O108 | unspecified | O102 | unspecified | 7 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 91 |
| subobject / delta +8 bytes | address calculation | O108 | unspecified | O102 | unspecified | 12 | `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` | may | 91 |
| subobject / delta +20 bytes | address calculation | O108 | unspecified | O106 | unspecified | 32 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 98 |
| subobject / delta +20 bytes | address calculation | O108 | unspecified | O106 | unspecified | 33 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 98 |
| subobject / delta +20 bytes | address calculation | O108 | unspecified | O106 | unspecified | 34 | `(callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))` | may | 98 |
| type assignability | unspecified | O24 | unspecified | O107 | unspecified | 35 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >u const:6:4)` | may | - |
| type assignability | unspecified | O86 | unspecified | O107 | unspecified | 37 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | may | - |

## Independent machine oracle

### MUST

- selector >= 6 implies selector - 1 >= 5 without unsigned underflow.
- The stricter selector > 6 route maps to [7, UINT32_MAX], contained in the rebased source interval [6, UINT32_MAX].
- The field-slot relation is MAY and retains the subtractive operation and both call-boundary projections.
- The computed selector stays distinct from its source value; no ExactBits or SameType fact is created.

### MAY

- selector >= 5 includes the boundary value 5, which becomes 4 at the reader, so no guarded relation is inferred.

### MUST NOT

- The unsupported weak lower-bound route retains an aggregate guarded-projection frontier.

## Unresolved frontiers

- **no_caller_for_implicit_entry** at `stronger_subtractive_range_caller/O9`: Backward transparent value flow could not reach a complete source for the stored value.
- **no_caller_for_implicit_entry** at `weak_subtractive_range_caller/O9`: Backward transparent value flow could not reach a complete source for the stored value.
- **no_caller_for_implicit_entry** at `bounded_subtractive_range_caller/O9`: Backward transparent value flow could not reach a complete source for the stored value.
- **guarded_interprocedural_field_slot_type_constraint_unsupported** at `subtract_range_reader/V6` / G12: An exact projected field crosses a function-local guard that the complete typed caller context does not prove after rebasing exact field operands and full-width scalar ABI operands across every call hop. Scalar argument mappings must be unique for the exact callsite and invocation context. Field and call-boundary provenance remain available, but field-slot type compatibility is withheld. Guard normalization detail: caller context does not imply a required source guard.
