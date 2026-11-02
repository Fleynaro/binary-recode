# SubtractiveScalarGuardNoUnderflowRebasesAcrossCallOnlyRelay

The reader requires an unsigned selector >= 5. A caller guarded by selector >= 6 passes selector - 1 through a call-only relay, proving the reader guard on a no-underflow subset. The weaker selector >= 5 caller remains unresolved. Only the bounded route receives a MAY field type relation, and the computed INT_SUB plus both call hops remain in provenance.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `scalar-guard-subtractive-range-rebase-v1` |
| Model identity | `psm-model-sha256-v24-33852de94df3eac706b9c0597cc1e147b47ee50fd818f03d9cec3f7a4246cb2b` |
| Rule set | `program-semantic-model.rules.v47` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 4 / 37 / 52 |
| Symbolic implicit-entry ports | 2 |
| Memory accesses / transparent queries | 6 / 2 |
| Current memory-state facts | 0 |
| Call input / return queries | 6 / 0 |
| Relations / fields / type uses / frontiers | 104 / 12 / 112 / 3 |
| Source instructions / exact encodings / observed bytes | 17 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `weak_subtractive_range_caller` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `subtract_range_relay` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `bounded_subtractive_range_caller` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `subtract_range_reader` | 0 / 5 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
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

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O17, O24 | `integer.constant.quantity_update.v1` |
| 1 | O50, O57 | `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G0 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(value:v2[unique:8688904:4] == const:1:4 && register:16:4 >=u const:5:4)` | may | prior row #6 / original machine field #4 / source guard context C4 `true` via call O11 / actual O7 / delta 0 |
| G0 | 20 | 4 bytes | whole access |  | read | unknown (no typed use) | `(value:v2[unique:8688904:4] == const:1:4 && register:16:4 >=u const:5:4)` | may | prior row #7 / original machine field #5 / source guard context C28 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` via call O11 / actual O7 / delta 0 |
| G0 | 20 | 4 bytes | whole access |  | write | integer (32 bits, must) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(value:v2[unique:8688648:4] == const:1:4 && register:16:4 >=u const:6:4)` | may | prior row #6 / original machine field #4 / source guard context C4 `true` via call O11 / actual O7 / delta 0 |
| G1 | 20 | 4 bytes | whole access |  | read | unknown (no typed use) | `(value:v2[unique:8688648:4] == const:1:4 && register:16:4 >=u const:6:4)` | may | prior row #7 / original machine field #5 / source guard context C28 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` via call O11 / actual O7 / delta 0 |
| G1 | 20 | 4 bytes | whole access |  | write | integer (32 bits, must) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | must | machine observation |
| G2 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G2 | 20 | 4 bytes | whole access |  | read | unknown (no typed use) | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | machine observation |
| G9 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | may | prior row #4 / original machine field #4 / source guard context C4 `true` via call O1 / actual O9223372036854775897 / delta 0 |
| G9 | 20 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #5 / original machine field #5 / source guard context C28 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` via call O1 / actual O9223372036854775897 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G1 | 2 | yes | +0x8/4B / R / integer<br>+0x14/4B / RW / integer | F0, F1, F2, F3, F8, F9, F10, F11 |
| S1 | G2, G9 | 2 | yes | +0x8/4B / R / integer<br>+0x14/4B / R | F4, F5, F6, F7 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|
| `O18 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | lower alternative | none | must | C0 / `true` | `O1 (weak_subtractive_range_caller / op2)` |
| `O18 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | none | must | C0 / `true` | `O1 (weak_subtractive_range_caller / op2)` |
| `O12 (weak_subtractive_range_caller / V1)` | data pointer | 64 bits | lower alternative | none | must | C0 / `true` | `O1 (weak_subtractive_range_caller / op2)` |
| `O12 (weak_subtractive_range_caller / V1)` | data pointer | 64 bits | upper requirement | none | must | C0 / `true` | `O1 (weak_subtractive_range_caller / op2)` |
| `O18 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | lower alternative | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O8 (weak_subtractive_range_caller / op9)` |
| `O18 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O8 (weak_subtractive_range_caller / op9)` |
| `O16 (weak_subtractive_range_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O8 (weak_subtractive_range_caller / op9)` |
| `O16 (weak_subtractive_range_caller / V5)` | data pointer | 64 bits | upper requirement | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O8 (weak_subtractive_range_caller / op9)` |
| `O51 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | lower alternative | none | must | C2 / `true` | `O34 (bounded_subtractive_range_caller / op2)` |
| `O51 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | none | must | C2 / `true` | `O34 (bounded_subtractive_range_caller / op2)` |
| `O45 (bounded_subtractive_range_caller / V1)` | data pointer | 64 bits | lower alternative | none | must | C2 / `true` | `O34 (bounded_subtractive_range_caller / op2)` |
| `O45 (bounded_subtractive_range_caller / V1)` | data pointer | 64 bits | upper requirement | none | must | C2 / `true` | `O34 (bounded_subtractive_range_caller / op2)` |
| `O51 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | lower alternative | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O41 (bounded_subtractive_range_caller / op9)` |
| `O51 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O41 (bounded_subtractive_range_caller / op9)` |
| `O49 (bounded_subtractive_range_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O41 (bounded_subtractive_range_caller / op9)` |
| `O49 (bounded_subtractive_range_caller / V5)` | data pointer | 64 bits | upper requirement | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O41 (bounded_subtractive_range_caller / op9)` |
| `O79 (subtract_range_reader / V7)` | data pointer | 64 bits | lower alternative | none | must | C4 / `true` | `O63 (subtract_range_reader / op2)` |
| `O79 (subtract_range_reader / V7)` | data pointer | 64 bits | upper requirement | none | must | C4 / `true` | `O63 (subtract_range_reader / op2)` |
| `O73 (subtract_range_reader / V1)` | data pointer | 64 bits | lower alternative | none | must | C4 / `true` | `O63 (subtract_range_reader / op2)` |
| `O73 (subtract_range_reader / V1)` | data pointer | 64 bits | upper requirement | none | must | C4 / `true` | `O63 (subtract_range_reader / op2)` |
| `O79 (subtract_range_reader / V7)` | data pointer | 64 bits | lower alternative | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O70 (subtract_range_reader / op9)` |
| `O79 (subtract_range_reader / V7)` | data pointer | 64 bits | upper requirement | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O70 (subtract_range_reader / op9)` |
| `O77 (subtract_range_reader / V5)` | data pointer | 64 bits | lower alternative | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O70 (subtract_range_reader / op9)` |
| `O77 (subtract_range_reader / V5)` | data pointer | 64 bits | upper requirement | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O70 (subtract_range_reader / op9)` |
| `O14 (weak_subtractive_range_caller / V3)` | boolean | 8 bits | lower alternative | none | must | - | `O2 (weak_subtractive_range_caller / op3)` |
| `O13 (weak_subtractive_range_caller / V2)` | integer | 32 bits | upper requirement | none | must | - | `O2 (weak_subtractive_range_caller / op3)` |
| `O14 (weak_subtractive_range_caller / V3)` | boolean | 8 bits | upper requirement | none | must | - | `O3 (weak_subtractive_range_caller / op4)` |
| `O15 (weak_subtractive_range_caller / V4)` | boolean | 8 bits | lower alternative | none | must | - | `O5 (weak_subtractive_range_caller / op6)` |
| `O24 (weak_subtractive_range_caller / V13)` | integer | 32 bits | upper requirement | none | must | - | `O5 (weak_subtractive_range_caller / op6)` |
| `O15 (weak_subtractive_range_caller / V4)` | boolean | 8 bits | upper requirement | none | must | - | `O6 (weak_subtractive_range_caller / op7)` |
| `O17 (weak_subtractive_range_caller / V6)` | integer | 32 bits | lower alternative | none | must | - | `O9 (weak_subtractive_range_caller / op10)` |
| `O24 (weak_subtractive_range_caller / V13)` | integer | 32 bits | upper requirement | none | must | - | `O9 (weak_subtractive_range_caller / op10)` |
| `O47 (bounded_subtractive_range_caller / V3)` | boolean | 8 bits | lower alternative | none | must | - | `O35 (bounded_subtractive_range_caller / op3)` |
| `O46 (bounded_subtractive_range_caller / V2)` | integer | 32 bits | upper requirement | none | must | - | `O35 (bounded_subtractive_range_caller / op3)` |
| `O47 (bounded_subtractive_range_caller / V3)` | boolean | 8 bits | upper requirement | none | must | - | `O36 (bounded_subtractive_range_caller / op4)` |
| `O48 (bounded_subtractive_range_caller / V4)` | boolean | 8 bits | lower alternative | none | must | - | `O38 (bounded_subtractive_range_caller / op6)` |
| `O57 (bounded_subtractive_range_caller / V13)` | integer | 32 bits | upper requirement | none | must | - | `O38 (bounded_subtractive_range_caller / op6)` |
| `O48 (bounded_subtractive_range_caller / V4)` | boolean | 8 bits | upper requirement | none | must | - | `O39 (bounded_subtractive_range_caller / op7)` |
| `O50 (bounded_subtractive_range_caller / V6)` | integer | 32 bits | lower alternative | none | must | - | `O42 (bounded_subtractive_range_caller / op10)` |
| `O57 (bounded_subtractive_range_caller / V13)` | integer | 32 bits | upper requirement | none | must | - | `O42 (bounded_subtractive_range_caller / op10)` |
| `O75 (subtract_range_reader / V3)` | boolean | 8 bits | lower alternative | none | must | - | `O64 (subtract_range_reader / op3)` |
| `O74 (subtract_range_reader / V2)` | integer | 32 bits | upper requirement | none | must | - | `O64 (subtract_range_reader / op3)` |
| `O75 (subtract_range_reader / V3)` | boolean | 8 bits | upper requirement | none | must | - | `O65 (subtract_range_reader / op4)` |
| `O76 (subtract_range_reader / V4)` | boolean | 8 bits | lower alternative | none | must | - | `O67 (subtract_range_reader / op6)` |
| `O85 (subtract_range_reader / V13)` | integer | 32 bits | upper requirement | none | must | - | `O67 (subtract_range_reader / op6)` |
| `O76 (subtract_range_reader / V4)` | boolean | 8 bits | upper requirement | none | must | - | `O68 (subtract_range_reader / op7)` |
| `O12 (weak_subtractive_range_caller / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C0 / `true` | `O1 (weak_subtractive_range_caller / op2)` |
| `O16 (weak_subtractive_range_caller / V5)` | data pointer | 64 bits | upper requirement | write pointee | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O8 (weak_subtractive_range_caller / op9)` |
| `O28 (weak_subtractive_range_caller / V17)` | code pointer | unspecified | upper requirement | none | must | - | `O10 (weak_subtractive_range_caller / op11)` |
| `O31 (subtract_range_relay / V1)` | code pointer | unspecified | upper requirement | none | must | - | `O29 (subtract_range_relay / op1)` |
| `O45 (bounded_subtractive_range_caller / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C2 / `true` | `O34 (bounded_subtractive_range_caller / op2)` |
| `O49 (bounded_subtractive_range_caller / V5)` | data pointer | 64 bits | upper requirement | write pointee | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O41 (bounded_subtractive_range_caller / op9)` |
| `O61 (bounded_subtractive_range_caller / V17)` | code pointer | unspecified | upper requirement | none | must | - | `O43 (bounded_subtractive_range_caller / op11)` |
| `O73 (subtract_range_reader / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C4 / `true` | `O63 (subtract_range_reader / op2)` |
| `O77 (subtract_range_reader / V5)` | data pointer | 64 bits | upper requirement | read pointee | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O70 (subtract_range_reader / op9)` |
| `O89 (subtract_range_relay / V9223372036854775897)` | data pointer | 64 bits | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))` | `O10 (weak_subtractive_range_caller / op11)` |
| `O89 (subtract_range_relay / V9223372036854775897)` | data pointer | 64 bits | lower alternative | none | may | C9 / `callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))` | `O43 (bounded_subtractive_range_caller / op11)` |
| `O89 (subtract_range_relay / V9223372036854775897)` | data pointer | 64 bits | upper requirement | none | may | C8 / `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` | `O29 (subtract_range_relay / op1)` |
| `O18 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C0 / `true` | `O1 (weak_subtractive_range_caller / op2)` |
| `O18 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | write pointee | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O8 (weak_subtractive_range_caller / op9)` |
| `O51 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C2 / `true` | `O34 (bounded_subtractive_range_caller / op2)` |
| `O51 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | write pointee | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O41 (bounded_subtractive_range_caller / op9)` |
| `O79 (subtract_range_reader / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C4 / `true` | `O63 (subtract_range_reader / op2)` |
| `O79 (subtract_range_reader / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O70 (subtract_range_reader / op9)` |
| `O79 (subtract_range_reader / V7)` | data pointer | 64 bits | lower alternative | none | may | C8 / `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` | `O29 (subtract_range_relay / op1)` |
| `O18 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))` | `O10 (weak_subtractive_range_caller / op11)` |
| `O51 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | none | may | C9 / `callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))` | `O43 (bounded_subtractive_range_caller / op11)` |
| `O89 (subtract_range_relay / V9223372036854775897)` | data pointer | 64 bits | upper requirement | read pointee | may | C8 / `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` | `O29 (subtract_range_relay / op1)` |
| `O73 (subtract_range_reader / V1)` | data pointer | 64 bits | lower alternative | none | may | C4 / `true` | `O63 (subtract_range_reader / op2)` |
| `O77 (subtract_range_reader / V5)` | data pointer | 64 bits | lower alternative | none | may | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O70 (subtract_range_reader / op9)` |
| `O18 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))` | `O10 (weak_subtractive_range_caller / op11)` |
| `O51 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | read pointee | may | C9 / `callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))` | `O43 (bounded_subtractive_range_caller / op11)` |
| `O12 (weak_subtractive_range_caller / V1)` | data pointer | 64 bits | lower alternative | none | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O0 (weak_subtractive_range_caller / op1)` |
| `O12 (weak_subtractive_range_caller / V1)` | data pointer | 64 bits | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))` | `O0 (weak_subtractive_range_caller / op1)` |
| `O16 (weak_subtractive_range_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C13 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O7 (weak_subtractive_range_caller / op8)` |
| `O16 (weak_subtractive_range_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C14 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O7 (weak_subtractive_range_caller / op8)` |
| `O16 (weak_subtractive_range_caller / V5)` | data pointer | 64 bits | lower alternative | none | may | C15 / `(callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))` | `O7 (weak_subtractive_range_caller / op8)` |
| `O18 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | none | must | C13 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O7 (weak_subtractive_range_caller / op8)` |
| `O18 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | none | must | C14 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O7 (weak_subtractive_range_caller / op8)` |
| `O18 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | none | may | C15 / `(callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))` | `O7 (weak_subtractive_range_caller / op8)` |
| `O45 (bounded_subtractive_range_caller / V1)` | data pointer | 64 bits | lower alternative | none | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O33 (bounded_subtractive_range_caller / op1)` |
| `O45 (bounded_subtractive_range_caller / V1)` | data pointer | 64 bits | lower alternative | none | may | C9 / `callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))` | `O33 (bounded_subtractive_range_caller / op1)` |
| `O49 (bounded_subtractive_range_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C18 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O40 (bounded_subtractive_range_caller / op8)` |
| `O49 (bounded_subtractive_range_caller / V5)` | data pointer | 64 bits | lower alternative | none | must | C19 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O40 (bounded_subtractive_range_caller / op8)` |
| `O49 (bounded_subtractive_range_caller / V5)` | data pointer | 64 bits | lower alternative | none | may | C20 / `(callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4))` | `O40 (bounded_subtractive_range_caller / op8)` |
| `O51 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | none | must | C18 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O40 (bounded_subtractive_range_caller / op8)` |
| `O51 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | none | must | C19 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O40 (bounded_subtractive_range_caller / op8)` |
| `O51 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | none | may | C20 / `(callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4))` | `O40 (bounded_subtractive_range_caller / op8)` |
| `O73 (subtract_range_reader / V1)` | data pointer | 64 bits | lower alternative | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O62 (subtract_range_reader / op1)` |
| `O73 (subtract_range_reader / V1)` | data pointer | 64 bits | lower alternative | none | may | C8 / `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` | `O62 (subtract_range_reader / op1)` |
| `O77 (subtract_range_reader / V5)` | data pointer | 64 bits | lower alternative | none | must | C23 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O69 (subtract_range_reader / op8)` |
| `O77 (subtract_range_reader / V5)` | data pointer | 64 bits | lower alternative | none | must | C24 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O69 (subtract_range_reader / op8)` |
| `O77 (subtract_range_reader / V5)` | data pointer | 64 bits | lower alternative | none | may | C25 / `(callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))` | `O69 (subtract_range_reader / op8)` |
| `O79 (subtract_range_reader / V7)` | data pointer | 64 bits | upper requirement | none | may | C8 / `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` | `O62 (subtract_range_reader / op1)` |
| `O79 (subtract_range_reader / V7)` | data pointer | 64 bits | upper requirement | none | must | C23 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O69 (subtract_range_reader / op8)` |
| `O79 (subtract_range_reader / V7)` | data pointer | 64 bits | upper requirement | none | must | C24 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O69 (subtract_range_reader / op8)` |
| `O79 (subtract_range_reader / V7)` | data pointer | 64 bits | upper requirement | none | may | C25 / `(callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))` | `O69 (subtract_range_reader / op8)` |
| `O18 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C1 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O0 (weak_subtractive_range_caller / op1)` |
| `O18 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | write pointee | must | C13 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O7 (weak_subtractive_range_caller / op8)` |
| `O18 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | write pointee | must | C14 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O7 (weak_subtractive_range_caller / op8)` |
| `O18 (weak_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | write pointee | may | C15 / `(callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))` | `O7 (weak_subtractive_range_caller / op8)` |
| `O51 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C3 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O33 (bounded_subtractive_range_caller / op1)` |
| `O51 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | write pointee | must | C18 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O40 (bounded_subtractive_range_caller / op8)` |
| `O51 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | write pointee | must | C19 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | `O40 (bounded_subtractive_range_caller / op8)` |
| `O51 (bounded_subtractive_range_caller / V7)` | data pointer | 64 bits | upper requirement | write pointee | may | C20 / `(callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4))` | `O40 (bounded_subtractive_range_caller / op8)` |
| `O79 (subtract_range_reader / V7)` | data pointer | 64 bits | upper requirement | read pointee | may | C8 / `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` | `O62 (subtract_range_reader / op1)` |
| `O79 (subtract_range_reader / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C23 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O69 (subtract_range_reader / op8)` |
| `O79 (subtract_range_reader / V7)` | data pointer | 64 bits | upper requirement | read pointee | must | C24 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O69 (subtract_range_reader / op8)` |
| `O79 (subtract_range_reader / V7)` | data pointer | 64 bits | upper requirement | read pointee | may | C25 / `(callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))` | `O69 (subtract_range_reader / op8)` |
| `O73 (subtract_range_reader / V1)` | data pointer | 64 bits | lower alternative | none | may | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O62 (subtract_range_reader / op1)` |
| `O77 (subtract_range_reader / V5)` | data pointer | 64 bits | lower alternative | none | may | C23 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O69 (subtract_range_reader / op8)` |
| `O77 (subtract_range_reader / V5)` | data pointer | 64 bits | lower alternative | none | may | C24 / `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | `O69 (subtract_range_reader / op8)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #4 / local observation / subtract_range_reader / G2 +0x8 / 4 bytes / operation subtract_range_reader O2 / constant address / original guard C4 `true` | field #6 / subtract_range_relay / G9 +0x8 / 4 bytes (delta +0x0, may; constant address) | subtract_range_relay O9223372036854775897 -> subtract_range_reader O7 | C8 / subtract_range_relay / `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` |
| field #5 / local observation / subtract_range_reader / G2 +0x14 / 4 bytes / operation subtract_range_reader O9 / constant address / original guard C28 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | field #7 / subtract_range_relay / G9 +0x14 / 4 bytes (delta +0x0, may; constant address) | subtract_range_relay O9223372036854775897 -> subtract_range_reader O7 | C8 / subtract_range_relay / `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` |
| field #6 / immediate parent #4 / subtract_range_relay / G9 +0x8 / 4 bytes / operation subtract_range_reader O2 / constant address / original guard C4 `true` | field #8 / weak_subtractive_range_caller / G0 +0x8 / 4 bytes (delta +0x0, may; constant address) | weak_subtractive_range_caller O7 -> subtract_range_relay O9223372036854775897 | C6 / weak_subtractive_range_caller / `callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))` |
| field #6 / immediate parent #4 / subtract_range_relay / G9 +0x8 / 4 bytes / operation subtract_range_reader O2 / constant address / original guard C4 `true` | field #9 / bounded_subtractive_range_caller / G1 +0x8 / 4 bytes (delta +0x0, may; constant address) | bounded_subtractive_range_caller O7 -> subtract_range_relay O9223372036854775897 | C9 / bounded_subtractive_range_caller / `callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))` |
| field #7 / immediate parent #5 / subtract_range_relay / G9 +0x14 / 4 bytes / operation subtract_range_reader O9 / constant address / original guard C28 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | field #10 / weak_subtractive_range_caller / G0 +0x14 / 4 bytes (delta +0x0, may; constant address) | weak_subtractive_range_caller O7 -> subtract_range_relay O9223372036854775897 | C6 / weak_subtractive_range_caller / `callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))` |
| field #7 / immediate parent #5 / subtract_range_relay / G9 +0x14 / 4 bytes / operation subtract_range_reader O9 / constant address / original guard C28 `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | field #11 / bounded_subtractive_range_caller / G1 +0x14 / 4 bytes (delta +0x0, may; constant address) | bounded_subtractive_range_caller O7 -> subtract_range_relay O9223372036854775897 | C9 / bounded_subtractive_range_caller / `callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e2 | `==` | O13 (32) | O21 (32) | O2 | may |
| C1 | 0 | yes | F0 | - | B3 | e5 | `>= unsigned` | O24 (32) | O25 (32) | O5 | may |
| C3 | 0 | yes | F2 | - | B1 | e2 | `==` | O46 (32) | O54 (32) | O35 | may |
| C3 | 0 | yes | F2 | - | B3 | e5 | `>= unsigned` | O57 (32) | O58 (32) | O38 | may |
| C5 | 0 | yes | F3 | - | B1 | e2 | `==` | O74 (32) | O82 (32) | O64 | may |
| C5 | 0 | yes | F3 | - | B3 | e5 | `>= unsigned` | O85 (32) | O86 (32) | O67 | may |
| C6 | 0 | yes | F0 | O13 | B1 | e2 | `==` | O13 (32) | O21 (32) | O2 | may |
| C6 | 0 | yes | F0 | O13 | B3 | e5 | `>= unsigned` | O24 (32) | O25 (32) | O5 | may |
| C7 | 0 | yes | F0 | O13 | B1 | e2 | `==` | O13 (32) | O21 (32) | O2 | may |
| C7 | 0 | yes | F0 | O13 | B3 | e5 | `>= unsigned` | O24 (32) | O25 (32) | O5 | may |
| C8 | 0 | yes | F1 | O79 | - | - | No typed atoms | - | - | - | - |
| C9 | 0 | yes | F2 | O46 | B1 | e2 | `==` | O46 (32) | O54 (32) | O35 | may |
| C9 | 0 | yes | F2 | O46 | B3 | e5 | `>= unsigned` | O57 (32) | O58 (32) | O38 | may |
| C10 | 0 | yes | F2 | O46 | B1 | e2 | `==` | O46 (32) | O54 (32) | O35 | may |
| C10 | 0 | yes | F2 | O46 | B3 | e5 | `>= unsigned` | O57 (32) | O58 (32) | O38 | may |
| C12 | 0 | yes | F0 | - | B1 | e2 | `==` | O13 (32) | O21 (32) | O2 | may |
| C12 | 0 | yes | F0 | - | B3 | e5 | `>= unsigned` | O24 (32) | O25 (32) | O5 | may |
| C13 | 0 | yes | F0 | - | B1 | e2 | `==` | O13 (32) | O21 (32) | O2 | may |
| C13 | 0 | yes | F0 | - | B3 | e5 | `>= unsigned` | O24 (32) | O25 (32) | O5 | may |
| C14 | 0 | yes | F0 | - | B1 | e2 | `==` | O13 (32) | O21 (32) | O2 | may |
| C14 | 0 | yes | F0 | - | B3 | e5 | `>= unsigned` | O24 (32) | O25 (32) | O5 | may |
| C15 | 0 | yes | F0 | - | B1 | e2 | `==` | O13 (32) | O21 (32) | O2 | may |
| C15 | 0 | yes | F0 | - | B3 | e5 | `>= unsigned` | O24 (32) | O25 (32) | O5 | may |
| C17 | 0 | yes | F2 | - | B1 | e2 | `==` | O46 (32) | O54 (32) | O35 | may |
| C17 | 0 | yes | F2 | - | B3 | e5 | `>= unsigned` | O57 (32) | O58 (32) | O38 | may |
| C18 | 0 | yes | F2 | - | B1 | e2 | `==` | O46 (32) | O54 (32) | O35 | may |
| C18 | 0 | yes | F2 | - | B3 | e5 | `>= unsigned` | O57 (32) | O58 (32) | O38 | may |
| C19 | 0 | yes | F2 | - | B1 | e2 | `==` | O46 (32) | O54 (32) | O35 | may |
| C19 | 0 | yes | F2 | - | B3 | e5 | `>= unsigned` | O57 (32) | O58 (32) | O38 | may |
| C20 | 0 | yes | F2 | - | B1 | e2 | `==` | O46 (32) | O54 (32) | O35 | may |
| C20 | 0 | yes | F2 | - | B3 | e5 | `>= unsigned` | O57 (32) | O58 (32) | O38 | may |
| C22 | 0 | yes | F3 | - | B1 | e2 | `==` | O74 (32) | O82 (32) | O64 | may |
| C22 | 0 | yes | F3 | - | B3 | e5 | `>= unsigned` | O85 (32) | O86 (32) | O67 | may |
| C23 | 0 | yes | F3 | - | B1 | e2 | `==` | O74 (32) | O82 (32) | O64 | may |
| C23 | 0 | yes | F3 | - | B3 | e5 | `>= unsigned` | O85 (32) | O86 (32) | O67 | may |
| C24 | 0 | yes | F3 | - | B1 | e2 | `==` | O74 (32) | O82 (32) | O64 | may |
| C24 | 0 | yes | F3 | - | B3 | e5 | `>= unsigned` | O85 (32) | O86 (32) | O67 | may |
| C25 | 0 | yes | F3 | - | B1 | e2 | `==` | O74 (32) | O82 (32) | O64 | may |
| C25 | 0 | yes | F3 | - | B3 | e5 | `>= unsigned` | O85 (32) | O86 (32) | O67 | may |
| C26 | 0 | yes | F0 | O18 | B1 | e2 | `==` | O13 (32) | O21 (32) | O2 | may |
| C26 | 0 | yes | F0 | O18 | B3 | e5 | `>= unsigned` | O24 (32) | O25 (32) | O5 | may |
| C27 | 0 | yes | F2 | O51 | B1 | e2 | `==` | O46 (32) | O54 (32) | O35 | may |
| C27 | 0 | yes | F2 | O51 | B3 | e5 | `>= unsigned` | O57 (32) | O58 (32) | O38 | may |
| C28 | 0 | yes | F3 | O79 | B1 | e2 | `==` | O74 (32) | O82 (32) | O64 | may |
| C28 | 0 | yes | F3 | O79 | B3 | e5 | `>= unsigned` | O85 (32) | O86 (32) | O67 | may |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O89 | F1 | `register:0x8:8` |
| O90 | F1 | `register:0x10:4` |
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
  O45["F2 / V1"]
  O46["F2 / V2"]
  O47["F2 / V3"]
  O48["F2 / V4"]
  O49["F2 / V5"]
  O50["F2 / V6"]
  O51["F2 / V7"]
  O52["F2 / V8"]
  O53["F2 / V9"]
  O54["F2 / V10"]
  O57["F2 / V13"]
  O58["F2 / V14"]
  O60["F2 / V16"]
  O73["F3 / V1"]
  O74["F3 / V2"]
  O75["F3 / V3"]
  O76["F3 / V4"]
  O77["F3 / V5"]
  O78["F3 / V6"]
  O79["F3 / V7"]
  O80["F3 / V8"]
  O81["F3 / V9"]
  O82["F3 / V10"]
  O85["F3 / V13"]
  O86["F3 / V14"]
  O88["F3 / V16"]
  O89["F1 / implicit input register:0x8:8"]
  O90["F1 / implicit input register:0x10:4"]
  O18 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O12
  O18 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O16
  O51 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O34| O45
  O51 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c3 / boundary O41| O49
  O79 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O63| O73
  O79 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c5 / boundary O70| O77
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
  O51 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O33| O45
  O52 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O33| O45
  O53 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O34| O46
  O45 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O34| O46
  O46 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O35| O47
  O54 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O35| O47
  O57 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O38| O48
  O58 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O38| O48
  O51 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O40| O49
  O60 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O40| O49
  O57 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O42| O50
  O57 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O42| O50
  O54 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O42| O50
  O79 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O62| O73
  O80 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O62| O73
  O81 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O63| O74
  O73 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O63| O74
  O74 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O64| O75
  O82 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O64| O75
  O85 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O67| O76
  O86 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O67| O76
  O79 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O69| O77
  O88 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O69| O77
  O81 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O70| O78
  O77 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O70| O78
  O18 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6 / boundary O10| O89
  O18 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6 / boundary O10| O89
  O17 -.->|call argument / call argument transfer / 0..32 to 0..32 / c7 / boundary O10| O90
  O17 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c7 / boundary O10| O90
  O24 -.->|address expression / delta -1 bytes / address calculation / unspecified to unspecified / c7 / boundary O10| O17
  O89 -.->|call argument / call argument transfer / 0..64 to 0..64 / c8 / boundary O29| O79
  O89 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c8 / boundary O29| O79
  O90 -.->|call argument / call argument transfer / 0..32 to 0..32 / c8 / boundary O29| O85
  O90 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c8 / boundary O29| O85
  O51 -.->|call argument / call argument transfer / 0..64 to 0..64 / c9 / boundary O43| O89
  O51 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c9 / boundary O43| O89
  O50 -.->|call argument / call argument transfer / 0..32 to 0..32 / c10 / boundary O43| O90
  O50 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c10 / boundary O43| O90
  O57 -.->|address expression / delta -1 bytes / address calculation / unspecified to unspecified / c10 / boundary O43| O50
  O18 -.->|same object / call argument transfer / 0..64 to 0..64 / c6 / boundary O10| O89
  O89 -.->|same object / call argument transfer / 0..64 to 0..64 / c8 / boundary O29| O79
  O51 -.->|same object / call argument transfer / 0..64 to 0..64 / c9 / boundary O43| O89
  O18 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O12
  O18 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O16
  O51 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O34| O45
  O51 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c3 / boundary O41| O49
  O79 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O63| O73
  O79 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c5 / boundary O70| O77
  O18 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O12
  O18 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O12
  O18 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O0| O12
  O18 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c13 / boundary O7| O16
  O18 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c14 / boundary O7| O16
  O18 -.->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c15 / boundary O7| O16
  O51 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O33| O45
  O51 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O33| O45
  O51 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c9 / boundary O33| O45
  O51 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c18 / boundary O40| O49
  O51 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c19 / boundary O40| O49
  O51 -.->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c20 / boundary O40| O49
  O79 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O62| O73
  O79 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O62| O73
  O79 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O62| O73
  O79 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c23 / boundary O69| O77
  O79 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c24 / boundary O69| O77
  O79 -.->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c25 / boundary O69| O77
  O18 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O12
  O18 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O12
  O18 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O0| O12
  O18 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c13 / boundary O7| O16
  O18 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c14 / boundary O7| O16
  O18 -.->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c15 / boundary O7| O16
  O51 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O33| O45
  O51 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O33| O45
  O51 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c9 / boundary O33| O45
  O51 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c18 / boundary O40| O49
  O51 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c19 / boundary O40| O49
  O51 -.->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c20 / boundary O40| O49
  O79 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O62| O73
  O79 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O62| O73
  O79 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O62| O73
  O79 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c23 / boundary O69| O77
  O79 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c24 / boundary O69| O77
  O79 -.->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c25 / boundary O69| O77
  O57 -.->|type assignability / unspecified / unspecified to unspecified / c27 / boundary none| O78
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O18 | unspecified | O12 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +20 bytes | address calculation | O18 | unspecified | O16 | unspecified | 1 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 8 |
| address expression / delta +8 bytes | address calculation | O51 | unspecified | O45 | unspecified | 2 | `true` | must | 34 |
| address expression / delta +20 bytes | address calculation | O51 | unspecified | O49 | unspecified | 3 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | must | 41 |
| address expression / delta +8 bytes | address calculation | O79 | unspecified | O73 | unspecified | 4 | `true` | must | 63 |
| address expression / delta +20 bytes | address calculation | O79 | unspecified | O77 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 70 |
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
| computed dependency | address calculation | O51 | unspecified | O45 | unspecified | - | `true` | may | 33 |
| computed dependency | address calculation | O52 | unspecified | O45 | unspecified | - | `true` | may | 33 |
| computed dependency | memory load | O53 | unspecified | O46 | unspecified | - | `true` | may | 34 |
| computed dependency | memory load | O45 | unspecified | O46 | unspecified | - | `true` | may | 34 |
| computed dependency | computed | O46 | unspecified | O47 | unspecified | - | `true` | may | 35 |
| computed dependency | computed | O54 | unspecified | O47 | unspecified | - | `true` | may | 35 |
| computed dependency | computed | O57 | unspecified | O48 | unspecified | - | `true` | may | 38 |
| computed dependency | computed | O58 | unspecified | O48 | unspecified | - | `true` | may | 38 |
| computed dependency | address calculation | O51 | unspecified | O49 | unspecified | - | `true` | may | 40 |
| computed dependency | address calculation | O60 | unspecified | O49 | unspecified | - | `true` | may | 40 |
| computed dependency | computed | O57 | unspecified | O50 | unspecified | - | `true` | may | 42 |
| semantic quantity | computed | O57 | unspecified | O50 | unspecified | - | `true` | hypothesis | 42 |
| computed dependency | computed | O54 | unspecified | O50 | unspecified | - | `true` | may | 42 |
| computed dependency | address calculation | O79 | unspecified | O73 | unspecified | - | `true` | may | 62 |
| computed dependency | address calculation | O80 | unspecified | O73 | unspecified | - | `true` | may | 62 |
| computed dependency | memory load | O81 | unspecified | O74 | unspecified | - | `true` | may | 63 |
| computed dependency | memory load | O73 | unspecified | O74 | unspecified | - | `true` | may | 63 |
| computed dependency | computed | O74 | unspecified | O75 | unspecified | - | `true` | may | 64 |
| computed dependency | computed | O82 | unspecified | O75 | unspecified | - | `true` | may | 64 |
| computed dependency | computed | O85 | unspecified | O76 | unspecified | - | `true` | may | 67 |
| computed dependency | computed | O86 | unspecified | O76 | unspecified | - | `true` | may | 67 |
| computed dependency | address calculation | O79 | unspecified | O77 | unspecified | - | `true` | may | 69 |
| computed dependency | address calculation | O88 | unspecified | O77 | unspecified | - | `true` | may | 69 |
| computed dependency | memory load | O81 | unspecified | O78 | unspecified | - | `true` | may | 70 |
| computed dependency | memory load | O77 | unspecified | O78 | unspecified | - | `true` | may | 70 |
| call argument | call argument transfer | O18 | [0,64) | O89 | [0,64) | 6 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4)` | may | 10 |
| exact bits | call argument transfer | O18 | [0,64) | O89 | [0,64) | 6 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4)` | may | 10 |
| call argument | call argument transfer | O17 | [0,32) | O90 | [0,32) | 7 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | may | 10 |
| exact bits | call argument transfer | O17 | [0,32) | O90 | [0,32) | 7 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | may | 10 |
| address expression / delta -1 bytes | address calculation | O24 | unspecified | O17 | unspecified | 7 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | may | 10 |
| call argument | call argument transfer | O89 | [0,64) | O79 | [0,64) | 8 | `true` | may | 29 |
| exact bits | call argument transfer | O89 | [0,64) | O79 | [0,64) | 8 | `true` | may | 29 |
| call argument | call argument transfer | O90 | [0,32) | O85 | [0,32) | 8 | `true` | may | 29 |
| exact bits | call argument transfer | O90 | [0,32) | O85 | [0,32) | 8 | `true` | may | 29 |
| call argument | call argument transfer | O51 | [0,64) | O89 | [0,64) | 9 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4)` | may | 43 |
| exact bits | call argument transfer | O51 | [0,64) | O89 | [0,64) | 9 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4)` | may | 43 |
| call argument | call argument transfer | O50 | [0,32) | O90 | [0,32) | 10 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | may | 43 |
| exact bits | call argument transfer | O50 | [0,32) | O90 | [0,32) | 10 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | may | 43 |
| address expression / delta -1 bytes | address calculation | O57 | unspecified | O50 | unspecified | 10 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | may | 43 |
| same object | call argument transfer | O18 | [0,64) | O89 | [0,64) | 6 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4)` | may | 10 |
| same object | call argument transfer | O89 | [0,64) | O79 | [0,64) | 8 | `true` | may | 29 |
| same object | call argument transfer | O51 | [0,64) | O89 | [0,64) | 9 | `(value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4)` | may | 43 |
| subobject / delta +8 bytes | address calculation | O18 | unspecified | O12 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +20 bytes | address calculation | O18 | unspecified | O16 | unspecified | 1 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 8 |
| subobject / delta +8 bytes | address calculation | O51 | unspecified | O45 | unspecified | 2 | `true` | must | 34 |
| subobject / delta +20 bytes | address calculation | O51 | unspecified | O49 | unspecified | 3 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | must | 41 |
| subobject / delta +8 bytes | address calculation | O79 | unspecified | O73 | unspecified | 4 | `true` | must | 63 |
| subobject / delta +20 bytes | address calculation | O79 | unspecified | O77 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 70 |
| address expression / delta +8 bytes | address calculation | O18 | unspecified | O12 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O18 | unspecified | O12 | unspecified | 1 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 0 |
| address expression / delta +8 bytes | address calculation | O18 | unspecified | O12 | unspecified | 6 | `callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))` | may | 0 |
| address expression / delta +20 bytes | address calculation | O18 | unspecified | O16 | unspecified | 13 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 7 |
| address expression / delta +20 bytes | address calculation | O18 | unspecified | O16 | unspecified | 14 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 7 |
| address expression / delta +20 bytes | address calculation | O18 | unspecified | O16 | unspecified | 15 | `(callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))` | may | 7 |
| address expression / delta +8 bytes | address calculation | O51 | unspecified | O45 | unspecified | 2 | `true` | must | 33 |
| address expression / delta +8 bytes | address calculation | O51 | unspecified | O45 | unspecified | 3 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | must | 33 |
| address expression / delta +8 bytes | address calculation | O51 | unspecified | O45 | unspecified | 9 | `callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))` | may | 33 |
| address expression / delta +20 bytes | address calculation | O51 | unspecified | O49 | unspecified | 18 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | must | 40 |
| address expression / delta +20 bytes | address calculation | O51 | unspecified | O49 | unspecified | 19 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | must | 40 |
| address expression / delta +20 bytes | address calculation | O51 | unspecified | O49 | unspecified | 20 | `(callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4))` | may | 40 |
| address expression / delta +8 bytes | address calculation | O79 | unspecified | O73 | unspecified | 4 | `true` | must | 62 |
| address expression / delta +8 bytes | address calculation | O79 | unspecified | O73 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 62 |
| address expression / delta +8 bytes | address calculation | O79 | unspecified | O73 | unspecified | 8 | `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` | may | 62 |
| address expression / delta +20 bytes | address calculation | O79 | unspecified | O77 | unspecified | 23 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 69 |
| address expression / delta +20 bytes | address calculation | O79 | unspecified | O77 | unspecified | 24 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 69 |
| address expression / delta +20 bytes | address calculation | O79 | unspecified | O77 | unspecified | 25 | `(callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))` | may | 69 |
| subobject / delta +8 bytes | address calculation | O18 | unspecified | O12 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O18 | unspecified | O12 | unspecified | 1 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 0 |
| subobject / delta +8 bytes | address calculation | O18 | unspecified | O12 | unspecified | 6 | `callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))` | may | 0 |
| subobject / delta +20 bytes | address calculation | O18 | unspecified | O16 | unspecified | 13 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 7 |
| subobject / delta +20 bytes | address calculation | O18 | unspecified | O16 | unspecified | 14 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 7 |
| subobject / delta +20 bytes | address calculation | O18 | unspecified | O16 | unspecified | 15 | `(callsite(psm-function-sha256-v1-54d8aa522a2f06ed6bb542f1c847062ef9598d446dddb14edb7ccc0cddb66591,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:5:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))` | may | 7 |
| subobject / delta +8 bytes | address calculation | O51 | unspecified | O45 | unspecified | 2 | `true` | must | 33 |
| subobject / delta +8 bytes | address calculation | O51 | unspecified | O45 | unspecified | 3 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | must | 33 |
| subobject / delta +8 bytes | address calculation | O51 | unspecified | O45 | unspecified | 9 | `callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))` | may | 33 |
| subobject / delta +20 bytes | address calculation | O51 | unspecified | O49 | unspecified | 18 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | must | 40 |
| subobject / delta +20 bytes | address calculation | O51 | unspecified | O49 | unspecified | 19 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | must | 40 |
| subobject / delta +20 bytes | address calculation | O51 | unspecified | O49 | unspecified | 20 | `(callsite(psm-function-sha256-v1-af7cffbaf3a60386d46996dceb8a195df1783c5d2e506f0c675413a7c4a8269d,op=11) && ((value:v2[unique:slot1:4] == const:1:4 && register:16:4 >=u const:6:4))) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4))` | may | 40 |
| subobject / delta +8 bytes | address calculation | O79 | unspecified | O73 | unspecified | 4 | `true` | must | 62 |
| subobject / delta +8 bytes | address calculation | O79 | unspecified | O73 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 62 |
| subobject / delta +8 bytes | address calculation | O79 | unspecified | O73 | unspecified | 8 | `callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)` | may | 62 |
| subobject / delta +20 bytes | address calculation | O79 | unspecified | O77 | unspecified | 23 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 69 |
| subobject / delta +20 bytes | address calculation | O79 | unspecified | O77 | unspecified | 24 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4)` | must | 69 |
| subobject / delta +20 bytes | address calculation | O79 | unspecified | O77 | unspecified | 25 | `(callsite(psm-function-sha256-v1-ad9b08be7a7fa316fe3d43e837a5820b15d40a65a55444ab6895d5154277d935,op=1) && (true)) && (((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:5:4))` | may | 69 |
| type assignability | unspecified | O57 | unspecified | O78 | unspecified | 27 | `((true && value:v2[unique:slot1:4] == const:1:4) && register:16:4 >=u const:6:4)` | may | - |

## Independent machine oracle

### MUST

- selector >= 6 implies selector - 1 >= 5 without unsigned underflow.
- The field-slot relation is MAY and retains the subtractive operation and both call-boundary projections.
- The computed selector stays distinct from its source value; no ExactBits or SameType fact is created.

### MAY

- selector >= 5 includes the boundary value 5, which becomes 4 at the reader, so no guarded relation is inferred.

### MUST NOT

- The unsupported weak lower-bound route retains an aggregate guarded-projection frontier.

## Unresolved frontiers

- **no_caller_for_implicit_entry** at `weak_subtractive_range_caller/O9`: Backward transparent value flow could not reach a complete source for the stored value.
- **no_caller_for_implicit_entry** at `bounded_subtractive_range_caller/O9`: Backward transparent value flow could not reach a complete source for the stored value.
- **guarded_interprocedural_field_slot_type_constraint_unsupported** at `subtract_range_reader/V6` / G9: An exact projected field crosses a function-local guard that the complete typed caller context does not prove after rebasing exact field operands and full-width scalar ABI operands across every call hop. Scalar argument mappings must be unique for the exact callsite and invocation context. Field and call-boundary provenance remain available, but field-slot type compatibility is withheld.
