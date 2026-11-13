# GuardedIntermediateFieldSlotProjectionComposition

A type==1 writer calls a type==1 guarded relay and may constrain the leaf reader's field slot. A second writer guarded by type==2 reaches the same relay but must remain separated by an explicit frontier.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `guarded-intermediate-field-slot-v1` |
| Global DFG target epoch | 7 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 4 / 34 / 49 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 8 / 2 |
| Current memory-state facts | 0 |
| Call input / return queries | 3 / 0 |
| Relations / fields / type uses / frontiers | 116 / 13 / 126 / 1 |
| Source instructions / exact encodings / observed bytes | 34 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `guarded_field_slot_relay` | 0 / 7 | 0 B | partial | `unavailable` | 0 |
| `guarded_field_slot_writer` | 0 / 12 | 0 B | partial | `unavailable` | 0 |
| `shared_guard_projection_callee` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `mismatched_guard_field_slot_writer` | 0 / 12 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `guarded_field_slot_relay` at `ram:0x9f1000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `guarded_field_slot_writer` at `ram:0x9f2000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `shared_guard_projection_callee` at `ram:0x9f0000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `mismatched_guard_field_slot_writer` at `ram:0x9f3000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function shared_guard_projection_callee

Entry: `ram:0x9f0000`; graph revision: 1; operations: 3; values: 5.

### Independent source-model oracle

