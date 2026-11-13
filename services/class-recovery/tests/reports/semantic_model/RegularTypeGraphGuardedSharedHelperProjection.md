# RegularTypeGraphGuardedSharedHelperProjection

Two independent caller functions pass unadjusted object pointers to one helper. The helper reads +0x10 only under its own +0x08 tag-equals-one guard. The semantic index must project that machine field into each caller without mixing either caller's invocation context with the helper-local predicate scope.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `guarded-shared-helper-type-views-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 3 / 19 / 30 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 5 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 0 |
| Relations / fields / type uses / frontiers | 67 / 9 / 74 / 1 |
| Source instructions / exact encodings / observed bytes | 19 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `second_guarded_helper_caller` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `first_guarded_helper_caller` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `guarded_shared_helper` | 0 / 11 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `second_guarded_helper_caller` at `ram:0x9d3000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `first_guarded_helper_caller` at `ram:0x9d2000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `guarded_shared_helper` at `ram:0x9d1000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function guarded_shared_helper

Entry: `ram:0x9d1000`; graph revision: 1; operations: 11; values: 16.

### Independent source-model oracle

```c
unsigned int guarded_shared_helper(Record *p) {
    if (p->tag == 1) return p->payload->value + 1U;
    return 0;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9d1000 | 0 | INT_ADD | unique:0x9d1100:8 | register:0x8:8, const:0x8:8 |
| ram:0x9d1001 | 0 | LOAD | unique:0x9d1108:4 | const:0x1:8, unique:0x9d1100:8 |
| ram:0x9d1002 | 0 | INT_EQUAL | unique:0x9d1110:1 | unique:0x9d1108:4, const:0x1:4 |
| ram:0x9d1003 | 0 | CBRANCH | - | const:0x9d1006:8, unique:0x9d1110:1 |
| ram:0x9d1004 | 0 | RETURN | - | const:0x0:8 |
| ram:0x9d1006 | 0 | INT_ADD | unique:0x9d1118:8 | register:0x8:8, const:0x10:8 |
| ram:0x9d1007 | 0 | LOAD | unique:0x9d1120:8 | const:0x1:8, unique:0x9d1118:8 |
| ram:0x9d1008 | 0 | INT_ADD | unique:0x9d1128:8 | unique:0x9d1120:8, const:0x20:8 |
| ram:0x9d1009 | 0 | LOAD | unique:0x9d1130:4 | const:0x1:8, unique:0x9d1128:8 |
| ram:0x9d100a | 0 | INT_ADD | register:0x0:4 | unique:0x9d1130:4, const:0x1:4 |
| ram:0x9d100b | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_3
  B_F0_1 -->|e3 / guarded| B_F0_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:10293512:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:10293512:4] != const:1:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 7 | 8 bytes | read | 16 | no |
| 3 | 9 | 4 bytes | read | 32 | no |

## Function first_guarded_helper_caller

Entry: `ram:0x9d2000`; graph revision: 2; operations: 4; values: 7.

### Independent source-model oracle

