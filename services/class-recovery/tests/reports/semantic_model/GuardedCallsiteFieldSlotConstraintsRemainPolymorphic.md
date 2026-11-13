# GuardedCallsiteFieldSlotConstraintsRemainPolymorphic

Two guarded callers write differently interpreted values to the same owner-relative slot and invoke one shared field reader. Exact caller guards, field views, and call-argument substitutions must create two separate MAY assignability constraints without merging caller objects or inventing value identity.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `guarded-shared-callee-field-slots-v1` |
| Global DFG target epoch | 5 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 3 / 27 / 39 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 7 / 2 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 0 |
| Relations / fields / type uses / frontiers | 101 / 9 / 109 / 0 |
| Source instructions / exact encodings / observed bytes | 27 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `guarded_integer_field_writer` | 0 / 12 | 0 B | partial | `unavailable` | 0 |
| `guarded_float_field_writer` | 0 / 12 | 0 B | partial | `unavailable` | 0 |
| `shared_guard_projection_callee` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `guarded_integer_field_writer` at `ram:0x9e9000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `guarded_float_field_writer` at `ram:0x9e8000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `shared_guard_projection_callee` at `ram:0x9e7000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function shared_guard_projection_callee

Entry: `ram:0x9e7000`; graph revision: 1; operations: 3; values: 5.

### Independent source-model oracle

```c
unsigned int shared_guard_projection_callee(Record *p) {
    return p->field_0x10;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e7000 | 0 | INT_ADD | unique:0x9e7100:8 | register:0x8:8, const:0x10:8 |
| ram:0x9e7001 | 0 | LOAD | unique:0x9e7108:4 | const:0x1:8, unique:0x9e7100:8 |
| ram:0x9e7002 | 0 | RETURN | - | unique:0x9e7108:4 |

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
| 1 | 2 | 4 bytes | read | 16 | no |

## Function guarded_float_field_writer

Entry: `ram:0x9e8000`; graph revision: 2; operations: 12; values: 17.

### Independent source-model oracle

```c
void guarded_float_field_writer(Record *p) {
    if (p->type == 1) { p->field_0x10 = p->source_0x18 * 2.0f; shared_guard_projection_callee(p); }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e8000 | 0 | INT_ADD | unique:0x9e8100:8 | register:0x8:8, const:0x8:8 |
| ram:0x9e8001 | 0 | LOAD | unique:0x9e8108:4 | const:0x1:8, unique:0x9e8100:8 |
| ram:0x9e8002 | 0 | INT_EQUAL | unique:0x9e8110:1 | unique:0x9e8108:4, const:0x1:4 |
| ram:0x9e8003 | 0 | CBRANCH | - | const:0x9e8005:8, unique:0x9e8110:1 |
| ram:0x9e8004 | 0 | RETURN | - | const:0x0:8 |
| ram:0x9e8005 | 0 | INT_ADD | unique:0x9e8118:8 | register:0x8:8, const:0x18:8 |
| ram:0x9e8006 | 0 | LOAD | unique:0x9e8120:4 | const:0x1:8, unique:0x9e8118:8 |
| ram:0x9e8007 | 0 | FLOAT_MULT | unique:0x9e8128:4 | unique:0x9e8120:4, const:0x40000000:4 |
| ram:0x9e8008 | 0 | INT_ADD | unique:0x9e8130:8 | register:0x8:8, const:0x10:8 |
| ram:0x9e8009 | 0 | STORE | - | const:0x1:8, unique:0x9e8130:8, unique:0x9e8128:4 |
| ram:0x9e800a | 0 | CALL | - | const:0x9e7000:8 |
| ram:0x9e800b | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F1([function entry])
  B_F1_1["block 1"]
  B_F1_2["block 2"]
  B_F1_3["block 3"]
  B_F1_4["block 4"]
  ENTRY_F1 -->|entry e1| B_F1_1
  B_F1_1 -->|e2 / guarded| B_F1_3
  B_F1_1 -->|e3 / guarded| B_F1_2
  B_F1_3 -->|e4 / unconditional| B_F1_4
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:10387720:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:10387720:4] != const:1:4` | no |
| 4 | 3 | 4 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 7 | 4 bytes | read | 24 | no |
| 3 | 10 | 4 bytes | write | 16 | no |

## Function guarded_integer_field_writer

Entry: `ram:0x9e9000`; graph revision: 3; operations: 12; values: 17.

### Independent source-model oracle

```c
void guarded_integer_field_writer(Record *p) {
    if (p->type == 2) { p->field_0x10 = p->source_0x18 + 1; shared_guard_projection_callee(p); }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e9000 | 0 | INT_ADD | unique:0x9e9100:8 | register:0x8:8, const:0x8:8 |
| ram:0x9e9001 | 0 | LOAD | unique:0x9e9108:4 | const:0x1:8, unique:0x9e9100:8 |
| ram:0x9e9002 | 0 | INT_EQUAL | unique:0x9e9110:1 | unique:0x9e9108:4, const:0x2:4 |
| ram:0x9e9003 | 0 | CBRANCH | - | const:0x9e9005:8, unique:0x9e9110:1 |
| ram:0x9e9004 | 0 | RETURN | - | const:0x0:8 |
| ram:0x9e9005 | 0 | INT_ADD | unique:0x9e9118:8 | register:0x8:8, const:0x18:8 |
| ram:0x9e9006 | 0 | LOAD | unique:0x9e9120:4 | const:0x1:8, unique:0x9e9118:8 |
| ram:0x9e9007 | 0 | INT_ADD | unique:0x9e9128:4 | unique:0x9e9120:4, const:0x1:4 |
| ram:0x9e9008 | 0 | INT_ADD | unique:0x9e9130:8 | register:0x8:8, const:0x10:8 |
| ram:0x9e9009 | 0 | STORE | - | const:0x1:8, unique:0x9e9130:8, unique:0x9e9128:4 |
| ram:0x9e900a | 0 | CALL | - | const:0x9e7000:8 |
| ram:0x9e900b | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  B_F2_2["block 2"]
  B_F2_3["block 3"]
  B_F2_4["block 4"]
  ENTRY_F2 -->|entry e1| B_F2_1
  B_F2_1 -->|e2 / guarded| B_F2_3
  B_F2_1 -->|e3 / guarded| B_F2_2
  B_F2_3 -->|e4 / unconditional| B_F2_4
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:10391816:4] == const:2:4` | no |
| 3 | 1 | 2 | `value:v2[unique:10391816:4] != const:2:4` | no |
| 4 | 3 | 4 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 7 | 4 bytes | read | 24 | no |
| 3 | 10 | 4 bytes | write | 16 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O16, O17 | `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G0 | 16 | 4 bytes | whole access |  | read | floating point (32 bits, may, C27: (true && value:v2[unique:slot1:4] == const:1:4))<br/>integer (32 bits, may, C26: (true && value:v2[unique:slot1:4] == const:2:4)) | `value:v2[unique:10391816:4] == const:2:4` | may | prior row #6 / original machine field #6 / source guard context C4 `true` via call O11 / actual O8 / delta 0 |
| G0 | 16 | 4 bytes | whole access |  | write | integer (32 bits, must) | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | machine observation |
| G0 | 24 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | machine observation |
| G1 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | read | floating point (32 bits, may, C27: (true && value:v2[unique:slot1:4] == const:1:4))<br/>integer (32 bits, may, C26: (true && value:v2[unique:slot1:4] == const:2:4)) | `value:v2[unique:10387720:4] == const:1:4` | may | prior row #6 / original machine field #6 / source guard context C4 `true` via call O11 / actual O8 / delta 0 |
| G1 | 16 | 4 bytes | whole access |  | write | floating point (32 bits, must) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G1 | 24 | 4 bytes | whole access |  | read | floating point (32 bits, must) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G2 | 16 | 4 bytes | whole access |  | read | floating point (32 bits, may, C27: (true && value:v2[unique:slot1:4] == const:1:4))<br/>integer (32 bits, may, C26: (true && value:v2[unique:slot1:4] == const:2:4)) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 3 | yes | +0x8/4B / R / integer<br>+0x10/4B / RW / integer, floating point<br>+0x18/4B / R / integer | F0, F1, F2, F7 |
| S1 | G1 | 3 | yes | +0x8/4B / R / integer<br>+0x10/4B / RW / integer, floating point<br>+0x18/4B / R / floating point | F3, F4, F5, F8 |
| S2 | G2 | 1 | yes | +0x10/4B / R / integer, floating point | F6 |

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

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (guarded_integer_field_writer / op2)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (guarded_integer_field_writer / op2)` |
| `O12 (guarded_integer_field_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (guarded_integer_field_writer / op2)` |
| `O12 (guarded_integer_field_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (guarded_integer_field_writer / op2)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O6 (guarded_integer_field_writer / op7)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O6 (guarded_integer_field_writer / op7)` |
| `O15 (guarded_integer_field_writer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O6 (guarded_integer_field_writer / op7)` |
| `O15 (guarded_integer_field_writer / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O6 (guarded_integer_field_writer / op7)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O9 (guarded_integer_field_writer / op10)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O9 (guarded_integer_field_writer / op10)` |
| `O18 (guarded_integer_field_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O9 (guarded_integer_field_writer / op10)` |
| `O18 (guarded_integer_field_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O9 (guarded_integer_field_writer / op10)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O30 (guarded_float_field_writer / op2)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O30 (guarded_float_field_writer / op2)` |
| `O41 (guarded_float_field_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O30 (guarded_float_field_writer / op2)` |
| `O41 (guarded_float_field_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O30 (guarded_float_field_writer / op2)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O35 (guarded_float_field_writer / op7)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O35 (guarded_float_field_writer / op7)` |
| `O44 (guarded_float_field_writer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O35 (guarded_float_field_writer / op7)` |
| `O44 (guarded_float_field_writer / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O35 (guarded_float_field_writer / op7)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O38 (guarded_float_field_writer / op10)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O38 (guarded_float_field_writer / op10)` |
| `O47 (guarded_float_field_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O38 (guarded_float_field_writer / op10)` |
| `O47 (guarded_float_field_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O38 (guarded_float_field_writer / op10)` |
| `O63 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O59 (shared_guard_projection_callee / op2)` |
| `O63 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O59 (shared_guard_projection_callee / op2)` |
| `O61 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O59 (shared_guard_projection_callee / op2)` |
| `O61 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O59 (shared_guard_projection_callee / op2)` |
| `O14 (guarded_integer_field_writer / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O2 (guarded_integer_field_writer / op3)` |
| `O13 (guarded_integer_field_writer / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O2 (guarded_integer_field_writer / op3)` |
| `O14 (guarded_integer_field_writer / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O3 (guarded_integer_field_writer / op4)` |
| `O17 (guarded_integer_field_writer / V6)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O7 (guarded_integer_field_writer / op8)` |
| `O16 (guarded_integer_field_writer / V5)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O7 (guarded_integer_field_writer / op8)` |
| `O43 (guarded_float_field_writer / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O31 (guarded_float_field_writer / op3)` |
| `O42 (guarded_float_field_writer / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O31 (guarded_float_field_writer / op3)` |
| `O43 (guarded_float_field_writer / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O32 (guarded_float_field_writer / op4)` |
| `O46 (guarded_float_field_writer / V6)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O36 (guarded_float_field_writer / op8)` |
| `O45 (guarded_float_field_writer / V5)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O36 (guarded_float_field_writer / op8)` |
| `O12 (guarded_integer_field_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (guarded_integer_field_writer / op2)` |
| `O15 (guarded_integer_field_writer / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O6 (guarded_integer_field_writer / op7)` |
| `O18 (guarded_integer_field_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O9 (guarded_integer_field_writer / op10)` |
| `O28 (guarded_integer_field_writer / V17)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O10 (guarded_integer_field_writer / op11)` |
| `O41 (guarded_float_field_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O30 (guarded_float_field_writer / op2)` |
| `O44 (guarded_float_field_writer / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O35 (guarded_float_field_writer / op7)` |
| `O47 (guarded_float_field_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O38 (guarded_float_field_writer / op10)` |
| `O57 (guarded_float_field_writer / V17)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O39 (guarded_float_field_writer / op11)` |
| `O61 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O59 (shared_guard_projection_callee / op2)` |
| `O63 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | `O10 (guarded_integer_field_writer / op11)` |
| `O63 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | `O39 (guarded_float_field_writer / op11)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | `O10 (guarded_integer_field_writer / op11)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | `O39 (guarded_float_field_writer / op11)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (guarded_integer_field_writer / op2)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O6 (guarded_integer_field_writer / op7)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O9 (guarded_integer_field_writer / op10)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O30 (guarded_float_field_writer / op2)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O35 (guarded_float_field_writer / op7)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O38 (guarded_float_field_writer / op10)` |
| `O63 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O59 (shared_guard_projection_callee / op2)` |
| `O61 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `true` | `O59 (shared_guard_projection_callee / op2)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | `O10 (guarded_integer_field_writer / op11)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | `O39 (guarded_float_field_writer / op11)` |
| `O12 (guarded_integer_field_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O0 (guarded_integer_field_writer / op1)` |
| `O12 (guarded_integer_field_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | `O0 (guarded_integer_field_writer / op1)` |
| `O15 (guarded_integer_field_writer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C9 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O5 (guarded_integer_field_writer / op6)` |
| `O15 (guarded_integer_field_writer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C10 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O5 (guarded_integer_field_writer / op6)` |
| `O15 (guarded_integer_field_writer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C11 / `(callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:2:4))` | `O5 (guarded_integer_field_writer / op6)` |
| `O18 (guarded_integer_field_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O8 (guarded_integer_field_writer / op9)` |
| `O18 (guarded_integer_field_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C14 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O8 (guarded_integer_field_writer / op9)` |
| `O18 (guarded_integer_field_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C15 / `(callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:2:4))` | `O8 (guarded_integer_field_writer / op9)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C9 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O5 (guarded_integer_field_writer / op6)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C10 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O5 (guarded_integer_field_writer / op6)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C11 / `(callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:2:4))` | `O5 (guarded_integer_field_writer / op6)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O8 (guarded_integer_field_writer / op9)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C14 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O8 (guarded_integer_field_writer / op9)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C15 / `(callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:2:4))` | `O8 (guarded_integer_field_writer / op9)` |
| `O41 (guarded_float_field_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O29 (guarded_float_field_writer / op1)` |
| `O41 (guarded_float_field_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | `O29 (guarded_float_field_writer / op1)` |
| `O44 (guarded_float_field_writer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C18 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O34 (guarded_float_field_writer / op6)` |
| `O44 (guarded_float_field_writer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C19 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O34 (guarded_float_field_writer / op6)` |
| `O44 (guarded_float_field_writer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C20 / `(callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O34 (guarded_float_field_writer / op6)` |
| `O47 (guarded_float_field_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C22 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O37 (guarded_float_field_writer / op9)` |
| `O47 (guarded_float_field_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C23 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O37 (guarded_float_field_writer / op9)` |
| `O47 (guarded_float_field_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C24 / `(callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O37 (guarded_float_field_writer / op9)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C18 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O34 (guarded_float_field_writer / op6)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C19 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O34 (guarded_float_field_writer / op6)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C20 / `(callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O34 (guarded_float_field_writer / op6)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C22 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O37 (guarded_float_field_writer / op9)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C23 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O37 (guarded_float_field_writer / op9)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C24 / `(callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O37 (guarded_float_field_writer / op9)` |
| `O61 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | `O58 (shared_guard_projection_callee / op1)` |
| `O61 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | `O58 (shared_guard_projection_callee / op1)` |
| `O63 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | `O58 (shared_guard_projection_callee / op1)` |
| `O63 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | `O58 (shared_guard_projection_callee / op1)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C9 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O5 (guarded_integer_field_writer / op6)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C10 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O5 (guarded_integer_field_writer / op6)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C11 / `(callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:2:4))` | `O5 (guarded_integer_field_writer / op6)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C13 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O8 (guarded_integer_field_writer / op9)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C14 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O8 (guarded_integer_field_writer / op9)` |
| `O19 (guarded_integer_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C15 / `(callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:2:4))` | `O8 (guarded_integer_field_writer / op9)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C18 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O34 (guarded_float_field_writer / op6)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C19 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O34 (guarded_float_field_writer / op6)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C20 / `(callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O34 (guarded_float_field_writer / op6)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C22 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O37 (guarded_float_field_writer / op9)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C23 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O37 (guarded_float_field_writer / op9)` |
| `O48 (guarded_float_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C24 / `(callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O37 (guarded_float_field_writer / op9)` |
| `O63 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | `O58 (shared_guard_projection_callee / op1)` |
| `O63 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | `O58 (shared_guard_projection_callee / op1)` |
| `O62 (shared_guard_projection_callee / V2)` | integer | 32 bits | whole value | lower alternative | none | may | C26 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O9 (guarded_integer_field_writer / op10)` |
| `O62 (shared_guard_projection_callee / V2)` | floating point | 32 bits | whole value | lower alternative | none | may | C27 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O38 (guarded_float_field_writer / op10)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #6 / local observation / shared_guard_projection_callee / G2 +0x10 / 4 bytes / operation shared_guard_projection_callee O2 / constant address / original guard C4 `true` | field #7 / guarded_integer_field_writer / G0 +0x10 / 4 bytes (delta +0x0, may; constant address; context C28: value:v2[unique:10391816:4] == const:2:4) | guarded_integer_field_writer O8 -> shared_guard_projection_callee O3 | C5 / guarded_integer_field_writer / `callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)` |
| field #6 / local observation / shared_guard_projection_callee / G2 +0x10 / 4 bytes / operation shared_guard_projection_callee O2 / constant address / original guard C4 `true` | field #8 / guarded_float_field_writer / G1 +0x10 / 4 bytes (delta +0x0, may; constant address; context C29: value:v2[unique:10387720:4] == const:1:4) | guarded_float_field_writer O8 -> shared_guard_projection_callee O3 | C6 / guarded_float_field_writer / `callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e2 | `==` | O13 (32) | O22 (32) | O2 | may |
| C3 | 0 | yes | F1 | - | B1 | e2 | `==` | O42 (32) | O51 (32) | O31 | may |
| C5 | 0 | yes | F0 | O13 | B1 | e2 | `==` | O13 (32) | O22 (32) | O2 | may |
| C6 | 0 | yes | F1 | O42 | B1 | e2 | `==` | O42 (32) | O51 (32) | O31 | may |
| C8 | 0 | yes | F0 | - | B1 | e2 | `==` | O13 (32) | O22 (32) | O2 | may |
| C9 | 0 | yes | F0 | - | B1 | e2 | `==` | O13 (32) | O22 (32) | O2 | may |
| C10 | 0 | yes | F0 | - | B1 | e2 | `==` | O13 (32) | O22 (32) | O2 | may |
| C11 | 0 | yes | F0 | - | B1 | e2 | `==` | O13 (32) | O22 (32) | O2 | may |
| C12 | 0 | yes | F0 | - | B1 | e2 | `==` | O13 (32) | O22 (32) | O2 | may |
| C13 | 0 | yes | F0 | - | B1 | e2 | `==` | O13 (32) | O22 (32) | O2 | may |
| C14 | 0 | yes | F0 | - | B1 | e2 | `==` | O13 (32) | O22 (32) | O2 | may |
| C15 | 0 | yes | F0 | - | B1 | e2 | `==` | O13 (32) | O22 (32) | O2 | may |
| C17 | 0 | yes | F1 | - | B1 | e2 | `==` | O42 (32) | O51 (32) | O31 | may |
| C18 | 0 | yes | F1 | - | B1 | e2 | `==` | O42 (32) | O51 (32) | O31 | may |
| C19 | 0 | yes | F1 | - | B1 | e2 | `==` | O42 (32) | O51 (32) | O31 | may |
| C20 | 0 | yes | F1 | - | B1 | e2 | `==` | O42 (32) | O51 (32) | O31 | may |
| C21 | 0 | yes | F1 | - | B1 | e2 | `==` | O42 (32) | O51 (32) | O31 | may |
| C22 | 0 | yes | F1 | - | B1 | e2 | `==` | O42 (32) | O51 (32) | O31 | may |
| C23 | 0 | yes | F1 | - | B1 | e2 | `==` | O42 (32) | O51 (32) | O31 | may |
| C24 | 0 | yes | F1 | - | B1 | e2 | `==` | O42 (32) | O51 (32) | O31 | may |
| C26 | 0 | yes | F0 | O19 | B1 | e2 | `==` | O13 (32) | O22 (32) | O2 | may |
| C27 | 0 | yes | F1 | O48 | B1 | e2 | `==` | O42 (32) | O51 (32) | O31 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C28 | C4 | shared_guard_projection_callee / F2 | `true` |
| C28 | C5 | guarded_integer_field_writer / F0 | `callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)` |
| C29 | C4 | shared_guard_projection_callee / F2 | `true` |
| C29 | C6 | guarded_float_field_writer / F1 | `callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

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
  O22["F0 / V11"]
  O25["F0 / V14"]
  O26["F0 / V15"]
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
  O51["F1 / V11"]
  O54["F1 / V14"]
  O55["F1 / V15"]
  O56["F1 / V16"]
  O61["F2 / V1"]
  O62["F2 / V2"]
  O63["F2 / V3"]
  O64["F2 / V4"]
  O65["F2 / V5"]
  O19 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O12
  O19 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O15
  O19 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O18
  O48 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O30| O41
  O48 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O35| O44
  O48 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O38| O47
  O63 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O59| O61
  O16 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O7| O17
  O26 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O7| O17
  O45 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O36| O46
  O55 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O36| O46
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O12
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O12
  O21 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O13
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O13
  O13 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O14
  O22 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O14
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O15
  O25 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O15
  O21 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O16
  O15 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O16
  O16 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O7| O17
  O16 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O7| O17
  O26 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O7| O17
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O18
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O18
  O48 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O41
  O49 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O41
  O50 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O30| O42
  O41 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O30| O42
  O42 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O31| O43
  O51 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O31| O43
  O48 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O34| O44
  O54 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O34| O44
  O50 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O35| O45
  O44 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O35| O45
  O45 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O36| O46
  O55 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O36| O46
  O48 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O37| O47
  O56 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O37| O47
  O63 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O58| O61
  O64 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O58| O61
  O65 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O59| O62
  O61 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O59| O62
  O19 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5 / boundary O10| O63
  O19 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5 / boundary O10| O63
  O48 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6 / boundary O39| O63
  O48 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6 / boundary O39| O63
  O19 -.->|same object / call argument transfer / 0..64 to 0..64 / c5 / boundary O10| O63
  O48 -.->|same object / call argument transfer / 0..64 to 0..64 / c6 / boundary O39| O63
  O19 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O12
  O19 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O15
  O19 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O18
  O48 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O30| O41
  O48 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O35| O44
  O48 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O38| O47
  O63 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O59| O61
  O19 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O12
  O19 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O12
  O19 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O0| O12
  O19 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c9 / boundary O5| O15
  O19 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c10 / boundary O5| O15
  O19 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c11 / boundary O5| O15
  O19 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c13 / boundary O8| O18
  O19 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c14 / boundary O8| O18
  O19 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c15 / boundary O8| O18
  O48 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O29| O41
  O48 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O29| O41
  O48 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O29| O41
  O48 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c18 / boundary O34| O44
  O48 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c19 / boundary O34| O44
  O48 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c20 / boundary O34| O44
  O48 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c22 / boundary O37| O47
  O48 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c23 / boundary O37| O47
  O48 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c24 / boundary O37| O47
  O63 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O58| O61
  O63 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O58| O61
  O63 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c6 / boundary O58| O61
  O19 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O12
  O19 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O12
  O19 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O0| O12
  O19 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c9 / boundary O5| O15
  O19 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c10 / boundary O5| O15
  O19 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c11 / boundary O5| O15
  O19 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c13 / boundary O8| O18
  O19 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c14 / boundary O8| O18
  O19 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c15 / boundary O8| O18
  O48 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O29| O41
  O48 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O29| O41
  O48 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O29| O41
  O48 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c18 / boundary O34| O44
  O48 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c19 / boundary O34| O44
  O48 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c20 / boundary O34| O44
  O48 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c22 / boundary O37| O47
  O48 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c23 / boundary O37| O47
  O48 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c24 / boundary O37| O47
  O63 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O58| O61
  O63 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O58| O61
  O63 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c6 / boundary O58| O61
  O17 -.->|type assignability / unspecified / unspecified to unspecified / c26 / boundary none| O62
  O46 -.->|type assignability / unspecified / unspecified to unspecified / c27 / boundary none| O62
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O12 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +24 bytes | address calculation | O19 | unspecified | O15 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 6 |
| address expression / delta +16 bytes | address calculation | O19 | unspecified | O18 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 9 |
| address expression / delta +8 bytes | address calculation | O48 | unspecified | O41 | unspecified | 2 | `true` | must | 30 |
| address expression / delta +24 bytes | address calculation | O48 | unspecified | O44 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 35 |
| address expression / delta +16 bytes | address calculation | O48 | unspecified | O47 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 38 |
| address expression / delta +16 bytes | address calculation | O63 | unspecified | O61 | unspecified | 4 | `true` | must | 59 |
| computed dependency | computed | O16 | [0,32) | O17 | [0,32) | - | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 7 |
| computed dependency | computed | O26 | [0,32) | O17 | [0,32) | - | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 7 |
| computed dependency | computed | O45 | [0,32) | O46 | [0,32) | - | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 36 |
| computed dependency | computed | O55 | [0,32) | O46 | [0,32) | - | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 36 |
| computed dependency | address calculation | O19 | unspecified | O12 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O20 | unspecified | O12 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O21 | unspecified | O13 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O12 | unspecified | O13 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O13 | unspecified | O14 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O22 | unspecified | O14 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O19 | unspecified | O15 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O25 | unspecified | O15 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O21 | unspecified | O16 | unspecified | - | `true` | may | 6 |
| computed dependency | memory load | O15 | unspecified | O16 | unspecified | - | `true` | may | 6 |
| computed dependency | computed | O16 | unspecified | O17 | unspecified | - | `true` | may | 7 |
| semantic quantity | computed | O16 | unspecified | O17 | unspecified | - | `true` | hypothesis | 7 |
| computed dependency | computed | O26 | unspecified | O17 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O19 | unspecified | O18 | unspecified | - | `true` | may | 8 |
| computed dependency | address calculation | O27 | unspecified | O18 | unspecified | - | `true` | may | 8 |
| computed dependency | address calculation | O48 | unspecified | O41 | unspecified | - | `true` | may | 29 |
| computed dependency | address calculation | O49 | unspecified | O41 | unspecified | - | `true` | may | 29 |
| computed dependency | memory load | O50 | unspecified | O42 | unspecified | - | `true` | may | 30 |
| computed dependency | memory load | O41 | unspecified | O42 | unspecified | - | `true` | may | 30 |
| computed dependency | computed | O42 | unspecified | O43 | unspecified | - | `true` | may | 31 |
| computed dependency | computed | O51 | unspecified | O43 | unspecified | - | `true` | may | 31 |
| computed dependency | address calculation | O48 | unspecified | O44 | unspecified | - | `true` | may | 34 |
| computed dependency | address calculation | O54 | unspecified | O44 | unspecified | - | `true` | may | 34 |
| computed dependency | memory load | O50 | unspecified | O45 | unspecified | - | `true` | may | 35 |
| computed dependency | memory load | O44 | unspecified | O45 | unspecified | - | `true` | may | 35 |
| computed dependency | computed | O45 | unspecified | O46 | unspecified | - | `true` | may | 36 |
| computed dependency | computed | O55 | unspecified | O46 | unspecified | - | `true` | may | 36 |
| computed dependency | address calculation | O48 | unspecified | O47 | unspecified | - | `true` | may | 37 |
| computed dependency | address calculation | O56 | unspecified | O47 | unspecified | - | `true` | may | 37 |
| computed dependency | address calculation | O63 | unspecified | O61 | unspecified | - | `true` | may | 58 |
| computed dependency | address calculation | O64 | unspecified | O61 | unspecified | - | `true` | may | 58 |
| computed dependency | memory load | O65 | unspecified | O62 | unspecified | - | `true` | may | 59 |
| computed dependency | memory load | O61 | unspecified | O62 | unspecified | - | `true` | may | 59 |
| call argument | call argument transfer | O19 | [0,64) | O63 | [0,64) | 5 | `value:v2[unique:slot1:4] == const:2:4` | may | 10 |
| exact bits | call argument transfer | O19 | [0,64) | O63 | [0,64) | 5 | `value:v2[unique:slot1:4] == const:2:4` | may | 10 |
| call argument | call argument transfer | O48 | [0,64) | O63 | [0,64) | 6 | `value:v2[unique:slot1:4] == const:1:4` | may | 39 |
| exact bits | call argument transfer | O48 | [0,64) | O63 | [0,64) | 6 | `value:v2[unique:slot1:4] == const:1:4` | may | 39 |
| same object | call argument transfer | O19 | [0,64) | O63 | [0,64) | 5 | `value:v2[unique:slot1:4] == const:2:4` | may | 10 |
| same object | call argument transfer | O48 | [0,64) | O63 | [0,64) | 6 | `value:v2[unique:slot1:4] == const:1:4` | may | 39 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O12 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +24 bytes | address calculation | O19 | unspecified | O15 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 6 |
| subobject / delta +16 bytes | address calculation | O19 | unspecified | O18 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 9 |
| subobject / delta +8 bytes | address calculation | O48 | unspecified | O41 | unspecified | 2 | `true` | must | 30 |
| subobject / delta +24 bytes | address calculation | O48 | unspecified | O44 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 35 |
| subobject / delta +16 bytes | address calculation | O48 | unspecified | O47 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 38 |
| subobject / delta +16 bytes | address calculation | O63 | unspecified | O61 | unspecified | 4 | `true` | must | 59 |
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O12 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O12 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 0 |
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O12 | unspecified | 5 | `callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | may | 0 |
| address expression / delta +24 bytes | address calculation | O19 | unspecified | O15 | unspecified | 9 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 5 |
| address expression / delta +24 bytes | address calculation | O19 | unspecified | O15 | unspecified | 10 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 5 |
| address expression / delta +24 bytes | address calculation | O19 | unspecified | O15 | unspecified | 11 | `(callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:2:4))` | may | 5 |
| address expression / delta +16 bytes | address calculation | O19 | unspecified | O18 | unspecified | 13 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 8 |
| address expression / delta +16 bytes | address calculation | O19 | unspecified | O18 | unspecified | 14 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 8 |
| address expression / delta +16 bytes | address calculation | O19 | unspecified | O18 | unspecified | 15 | `(callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:2:4))` | may | 8 |
| address expression / delta +8 bytes | address calculation | O48 | unspecified | O41 | unspecified | 2 | `true` | must | 29 |
| address expression / delta +8 bytes | address calculation | O48 | unspecified | O41 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 29 |
| address expression / delta +8 bytes | address calculation | O48 | unspecified | O41 | unspecified | 6 | `callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | may | 29 |
| address expression / delta +24 bytes | address calculation | O48 | unspecified | O44 | unspecified | 18 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 34 |
| address expression / delta +24 bytes | address calculation | O48 | unspecified | O44 | unspecified | 19 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 34 |
| address expression / delta +24 bytes | address calculation | O48 | unspecified | O44 | unspecified | 20 | `(callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | may | 34 |
| address expression / delta +16 bytes | address calculation | O48 | unspecified | O47 | unspecified | 22 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 37 |
| address expression / delta +16 bytes | address calculation | O48 | unspecified | O47 | unspecified | 23 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 37 |
| address expression / delta +16 bytes | address calculation | O48 | unspecified | O47 | unspecified | 24 | `(callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | may | 37 |
| address expression / delta +16 bytes | address calculation | O63 | unspecified | O61 | unspecified | 4 | `true` | must | 58 |
| address expression / delta +16 bytes | address calculation | O63 | unspecified | O61 | unspecified | 5 | `callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | may | 58 |
| address expression / delta +16 bytes | address calculation | O63 | unspecified | O61 | unspecified | 6 | `callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | may | 58 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O12 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O12 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 0 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O12 | unspecified | 5 | `callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | may | 0 |
| subobject / delta +24 bytes | address calculation | O19 | unspecified | O15 | unspecified | 9 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 5 |
| subobject / delta +24 bytes | address calculation | O19 | unspecified | O15 | unspecified | 10 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 5 |
| subobject / delta +24 bytes | address calculation | O19 | unspecified | O15 | unspecified | 11 | `(callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:2:4))` | may | 5 |
| subobject / delta +16 bytes | address calculation | O19 | unspecified | O18 | unspecified | 13 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 8 |
| subobject / delta +16 bytes | address calculation | O19 | unspecified | O18 | unspecified | 14 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 8 |
| subobject / delta +16 bytes | address calculation | O19 | unspecified | O18 | unspecified | 15 | `(callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:2:4))` | may | 8 |
| subobject / delta +8 bytes | address calculation | O48 | unspecified | O41 | unspecified | 2 | `true` | must | 29 |
| subobject / delta +8 bytes | address calculation | O48 | unspecified | O41 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 29 |
| subobject / delta +8 bytes | address calculation | O48 | unspecified | O41 | unspecified | 6 | `callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | may | 29 |
| subobject / delta +24 bytes | address calculation | O48 | unspecified | O44 | unspecified | 18 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 34 |
| subobject / delta +24 bytes | address calculation | O48 | unspecified | O44 | unspecified | 19 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 34 |
| subobject / delta +24 bytes | address calculation | O48 | unspecified | O44 | unspecified | 20 | `(callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | may | 34 |
| subobject / delta +16 bytes | address calculation | O48 | unspecified | O47 | unspecified | 22 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 37 |
| subobject / delta +16 bytes | address calculation | O48 | unspecified | O47 | unspecified | 23 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 37 |
| subobject / delta +16 bytes | address calculation | O48 | unspecified | O47 | unspecified | 24 | `(callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | may | 37 |
| subobject / delta +16 bytes | address calculation | O63 | unspecified | O61 | unspecified | 4 | `true` | must | 58 |
| subobject / delta +16 bytes | address calculation | O63 | unspecified | O61 | unspecified | 5 | `callsite(psm-function-sha256-v1-0a3b04ed4f1ebc984423252caef72e3454fa9b6a385d53b88737f7358497c8d3,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | may | 58 |
| subobject / delta +16 bytes | address calculation | O63 | unspecified | O61 | unspecified | 6 | `callsite(psm-function-sha256-v1-4cd37cbb73e854f66beafc652eb40d24b477c3258e25070c8c70ccdb16ea35fd,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | may | 58 |
| type assignability | unspecified | O17 | unspecified | O62 | unspecified | 26 | `(true && value:v2[unique:slot1:4] == const:2:4)` | may | - |
| type assignability | unspecified | O46 | unspecified | O62 | unspecified | 27 | `(true && value:v2[unique:slot1:4] == const:1:4)` | may | - |

## Independent machine oracle

### MUST

- The type==1 caller STORE relates to the shared helper LOAD under the type==1 caller guard.
- The type==2 caller STORE relates to the same static helper LOAD under the type==2 caller guard.
- Each relation includes the exact callsite and receiver-binding provenance.

### MAY

- The two context-qualified constraints are MAY type assignability, not SameType or ExactBits.

### MUST NOT

- A caller's field value, discriminator, or typed use leaks into the sibling call route.
- Caller-specific guards are rewritten as local CFG guards in the shared helper.

## Unresolved frontiers

No unresolved frontiers were returned.

## Guarded field-slot constraints across the shared helper

Each caller writes the same `+0x10` slot only after its own discriminator check, then passes the receiver to one shared reader. The type-constraint edges are conditional MAY assignability relations. The helper LOAD stays one static value, while each caller route retains its own typed guard and call-binding provenance.

```mermaid
flowchart LR
  fguard["float caller: p.type == 1"] --> fstore["STORE f32 to p+0x10"]
  fstore --> fcall["CALL shared reader with p"]
  fcall -->|exact receiver binding| helper["shared helper: LOAD p+0x10"]
  fstore -.->|MAY assignability, caller guard C27| helper
  iguard["integer caller: p.type == 2"] --> istore["STORE integer to p+0x10"]
  istore --> icall["CALL shared reader with p"]
  icall -->|exact receiver binding| helper
  istore -.->|MAY assignability, caller guard C26| helper
```

The two MAY edges keep their respective caller guard context. They do not assert `ExactBits` or `SameType`, and neither caller's field value is propagated through the sibling route.