```c
unsigned int field_reader(Record *p) {
    return p->field_0x10;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9f0000 | 0 | INT_ADD | unique:0x9f0100:8 | register:0x8:8, const:0x10:8 |
| ram:0x9f0001 | 0 | LOAD | unique:0x9f0108:4 | const:0x1:8, unique:0x9f0100:8 |
| ram:0x9f0002 | 0 | RETURN | - | unique:0x9f0108:4 |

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

## Function guarded_field_slot_relay

Entry: `ram:0x9f1000`; graph revision: 2; operations: 7; values: 10.

### Independent source-model oracle

```c
unsigned int guarded_relay(Record *p) {
    if (p->type == 1) return field_reader(p);
    return 0;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9f1000 | 0 | INT_ADD | unique:0x9f1100:8 | register:0x8:8, const:0x8:8 |
| ram:0x9f1001 | 0 | LOAD | unique:0x9f1108:4 | const:0x1:8, unique:0x9f1100:8 |
| ram:0x9f1002 | 0 | INT_EQUAL | unique:0x9f1110:1 | unique:0x9f1108:4, const:0x1:4 |
| ram:0x9f1003 | 0 | CBRANCH | - | const:0x9f1005:8, unique:0x9f1110:1 |
| ram:0x9f1004 | 0 | RETURN | - | const:0x0:8 |
| ram:0x9f1005 | 0 | CALL | - | const:0x9f0000:8 |
| ram:0x9f1006 | 0 | RETURN | - | const:0x0:8 |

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
| 2 | 1 | 3 | `value:v2[unique:10424584:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:10424584:4] != const:1:4` | no |
| 4 | 3 | 4 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |

## Function guarded_field_slot_writer

Entry: `ram:0x9f2000`; graph revision: 3; operations: 12; values: 17.

### Independent source-model oracle

```c
void guarded_writer(Record *p) {
    if (p->type == 1) {
        p->field_0x10 = p->source_0x18 * 2.0f;
        guarded_relay(p);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9f2000 | 0 | INT_ADD | unique:0x9f2100:8 | register:0x8:8, const:0x8:8 |
| ram:0x9f2001 | 0 | LOAD | unique:0x9f2108:4 | const:0x1:8, unique:0x9f2100:8 |
| ram:0x9f2002 | 0 | INT_EQUAL | unique:0x9f2110:1 | unique:0x9f2108:4, const:0x1:4 |
| ram:0x9f2003 | 0 | CBRANCH | - | const:0x9f2005:8, unique:0x9f2110:1 |
| ram:0x9f2004 | 0 | RETURN | - | const:0x0:8 |
| ram:0x9f2005 | 0 | INT_ADD | unique:0x9f2118:8 | register:0x8:8, const:0x18:8 |
| ram:0x9f2006 | 0 | LOAD | unique:0x9f2120:4 | const:0x1:8, unique:0x9f2118:8 |
| ram:0x9f2007 | 0 | FLOAT_MULT | unique:0x9f2128:4 | unique:0x9f2120:4, const:0x40000000:4 |
| ram:0x9f2008 | 0 | INT_ADD | unique:0x9f2130:8 | register:0x8:8, const:0x10:8 |
| ram:0x9f2009 | 0 | STORE | - | const:0x1:8, unique:0x9f2130:8, unique:0x9f2128:4 |
| ram:0x9f200a | 0 | CALL | - | const:0x9f1000:8 |
| ram:0x9f200b | 0 | RETURN | - | const:0x0:8 |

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
| 2 | 1 | 3 | `value:v2[unique:10428680:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:10428680:4] != const:1:4` | no |
| 4 | 3 | 4 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |
| 2 | 7 | 4 bytes | read | 24 | no |
| 3 | 10 | 4 bytes | write | 16 | no |

## Function mismatched_guard_field_slot_writer

Entry: `ram:0x9f3000`; graph revision: 4; operations: 12; values: 17.

### Independent source-model oracle

```c
void mismatched_guard_field_slot_writer(Record *p) {
    if (p->type == 2) {
        p->field_0x10 = p->source_0x18 * 2.0f;
        guarded_relay(p);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9f3000 | 0 | INT_ADD | unique:0x9f3100:8 | register:0x8:8, const:0x8:8 |
| ram:0x9f3001 | 0 | LOAD | unique:0x9f3108:4 | const:0x1:8, unique:0x9f3100:8 |
| ram:0x9f3002 | 0 | INT_EQUAL | unique:0x9f3110:1 | unique:0x9f3108:4, const:0x2:4 |
| ram:0x9f3003 | 0 | CBRANCH | - | const:0x9f3005:8, unique:0x9f3110:1 |
| ram:0x9f3004 | 0 | RETURN | - | const:0x0:8 |
| ram:0x9f3005 | 0 | INT_ADD | unique:0x9f3118:8 | register:0x8:8, const:0x18:8 |
| ram:0x9f3006 | 0 | LOAD | unique:0x9f3120:4 | const:0x1:8, unique:0x9f3118:8 |
| ram:0x9f3007 | 0 | FLOAT_MULT | unique:0x9f3128:4 | unique:0x9f3120:4, const:0x40000000:4 |
| ram:0x9f3008 | 0 | INT_ADD | unique:0x9f3130:8 | register:0x8:8, const:0x10:8 |
| ram:0x9f3009 | 0 | STORE | - | const:0x1:8, unique:0x9f3130:8, unique:0x9f3128:4 |
| ram:0x9f300a | 0 | CALL | - | const:0x9f1000:8 |
| ram:0x9f300b | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F3([function entry])
  B_F3_1["block 1"]
  B_F3_2["block 2"]
  B_F3_3["block 3"]
  B_F3_4["block 4"]
  ENTRY_F3 -->|entry e1| B_F3_1
  B_F3_1 -->|e2 / guarded| B_F3_3
  B_F3_1 -->|e3 / guarded| B_F3_2
  B_F3_3 -->|e4 / unconditional| B_F3_4
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:10432776:4] == const:2:4` | no |
| 3 | 1 | 2 | `value:v2[unique:10432776:4] != const:2:4` | no |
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

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G0 | 16 | 4 bytes | whole access |  | read | floating point (32 bits, may, C29: (true && value:v2[unique:slot1:4] == const:1:4)) | `value:v2[unique:10424584:4] == const:1:4` | may | prior row #4 / original machine field #4 / source guard context C3 `true` via call O6 / actual O4 / delta 0 |
| G1 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `value:v2[unique:10428680:4] == const:1:4` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O11 / actual O8 / delta 0 |
| G1 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | read | floating point (32 bits, may, C29: (true && value:v2[unique:slot1:4] == const:1:4)) | `(value:v2[unique:10428680:4] == const:1:4) && (value:v2[unique:10424584:4] == const:1:4)` | may | prior row #10 / original machine field #4 / source guard context C3 `true` via call O11 / actual O8 / delta 0 |
| G1 | 16 | 4 bytes | whole access |  | write | floating point (32 bits, must) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G1 | 24 | 4 bytes | whole access |  | read | floating point (32 bits, must) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G2 | 16 | 4 bytes | whole access |  | read | floating point (32 bits, may, C29: (true && value:v2[unique:slot1:4] == const:1:4)) | `true` | must | machine observation |
| G3 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `value:v2[unique:10432776:4] == const:2:4` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O11 / actual O8 / delta 0 |
| G3 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G3 | 16 | 4 bytes | whole access |  | read | floating point (32 bits, may, C29: (true && value:v2[unique:slot1:4] == const:1:4)) | `(value:v2[unique:10432776:4] == const:2:4) && (value:v2[unique:10424584:4] == const:1:4)` | may | prior row #10 / original machine field #4 / source guard context C3 `true` via call O11 / actual O8 / delta 0 |
| G3 | 16 | 4 bytes | whole access |  | write | floating point (32 bits, must) | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | machine observation |
| G3 | 24 | 4 bytes | whole access |  | read | floating point (32 bits, must) | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 2 | yes | +0x8/4B / R / integer<br>+0x10/4B / R / floating point | F0, F10 |
| S1 | G1, G3 | 3 | yes | +0x8/4B / R / integer<br>+0x10/4B / RW / floating point<br>+0x18/4B / R / floating point | F1, F2, F3, F5, F6, F7, F8, F9, F11, F12 |
| S2 | G2 | 1 | yes | +0x10/4B / R / floating point | F4 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O10 (guarded_field_slot_relay / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (guarded_field_slot_relay / op2)` |
| `O10 (guarded_field_slot_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (guarded_field_slot_relay / op2)` |
| `O7 (guarded_field_slot_relay / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (guarded_field_slot_relay / op2)` |
| `O7 (guarded_field_slot_relay / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (guarded_field_slot_relay / op2)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O18 (guarded_field_slot_writer / op2)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O18 (guarded_field_slot_writer / op2)` |
| `O29 (guarded_field_slot_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O18 (guarded_field_slot_writer / op2)` |
| `O29 (guarded_field_slot_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O18 (guarded_field_slot_writer / op2)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O23 (guarded_field_slot_writer / op7)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O23 (guarded_field_slot_writer / op7)` |
| `O32 (guarded_field_slot_writer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O23 (guarded_field_slot_writer / op7)` |
| `O32 (guarded_field_slot_writer / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O23 (guarded_field_slot_writer / op7)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O26 (guarded_field_slot_writer / op10)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O26 (guarded_field_slot_writer / op10)` |
| `O35 (guarded_field_slot_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O26 (guarded_field_slot_writer / op10)` |
| `O35 (guarded_field_slot_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O26 (guarded_field_slot_writer / op10)` |
| `O51 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O47 (shared_guard_projection_callee / op2)` |
| `O51 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O47 (shared_guard_projection_callee / op2)` |
| `O49 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O47 (shared_guard_projection_callee / op2)` |
| `O49 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O47 (shared_guard_projection_callee / op2)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O55 (mismatched_guard_field_slot_writer / op2)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O55 (mismatched_guard_field_slot_writer / op2)` |
| `O66 (mismatched_guard_field_slot_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `true` | `O55 (mismatched_guard_field_slot_writer / op2)` |
| `O66 (mismatched_guard_field_slot_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `true` | `O55 (mismatched_guard_field_slot_writer / op2)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O60 (mismatched_guard_field_slot_writer / op7)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O60 (mismatched_guard_field_slot_writer / op7)` |
| `O69 (mismatched_guard_field_slot_writer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O60 (mismatched_guard_field_slot_writer / op7)` |
| `O69 (mismatched_guard_field_slot_writer / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O60 (mismatched_guard_field_slot_writer / op7)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O63 (mismatched_guard_field_slot_writer / op10)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O63 (mismatched_guard_field_slot_writer / op10)` |
| `O72 (mismatched_guard_field_slot_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O63 (mismatched_guard_field_slot_writer / op10)` |
| `O72 (mismatched_guard_field_slot_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O63 (mismatched_guard_field_slot_writer / op10)` |
| `O9 (guarded_field_slot_relay / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O2 (guarded_field_slot_relay / op3)` |
| `O8 (guarded_field_slot_relay / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O2 (guarded_field_slot_relay / op3)` |
| `O9 (guarded_field_slot_relay / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O3 (guarded_field_slot_relay / op4)` |
| `O31 (guarded_field_slot_writer / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O19 (guarded_field_slot_writer / op3)` |
| `O30 (guarded_field_slot_writer / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O19 (guarded_field_slot_writer / op3)` |
| `O31 (guarded_field_slot_writer / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O20 (guarded_field_slot_writer / op4)` |
| `O34 (guarded_field_slot_writer / V6)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O24 (guarded_field_slot_writer / op8)` |
| `O33 (guarded_field_slot_writer / V5)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O24 (guarded_field_slot_writer / op8)` |
| `O68 (mismatched_guard_field_slot_writer / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O56 (mismatched_guard_field_slot_writer / op3)` |
| `O67 (mismatched_guard_field_slot_writer / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O56 (mismatched_guard_field_slot_writer / op3)` |
| `O68 (mismatched_guard_field_slot_writer / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O57 (mismatched_guard_field_slot_writer / op4)` |
| `O71 (mismatched_guard_field_slot_writer / V6)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O61 (mismatched_guard_field_slot_writer / op8)` |
| `O70 (mismatched_guard_field_slot_writer / V5)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O61 (mismatched_guard_field_slot_writer / op8)` |
| `O7 (guarded_field_slot_relay / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (guarded_field_slot_relay / op2)` |
| `O16 (guarded_field_slot_relay / V10)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O5 (guarded_field_slot_relay / op6)` |
| `O29 (guarded_field_slot_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O18 (guarded_field_slot_writer / op2)` |
| `O32 (guarded_field_slot_writer / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O23 (guarded_field_slot_writer / op7)` |
| `O35 (guarded_field_slot_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O26 (guarded_field_slot_writer / op10)` |
| `O45 (guarded_field_slot_writer / V17)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O27 (guarded_field_slot_writer / op11)` |
| `O49 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O47 (shared_guard_projection_callee / op2)` |
| `O66 (mismatched_guard_field_slot_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O55 (mismatched_guard_field_slot_writer / op2)` |
| `O69 (mismatched_guard_field_slot_writer / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O60 (mismatched_guard_field_slot_writer / op7)` |
| `O72 (mismatched_guard_field_slot_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C5 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O63 (mismatched_guard_field_slot_writer / op10)` |
| `O82 (mismatched_guard_field_slot_writer / V17)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O64 (mismatched_guard_field_slot_writer / op11)` |
| `O51 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-0224fa777c66bf504f8337485f857cdaf5c896cc1478a786ee202e674055b17d,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O5 (guarded_field_slot_relay / op6)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | `O27 (guarded_field_slot_writer / op11)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C8 / `callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | `O64 (mismatched_guard_field_slot_writer / op11)` |
| `O10 (guarded_field_slot_relay / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C7 / `callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | `O27 (guarded_field_slot_writer / op11)` |
| `O10 (guarded_field_slot_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-0224fa777c66bf504f8337485f857cdaf5c896cc1478a786ee202e674055b17d,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O5 (guarded_field_slot_relay / op6)` |
| `O10 (guarded_field_slot_relay / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C8 / `callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | `O64 (mismatched_guard_field_slot_writer / op11)` |
| `O10 (guarded_field_slot_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (guarded_field_slot_relay / op2)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O18 (guarded_field_slot_writer / op2)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O23 (guarded_field_slot_writer / op7)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O26 (guarded_field_slot_writer / op10)` |
| `O51 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O47 (shared_guard_projection_callee / op2)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `true` | `O55 (mismatched_guard_field_slot_writer / op2)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O60 (mismatched_guard_field_slot_writer / op7)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C5 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O63 (mismatched_guard_field_slot_writer / op10)` |
| `O49 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `true` | `O47 (shared_guard_projection_callee / op2)` |
| `O7 (guarded_field_slot_relay / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O1 (guarded_field_slot_relay / op2)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7 / `callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | `O27 (guarded_field_slot_writer / op11)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C8 / `callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | `O64 (mismatched_guard_field_slot_writer / op11)` |
| `O10 (guarded_field_slot_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-0224fa777c66bf504f8337485f857cdaf5c896cc1478a786ee202e674055b17d,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O5 (guarded_field_slot_relay / op6)` |
| `O7 (guarded_field_slot_relay / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-0224fa777c66bf504f8337485f857cdaf5c896cc1478a786ee202e674055b17d,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O0 (guarded_field_slot_relay / op1)` |
| `O7 (guarded_field_slot_relay / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C7 / `callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | `O0 (guarded_field_slot_relay / op1)` |
| `O7 (guarded_field_slot_relay / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C8 / `callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | `O0 (guarded_field_slot_relay / op1)` |
| `O10 (guarded_field_slot_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | `O0 (guarded_field_slot_relay / op1)` |
| `O10 (guarded_field_slot_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C8 / `callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | `O0 (guarded_field_slot_relay / op1)` |
| `O29 (guarded_field_slot_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O17 (guarded_field_slot_writer / op1)` |
| `O29 (guarded_field_slot_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C7 / `callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | `O17 (guarded_field_slot_writer / op1)` |
| `O32 (guarded_field_slot_writer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C12 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O22 (guarded_field_slot_writer / op6)` |
| `O32 (guarded_field_slot_writer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O22 (guarded_field_slot_writer / op6)` |
| `O32 (guarded_field_slot_writer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C14 / `(callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O22 (guarded_field_slot_writer / op6)` |
| `O35 (guarded_field_slot_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C16 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O25 (guarded_field_slot_writer / op9)` |
| `O35 (guarded_field_slot_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C17 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O25 (guarded_field_slot_writer / op9)` |
| `O35 (guarded_field_slot_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C18 / `(callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O25 (guarded_field_slot_writer / op9)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C12 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O22 (guarded_field_slot_writer / op6)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O22 (guarded_field_slot_writer / op6)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C14 / `(callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O22 (guarded_field_slot_writer / op6)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C16 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O25 (guarded_field_slot_writer / op9)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C17 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O25 (guarded_field_slot_writer / op9)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C18 / `(callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O25 (guarded_field_slot_writer / op9)` |
| `O49 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-0224fa777c66bf504f8337485f857cdaf5c896cc1478a786ee202e674055b17d,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O46 (shared_guard_projection_callee / op1)` |
| `O51 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-0224fa777c66bf504f8337485f857cdaf5c896cc1478a786ee202e674055b17d,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O46 (shared_guard_projection_callee / op1)` |
| `O66 (mismatched_guard_field_slot_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O54 (mismatched_guard_field_slot_writer / op1)` |
| `O66 (mismatched_guard_field_slot_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C8 / `callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | `O54 (mismatched_guard_field_slot_writer / op1)` |
| `O69 (mismatched_guard_field_slot_writer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C22 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O59 (mismatched_guard_field_slot_writer / op6)` |
| `O69 (mismatched_guard_field_slot_writer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C23 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O59 (mismatched_guard_field_slot_writer / op6)` |
| `O69 (mismatched_guard_field_slot_writer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C24 / `(callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:2:4))` | `O59 (mismatched_guard_field_slot_writer / op6)` |
| `O72 (mismatched_guard_field_slot_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C26 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O62 (mismatched_guard_field_slot_writer / op9)` |
| `O72 (mismatched_guard_field_slot_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C27 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O62 (mismatched_guard_field_slot_writer / op9)` |
| `O72 (mismatched_guard_field_slot_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C28 / `(callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:2:4))` | `O62 (mismatched_guard_field_slot_writer / op9)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C22 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O59 (mismatched_guard_field_slot_writer / op6)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C23 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O59 (mismatched_guard_field_slot_writer / op6)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C24 / `(callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:2:4))` | `O59 (mismatched_guard_field_slot_writer / op6)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C26 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O62 (mismatched_guard_field_slot_writer / op9)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C27 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O62 (mismatched_guard_field_slot_writer / op9)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C28 / `(callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:2:4))` | `O62 (mismatched_guard_field_slot_writer / op9)` |
| `O10 (guarded_field_slot_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C7 / `callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | `O0 (guarded_field_slot_relay / op1)` |
| `O10 (guarded_field_slot_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C8 / `callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | `O0 (guarded_field_slot_relay / op1)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C12 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O22 (guarded_field_slot_writer / op6)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C13 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O22 (guarded_field_slot_writer / op6)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C14 / `(callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O22 (guarded_field_slot_writer / op6)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C16 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O25 (guarded_field_slot_writer / op9)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C17 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O25 (guarded_field_slot_writer / op9)` |
| `O36 (guarded_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C18 / `(callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O25 (guarded_field_slot_writer / op9)` |
| `O51 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C6 / `callsite(psm-function-sha256-v1-0224fa777c66bf504f8337485f857cdaf5c896cc1478a786ee202e674055b17d,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O46 (shared_guard_projection_callee / op1)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C22 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O59 (mismatched_guard_field_slot_writer / op6)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C23 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O59 (mismatched_guard_field_slot_writer / op6)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C24 / `(callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:2:4))` | `O59 (mismatched_guard_field_slot_writer / op6)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C26 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O62 (mismatched_guard_field_slot_writer / op9)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C27 / `(true && value:v2[unique:slot1:4] == const:2:4)` | `O62 (mismatched_guard_field_slot_writer / op9)` |
| `O73 (mismatched_guard_field_slot_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C28 / `(callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:2:4))` | `O62 (mismatched_guard_field_slot_writer / op9)` |
| `O50 (shared_guard_projection_callee / V2)` | floating point | 32 bits | whole value | lower alternative | none | may | C29 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (guarded_field_slot_relay / op6)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / guarded_field_slot_relay / G0 +0x8 / 4 bytes / operation guarded_field_slot_relay O2 / constant address / original guard C0 `true` | field #8 / guarded_field_slot_writer / G1 +0x8 / 4 bytes (delta +0x0, may; constant address; context C31: value:v2[unique:10428680:4] == const:1:4) | guarded_field_slot_writer O8 -> guarded_field_slot_relay O4 | C7 / guarded_field_slot_writer / `callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)` |
| field #0 / local observation / guarded_field_slot_relay / G0 +0x8 / 4 bytes / operation guarded_field_slot_relay O2 / constant address / original guard C0 `true` | field #9 / mismatched_guard_field_slot_writer / G3 +0x8 / 4 bytes (delta +0x0, may; constant address; context C32: value:v2[unique:10432776:4] == const:2:4) | mismatched_guard_field_slot_writer O8 -> guarded_field_slot_relay O4 | C8 / mismatched_guard_field_slot_writer / `callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)` |
| field #4 / local observation / shared_guard_projection_callee / G2 +0x10 / 4 bytes / operation shared_guard_projection_callee O2 / constant address / original guard C3 `true` | field #10 / guarded_field_slot_relay / G0 +0x10 / 4 bytes (delta +0x0, may; constant address; context C33: value:v2[unique:10424584:4] == const:1:4) | guarded_field_slot_relay O4 -> shared_guard_projection_callee O3 | C6 / guarded_field_slot_relay / `callsite(psm-function-sha256-v1-0224fa777c66bf504f8337485f857cdaf5c896cc1478a786ee202e674055b17d,op=6) && (value:v2[unique:slot1:4] == const:1:4)` |
| field #10 / immediate parent #4 / guarded_field_slot_relay / G0 +0x10 / 4 bytes / operation shared_guard_projection_callee O2 / constant address / original guard C3 `true` | field #11 / guarded_field_slot_writer / G1 +0x10 / 4 bytes (delta +0x0, may; constant address; context C34: (value:v2[unique:10428680:4] == const:1:4) && (value:v2[unique:10424584:4] == const:1:4)) | guarded_field_slot_writer O8 -> guarded_field_slot_relay O4 | C7 / guarded_field_slot_writer / `callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)` |
| field #10 / immediate parent #4 / guarded_field_slot_relay / G0 +0x10 / 4 bytes / operation shared_guard_projection_callee O2 / constant address / original guard C3 `true` | field #12 / mismatched_guard_field_slot_writer / G3 +0x10 / 4 bytes (delta +0x0, may; constant address; context C35: (value:v2[unique:10432776:4] == const:2:4) && (value:v2[unique:10424584:4] == const:1:4)) | mismatched_guard_field_slot_writer O8 -> guarded_field_slot_relay O4 | C8 / mismatched_guard_field_slot_writer / `callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F1 | - | B1 | e2 | `==` | O30 (32) | O39 (32) | O19 | may |
| C5 | 0 | yes | F3 | - | B1 | e2 | `==` | O67 (32) | O76 (32) | O56 | may |
| C6 | 0 | yes | F0 | O8 | B1 | e2 | `==` | O8 (32) | O13 (32) | O2 | may |
| C7 | 0 | yes | F1 | O30 | B1 | e2 | `==` | O30 (32) | O39 (32) | O19 | may |
| C8 | 0 | yes | F3 | O67 | B1 | e2 | `==` | O67 (32) | O76 (32) | O56 | may |
| C11 | 0 | yes | F1 | - | B1 | e2 | `==` | O30 (32) | O39 (32) | O19 | may |
| C12 | 0 | yes | F1 | - | B1 | e2 | `==` | O30 (32) | O39 (32) | O19 | may |
| C13 | 0 | yes | F1 | - | B1 | e2 | `==` | O30 (32) | O39 (32) | O19 | may |
| C14 | 0 | yes | F1 | - | B1 | e2 | `==` | O30 (32) | O39 (32) | O19 | may |
| C15 | 0 | yes | F1 | - | B1 | e2 | `==` | O30 (32) | O39 (32) | O19 | may |
| C16 | 0 | yes | F1 | - | B1 | e2 | `==` | O30 (32) | O39 (32) | O19 | may |
| C17 | 0 | yes | F1 | - | B1 | e2 | `==` | O30 (32) | O39 (32) | O19 | may |
| C18 | 0 | yes | F1 | - | B1 | e2 | `==` | O30 (32) | O39 (32) | O19 | may |
| C21 | 0 | yes | F3 | - | B1 | e2 | `==` | O67 (32) | O76 (32) | O56 | may |
| C22 | 0 | yes | F3 | - | B1 | e2 | `==` | O67 (32) | O76 (32) | O56 | may |
| C23 | 0 | yes | F3 | - | B1 | e2 | `==` | O67 (32) | O76 (32) | O56 | may |
| C24 | 0 | yes | F3 | - | B1 | e2 | `==` | O67 (32) | O76 (32) | O56 | may |
| C25 | 0 | yes | F3 | - | B1 | e2 | `==` | O67 (32) | O76 (32) | O56 | may |
| C26 | 0 | yes | F3 | - | B1 | e2 | `==` | O67 (32) | O76 (32) | O56 | may |
| C27 | 0 | yes | F3 | - | B1 | e2 | `==` | O67 (32) | O76 (32) | O56 | may |
| C28 | 0 | yes | F3 | - | B1 | e2 | `==` | O67 (32) | O76 (32) | O56 | may |
| C29 | 0 | yes | F1 | O36 | B1 | e2 | `==` | O30 (32) | O39 (32) | O19 | may |
| C30 | 0 | yes | F3 | O73 | B1 | e2 | `==` | O67 (32) | O76 (32) | O56 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C31 | C0 | guarded_field_slot_relay / F0 | `true` |
| C31 | C7 | guarded_field_slot_writer / F1 | `callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)` |
| C32 | C0 | guarded_field_slot_relay / F0 | `true` |
| C32 | C8 | mismatched_guard_field_slot_writer / F3 | `callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)` |
| C33 | C3 | shared_guard_projection_callee / F2 | `true` |
| C33 | C6 | guarded_field_slot_relay / F0 | `callsite(psm-function-sha256-v1-0224fa777c66bf504f8337485f857cdaf5c896cc1478a786ee202e674055b17d,op=6) && (value:v2[unique:slot1:4] == const:1:4)` |
| C34 | C7 | guarded_field_slot_writer / F1 | `callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)` |
| C34 | C33 | function-neutral | `projected F0 AND(context#6, context#3)` |
| C35 | C8 | mismatched_guard_field_slot_writer / F3 | `callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)` |
| C35 | C33 | function-neutral | `projected F0 AND(context#6, context#3)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O7["F0 / V1"]
  O8["F0 / V2"]
  O9["F0 / V3"]
  O10["F0 / V4"]
  O11["F0 / V5"]
  O12["F0 / V6"]
  O13["F0 / V7"]
  O29["F1 / V1"]
  O30["F1 / V2"]
  O31["F1 / V3"]
  O32["F1 / V4"]
  O33["F1 / V5"]
  O34["F1 / V6"]
  O35["F1 / V7"]
  O36["F1 / V8"]
  O37["F1 / V9"]
  O38["F1 / V10"]
  O39["F1 / V11"]
  O42["F1 / V14"]
  O43["F1 / V15"]
  O44["F1 / V16"]
  O49["F2 / V1"]
  O50["F2 / V2"]
  O51["F2 / V3"]
  O52["F2 / V4"]
  O53["F2 / V5"]
  O66["F3 / V1"]
  O67["F3 / V2"]
  O68["F3 / V3"]
  O69["F3 / V4"]
  O70["F3 / V5"]
  O71["F3 / V6"]
  O72["F3 / V7"]
  O73["F3 / V8"]
  O74["F3 / V9"]
  O75["F3 / V10"]
  O76["F3 / V11"]
  O79["F3 / V14"]
  O80["F3 / V15"]
  O81["F3 / V16"]
  O10 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O7
  O36 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O18| O29
  O36 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O32
  O36 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O26| O35
  O51 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O47| O49
  O73 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O55| O66
  O73 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c5 / boundary O60| O69
  O73 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O63| O72
  O33 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O24| O34
  O43 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O24| O34
  O70 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O61| O71
  O80 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O61| O71
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O7
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O7
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O8
  O7 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O8
  O8 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O9
  O13 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O9
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O17| O29
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O17| O29
  O38 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O18| O30
  O29 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O18| O30
  O30 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O19| O31
  O39 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O19| O31
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O32
  O42 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O32
  O38 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O23| O33
  O32 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O23| O33
  O33 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O24| O34
  O43 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O24| O34
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O35
  O44 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O35
  O51 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O46| O49
  O52 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O46| O49
  O53 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O47| O50
  O49 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O47| O50
  O73 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O54| O66
  O74 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O54| O66
  O75 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O55| O67
  O66 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O55| O67
  O67 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O56| O68
  O76 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O56| O68
  O73 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O59| O69
  O79 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O59| O69
  O75 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O60| O70
  O69 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O60| O70
  O70 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O61| O71
  O80 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O61| O71
  O73 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O62| O72
  O81 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O62| O72
  O10 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6 / boundary O5| O51
  O10 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6 / boundary O5| O51
  O36 -.->|call argument / call argument transfer / 0..64 to 0..64 / c7 / boundary O27| O10
  O36 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c7 / boundary O27| O10
  O73 -.->|call argument / call argument transfer / 0..64 to 0..64 / c8 / boundary O64| O10
  O73 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c8 / boundary O64| O10
  O10 -.->|same object / call argument transfer / 0..64 to 0..64 / c6 / boundary O5| O51
  O36 -.->|same object / call argument transfer / 0..64 to 0..64 / c7 / boundary O27| O10
  O73 -.->|same object / call argument transfer / 0..64 to 0..64 / c8 / boundary O64| O10
  O10 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O7
  O36 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O18| O29
  O36 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O32
  O36 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O26| O35
  O51 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O47| O49
  O73 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O55| O66
  O73 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c5 / boundary O60| O69
  O73 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O63| O72
  O10 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O7
  O10 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O0| O7
  O10 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c7 / boundary O0| O7
  O10 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O0| O7
  O36 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O17| O29
  O36 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O17| O29
  O36 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c7 / boundary O17| O29
  O36 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c12 / boundary O22| O32
  O36 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c13 / boundary O22| O32
  O36 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c14 / boundary O22| O32
  O36 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c16 / boundary O25| O35
  O36 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c17 / boundary O25| O35
  O36 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c18 / boundary O25| O35
  O51 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O46| O49
  O51 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c6 / boundary O46| O49
  O73 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O54| O66
  O73 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O54| O66
  O73 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O54| O66
  O73 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c22 / boundary O59| O69
  O73 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c23 / boundary O59| O69
  O73 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c24 / boundary O59| O69
  O73 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c26 / boundary O62| O72
  O73 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c27 / boundary O62| O72
  O73 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c28 / boundary O62| O72
  O10 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O7
  O10 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O0| O7
  O10 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c7 / boundary O0| O7
  O10 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O0| O7
  O36 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O17| O29
  O36 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O17| O29
  O36 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c7 / boundary O17| O29
  O36 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c12 / boundary O22| O32
  O36 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c13 / boundary O22| O32
  O36 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c14 / boundary O22| O32
  O36 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c16 / boundary O25| O35
  O36 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c17 / boundary O25| O35
  O36 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c18 / boundary O25| O35
  O51 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O46| O49
  O51 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c6 / boundary O46| O49
  O73 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O54| O66
  O73 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O54| O66
  O73 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O54| O66
  O73 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c22 / boundary O59| O69
  O73 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c23 / boundary O59| O69
  O73 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c24 / boundary O59| O69
  O73 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c26 / boundary O62| O72
  O73 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c27 / boundary O62| O72
  O73 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c28 / boundary O62| O72
  O34 -.->|type assignability / unspecified / unspecified to unspecified / c29 / boundary none| O50
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O36 | unspecified | O29 | unspecified | 1 | `true` | must | 18 |
| address expression / delta +24 bytes | address calculation | O36 | unspecified | O32 | unspecified | 2 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 23 |
| address expression / delta +16 bytes | address calculation | O36 | unspecified | O35 | unspecified | 2 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 26 |
| address expression / delta +16 bytes | address calculation | O51 | unspecified | O49 | unspecified | 3 | `true` | must | 47 |
| address expression / delta +8 bytes | address calculation | O73 | unspecified | O66 | unspecified | 4 | `true` | must | 55 |
| address expression / delta +24 bytes | address calculation | O73 | unspecified | O69 | unspecified | 5 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 60 |
| address expression / delta +16 bytes | address calculation | O73 | unspecified | O72 | unspecified | 5 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 63 |
| computed dependency | computed | O33 | [0,32) | O34 | [0,32) | - | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 24 |
| computed dependency | computed | O43 | [0,32) | O34 | [0,32) | - | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 24 |
| computed dependency | computed | O70 | [0,32) | O71 | [0,32) | - | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 61 |
| computed dependency | computed | O80 | [0,32) | O71 | [0,32) | - | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 61 |
| computed dependency | address calculation | O10 | unspecified | O7 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O11 | unspecified | O7 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O12 | unspecified | O8 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O7 | unspecified | O8 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O8 | unspecified | O9 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O13 | unspecified | O9 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O36 | unspecified | O29 | unspecified | - | `true` | may | 17 |
| computed dependency | address calculation | O37 | unspecified | O29 | unspecified | - | `true` | may | 17 |
| computed dependency | memory load | O38 | unspecified | O30 | unspecified | - | `true` | may | 18 |
| computed dependency | memory load | O29 | unspecified | O30 | unspecified | - | `true` | may | 18 |
| computed dependency | computed | O30 | unspecified | O31 | unspecified | - | `true` | may | 19 |
| computed dependency | computed | O39 | unspecified | O31 | unspecified | - | `true` | may | 19 |
| computed dependency | address calculation | O36 | unspecified | O32 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O42 | unspecified | O32 | unspecified | - | `true` | may | 22 |
| computed dependency | memory load | O38 | unspecified | O33 | unspecified | - | `true` | may | 23 |
| computed dependency | memory load | O32 | unspecified | O33 | unspecified | - | `true` | may | 23 |
| computed dependency | computed | O33 | unspecified | O34 | unspecified | - | `true` | may | 24 |
| computed dependency | computed | O43 | unspecified | O34 | unspecified | - | `true` | may | 24 |
| computed dependency | address calculation | O36 | unspecified | O35 | unspecified | - | `true` | may | 25 |
| computed dependency | address calculation | O44 | unspecified | O35 | unspecified | - | `true` | may | 25 |
| computed dependency | address calculation | O51 | unspecified | O49 | unspecified | - | `true` | may | 46 |
| computed dependency | address calculation | O52 | unspecified | O49 | unspecified | - | `true` | may | 46 |
| computed dependency | memory load | O53 | unspecified | O50 | unspecified | - | `true` | may | 47 |
| computed dependency | memory load | O49 | unspecified | O50 | unspecified | - | `true` | may | 47 |
| computed dependency | address calculation | O73 | unspecified | O66 | unspecified | - | `true` | may | 54 |
| computed dependency | address calculation | O74 | unspecified | O66 | unspecified | - | `true` | may | 54 |
| computed dependency | memory load | O75 | unspecified | O67 | unspecified | - | `true` | may | 55 |
| computed dependency | memory load | O66 | unspecified | O67 | unspecified | - | `true` | may | 55 |
| computed dependency | computed | O67 | unspecified | O68 | unspecified | - | `true` | may | 56 |
| computed dependency | computed | O76 | unspecified | O68 | unspecified | - | `true` | may | 56 |
| computed dependency | address calculation | O73 | unspecified | O69 | unspecified | - | `true` | may | 59 |
| computed dependency | address calculation | O79 | unspecified | O69 | unspecified | - | `true` | may | 59 |
| computed dependency | memory load | O75 | unspecified | O70 | unspecified | - | `true` | may | 60 |
| computed dependency | memory load | O69 | unspecified | O70 | unspecified | - | `true` | may | 60 |
| computed dependency | computed | O70 | unspecified | O71 | unspecified | - | `true` | may | 61 |
| computed dependency | computed | O80 | unspecified | O71 | unspecified | - | `true` | may | 61 |
| computed dependency | address calculation | O73 | unspecified | O72 | unspecified | - | `true` | may | 62 |
| computed dependency | address calculation | O81 | unspecified | O72 | unspecified | - | `true` | may | 62 |
| call argument | call argument transfer | O10 | [0,64) | O51 | [0,64) | 6 | `value:v2[unique:slot1:4] == const:1:4` | may | 5 |
| exact bits | call argument transfer | O10 | [0,64) | O51 | [0,64) | 6 | `value:v2[unique:slot1:4] == const:1:4` | may | 5 |
| call argument | call argument transfer | O36 | [0,64) | O10 | [0,64) | 7 | `value:v2[unique:slot1:4] == const:1:4` | may | 27 |
| exact bits | call argument transfer | O36 | [0,64) | O10 | [0,64) | 7 | `value:v2[unique:slot1:4] == const:1:4` | may | 27 |
| call argument | call argument transfer | O73 | [0,64) | O10 | [0,64) | 8 | `value:v2[unique:slot1:4] == const:2:4` | may | 64 |
| exact bits | call argument transfer | O73 | [0,64) | O10 | [0,64) | 8 | `value:v2[unique:slot1:4] == const:2:4` | may | 64 |
| same object | call argument transfer | O10 | [0,64) | O51 | [0,64) | 6 | `value:v2[unique:slot1:4] == const:1:4` | may | 5 |
| same object | call argument transfer | O36 | [0,64) | O10 | [0,64) | 7 | `value:v2[unique:slot1:4] == const:1:4` | may | 27 |
| same object | call argument transfer | O73 | [0,64) | O10 | [0,64) | 8 | `value:v2[unique:slot1:4] == const:2:4` | may | 64 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O36 | unspecified | O29 | unspecified | 1 | `true` | must | 18 |
| subobject / delta +24 bytes | address calculation | O36 | unspecified | O32 | unspecified | 2 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 23 |
| subobject / delta +16 bytes | address calculation | O36 | unspecified | O35 | unspecified | 2 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 26 |
| subobject / delta +16 bytes | address calculation | O51 | unspecified | O49 | unspecified | 3 | `true` | must | 47 |
| subobject / delta +8 bytes | address calculation | O73 | unspecified | O66 | unspecified | 4 | `true` | must | 55 |
| subobject / delta +24 bytes | address calculation | O73 | unspecified | O69 | unspecified | 5 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 60 |
| subobject / delta +16 bytes | address calculation | O73 | unspecified | O72 | unspecified | 5 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 63 |
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 6 | `callsite(psm-function-sha256-v1-0224fa777c66bf504f8337485f857cdaf5c896cc1478a786ee202e674055b17d,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | may | 0 |
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 7 | `callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | may | 0 |
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 8 | `callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | may | 0 |
| address expression / delta +8 bytes | address calculation | O36 | unspecified | O29 | unspecified | 1 | `true` | must | 17 |
| address expression / delta +8 bytes | address calculation | O36 | unspecified | O29 | unspecified | 2 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 17 |
| address expression / delta +8 bytes | address calculation | O36 | unspecified | O29 | unspecified | 7 | `callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | may | 17 |
| address expression / delta +24 bytes | address calculation | O36 | unspecified | O32 | unspecified | 12 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 22 |
| address expression / delta +24 bytes | address calculation | O36 | unspecified | O32 | unspecified | 13 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 22 |
| address expression / delta +24 bytes | address calculation | O36 | unspecified | O32 | unspecified | 14 | `(callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | may | 22 |
| address expression / delta +16 bytes | address calculation | O36 | unspecified | O35 | unspecified | 16 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 25 |
| address expression / delta +16 bytes | address calculation | O36 | unspecified | O35 | unspecified | 17 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 25 |
| address expression / delta +16 bytes | address calculation | O36 | unspecified | O35 | unspecified | 18 | `(callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | may | 25 |
| address expression / delta +16 bytes | address calculation | O51 | unspecified | O49 | unspecified | 3 | `true` | must | 46 |
| address expression / delta +16 bytes | address calculation | O51 | unspecified | O49 | unspecified | 6 | `callsite(psm-function-sha256-v1-0224fa777c66bf504f8337485f857cdaf5c896cc1478a786ee202e674055b17d,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | may | 46 |
| address expression / delta +8 bytes | address calculation | O73 | unspecified | O66 | unspecified | 4 | `true` | must | 54 |
| address expression / delta +8 bytes | address calculation | O73 | unspecified | O66 | unspecified | 5 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 54 |
| address expression / delta +8 bytes | address calculation | O73 | unspecified | O66 | unspecified | 8 | `callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | may | 54 |
| address expression / delta +24 bytes | address calculation | O73 | unspecified | O69 | unspecified | 22 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 59 |
| address expression / delta +24 bytes | address calculation | O73 | unspecified | O69 | unspecified | 23 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 59 |
| address expression / delta +24 bytes | address calculation | O73 | unspecified | O69 | unspecified | 24 | `(callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:2:4))` | may | 59 |
| address expression / delta +16 bytes | address calculation | O73 | unspecified | O72 | unspecified | 26 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 62 |
| address expression / delta +16 bytes | address calculation | O73 | unspecified | O72 | unspecified | 27 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 62 |
| address expression / delta +16 bytes | address calculation | O73 | unspecified | O72 | unspecified | 28 | `(callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:2:4))` | may | 62 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 6 | `callsite(psm-function-sha256-v1-0224fa777c66bf504f8337485f857cdaf5c896cc1478a786ee202e674055b17d,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | may | 0 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 7 | `callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | may | 0 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 8 | `callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | may | 0 |
| subobject / delta +8 bytes | address calculation | O36 | unspecified | O29 | unspecified | 1 | `true` | must | 17 |
| subobject / delta +8 bytes | address calculation | O36 | unspecified | O29 | unspecified | 2 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 17 |
| subobject / delta +8 bytes | address calculation | O36 | unspecified | O29 | unspecified | 7 | `callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | may | 17 |
| subobject / delta +24 bytes | address calculation | O36 | unspecified | O32 | unspecified | 12 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 22 |
| subobject / delta +24 bytes | address calculation | O36 | unspecified | O32 | unspecified | 13 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 22 |
| subobject / delta +24 bytes | address calculation | O36 | unspecified | O32 | unspecified | 14 | `(callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | may | 22 |
| subobject / delta +16 bytes | address calculation | O36 | unspecified | O35 | unspecified | 16 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 25 |
| subobject / delta +16 bytes | address calculation | O36 | unspecified | O35 | unspecified | 17 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 25 |
| subobject / delta +16 bytes | address calculation | O36 | unspecified | O35 | unspecified | 18 | `(callsite(psm-function-sha256-v1-05ec8aeb4b3d6be3777fac889498b1e0505b6af80466426cd2350d92232e6e18,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | may | 25 |
| subobject / delta +16 bytes | address calculation | O51 | unspecified | O49 | unspecified | 3 | `true` | must | 46 |
| subobject / delta +16 bytes | address calculation | O51 | unspecified | O49 | unspecified | 6 | `callsite(psm-function-sha256-v1-0224fa777c66bf504f8337485f857cdaf5c896cc1478a786ee202e674055b17d,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | may | 46 |
| subobject / delta +8 bytes | address calculation | O73 | unspecified | O66 | unspecified | 4 | `true` | must | 54 |
| subobject / delta +8 bytes | address calculation | O73 | unspecified | O66 | unspecified | 5 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 54 |
| subobject / delta +8 bytes | address calculation | O73 | unspecified | O66 | unspecified | 8 | `callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)` | may | 54 |
| subobject / delta +24 bytes | address calculation | O73 | unspecified | O69 | unspecified | 22 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 59 |
| subobject / delta +24 bytes | address calculation | O73 | unspecified | O69 | unspecified | 23 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 59 |
| subobject / delta +24 bytes | address calculation | O73 | unspecified | O69 | unspecified | 24 | `(callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:2:4))` | may | 59 |
| subobject / delta +16 bytes | address calculation | O73 | unspecified | O72 | unspecified | 26 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 62 |
| subobject / delta +16 bytes | address calculation | O73 | unspecified | O72 | unspecified | 27 | `(true && value:v2[unique:slot1:4] == const:2:4)` | must | 62 |
| subobject / delta +16 bytes | address calculation | O73 | unspecified | O72 | unspecified | 28 | `(callsite(psm-function-sha256-v1-d5bbf03e5d096aed71e3d62e69b7d847ae18f76126297b399623ebc985fc03f5,op=11) && (value:v2[unique:slot1:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:2:4))` | may | 62 |
| type assignability | unspecified | O34 | unspecified | O50 | unspecified | 29 | `(true && value:v2[unique:slot1:4] == const:1:4)` | may | - |

## Independent machine oracle

### MUST

- The writer STORE and reader LOAD remain distinct machine values.

### MAY

- Both call boundaries and the matching type==1 guard are retained as relation provenance.

### MUST NOT

- The mismatched type==2 route retains a frontier and emits no field-slot relation.
- The contextual relation remains MAY assignability and cannot become SameType/ExactBits.

## Unresolved frontiers

- **guarded_interprocedural_field_slot_type_constraint_unsupported** at `shared_guard_projection_callee/V2` / G3: An exact projected field crosses a function-local guard that the complete typed caller context does not prove after rebasing exact field operands and full-width scalar ABI operands across every call hop. Scalar argument mappings must be unique for the exact callsite and invocation context. Field and call-boundary provenance remain available, but field-slot type compatibility is withheld. Guard normalization detail: caller context does not imply a required source guard.

## Matching discriminator guards compose across the relay

The writer and relay both require `type == 1` on the same receiver field. Exact call bindings rebase the relay guard's field path into the writer's object view, allowing the writer STORE to constrain the reader LOAD under the writer's complete local guard.

```mermaid
flowchart LR
  writer_guard["writer guard: type equals 1"] --> writer_store["STORE f32 at plus 0x10"]
  writer_guard --> writer_call["CALL guarded relay"]
  writer_call --> relay_guard["relay guard: type equals 1"]
  relay_guard --> relay_call["CALL field reader"]
  relay_call --> reader_load["reader LOAD at plus 0x10"]
  writer_store -->|MAY type_assignability under type equals 1| reader_load
  mismatch_guard["mismatched writer guard: type equals 2"] --> mismatch_store["STORE f32 at plus 0x10"]
  mismatch_guard --> mismatch_call["CALL guarded relay"]
  mismatch_call --> relay_guard
  mismatch_store -.->|guard mismatch frontier| mismatch_frontier["No field-slot relation"]
```

The relation is contextual and directed from stored value to loaded value. It does not merge the two values with SameType or ExactBits.