```c
void first_caller(Record *p) {
    (void)p->marker;
    (void)guarded_shared_helper(p);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9d2000 | 0 | INT_ADD | unique:0x9d2100:8 | register:0x8:8, const:0x20:8 |
| ram:0x9d2001 | 0 | LOAD | unique:0x9d2108:4 | const:0x1:8, unique:0x9d2100:8 |
| ram:0x9d2002 | 0 | CALL | - | const:0x9d1000:8 |
| ram:0x9d2003 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 32 | no |

## Function second_guarded_helper_caller

Entry: `ram:0x9d3000`; graph revision: 3; operations: 4; values: 7.

### Independent source-model oracle

```c
void second_caller(Record *p) {
    (void)p->marker;
    (void)guarded_shared_helper(p);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9d3000 | 0 | INT_ADD | unique:0x9d3100:8 | register:0x8:8, const:0x20:8 |
| ram:0x9d3001 | 0 | LOAD | unique:0x9d3108:4 | const:0x1:8, unique:0x9d3100:8 |
| ram:0x9d3002 | 0 | CALL | - | const:0x9d1000:8 |
| ram:0x9d3003 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 32 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O39, O40 | `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | may | prior row #2 / original machine field #2 / source guard context C2 `true` via call O3 / actual O3 / delta 0 |
| G0 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C15: (true && value:v2[unique:slot1:4] == const:1:4))<br/>data pointer (64 bits, must, C3: (true && value:v2[unique:slot1:4] == const:1:4))<br/>data pointer (unspecified width, must, C16: (true && value:v2[unique:slot1:4] == const:1:4)) | `(true && value:v2[unique:slot1:4] == const:1:4)` | may | prior row #3 / original machine field #3 / source guard context C16 `(true && value:v2[unique:slot1:4] == const:1:4)` via call O3 / actual O3 / delta 0 |
| G0 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | may | prior row #2 / original machine field #2 / source guard context C2 `true` via call O3 / actual O3 / delta 0 |
| G1 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C15: (true && value:v2[unique:slot1:4] == const:1:4))<br/>data pointer (64 bits, must, C3: (true && value:v2[unique:slot1:4] == const:1:4))<br/>data pointer (unspecified width, must, C16: (true && value:v2[unique:slot1:4] == const:1:4)) | `(true && value:v2[unique:slot1:4] == const:1:4)` | may | prior row #3 / original machine field #3 / source guard context C16 `(true && value:v2[unique:slot1:4] == const:1:4)` via call O3 / actual O3 / delta 0 |
| G1 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G2 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C15: (true && value:v2[unique:slot1:4] == const:1:4))<br/>data pointer (64 bits, must, C3: (true && value:v2[unique:slot1:4] == const:1:4))<br/>data pointer (unspecified width, must, C16: (true && value:v2[unique:slot1:4] == const:1:4)) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G3 | 32 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G1 | 3 | yes | +0x8/4B / R / integer<br>+0x10/8B / R / data pointer<br>+0x20/4B / R | F0, F1, F5, F6, F7, F8 |
| S1 | G2 | 2 | yes | +0x8/4B / R / integer<br>+0x10/8B / R / data pointer | F2, F3 |
| S2 | G3 | 1 | yes | +0x20/4B / R / integer | F4 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O6 (second_guarded_helper_caller / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (second_guarded_helper_caller / op2)` |
| `O6 (second_guarded_helper_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (second_guarded_helper_caller / op2)` |
| `O4 (second_guarded_helper_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (second_guarded_helper_caller / op2)` |
| `O4 (second_guarded_helper_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (second_guarded_helper_caller / op2)` |
| `O17 (first_guarded_helper_caller / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (first_guarded_helper_caller / op2)` |
| `O17 (first_guarded_helper_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (first_guarded_helper_caller / op2)` |
| `O15 (first_guarded_helper_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (first_guarded_helper_caller / op2)` |
| `O15 (first_guarded_helper_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (first_guarded_helper_caller / op2)` |
| `O41 (guarded_shared_helper / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O23 (guarded_shared_helper / op2)` |
| `O41 (guarded_shared_helper / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O23 (guarded_shared_helper / op2)` |
| `O33 (guarded_shared_helper / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O23 (guarded_shared_helper / op2)` |
| `O33 (guarded_shared_helper / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O23 (guarded_shared_helper / op2)` |
| `O41 (guarded_shared_helper / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O28 (guarded_shared_helper / op7)` |
| `O41 (guarded_shared_helper / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O28 (guarded_shared_helper / op7)` |
| `O36 (guarded_shared_helper / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O28 (guarded_shared_helper / op7)` |
| `O36 (guarded_shared_helper / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O28 (guarded_shared_helper / op7)` |
| `O37 (guarded_shared_helper / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O30 (guarded_shared_helper / op9)` |
| `O37 (guarded_shared_helper / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O30 (guarded_shared_helper / op9)` |
| `O38 (guarded_shared_helper / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O30 (guarded_shared_helper / op9)` |
| `O38 (guarded_shared_helper / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O30 (guarded_shared_helper / op9)` |
| `O35 (guarded_shared_helper / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O24 (guarded_shared_helper / op3)` |
| `O34 (guarded_shared_helper / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O24 (guarded_shared_helper / op3)` |
| `O35 (guarded_shared_helper / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O25 (guarded_shared_helper / op4)` |
| `O40 (guarded_shared_helper / V8)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O31 (guarded_shared_helper / op10)` |
| `O39 (guarded_shared_helper / V7)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O31 (guarded_shared_helper / op10)` |
| `O4 (second_guarded_helper_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (second_guarded_helper_caller / op2)` |
| `O9 (second_guarded_helper_caller / V6)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O2 (second_guarded_helper_caller / op3)` |
| `O15 (first_guarded_helper_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O12 (first_guarded_helper_caller / op2)` |
| `O20 (first_guarded_helper_caller / V6)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O13 (first_guarded_helper_caller / op3)` |
| `O33 (guarded_shared_helper / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O23 (guarded_shared_helper / op2)` |
| `O36 (guarded_shared_helper / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O28 (guarded_shared_helper / op7)` |
| `O38 (guarded_shared_helper / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O30 (guarded_shared_helper / op9)` |
| `O41 (guarded_shared_helper / V9)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-05969845af3d898dae032085f9aec8980fcf5acce9db0652ba16d00014c46c58,op=3) && (true)` | `O2 (second_guarded_helper_caller / op3)` |
| `O41 (guarded_shared_helper / V9)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-25169e34bc95610b8cf6099515407f27e4728474b58ccf27afac9ced44ea20cd,op=3) && (true)` | `O13 (first_guarded_helper_caller / op3)` |
| `O6 (second_guarded_helper_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-05969845af3d898dae032085f9aec8980fcf5acce9db0652ba16d00014c46c58,op=3) && (true)` | `O2 (second_guarded_helper_caller / op3)` |
| `O17 (first_guarded_helper_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-25169e34bc95610b8cf6099515407f27e4728474b58ccf27afac9ced44ea20cd,op=3) && (true)` | `O13 (first_guarded_helper_caller / op3)` |
| `O6 (second_guarded_helper_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (second_guarded_helper_caller / op2)` |
| `O17 (first_guarded_helper_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O12 (first_guarded_helper_caller / op2)` |
| `O41 (guarded_shared_helper / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O23 (guarded_shared_helper / op2)` |
| `O41 (guarded_shared_helper / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O28 (guarded_shared_helper / op7)` |
| `O37 (guarded_shared_helper / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O30 (guarded_shared_helper / op9)` |
| `O33 (guarded_shared_helper / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `true` | `O23 (guarded_shared_helper / op2)` |
| `O36 (guarded_shared_helper / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O28 (guarded_shared_helper / op7)` |
| `O6 (second_guarded_helper_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-05969845af3d898dae032085f9aec8980fcf5acce9db0652ba16d00014c46c58,op=3) && (true)` | `O2 (second_guarded_helper_caller / op3)` |
| `O17 (first_guarded_helper_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-25169e34bc95610b8cf6099515407f27e4728474b58ccf27afac9ced44ea20cd,op=3) && (true)` | `O13 (first_guarded_helper_caller / op3)` |
| `O4 (second_guarded_helper_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-05969845af3d898dae032085f9aec8980fcf5acce9db0652ba16d00014c46c58,op=3) && (true)` | `O0 (second_guarded_helper_caller / op1)` |
| `O15 (first_guarded_helper_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-25169e34bc95610b8cf6099515407f27e4728474b58ccf27afac9ced44ea20cd,op=3) && (true)` | `O11 (first_guarded_helper_caller / op1)` |
| `O33 (guarded_shared_helper / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O22 (guarded_shared_helper / op1)` |
| `O33 (guarded_shared_helper / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-05969845af3d898dae032085f9aec8980fcf5acce9db0652ba16d00014c46c58,op=3) && (true)` | `O22 (guarded_shared_helper / op1)` |
| `O33 (guarded_shared_helper / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-25169e34bc95610b8cf6099515407f27e4728474b58ccf27afac9ced44ea20cd,op=3) && (true)` | `O22 (guarded_shared_helper / op1)` |
| `O36 (guarded_shared_helper / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C10 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O27 (guarded_shared_helper / op6)` |
| `O36 (guarded_shared_helper / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C11 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O27 (guarded_shared_helper / op6)` |
| `O36 (guarded_shared_helper / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C12 / `(callsite(psm-function-sha256-v1-05969845af3d898dae032085f9aec8980fcf5acce9db0652ba16d00014c46c58,op=3) && (true)) && ((true && value:v2[unique:10293512:4] == const:1:4))` | `O27 (guarded_shared_helper / op6)` |
| `O36 (guarded_shared_helper / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C13 / `(callsite(psm-function-sha256-v1-25169e34bc95610b8cf6099515407f27e4728474b58ccf27afac9ced44ea20cd,op=3) && (true)) && ((true && value:v2[unique:10293512:4] == const:1:4))` | `O27 (guarded_shared_helper / op6)` |
| `O41 (guarded_shared_helper / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-05969845af3d898dae032085f9aec8980fcf5acce9db0652ba16d00014c46c58,op=3) && (true)` | `O22 (guarded_shared_helper / op1)` |
| `O41 (guarded_shared_helper / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-25169e34bc95610b8cf6099515407f27e4728474b58ccf27afac9ced44ea20cd,op=3) && (true)` | `O22 (guarded_shared_helper / op1)` |
| `O41 (guarded_shared_helper / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C10 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O27 (guarded_shared_helper / op6)` |
| `O41 (guarded_shared_helper / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C11 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O27 (guarded_shared_helper / op6)` |
| `O41 (guarded_shared_helper / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C12 / `(callsite(psm-function-sha256-v1-05969845af3d898dae032085f9aec8980fcf5acce9db0652ba16d00014c46c58,op=3) && (true)) && ((true && value:v2[unique:10293512:4] == const:1:4))` | `O27 (guarded_shared_helper / op6)` |
| `O41 (guarded_shared_helper / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C13 / `(callsite(psm-function-sha256-v1-25169e34bc95610b8cf6099515407f27e4728474b58ccf27afac9ced44ea20cd,op=3) && (true)) && ((true && value:v2[unique:10293512:4] == const:1:4))` | `O27 (guarded_shared_helper / op6)` |
| `O38 (guarded_shared_helper / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C15 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O29 (guarded_shared_helper / op8)` |
| `O37 (guarded_shared_helper / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C15 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O29 (guarded_shared_helper / op8)` |
| `O41 (guarded_shared_helper / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-05969845af3d898dae032085f9aec8980fcf5acce9db0652ba16d00014c46c58,op=3) && (true)` | `O22 (guarded_shared_helper / op1)` |
| `O41 (guarded_shared_helper / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-25169e34bc95610b8cf6099515407f27e4728474b58ccf27afac9ced44ea20cd,op=3) && (true)` | `O22 (guarded_shared_helper / op1)` |
| `O41 (guarded_shared_helper / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C10 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O27 (guarded_shared_helper / op6)` |
| `O41 (guarded_shared_helper / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C11 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O27 (guarded_shared_helper / op6)` |
| `O41 (guarded_shared_helper / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C12 / `(callsite(psm-function-sha256-v1-05969845af3d898dae032085f9aec8980fcf5acce9db0652ba16d00014c46c58,op=3) && (true)) && ((true && value:v2[unique:10293512:4] == const:1:4))` | `O27 (guarded_shared_helper / op6)` |
| `O41 (guarded_shared_helper / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C13 / `(callsite(psm-function-sha256-v1-25169e34bc95610b8cf6099515407f27e4728474b58ccf27afac9ced44ea20cd,op=3) && (true)) && ((true && value:v2[unique:10293512:4] == const:1:4))` | `O27 (guarded_shared_helper / op6)` |
| `O37 (guarded_shared_helper / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C15 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O29 (guarded_shared_helper / op8)` |
| `O33 (guarded_shared_helper / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O22 (guarded_shared_helper / op1)` |
| `O36 (guarded_shared_helper / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C10 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O27 (guarded_shared_helper / op6)` |
| `O36 (guarded_shared_helper / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C11 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O27 (guarded_shared_helper / op6)` |
| `O37 (guarded_shared_helper / V5)` | data pointer | unspecified | whole value | lower alternative | none | must | C16 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O28 (guarded_shared_helper / op7)` |
| `O37 (guarded_shared_helper / V5)` | data pointer | unspecified | whole value | upper requirement | none | must | C16 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O28 (guarded_shared_helper / op7)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #2 / local observation / guarded_shared_helper / G2 +0x8 / 4 bytes / operation guarded_shared_helper O2 / constant address / original guard C2 `true` | field #5 / second_guarded_helper_caller / G0 +0x8 / 4 bytes (delta +0x0, may; constant address; context C17: true) | second_guarded_helper_caller O3 -> guarded_shared_helper O9 | C4 / second_guarded_helper_caller / `callsite(psm-function-sha256-v1-05969845af3d898dae032085f9aec8980fcf5acce9db0652ba16d00014c46c58,op=3) && (true)` |
| field #2 / local observation / guarded_shared_helper / G2 +0x8 / 4 bytes / operation guarded_shared_helper O2 / constant address / original guard C2 `true` | field #6 / first_guarded_helper_caller / G1 +0x8 / 4 bytes (delta +0x0, may; constant address; context C18: true) | first_guarded_helper_caller O3 -> guarded_shared_helper O9 | C5 / first_guarded_helper_caller / `callsite(psm-function-sha256-v1-25169e34bc95610b8cf6099515407f27e4728474b58ccf27afac9ced44ea20cd,op=3) && (true)` |
| field #3 / local observation / guarded_shared_helper / G2 +0x10 / 8 bytes / operation guarded_shared_helper O7 / constant address / original guard C16 `(true && value:v2[unique:slot1:4] == const:1:4)` | field #7 / second_guarded_helper_caller / G0 +0x10 / 8 bytes (delta +0x0, may; constant address; context C19: (true && value:v2[unique:slot1:4] == const:1:4)) | second_guarded_helper_caller O3 -> guarded_shared_helper O9 | C4 / second_guarded_helper_caller / `callsite(psm-function-sha256-v1-05969845af3d898dae032085f9aec8980fcf5acce9db0652ba16d00014c46c58,op=3) && (true)` |
| field #3 / local observation / guarded_shared_helper / G2 +0x10 / 8 bytes / operation guarded_shared_helper O7 / constant address / original guard C16 `(true && value:v2[unique:slot1:4] == const:1:4)` | field #8 / first_guarded_helper_caller / G1 +0x10 / 8 bytes (delta +0x0, may; constant address; context C20: (true && value:v2[unique:slot1:4] == const:1:4)) | first_guarded_helper_caller O3 -> guarded_shared_helper O9 | C5 / first_guarded_helper_caller / `callsite(psm-function-sha256-v1-25169e34bc95610b8cf6099515407f27e4728474b58ccf27afac9ced44ea20cd,op=3) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F2 | - | B1 | e2 | `==` | O34 (32) | O44 (32) | O24 | may |
| C4 | 0 | yes | F0 | O41 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F1 | O41 | - | - | No typed atoms | - | - | - | - |
| C9 | 0 | yes | F2 | - | B1 | e2 | `==` | O34 (32) | O44 (32) | O24 | may |
| C10 | 0 | yes | F2 | - | B1 | e2 | `==` | O34 (32) | O44 (32) | O24 | may |
| C11 | 0 | yes | F2 | - | B1 | e2 | `==` | O34 (32) | O44 (32) | O24 | may |
| C14 | 0 | yes | F2 | - | B1 | e2 | `==` | O34 (32) | O44 (32) | O24 | may |
| C15 | 0 | yes | F2 | - | B1 | e2 | `==` | O34 (32) | O44 (32) | O24 | may |
| C16 | 0 | yes | F2 | O41 | B1 | e2 | `==` | O34 (32) | O44 (32) | O24 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C12 | C4 | second_guarded_helper_caller / F0 | `callsite(psm-function-sha256-v1-05969845af3d898dae032085f9aec8980fcf5acce9db0652ba16d00014c46c58,op=3) && (true)` |
| C12 | C9 | guarded_shared_helper / F2 | `(true && value:v2[unique:slot1:4] == const:1:4)` |
| C13 | C5 | first_guarded_helper_caller / F1 | `callsite(psm-function-sha256-v1-25169e34bc95610b8cf6099515407f27e4728474b58ccf27afac9ced44ea20cd,op=3) && (true)` |
| C13 | C9 | guarded_shared_helper / F2 | `(true && value:v2[unique:slot1:4] == const:1:4)` |
| C17 | C2 | guarded_shared_helper / F2 | `true` |
| C17 | C4 | second_guarded_helper_caller / F0 | `callsite(psm-function-sha256-v1-05969845af3d898dae032085f9aec8980fcf5acce9db0652ba16d00014c46c58,op=3) && (true)` |
| C18 | C2 | guarded_shared_helper / F2 | `true` |
| C18 | C5 | first_guarded_helper_caller / F1 | `callsite(psm-function-sha256-v1-25169e34bc95610b8cf6099515407f27e4728474b58ccf27afac9ced44ea20cd,op=3) && (true)` |
| C19 | C4 | second_guarded_helper_caller / F0 | `callsite(psm-function-sha256-v1-05969845af3d898dae032085f9aec8980fcf5acce9db0652ba16d00014c46c58,op=3) && (true)` |
| C19 | C16 | guarded_shared_helper / F2 | `(true && value:v2[unique:slot1:4] == const:1:4)` |
| C20 | C5 | first_guarded_helper_caller / F1 | `callsite(psm-function-sha256-v1-25169e34bc95610b8cf6099515407f27e4728474b58ccf27afac9ced44ea20cd,op=3) && (true)` |
| C20 | C16 | guarded_shared_helper / F2 | `(true && value:v2[unique:slot1:4] == const:1:4)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O4["F0 / V1"]
  O5["F0 / V2"]
  O6["F0 / V3"]
  O7["F0 / V4"]
  O8["F0 / V5"]
  O15["F1 / V1"]
  O16["F1 / V2"]
  O17["F1 / V3"]
  O18["F1 / V4"]
  O19["F1 / V5"]
  O33["F2 / V1"]
  O34["F2 / V2"]
  O35["F2 / V3"]
  O36["F2 / V4"]
  O37["F2 / V5"]
  O38["F2 / V6"]
  O39["F2 / V7"]
  O40["F2 / V8"]
  O41["F2 / V9"]
  O42["F2 / V10"]
  O43["F2 / V11"]
  O44["F2 / V12"]
  O47["F2 / V15"]
  O48["F2 / V16"]
  O6 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O17 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O15
  O41 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O33
  O41 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O28| O36
  O37 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O30| O38
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O8 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O4 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O15
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O15
  O19 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O16
  O15 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O16
  O41 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O33
  O42 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O33
  O43 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O23| O34
  O33 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O23| O34
  O34 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O24| O35
  O44 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O24| O35
  O41 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O36
  O47 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O36
  O43 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O28| O37
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O28| O37
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O38
  O48 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O38
  O43 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O30| O39
  O38 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O30| O39
  O39 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O31| O40
  O39 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O31| O40
  O44 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O31| O40
  O6 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O2| O41
  O6 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O2| O41
  O17 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5 / boundary O13| O41
  O17 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5 / boundary O13| O41
  O6 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O2| O41
  O17 -.->|same object / call argument transfer / 0..64 to 0..64 / c5 / boundary O13| O41
  O6 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O17 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O15
  O41 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O33
  O41 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O28| O36
  O37 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O30| O38
  O6 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O6 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O0| O4
  O17 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O15
  O17 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O11| O15
  O41 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O22| O33
  O41 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O22| O33
  O41 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O22| O33
  O41 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O22| O33
  O41 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c10 / boundary O27| O36
  O41 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c11 / boundary O27| O36
  O41 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c12 / boundary O27| O36
  O41 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c13 / boundary O27| O36
  O37 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c15 / boundary O29| O38
  O6 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O6 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O0| O4
  O17 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O15
  O17 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O11| O15
  O41 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O22| O33
  O41 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O22| O33
  O41 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O22| O33
  O41 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O22| O33
  O41 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c10 / boundary O27| O36
  O41 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c11 / boundary O27| O36
  O41 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c12 / boundary O27| O36
  O41 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c13 / boundary O27| O36
  O37 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c15 / boundary O29| O38
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +32 bytes | address calculation | O17 | unspecified | O15 | unspecified | 1 | `true` | must | 12 |
| address expression / delta +8 bytes | address calculation | O41 | unspecified | O33 | unspecified | 2 | `true` | must | 23 |
| address expression / delta +16 bytes | address calculation | O41 | unspecified | O36 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 28 |
| address expression / delta +32 bytes | address calculation | O37 | unspecified | O38 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 30 |
| computed dependency | address calculation | O6 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O7 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O8 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O4 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O17 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O18 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O19 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| computed dependency | memory load | O15 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O41 | unspecified | O33 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O42 | unspecified | O33 | unspecified | - | `true` | may | 22 |
| computed dependency | memory load | O43 | unspecified | O34 | unspecified | - | `true` | may | 23 |
| computed dependency | memory load | O33 | unspecified | O34 | unspecified | - | `true` | may | 23 |
| computed dependency | computed | O34 | unspecified | O35 | unspecified | - | `true` | may | 24 |
| computed dependency | computed | O44 | unspecified | O35 | unspecified | - | `true` | may | 24 |
| computed dependency | address calculation | O41 | unspecified | O36 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O47 | unspecified | O36 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O43 | unspecified | O37 | unspecified | - | `true` | may | 28 |
| computed dependency | address calculation | O36 | unspecified | O37 | unspecified | - | `true` | may | 28 |
| computed dependency | address calculation | O37 | unspecified | O38 | unspecified | - | `true` | may | 29 |
| computed dependency | address calculation | O48 | unspecified | O38 | unspecified | - | `true` | may | 29 |
| computed dependency | memory load | O43 | unspecified | O39 | unspecified | - | `true` | may | 30 |
| computed dependency | memory load | O38 | unspecified | O39 | unspecified | - | `true` | may | 30 |
| computed dependency | computed | O39 | unspecified | O40 | unspecified | - | `true` | may | 31 |
| semantic quantity | computed | O39 | unspecified | O40 | unspecified | - | `true` | hypothesis | 31 |
| computed dependency | computed | O44 | unspecified | O40 | unspecified | - | `true` | may | 31 |
| call argument | call argument transfer | O6 | [0,64) | O41 | [0,64) | 4 | `true` | may | 2 |
| exact bits | call argument transfer | O6 | [0,64) | O41 | [0,64) | 4 | `true` | may | 2 |
| call argument | call argument transfer | O17 | [0,64) | O41 | [0,64) | 5 | `true` | may | 13 |
| exact bits | call argument transfer | O17 | [0,64) | O41 | [0,64) | 5 | `true` | may | 13 |
| same object | call argument transfer | O6 | [0,64) | O41 | [0,64) | 4 | `true` | may | 2 |
| same object | call argument transfer | O17 | [0,64) | O41 | [0,64) | 5 | `true` | may | 13 |
| subobject / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +32 bytes | address calculation | O17 | unspecified | O15 | unspecified | 1 | `true` | must | 12 |
| subobject / delta +8 bytes | address calculation | O41 | unspecified | O33 | unspecified | 2 | `true` | must | 23 |
| subobject / delta +16 bytes | address calculation | O41 | unspecified | O36 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 28 |
| subobject / delta +32 bytes | address calculation | O37 | unspecified | O38 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 30 |
| address expression / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 4 | `callsite(psm-function-sha256-v1-05969845af3d898dae032085f9aec8980fcf5acce9db0652ba16d00014c46c58,op=3) && (true)` | may | 0 |
| address expression / delta +32 bytes | address calculation | O17 | unspecified | O15 | unspecified | 1 | `true` | must | 11 |
| address expression / delta +32 bytes | address calculation | O17 | unspecified | O15 | unspecified | 5 | `callsite(psm-function-sha256-v1-25169e34bc95610b8cf6099515407f27e4728474b58ccf27afac9ced44ea20cd,op=3) && (true)` | may | 11 |
| address expression / delta +8 bytes | address calculation | O41 | unspecified | O33 | unspecified | 2 | `true` | must | 22 |
| address expression / delta +8 bytes | address calculation | O41 | unspecified | O33 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 22 |
| address expression / delta +8 bytes | address calculation | O41 | unspecified | O33 | unspecified | 4 | `callsite(psm-function-sha256-v1-05969845af3d898dae032085f9aec8980fcf5acce9db0652ba16d00014c46c58,op=3) && (true)` | may | 22 |
| address expression / delta +8 bytes | address calculation | O41 | unspecified | O33 | unspecified | 5 | `callsite(psm-function-sha256-v1-25169e34bc95610b8cf6099515407f27e4728474b58ccf27afac9ced44ea20cd,op=3) && (true)` | may | 22 |
| address expression / delta +16 bytes | address calculation | O41 | unspecified | O36 | unspecified | 10 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 27 |
| address expression / delta +16 bytes | address calculation | O41 | unspecified | O36 | unspecified | 11 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 27 |
| address expression / delta +16 bytes | address calculation | O41 | unspecified | O36 | unspecified | 12 | `(callsite(psm-function-sha256-v1-05969845af3d898dae032085f9aec8980fcf5acce9db0652ba16d00014c46c58,op=3) && (true)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | may | 27 |
| address expression / delta +16 bytes | address calculation | O41 | unspecified | O36 | unspecified | 13 | `(callsite(psm-function-sha256-v1-25169e34bc95610b8cf6099515407f27e4728474b58ccf27afac9ced44ea20cd,op=3) && (true)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | may | 27 |
| address expression / delta +32 bytes | address calculation | O37 | unspecified | O38 | unspecified | 15 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 29 |
| subobject / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 4 | `callsite(psm-function-sha256-v1-05969845af3d898dae032085f9aec8980fcf5acce9db0652ba16d00014c46c58,op=3) && (true)` | may | 0 |
| subobject / delta +32 bytes | address calculation | O17 | unspecified | O15 | unspecified | 1 | `true` | must | 11 |
| subobject / delta +32 bytes | address calculation | O17 | unspecified | O15 | unspecified | 5 | `callsite(psm-function-sha256-v1-25169e34bc95610b8cf6099515407f27e4728474b58ccf27afac9ced44ea20cd,op=3) && (true)` | may | 11 |
| subobject / delta +8 bytes | address calculation | O41 | unspecified | O33 | unspecified | 2 | `true` | must | 22 |
| subobject / delta +8 bytes | address calculation | O41 | unspecified | O33 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 22 |
| subobject / delta +8 bytes | address calculation | O41 | unspecified | O33 | unspecified | 4 | `callsite(psm-function-sha256-v1-05969845af3d898dae032085f9aec8980fcf5acce9db0652ba16d00014c46c58,op=3) && (true)` | may | 22 |
| subobject / delta +8 bytes | address calculation | O41 | unspecified | O33 | unspecified | 5 | `callsite(psm-function-sha256-v1-25169e34bc95610b8cf6099515407f27e4728474b58ccf27afac9ced44ea20cd,op=3) && (true)` | may | 22 |
| subobject / delta +16 bytes | address calculation | O41 | unspecified | O36 | unspecified | 10 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 27 |
| subobject / delta +16 bytes | address calculation | O41 | unspecified | O36 | unspecified | 11 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 27 |
| subobject / delta +16 bytes | address calculation | O41 | unspecified | O36 | unspecified | 12 | `(callsite(psm-function-sha256-v1-05969845af3d898dae032085f9aec8980fcf5acce9db0652ba16d00014c46c58,op=3) && (true)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | may | 27 |
| subobject / delta +16 bytes | address calculation | O41 | unspecified | O36 | unspecified | 13 | `(callsite(psm-function-sha256-v1-25169e34bc95610b8cf6099515407f27e4728474b58ccf27afac9ced44ea20cd,op=3) && (true)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | may | 27 |
| subobject / delta +32 bytes | address calculation | O37 | unspecified | O38 | unspecified | 15 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 29 |

## Independent machine oracle

### MUST

- The guarded helper field is projected at offset +16 into both caller-owned object views, including zero pointer adjustment.
- Each projected row retains a distinct callsite context and points to the original guarded helper field.
- The regular type graph displays caller and helper contexts separately and attaches the exact helper-local integer use evidence.
- Encoding and reloading the model preserves both zero-displacement projection provenance rows.

### MAY

- Both routes reuse the same static helper field and type-use fact, while their caller object groups remain independent views.

### MUST NOT

- Do not conjoin function-local predicate identities or merge the two caller groups into one nominal type.

## Unresolved frontiers

- **guarded_interprocedural_field_slot_type_constraint_unsupported** at `guarded_shared_helper/V5` / G0: An exact projected field crosses a function-local guard that the complete typed caller context does not prove after rebasing exact field operands and full-width scalar ABI operands across every call hop. Scalar argument mappings must be unique for the exact callsite and invocation context. Field and call-boundary provenance remain available, but field-slot type compatibility is withheld. Guard normalization detail: guard route did not match a field of the receiver object.

### Caller one view

## Finite recursive type-shape graph

Each box is a candidate object view, not a nominal type declaration. Field nodes retain the exact memory observation; value nodes retain the stored or loaded contents; points-to arrows refer to candidate views without merging their identity. Dashed type-use arrows are annotations on a value, not value transfers; the connected field route supplies their context and certainty. Projected routes display caller and callee source contexts separately because their predicates belong to different function scopes. An annotation may use a different context ID when it duplicates the source field's exact local CFG route; it is never joined by display text alone. A cycle is represented by a reference to an already drawn node, so recursive shapes remain finite.

Graph status: **partial evidence slice**; nodes: 1; field routes: 2; type-use fact links: 14; recursive components: 0; frontier: source_model_partial.

```mermaid
graph TD
  G0["candidate object view G1<br/>context C20"]
  F0["field +16 B / 8 B access<br/>READ / occurrence O28 / function F2 / local O7<br/>context C20 / unknown<br/>callee source context C16"]
  G0 -->|owns| F0
  V37["contents occurrence O37 / function F2 / local V5"]
  F0 -->|contents| V37
  TE16["machine type-use evidence, not a source declaration<br/>data pointer use / 64 bits<br/>lower alternative / no pointee effect / must<br/>provenance occurrence O30 / function F2 / local O9 / context C3"]
  V37 -.->|type-use evidence| TE16
  TE17["machine type-use evidence, not a source declaration<br/>data pointer use / 64 bits<br/>upper requirement / no pointee effect / must<br/>provenance occurrence O30 / function F2 / local O9 / context C3"]
  V37 -.->|type-use evidence| TE17
  TE40["machine type-use evidence, not a source declaration<br/>data pointer use / 64 bits<br/>upper requirement / reads pointee / must<br/>provenance occurrence O30 / function F2 / local O9 / context C3"]
  V37 -.->|type-use evidence| TE40
  TE61["machine type-use evidence, not a source declaration<br/>data pointer use / 64 bits<br/>upper requirement / no pointee effect / must<br/>provenance occurrence O29 / function F2 / local O8 / context C15"]
  V37 -.->|type-use evidence| TE61
  TE68["machine type-use evidence, not a source declaration<br/>data pointer use / 64 bits<br/>upper requirement / reads pointee / must<br/>provenance occurrence O29 / function F2 / local O8 / context C15"]
  V37 -.->|type-use evidence| TE68
  TE72["machine type-use evidence, not a source declaration<br/>data pointer use / width unknown<br/>lower alternative / no pointee effect / must<br/>provenance occurrence O28 / function F2 / local O7 / context C16"]
  V37 -.->|type-use evidence| TE72
  TE73["machine type-use evidence, not a source declaration<br/>data pointer use / width unknown<br/>upper requirement / no pointee effect / must<br/>provenance occurrence O28 / function F2 / local O7 / context C16"]
  V37 -.->|type-use evidence| TE73
  R0[target region 0 not expanded as an object view]
  V37 -.->|open or unresolved target| R0
  F1["field +16 B / 8 B access<br/>READ / occurrence O28 / function F2 / local O7<br/>context C20 / unknown<br/>callee source context C16"]
  G0 -->|owns| F1
  V37["contents occurrence O37 / function F2 / local V5"]
  F1 -->|contents| V37
  V37 -.->|type-use evidence| TE16
  V37 -.->|type-use evidence| TE17
  V37 -.->|type-use evidence| TE40
  V37 -.->|type-use evidence| TE61
  V37 -.->|type-use evidence| TE68
  V37 -.->|type-use evidence| TE72
  V37 -.->|type-use evidence| TE73
  R0[target region 0 not expanded as an object view]
  V37 -.->|open or unresolved target| R0
```

Repeated field routes retain separate operation and context provenance; they are not silently collapsed into one declaration. The graph is a finite representation of observed shape and inclusion evidence. Recursive edges do not by themselves prove that every object in the candidate views has one source-language class type.

### Caller two view

## Finite recursive type-shape graph

Each box is a candidate object view, not a nominal type declaration. Field nodes retain the exact memory observation; value nodes retain the stored or loaded contents; points-to arrows refer to candidate views without merging their identity. Dashed type-use arrows are annotations on a value, not value transfers; the connected field route supplies their context and certainty. Projected routes display caller and callee source contexts separately because their predicates belong to different function scopes. An annotation may use a different context ID when it duplicates the source field's exact local CFG route; it is never joined by display text alone. A cycle is represented by a reference to an already drawn node, so recursive shapes remain finite.

Graph status: **partial evidence slice**; nodes: 1; field routes: 2; type-use fact links: 14; recursive components: 0; frontier: source_model_partial.

```mermaid
graph TD
  G0["candidate object view G0<br/>context C19"]
  F0["field +16 B / 8 B access<br/>READ / occurrence O28 / function F2 / local O7<br/>context C19 / unknown<br/>callee source context C16"]
  G0 -->|owns| F0
  V37["contents occurrence O37 / function F2 / local V5"]
  F0 -->|contents| V37
  TE16["machine type-use evidence, not a source declaration<br/>data pointer use / 64 bits<br/>lower alternative / no pointee effect / must<br/>provenance occurrence O30 / function F2 / local O9 / context C3"]
  V37 -.->|type-use evidence| TE16
  TE17["machine type-use evidence, not a source declaration<br/>data pointer use / 64 bits<br/>upper requirement / no pointee effect / must<br/>provenance occurrence O30 / function F2 / local O9 / context C3"]
  V37 -.->|type-use evidence| TE17
  TE40["machine type-use evidence, not a source declaration<br/>data pointer use / 64 bits<br/>upper requirement / reads pointee / must<br/>provenance occurrence O30 / function F2 / local O9 / context C3"]
  V37 -.->|type-use evidence| TE40
  TE61["machine type-use evidence, not a source declaration<br/>data pointer use / 64 bits<br/>upper requirement / no pointee effect / must<br/>provenance occurrence O29 / function F2 / local O8 / context C15"]
  V37 -.->|type-use evidence| TE61
  TE68["machine type-use evidence, not a source declaration<br/>data pointer use / 64 bits<br/>upper requirement / reads pointee / must<br/>provenance occurrence O29 / function F2 / local O8 / context C15"]
  V37 -.->|type-use evidence| TE68
  TE72["machine type-use evidence, not a source declaration<br/>data pointer use / width unknown<br/>lower alternative / no pointee effect / must<br/>provenance occurrence O28 / function F2 / local O7 / context C16"]
  V37 -.->|type-use evidence| TE72
  TE73["machine type-use evidence, not a source declaration<br/>data pointer use / width unknown<br/>upper requirement / no pointee effect / must<br/>provenance occurrence O28 / function F2 / local O7 / context C16"]
  V37 -.->|type-use evidence| TE73
  R0[target region 0 not expanded as an object view]
  V37 -.->|open or unresolved target| R0
  F1["field +16 B / 8 B access<br/>READ / occurrence O28 / function F2 / local O7<br/>context C19 / unknown<br/>callee source context C16"]
  G0 -->|owns| F1
  V37["contents occurrence O37 / function F2 / local V5"]
  F1 -->|contents| V37
  V37 -.->|type-use evidence| TE16
  V37 -.->|type-use evidence| TE17
  V37 -.->|type-use evidence| TE40
  V37 -.->|type-use evidence| TE61
  V37 -.->|type-use evidence| TE68
  V37 -.->|type-use evidence| TE72
  V37 -.->|type-use evidence| TE73
  R0[target region 0 not expanded as an object view]
  V37 -.->|open or unresolved target| R0
```

Repeated field routes retain separate operation and context provenance; they are not silently collapsed into one declaration. The graph is a finite representation of observed shape and inclusion evidence. Recursive edges do not by themselves prove that every object in the candidate views has one source-language class type.
