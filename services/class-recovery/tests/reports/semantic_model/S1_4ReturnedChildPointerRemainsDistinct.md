# S1_4ReturnedChildPointerRemainsDistinct

The unconditional getter returns the pointer loaded from the parent's +0 slot, while the conditional getter returns either that child pointer or the parent itself. Both caller continuations read +8. The reports must retain each return alternative, path condition, and object owner.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `returned-child-pointer-distinct-object-v1` |
| Global DFG target epoch | 4 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 4 / 20 / 30 |
| Symbolic implicit-entry ports | 3 |
| Memory accesses / transparent queries | 4 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 3 / 2 |
| Relations / fields / type uses / frontiers | 56 / 6 / 52 / 0 |
| Source instructions / exact encodings / observed bytes | 6 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `child_pointer_return_callee` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `conditional_child_pointer_return_callee` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `child_pointer_return_caller` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `conditional_child_pointer_return_caller` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `child_pointer_return_callee` at `ram:0x833100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `conditional_child_pointer_return_callee` at `ram:0x833300` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `child_pointer_return_caller` at `ram:0x833000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `conditional_child_pointer_return_caller` at `ram:0x833200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function child_pointer_return_callee

Entry: `ram:0x833100`; graph revision: 1; operations: 4; values: 6.

### Independent source-model oracle

```c
struct fx_Node { fx_Node *next; unsigned long long value; };
fx_Node *fx_get_next(fx_Node *p) { return p->next; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x833100 | 0 | INT_ADD | unique:0x833200:8 | register:0x8:8, const:0x0:8 |
| ram:0x833100 | 1 | LOAD | unique:0x833208:8 | const:0x1:8, unique:0x833200:8 |
| ram:0x833100 | 2 | COPY | register:0x0:8 | unique:0x833208:8 |
| ram:0x833100 | 3 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | read | 0 | no |

## Function child_pointer_return_caller

Entry: `ram:0x833000`; graph revision: 2; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned long long fx_read_next_value(fx_Node *p) {
    return fx_get_next(p)->value;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x833000 | 0 | CALL | - | const:0x833100:8 |
| ram:0x833000 | 1 | INT_ADD | unique:0x833100:8 | register:0x0:8, const:0x8:8 |
| ram:0x833000 | 2 | LOAD | unique:0x833108:8 | const:0x1:8, unique:0x833100:8 |
| ram:0x833000 | 3 | RETURN | - | const:0x0:8 |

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
| 1 | 3 | 8 bytes | read | 8 | yes |

## Function conditional_child_pointer_return_callee

Entry: `ram:0x833300`; graph revision: 3; operations: 8; values: 10.

### Independent source-model oracle

```c
fx_Node *fx_get_next_or_self(fx_Node *p, bool choose_next) {
    return choose_next ? p->next : p;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x833300 | 0 | INT_ADD | unique:0x833400:8 | register:0x8:8, const:0x0:8 |
| ram:0x833300 | 1 | LOAD | unique:0x833408:8 | const:0x1:8, unique:0x833400:8 |
| ram:0x833300 | 2 | INT_NOTEQUAL | unique:0x833410:1 | register:0x10:8, const:0x0:8 |
| ram:0x833300 | 3 | CBRANCH | - | const:0x833303:8, unique:0x833410:1 |
| ram:0x833301 | 0 | COPY | register:0x0:8 | register:0x8:8 |
| ram:0x833301 | 1 | RETURN | - | const:0x0:8 |
| ram:0x833303 | 0 | COPY | register:0x0:8 | unique:0x833408:8 |
| ram:0x833303 | 1 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  B_F2_2["block 2"]
  B_F2_3["block 3"]
  ENTRY_F2 -->|entry e1| B_F2_1
  B_F2_1 -->|e2 / guarded| B_F2_3
  B_F2_1 -->|e3 / guarded| B_F2_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `register:16:8 != const:0:8` | no |
| 3 | 1 | 2 | `register:16:8 == const:0:8` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 8 bytes | read | 0 | no |

## Function conditional_child_pointer_return_caller

Entry: `ram:0x833200`; graph revision: 4; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned long long fx_read_conditional_value(fx_Node *p, bool choose_next) {
    return fx_get_next_or_self(p, choose_next)->value;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x833200 | 0 | CALL | - | const:0x833300:8 |
| ram:0x833200 | 1 | INT_ADD | unique:0x833300:8 | register:0x0:8, const:0x8:8 |
| ram:0x833200 | 2 | LOAD | unique:0x833308:8 | const:0x1:8, unique:0x833300:8 |
| ram:0x833200 | 3 | RETURN | - | const:0x0:8 |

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
| 1 | 3 | 8 bytes | read | 8 | yes |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O5 (F0/V2), O6 (F0/V3) |
| 1 | O19 (F1/V2), O22 (F1/V5) |
| 2 | O21 (F1/V4), O23 (F1/V6) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O5, O6 | `copy.same-width.bits.v1` |
| 1 | O19, O22 | `copy.same-width.bits.v1` |
| 2 | O21, O23 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, may, C5: callsite(psm-function-sha256-v1-513ad04563d7839ddf47204bf33b1daa6d5042d7279569297a0434a2bfc0db13,op=1) && (target(child_pointer_return_callee@ram:8597760))) | `true` | must | machine observation |
| G1 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, may, C8: callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && ((target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 != const:0:8)))) | `true` | must | machine observation |
| G2 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G3 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G13 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, may, C5: callsite(psm-function-sha256-v1-513ad04563d7839ddf47204bf33b1daa6d5042d7279569297a0434a2bfc0db13,op=1) && (target(child_pointer_return_callee@ram:8597760))) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O1 / actual O9223372036854775858 / delta 0 |
| G14 | 0 | 8 bytes | whole access |  | read | data pointer (64 bits, may, C8: callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && ((target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 != const:0:8)))) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O1 / actual O9223372036854775859 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G1, G13, G14 | 1 | yes | +0x0/8B / R / data pointer | F0, F1, F4, F5 |
| S1 | G2, G3 | 1 | yes | +0x8/8B / R | F2, F3 |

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
| G13 | unknown origin | - | - | unknown |
| G14 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O7 (child_pointer_return_callee / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (child_pointer_return_callee / op2)` |
| `O7 (child_pointer_return_callee / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (child_pointer_return_callee / op2)` |
| `O4 (child_pointer_return_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (child_pointer_return_callee / op2)` |
| `O4 (child_pointer_return_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (child_pointer_return_callee / op2)` |
| `O23 (conditional_child_pointer_return_callee / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O11 (conditional_child_pointer_return_callee / op2)` |
| `O23 (conditional_child_pointer_return_callee / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O11 (conditional_child_pointer_return_callee / op2)` |
| `O18 (conditional_child_pointer_return_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O11 (conditional_child_pointer_return_callee / op2)` |
| `O18 (conditional_child_pointer_return_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O11 (conditional_child_pointer_return_callee / op2)` |
| `O32 (child_pointer_return_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O30 (child_pointer_return_caller / op3)` |
| `O32 (child_pointer_return_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O30 (child_pointer_return_caller / op3)` |
| `O33 (child_pointer_return_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O30 (child_pointer_return_caller / op3)` |
| `O33 (child_pointer_return_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O30 (child_pointer_return_caller / op3)` |
| `O43 (conditional_child_pointer_return_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O41 (conditional_child_pointer_return_caller / op3)` |
| `O43 (conditional_child_pointer_return_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O41 (conditional_child_pointer_return_caller / op3)` |
| `O44 (conditional_child_pointer_return_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O41 (conditional_child_pointer_return_caller / op3)` |
| `O44 (conditional_child_pointer_return_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O41 (conditional_child_pointer_return_caller / op3)` |
| `O20 (conditional_child_pointer_return_callee / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O12 (conditional_child_pointer_return_callee / op3)` |
| `O26 (conditional_child_pointer_return_callee / V9)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O12 (conditional_child_pointer_return_callee / op3)` |
| `O20 (conditional_child_pointer_return_callee / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O13 (conditional_child_pointer_return_callee / op4)` |
| `O4 (child_pointer_return_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (child_pointer_return_callee / op2)` |
| `O18 (conditional_child_pointer_return_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O11 (conditional_child_pointer_return_callee / op2)` |
| `O33 (child_pointer_return_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O30 (child_pointer_return_caller / op3)` |
| `O35 (child_pointer_return_caller / V4)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O28 (child_pointer_return_caller / op1)` |
| `O44 (conditional_child_pointer_return_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O41 (conditional_child_pointer_return_caller / op3)` |
| `O46 (conditional_child_pointer_return_caller / V4)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O39 (conditional_child_pointer_return_caller / op1)` |
| `O50 (child_pointer_return_caller / V9223372036854775858)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-513ad04563d7839ddf47204bf33b1daa6d5042d7279569297a0434a2bfc0db13,op=1) && (true)` | `O28 (child_pointer_return_caller / op1)` |
| `O21 (conditional_child_pointer_return_callee / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O14 (conditional_child_pointer_return_callee / op5)` |
| `O51 (conditional_child_pointer_return_caller / V9223372036854775859)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && (true)` | `O39 (conditional_child_pointer_return_caller / op1)` |
| `O6 (child_pointer_return_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-513ad04563d7839ddf47204bf33b1daa6d5042d7279569297a0434a2bfc0db13,op=1) && (target(child_pointer_return_callee@ram:8597760))` | `O28 (child_pointer_return_caller / op1)` |
| `O21 (conditional_child_pointer_return_callee / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && ((target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 == const:0:8)))` | `O39 (conditional_child_pointer_return_caller / op1)` |
| `O22 (conditional_child_pointer_return_callee / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C8 / `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && ((target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 != const:0:8)))` | `O39 (conditional_child_pointer_return_caller / op1)` |
| `O7 (child_pointer_return_callee / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (child_pointer_return_callee / op2)` |
| `O23 (conditional_child_pointer_return_callee / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O11 (conditional_child_pointer_return_callee / op2)` |
| `O32 (child_pointer_return_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O30 (child_pointer_return_caller / op3)` |
| `O43 (conditional_child_pointer_return_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O41 (conditional_child_pointer_return_caller / op3)` |
| `O43 (conditional_child_pointer_return_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C7 / `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && ((target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 == const:0:8)))` | `O39 (conditional_child_pointer_return_caller / op1)` |
| `O5 (child_pointer_return_callee / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-513ad04563d7839ddf47204bf33b1daa6d5042d7279569297a0434a2bfc0db13,op=1) && (target(child_pointer_return_callee@ram:8597760))` | `O2 (child_pointer_return_callee / op3)` |
| `O23 (conditional_child_pointer_return_callee / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && ((target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 == const:0:8)))` | `O14 (conditional_child_pointer_return_callee / op5)` |
| `O19 (conditional_child_pointer_return_callee / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C8 / `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && ((target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 != const:0:8)))` | `O16 (conditional_child_pointer_return_callee / op7)` |
| `O50 (child_pointer_return_caller / V9223372036854775858)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-513ad04563d7839ddf47204bf33b1daa6d5042d7279569297a0434a2bfc0db13,op=1) && (true)` | `O28 (child_pointer_return_caller / op1)` |
| `O51 (conditional_child_pointer_return_caller / V9223372036854775859)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && (true)` | `O39 (conditional_child_pointer_return_caller / op1)` |
| `O6 (child_pointer_return_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-513ad04563d7839ddf47204bf33b1daa6d5042d7279569297a0434a2bfc0db13,op=1) && (target(child_pointer_return_callee@ram:8597760))` | `O28 (child_pointer_return_caller / op1)` |
| `O21 (conditional_child_pointer_return_callee / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7 / `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && ((target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 == const:0:8)))` | `O39 (conditional_child_pointer_return_caller / op1)` |
| `O22 (conditional_child_pointer_return_callee / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C8 / `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && ((target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 != const:0:8)))` | `O39 (conditional_child_pointer_return_caller / op1)` |
| `O44 (conditional_child_pointer_return_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `true` | `O41 (conditional_child_pointer_return_caller / op3)` |
| `O5 (child_pointer_return_callee / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-513ad04563d7839ddf47204bf33b1daa6d5042d7279569297a0434a2bfc0db13,op=1) && (target(child_pointer_return_callee@ram:8597760))` | `O2 (child_pointer_return_callee / op3)` |
| `O23 (conditional_child_pointer_return_callee / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7 / `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && ((target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 == const:0:8)))` | `O14 (conditional_child_pointer_return_callee / op5)` |
| `O19 (conditional_child_pointer_return_callee / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C8 / `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && ((target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 != const:0:8)))` | `O16 (conditional_child_pointer_return_callee / op7)` |
| `O18 (conditional_child_pointer_return_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C7 / `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && ((target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 == const:0:8)))` | `O10 (conditional_child_pointer_return_callee / op1)` |
| `O44 (conditional_child_pointer_return_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C7 / `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && ((target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 == const:0:8)))` | `O40 (conditional_child_pointer_return_caller / op2)` |
| `O43 (conditional_child_pointer_return_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && ((target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 == const:0:8)))` | `O40 (conditional_child_pointer_return_caller / op2)` |
| `O43 (conditional_child_pointer_return_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7 / `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && ((target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 == const:0:8)))` | `O40 (conditional_child_pointer_return_caller / op2)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / child_pointer_return_callee / G0 +0x0 / 8 bytes / operation child_pointer_return_callee O2 / constant address / original guard C0 `true` | field #4 / child_pointer_return_caller / G13 +0x0 / 8 bytes (delta +0x0, may; constant address; context C13: true) | child_pointer_return_caller O9223372036854775858 -> child_pointer_return_callee O4 | C4 / child_pointer_return_caller / `callsite(psm-function-sha256-v1-513ad04563d7839ddf47204bf33b1daa6d5042d7279569297a0434a2bfc0db13,op=1) && (true)` |
| field #1 / local observation / conditional_child_pointer_return_callee / G1 +0x0 / 8 bytes / operation conditional_child_pointer_return_callee O2 / constant address / original guard C1 `true` | field #5 / conditional_child_pointer_return_caller / G14 +0x0 / 8 bytes (delta +0x0, may; constant address; context C14: true) | conditional_child_pointer_return_caller O9223372036854775859 -> conditional_child_pointer_return_callee O6 | C6 / conditional_child_pointer_return_caller / `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && (true)` |
| field #2 / local observation / child_pointer_return_caller / G2 +0x8 / 8 bytes / operation child_pointer_return_caller O3 / constant address / original guard C2 `true` | — | child_pointer_return_callee O3 -> child_pointer_return_caller O1 | C5 / child_pointer_return_caller / `callsite(psm-function-sha256-v1-513ad04563d7839ddf47204bf33b1daa6d5042d7279569297a0434a2bfc0db13,op=1) && (target(child_pointer_return_callee@ram:8597760))` |
| field #3 / local observation / conditional_child_pointer_return_caller / G3 +0x8 / 8 bytes / operation conditional_child_pointer_return_caller O3 / constant address / original guard C3 `true` | — | conditional_child_pointer_return_callee O4 -> conditional_child_pointer_return_caller O1 | C7 / conditional_child_pointer_return_caller / `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && ((target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 == const:0:8)))` |
| field #3 / local observation / conditional_child_pointer_return_caller / G3 +0x8 / 8 bytes / operation conditional_child_pointer_return_caller O3 / constant address / original guard C3 `true` | — | conditional_child_pointer_return_callee O5 -> conditional_child_pointer_return_caller O1 | C8 / conditional_child_pointer_return_caller / `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && ((target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 != const:0:8)))` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C4 | 0 | yes | F2 | O7 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F2 | O32 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | yes | F3 | O23 | - | - | No typed atoms | - | - | - | - |
| C7 | 0 | yes | F3 | O43 | - | - | No typed atoms | - | - | - | - |
| C8 | 0 | yes | F3 | O43 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C13 | C0 | child_pointer_return_callee / F0 | `true` |
| C13 | C4 | child_pointer_return_caller / F2 | `callsite(psm-function-sha256-v1-513ad04563d7839ddf47204bf33b1daa6d5042d7279569297a0434a2bfc0db13,op=1) && (true)` |
| C14 | C1 | conditional_child_pointer_return_callee / F1 | `true` |
| C14 | C6 | conditional_child_pointer_return_caller / F3 | `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O50 | F2 | `register:0x8:8` |
| O51 | F3 | `register:0x8:8` |
| O52 | F3 | `register:0x10:8` |
```mermaid
flowchart LR
  O4["F0 / V1"]
  O5["F0 / V2"]
  O6["F0 / V3"]
  O7["F0 / V4"]
  O8["F0 / V5"]
  O9["F0 / V6"]
  O18["F1 / V1"]
  O19["F1 / V2"]
  O20["F1 / V3"]
  O21["F1 / V4"]
  O22["F1 / V5"]
  O23["F1 / V6"]
  O24["F1 / V7"]
  O25["F1 / V8"]
  O26["F1 / V9"]
  O32["F2 / V1"]
  O33["F2 / V2"]
  O34["F2 / V3"]
  O36["F2 / V5"]
  O37["F2 / V6"]
  O43["F3 / V1"]
  O44["F3 / V2"]
  O45["F3 / V3"]
  O47["F3 / V5"]
  O48["F3 / V6"]
  O50["F2 / implicit input register:0x8:8"]
  O51["F3 / implicit input register:0x8:8"]
  O52["F3 / implicit input register:0x10:8"]
  O7 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O23 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O18
  O32 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O30| O33
  O43 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O41| O44
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O9 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O4 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O5 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O2| O6
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O18
  O24 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O18
  O25 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O11| O19
  O18 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O11| O19
  O26 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O12| O20
  O24 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O12| O20
  O23 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O14| O21
  O19 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O16| O22
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O33
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O33
  O37 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O30| O34
  O33 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O30| O34
  O43 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O40| O44
  O47 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O40| O44
  O48 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O41| O45
  O44 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O41| O45
  O50 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O28| O7
  O50 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O28| O7
  O6 -.->|call return / call return transfer / 0..64 to 0..64 / c5 / boundary O28| O32
  O6 -.->|exact bits / call return transfer / 0..64 to 0..64 / c5 / boundary O28| O32
  O51 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6 / boundary O39| O23
  O51 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6 / boundary O39| O23
  O52 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6 / boundary O39| O26
  O52 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6 / boundary O39| O26
  O21 -.->|call return / call return transfer / 0..64 to 0..64 / c7 / boundary O39| O43
  O21 -.->|exact bits / call return transfer / 0..64 to 0..64 / c7 / boundary O39| O43
  O22 -.->|call return / call return transfer / 0..64 to 0..64 / c8 / boundary O39| O43
  O22 -.->|exact bits / call return transfer / 0..64 to 0..64 / c8 / boundary O39| O43
  O5 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O2| O6
  O23 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O14| O21
  O19 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O16| O22
  O50 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O28| O7
  O6 -.->|same object / call return transfer / 0..64 to 0..64 / c5 / boundary O28| O32
  O51 -.->|same object / call argument transfer / 0..64 to 0..64 / c6 / boundary O39| O23
  O21 -.->|same object / call return transfer / 0..64 to 0..64 / c7 / boundary O39| O43
  O22 -.->|same object / call return transfer / 0..64 to 0..64 / c8 / boundary O39| O43
  O32 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O30| O33
  O43 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O41| O44
  O7 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O23 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O18
  O23 -.->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c7 / boundary O10| O18
  O32 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O29| O33
  O43 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O40| O44
  O43 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c7 / boundary O40| O44
  O32 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O29| O33
  O43 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O40| O44
  O43 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c7 / boundary O40| O44
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +0 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +0 bytes | address calculation | O23 | unspecified | O18 | unspecified | 1 | `true` | must | 11 |
| address expression / delta +8 bytes | address calculation | O32 | unspecified | O33 | unspecified | 2 | `true` | must | 30 |
| address expression / delta +8 bytes | address calculation | O43 | unspecified | O44 | unspecified | 3 | `true` | must | 41 |
| computed dependency | address calculation | O7 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O8 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O9 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O4 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| exact bits | exact identity | O5 | [0,64) | O6 | [0,64) | - | `true` | must | 2 |
| computed dependency | address calculation | O23 | unspecified | O18 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O24 | unspecified | O18 | unspecified | - | `true` | may | 10 |
| computed dependency | memory load | O25 | unspecified | O19 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O18 | unspecified | O19 | unspecified | - | `true` | may | 11 |
| computed dependency | computed | O26 | unspecified | O20 | unspecified | - | `true` | may | 12 |
| computed dependency | computed | O24 | unspecified | O20 | unspecified | - | `true` | may | 12 |
| exact bits | exact identity | O23 | [0,64) | O21 | [0,64) | - | `true` | must | 14 |
| exact bits | exact identity | O19 | [0,64) | O22 | [0,64) | - | `true` | must | 16 |
| computed dependency | address calculation | O32 | unspecified | O33 | unspecified | - | `true` | may | 29 |
| computed dependency | address calculation | O36 | unspecified | O33 | unspecified | - | `true` | may | 29 |
| computed dependency | memory load | O37 | unspecified | O34 | unspecified | - | `true` | may | 30 |
| computed dependency | memory load | O33 | unspecified | O34 | unspecified | - | `true` | may | 30 |
| computed dependency | address calculation | O43 | unspecified | O44 | unspecified | - | `true` | may | 40 |
| computed dependency | address calculation | O47 | unspecified | O44 | unspecified | - | `true` | may | 40 |
| computed dependency | memory load | O48 | unspecified | O45 | unspecified | - | `true` | may | 41 |
| computed dependency | memory load | O44 | unspecified | O45 | unspecified | - | `true` | may | 41 |
| call argument | call argument transfer | O50 | [0,64) | O7 | [0,64) | 4 | `true` | may | 28 |
| exact bits | call argument transfer | O50 | [0,64) | O7 | [0,64) | 4 | `true` | may | 28 |
| call return | call return transfer | O6 | [0,64) | O32 | [0,64) | 5 | `target(child_pointer_return_callee@ram:8597760)` | may | 28 |
| exact bits | call return transfer | O6 | [0,64) | O32 | [0,64) | 5 | `target(child_pointer_return_callee@ram:8597760)` | may | 28 |
| call argument | call argument transfer | O51 | [0,64) | O23 | [0,64) | 6 | `true` | may | 39 |
| exact bits | call argument transfer | O51 | [0,64) | O23 | [0,64) | 6 | `true` | may | 39 |
| call argument | call argument transfer | O52 | [0,64) | O26 | [0,64) | 6 | `true` | may | 39 |
| exact bits | call argument transfer | O52 | [0,64) | O26 | [0,64) | 6 | `true` | may | 39 |
| call return | call return transfer | O21 | [0,64) | O43 | [0,64) | 7 | `(target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 == const:0:8))` | may | 39 |
| exact bits | call return transfer | O21 | [0,64) | O43 | [0,64) | 7 | `(target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 == const:0:8))` | may | 39 |
| call return | call return transfer | O22 | [0,64) | O43 | [0,64) | 8 | `(target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 != const:0:8))` | may | 39 |
| exact bits | call return transfer | O22 | [0,64) | O43 | [0,64) | 8 | `(target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 != const:0:8))` | may | 39 |
| same object | exact identity | O5 | [0,64) | O6 | [0,64) | - | `true` | must | 2 |
| same object | exact identity | O23 | [0,64) | O21 | [0,64) | - | `true` | must | 14 |
| same object | exact identity | O19 | [0,64) | O22 | [0,64) | - | `true` | must | 16 |
| same object | call argument transfer | O50 | [0,64) | O7 | [0,64) | 4 | `true` | may | 28 |
| same object | call return transfer | O6 | [0,64) | O32 | [0,64) | 5 | `target(child_pointer_return_callee@ram:8597760)` | may | 28 |
| same object | call argument transfer | O51 | [0,64) | O23 | [0,64) | 6 | `true` | may | 39 |
| same object | call return transfer | O21 | [0,64) | O43 | [0,64) | 7 | `(target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 == const:0:8))` | may | 39 |
| same object | call return transfer | O22 | [0,64) | O43 | [0,64) | 8 | `(target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 != const:0:8))` | may | 39 |
| subobject / delta +8 bytes | address calculation | O32 | unspecified | O33 | unspecified | 2 | `true` | must | 30 |
| subobject / delta +8 bytes | address calculation | O43 | unspecified | O44 | unspecified | 3 | `true` | must | 41 |
| address expression / delta +0 bytes | address calculation | O7 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +0 bytes | address calculation | O23 | unspecified | O18 | unspecified | 1 | `true` | must | 10 |
| address expression / delta +0 bytes | address calculation | O23 | unspecified | O18 | unspecified | 7 | `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && ((target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 == const:0:8)))` | may | 10 |
| address expression / delta +8 bytes | address calculation | O32 | unspecified | O33 | unspecified | 2 | `true` | must | 29 |
| address expression / delta +8 bytes | address calculation | O43 | unspecified | O44 | unspecified | 3 | `true` | must | 40 |
| address expression / delta +8 bytes | address calculation | O43 | unspecified | O44 | unspecified | 7 | `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && ((target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 == const:0:8)))` | may | 40 |
| subobject / delta +8 bytes | address calculation | O32 | unspecified | O33 | unspecified | 2 | `true` | must | 29 |
| subobject / delta +8 bytes | address calculation | O43 | unspecified | O44 | unspecified | 3 | `true` | must | 40 |
| subobject / delta +8 bytes | address calculation | O43 | unspecified | O44 | unspecified | 7 | `callsite(psm-function-sha256-v1-bb293f3c77840a513d60458468702f1c30b4b50fd5e259289de34b1994f485ab,op=1) && ((target(conditional_child_pointer_return_callee@ram:8598272) && (true && register:16:8 == const:0:8)))` | may | 40 |

## Independent machine oracle

### MUST

- The callee's eight-byte LOAD is anchored at parent-relative offset +0.
- The caller's eight-byte LOAD is reached through the matching RAX return and is anchored at child-relative offset +8.
- The conditional return exposes two distinct RAX source values, one for the parent and one for the loaded child pointer.

### MAY

- The call-return relations keep both guarded alternatives and their provenance.

### MUST NOT

- The parent pointer slot and the returned pointee are separate object views; connectivity does not prove SameObject.
- The conditional self-return does not collapse the child-return path into the same object.

## Unresolved frontiers

No unresolved frontiers were returned.
