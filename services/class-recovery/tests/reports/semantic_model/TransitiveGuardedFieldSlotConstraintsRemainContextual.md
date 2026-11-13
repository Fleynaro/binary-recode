# TransitiveGuardedFieldSlotConstraintsRemainContextual

One guarded writer reaches a field reader through an unguarded relay. The field-slot type constraint must cross both exact receiver bindings, retain the writer's discriminator context, and preserve complete provenance without merging the two machine values.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `guarded-two-hop-field-slot-v1` |
| Global DFG target epoch | 5 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 3 / 19 / 29 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 5 / 1 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 0 |
| Relations / fields / type uses / frontiers | 69 / 8 / 73 / 0 |
| Source instructions / exact encodings / observed bytes | 19 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `field_slot_relay` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `shared_guard_projection_callee` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `guarded_transitive_field_writer` | 0 / 12 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `field_slot_relay` at `ram:0x9eb000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `shared_guard_projection_callee` at `ram:0x9ea000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `guarded_transitive_field_writer` at `ram:0x9ec000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function shared_guard_projection_callee

Entry: `ram:0x9ea000`; graph revision: 1; operations: 3; values: 5.

### Independent source-model oracle

```c
unsigned int shared_guard_projection_callee(Record *p) {
    return p->field_0x10;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9ea000 | 0 | INT_ADD | unique:0x9ea100:8 | register:0x8:8, const:0x10:8 |
| ram:0x9ea001 | 0 | LOAD | unique:0x9ea108:4 | const:0x1:8, unique:0x9ea100:8 |
| ram:0x9ea002 | 0 | RETURN | - | unique:0x9ea108:4 |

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

## Function field_slot_relay

Entry: `ram:0x9eb000`; graph revision: 2; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned int field_slot_relay(Record *p) {
    return shared_guard_projection_callee(p);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9eb000 | 0 | INT_ADD | unique:0x9eb100:8 | register:0x8:8, const:0x20:8 |
| ram:0x9eb001 | 0 | LOAD | unique:0x9eb108:4 | const:0x1:8, unique:0x9eb100:8 |
| ram:0x9eb002 | 0 | CALL | - | const:0x9ea000:8 |
| ram:0x9eb003 | 0 | RETURN | - | const:0x0:8 |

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

## Function guarded_transitive_field_writer

Entry: `ram:0x9ec000`; graph revision: 3; operations: 12; values: 17.

### Independent source-model oracle

```c
void guarded_transitive_field_writer(Record *p) {
    if (p->type == 1) {
        p->field_0x10 = p->source_0x18 * 2.0f;
        field_slot_relay(p);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9ec000 | 0 | INT_ADD | unique:0x9ec100:8 | register:0x8:8, const:0x8:8 |
| ram:0x9ec001 | 0 | LOAD | unique:0x9ec108:4 | const:0x1:8, unique:0x9ec100:8 |
| ram:0x9ec002 | 0 | INT_EQUAL | unique:0x9ec110:1 | unique:0x9ec108:4, const:0x1:4 |
| ram:0x9ec003 | 0 | CBRANCH | - | const:0x9ec005:8, unique:0x9ec110:1 |
| ram:0x9ec004 | 0 | RETURN | - | const:0x0:8 |
| ram:0x9ec005 | 0 | INT_ADD | unique:0x9ec118:8 | register:0x8:8, const:0x18:8 |
| ram:0x9ec006 | 0 | LOAD | unique:0x9ec120:4 | const:0x1:8, unique:0x9ec118:8 |
| ram:0x9ec007 | 0 | FLOAT_MULT | unique:0x9ec128:4 | unique:0x9ec120:4, const:0x40000000:4 |
| ram:0x9ec008 | 0 | INT_ADD | unique:0x9ec130:8 | register:0x8:8, const:0x10:8 |
| ram:0x9ec009 | 0 | STORE | - | const:0x1:8, unique:0x9ec130:8, unique:0x9ec128:4 |
| ram:0x9ec00a | 0 | CALL | - | const:0x9eb000:8 |
| ram:0x9ec00b | 0 | RETURN | - | const:0x0:8 |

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
| 2 | 1 | 3 | `value:v2[unique:10404104:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:10404104:4] != const:1:4` | no |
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
| G0 | 16 | 4 bytes | whole access |  | read | floating point (32 bits, may, C17: (true && value:v2[unique:slot1:4] == const:1:4)) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O3 / actual O3 / delta 0 |
| G0 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | read | floating point (32 bits, may, C17: (true && value:v2[unique:slot1:4] == const:1:4)) | `true` | must | machine observation |
| G2 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G2 | 16 | 4 bytes | whole access |  | read | floating point (32 bits, may, C17: (true && value:v2[unique:slot1:4] == const:1:4)) | `value:v2[unique:10404104:4] == const:1:4` | may | prior row #6 / original machine field #1 / source guard context C1 `true` via call O11 / actual O8 / delta 0 |
| G2 | 16 | 4 bytes | whole access |  | write | floating point (32 bits, must) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G2 | 24 | 4 bytes | whole access |  | read | floating point (32 bits, must) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G2 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `value:v2[unique:10404104:4] == const:1:4` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O11 / actual O8 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 2 | yes | +0x10/4B / R / floating point<br>+0x20/4B / R | F0, F6 |
| S1 | G1 | 1 | yes | +0x10/4B / R / floating point | F1 |
| S2 | G2 | 4 | yes | +0x8/4B / R / integer<br>+0x10/4B / RW / floating point<br>+0x18/4B / R / floating point<br>+0x20/4B / R | F2, F3, F4, F5, F7 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O6 (field_slot_relay / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (field_slot_relay / op2)` |
| `O6 (field_slot_relay / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (field_slot_relay / op2)` |
| `O4 (field_slot_relay / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (field_slot_relay / op2)` |
| `O4 (field_slot_relay / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (field_slot_relay / op2)` |
| `O16 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (shared_guard_projection_callee / op2)` |
| `O16 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (shared_guard_projection_callee / op2)` |
| `O14 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (shared_guard_projection_callee / op2)` |
| `O14 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (shared_guard_projection_callee / op2)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O20 (guarded_transitive_field_writer / op2)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O20 (guarded_transitive_field_writer / op2)` |
| `O31 (guarded_transitive_field_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O20 (guarded_transitive_field_writer / op2)` |
| `O31 (guarded_transitive_field_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O20 (guarded_transitive_field_writer / op2)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O25 (guarded_transitive_field_writer / op7)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O25 (guarded_transitive_field_writer / op7)` |
| `O34 (guarded_transitive_field_writer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O25 (guarded_transitive_field_writer / op7)` |
| `O34 (guarded_transitive_field_writer / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O25 (guarded_transitive_field_writer / op7)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O28 (guarded_transitive_field_writer / op10)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O28 (guarded_transitive_field_writer / op10)` |
| `O37 (guarded_transitive_field_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O28 (guarded_transitive_field_writer / op10)` |
| `O37 (guarded_transitive_field_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O28 (guarded_transitive_field_writer / op10)` |
| `O33 (guarded_transitive_field_writer / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O21 (guarded_transitive_field_writer / op3)` |
| `O32 (guarded_transitive_field_writer / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O21 (guarded_transitive_field_writer / op3)` |
| `O33 (guarded_transitive_field_writer / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O22 (guarded_transitive_field_writer / op4)` |
| `O36 (guarded_transitive_field_writer / V6)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O26 (guarded_transitive_field_writer / op8)` |
| `O35 (guarded_transitive_field_writer / V5)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O26 (guarded_transitive_field_writer / op8)` |
| `O4 (field_slot_relay / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (field_slot_relay / op2)` |
| `O9 (field_slot_relay / V6)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O2 (field_slot_relay / op3)` |
| `O14 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O12 (shared_guard_projection_callee / op2)` |
| `O31 (guarded_transitive_field_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O20 (guarded_transitive_field_writer / op2)` |
| `O34 (guarded_transitive_field_writer / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O25 (guarded_transitive_field_writer / op7)` |
| `O37 (guarded_transitive_field_writer / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O28 (guarded_transitive_field_writer / op10)` |
| `O47 (guarded_transitive_field_writer / V17)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O29 (guarded_transitive_field_writer / op11)` |
| `O16 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-0e9a36ee751c5169073ed2ed88e49c887919cc376ecf35ccfc883756c06a0086,op=3) && (true)` | `O2 (field_slot_relay / op3)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | `O29 (guarded_transitive_field_writer / op11)` |
| `O6 (field_slot_relay / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-0e9a36ee751c5169073ed2ed88e49c887919cc376ecf35ccfc883756c06a0086,op=3) && (true)` | `O2 (field_slot_relay / op3)` |
| `O6 (field_slot_relay / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | `O29 (guarded_transitive_field_writer / op11)` |
| `O6 (field_slot_relay / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (field_slot_relay / op2)` |
| `O16 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O12 (shared_guard_projection_callee / op2)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O20 (guarded_transitive_field_writer / op2)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O25 (guarded_transitive_field_writer / op7)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O28 (guarded_transitive_field_writer / op10)` |
| `O14 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O12 (shared_guard_projection_callee / op2)` |
| `O4 (field_slot_relay / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O1 (field_slot_relay / op2)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | `O29 (guarded_transitive_field_writer / op11)` |
| `O6 (field_slot_relay / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-0e9a36ee751c5169073ed2ed88e49c887919cc376ecf35ccfc883756c06a0086,op=3) && (true)` | `O2 (field_slot_relay / op3)` |
| `O4 (field_slot_relay / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-0e9a36ee751c5169073ed2ed88e49c887919cc376ecf35ccfc883756c06a0086,op=3) && (true)` | `O0 (field_slot_relay / op1)` |
| `O4 (field_slot_relay / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | `O0 (field_slot_relay / op1)` |
| `O6 (field_slot_relay / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | `O0 (field_slot_relay / op1)` |
| `O14 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-0e9a36ee751c5169073ed2ed88e49c887919cc376ecf35ccfc883756c06a0086,op=3) && (true)` | `O11 (shared_guard_projection_callee / op1)` |
| `O16 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-0e9a36ee751c5169073ed2ed88e49c887919cc376ecf35ccfc883756c06a0086,op=3) && (true)` | `O11 (shared_guard_projection_callee / op1)` |
| `O31 (guarded_transitive_field_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O19 (guarded_transitive_field_writer / op1)` |
| `O31 (guarded_transitive_field_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | `O19 (guarded_transitive_field_writer / op1)` |
| `O34 (guarded_transitive_field_writer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C10 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O24 (guarded_transitive_field_writer / op6)` |
| `O34 (guarded_transitive_field_writer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C11 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O24 (guarded_transitive_field_writer / op6)` |
| `O34 (guarded_transitive_field_writer / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C12 / `(callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O24 (guarded_transitive_field_writer / op6)` |
| `O37 (guarded_transitive_field_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C14 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O27 (guarded_transitive_field_writer / op9)` |
| `O37 (guarded_transitive_field_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C15 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O27 (guarded_transitive_field_writer / op9)` |
| `O37 (guarded_transitive_field_writer / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C16 / `(callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O27 (guarded_transitive_field_writer / op9)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C10 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O24 (guarded_transitive_field_writer / op6)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C11 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O24 (guarded_transitive_field_writer / op6)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C12 / `(callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O24 (guarded_transitive_field_writer / op6)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C14 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O27 (guarded_transitive_field_writer / op9)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C15 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O27 (guarded_transitive_field_writer / op9)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C16 / `(callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O27 (guarded_transitive_field_writer / op9)` |
| `O6 (field_slot_relay / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C5 / `callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | `O0 (field_slot_relay / op1)` |
| `O16 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-0e9a36ee751c5169073ed2ed88e49c887919cc376ecf35ccfc883756c06a0086,op=3) && (true)` | `O11 (shared_guard_projection_callee / op1)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C10 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O24 (guarded_transitive_field_writer / op6)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C11 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O24 (guarded_transitive_field_writer / op6)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C12 / `(callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O24 (guarded_transitive_field_writer / op6)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C14 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O27 (guarded_transitive_field_writer / op9)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C15 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O27 (guarded_transitive_field_writer / op9)` |
| `O38 (guarded_transitive_field_writer / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C16 / `(callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O27 (guarded_transitive_field_writer / op9)` |
| `O15 (shared_guard_projection_callee / V2)` | floating point | 32 bits | whole value | lower alternative | none | may | C17 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O2 (field_slot_relay / op3)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / field_slot_relay / G0 +0x20 / 4 bytes / operation field_slot_relay O2 / constant address / original guard C0 `true` | field #5 / guarded_transitive_field_writer / G2 +0x20 / 4 bytes (delta +0x0, may; constant address; context C18: value:v2[unique:10404104:4] == const:1:4) | guarded_transitive_field_writer O8 -> field_slot_relay O3 | C5 / guarded_transitive_field_writer / `callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)` |
| field #1 / local observation / shared_guard_projection_callee / G1 +0x10 / 4 bytes / operation shared_guard_projection_callee O2 / constant address / original guard C1 `true` | field #6 / field_slot_relay / G0 +0x10 / 4 bytes (delta +0x0, may; constant address; context C19: true) | field_slot_relay O3 -> shared_guard_projection_callee O3 | C4 / field_slot_relay / `callsite(psm-function-sha256-v1-0e9a36ee751c5169073ed2ed88e49c887919cc376ecf35ccfc883756c06a0086,op=3) && (true)` |
| field #6 / immediate parent #1 / field_slot_relay / G0 +0x10 / 4 bytes / operation shared_guard_projection_callee O2 / constant address / original guard C1 `true` | field #7 / guarded_transitive_field_writer / G2 +0x10 / 4 bytes (delta +0x0, may; constant address; context C20: value:v2[unique:10404104:4] == const:1:4) | guarded_transitive_field_writer O8 -> field_slot_relay O3 | C5 / guarded_transitive_field_writer / `callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F2 | - | B1 | e2 | `==` | O32 (32) | O41 (32) | O21 | may |
| C4 | 0 | yes | F0 | O16 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F2 | O32 | B1 | e2 | `==` | O32 (32) | O41 (32) | O21 | may |
| C9 | 0 | yes | F2 | - | B1 | e2 | `==` | O32 (32) | O41 (32) | O21 | may |
| C10 | 0 | yes | F2 | - | B1 | e2 | `==` | O32 (32) | O41 (32) | O21 | may |
| C11 | 0 | yes | F2 | - | B1 | e2 | `==` | O32 (32) | O41 (32) | O21 | may |
| C12 | 0 | yes | F2 | - | B1 | e2 | `==` | O32 (32) | O41 (32) | O21 | may |
| C13 | 0 | yes | F2 | - | B1 | e2 | `==` | O32 (32) | O41 (32) | O21 | may |
| C14 | 0 | yes | F2 | - | B1 | e2 | `==` | O32 (32) | O41 (32) | O21 | may |
| C15 | 0 | yes | F2 | - | B1 | e2 | `==` | O32 (32) | O41 (32) | O21 | may |
| C16 | 0 | yes | F2 | - | B1 | e2 | `==` | O32 (32) | O41 (32) | O21 | may |
| C17 | 0 | yes | F2 | O38 | B1 | e2 | `==` | O32 (32) | O41 (32) | O21 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C18 | C0 | field_slot_relay / F0 | `true` |
| C18 | C5 | guarded_transitive_field_writer / F2 | `callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)` |
| C19 | C1 | shared_guard_projection_callee / F1 | `true` |
| C19 | C4 | field_slot_relay / F0 | `callsite(psm-function-sha256-v1-0e9a36ee751c5169073ed2ed88e49c887919cc376ecf35ccfc883756c06a0086,op=3) && (true)` |
| C20 | C5 | guarded_transitive_field_writer / F2 | `callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)` |
| C20 | C19 | function-neutral | `projected F0 AND(context#4, context#1)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O4["F0 / V1"]
  O5["F0 / V2"]
  O6["F0 / V3"]
  O7["F0 / V4"]
  O8["F0 / V5"]
  O14["F1 / V1"]
  O15["F1 / V2"]
  O16["F1 / V3"]
  O17["F1 / V4"]
  O18["F1 / V5"]
  O31["F2 / V1"]
  O32["F2 / V2"]
  O33["F2 / V3"]
  O34["F2 / V4"]
  O35["F2 / V5"]
  O36["F2 / V6"]
  O37["F2 / V7"]
  O38["F2 / V8"]
  O39["F2 / V9"]
  O40["F2 / V10"]
  O41["F2 / V11"]
  O44["F2 / V14"]
  O45["F2 / V15"]
  O46["F2 / V16"]
  O6 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O16 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O14
  O38 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O20| O31
  O38 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O25| O34
  O38 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O28| O37
  O35 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O26| O36
  O45 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O26| O36
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O8 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O4 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O5
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O14
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O14
  O18 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O15
  O14 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O15
  O38 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O19| O31
  O39 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O19| O31
  O40 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O20| O32
  O31 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O20| O32
  O32 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O21| O33
  O41 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O21| O33
  O38 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O24| O34
  O44 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O24| O34
  O40 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O25| O35
  O34 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O25| O35
  O35 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O26| O36
  O45 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O26| O36
  O38 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O37
  O46 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O37
  O6 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O2| O16
  O6 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O2| O16
  O38 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5 / boundary O29| O6
  O38 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5 / boundary O29| O6
  O6 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O2| O16
  O38 -.->|same object / call argument transfer / 0..64 to 0..64 / c5 / boundary O29| O6
  O6 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O16 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O14
  O38 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O20| O31
  O38 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O25| O34
  O38 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O28| O37
  O6 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O6 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O0| O4
  O6 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O0| O4
  O16 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O14
  O16 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O11| O14
  O38 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O19| O31
  O38 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O19| O31
  O38 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O19| O31
  O38 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c10 / boundary O24| O34
  O38 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c11 / boundary O24| O34
  O38 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c12 / boundary O24| O34
  O38 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c14 / boundary O27| O37
  O38 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c15 / boundary O27| O37
  O38 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c16 / boundary O27| O37
  O6 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O4
  O6 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O0| O4
  O6 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c5 / boundary O0| O4
  O16 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O14
  O16 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O11| O14
  O38 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O19| O31
  O38 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O19| O31
  O38 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O19| O31
  O38 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c10 / boundary O24| O34
  O38 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c11 / boundary O24| O34
  O38 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c12 / boundary O24| O34
  O38 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c14 / boundary O27| O37
  O38 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c15 / boundary O27| O37
  O38 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c16 / boundary O27| O37
  O36 -.->|type assignability / unspecified / unspecified to unspecified / c17 / boundary none| O15
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O16 | unspecified | O14 | unspecified | 1 | `true` | must | 12 |
| address expression / delta +8 bytes | address calculation | O38 | unspecified | O31 | unspecified | 2 | `true` | must | 20 |
| address expression / delta +24 bytes | address calculation | O38 | unspecified | O34 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 25 |
| address expression / delta +16 bytes | address calculation | O38 | unspecified | O37 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 28 |
| computed dependency | computed | O35 | [0,32) | O36 | [0,32) | - | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 26 |
| computed dependency | computed | O45 | [0,32) | O36 | [0,32) | - | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 26 |
| computed dependency | address calculation | O6 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O7 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O8 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O4 | unspecified | O5 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O16 | unspecified | O14 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O17 | unspecified | O14 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O18 | unspecified | O15 | unspecified | - | `true` | may | 12 |
| computed dependency | memory load | O14 | unspecified | O15 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O38 | unspecified | O31 | unspecified | - | `true` | may | 19 |
| computed dependency | address calculation | O39 | unspecified | O31 | unspecified | - | `true` | may | 19 |
| computed dependency | memory load | O40 | unspecified | O32 | unspecified | - | `true` | may | 20 |
| computed dependency | memory load | O31 | unspecified | O32 | unspecified | - | `true` | may | 20 |
| computed dependency | computed | O32 | unspecified | O33 | unspecified | - | `true` | may | 21 |
| computed dependency | computed | O41 | unspecified | O33 | unspecified | - | `true` | may | 21 |
| computed dependency | address calculation | O38 | unspecified | O34 | unspecified | - | `true` | may | 24 |
| computed dependency | address calculation | O44 | unspecified | O34 | unspecified | - | `true` | may | 24 |
| computed dependency | memory load | O40 | unspecified | O35 | unspecified | - | `true` | may | 25 |
| computed dependency | memory load | O34 | unspecified | O35 | unspecified | - | `true` | may | 25 |
| computed dependency | computed | O35 | unspecified | O36 | unspecified | - | `true` | may | 26 |
| computed dependency | computed | O45 | unspecified | O36 | unspecified | - | `true` | may | 26 |
| computed dependency | address calculation | O38 | unspecified | O37 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O46 | unspecified | O37 | unspecified | - | `true` | may | 27 |
| call argument | call argument transfer | O6 | [0,64) | O16 | [0,64) | 4 | `true` | may | 2 |
| exact bits | call argument transfer | O6 | [0,64) | O16 | [0,64) | 4 | `true` | may | 2 |
| call argument | call argument transfer | O38 | [0,64) | O6 | [0,64) | 5 | `value:v2[unique:slot1:4] == const:1:4` | may | 29 |
| exact bits | call argument transfer | O38 | [0,64) | O6 | [0,64) | 5 | `value:v2[unique:slot1:4] == const:1:4` | may | 29 |
| same object | call argument transfer | O6 | [0,64) | O16 | [0,64) | 4 | `true` | may | 2 |
| same object | call argument transfer | O38 | [0,64) | O6 | [0,64) | 5 | `value:v2[unique:slot1:4] == const:1:4` | may | 29 |
| subobject / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +16 bytes | address calculation | O16 | unspecified | O14 | unspecified | 1 | `true` | must | 12 |
| subobject / delta +8 bytes | address calculation | O38 | unspecified | O31 | unspecified | 2 | `true` | must | 20 |
| subobject / delta +24 bytes | address calculation | O38 | unspecified | O34 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 25 |
| subobject / delta +16 bytes | address calculation | O38 | unspecified | O37 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 28 |
| address expression / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 4 | `callsite(psm-function-sha256-v1-0e9a36ee751c5169073ed2ed88e49c887919cc376ecf35ccfc883756c06a0086,op=3) && (true)` | may | 0 |
| address expression / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 5 | `callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | may | 0 |
| address expression / delta +16 bytes | address calculation | O16 | unspecified | O14 | unspecified | 1 | `true` | must | 11 |
| address expression / delta +16 bytes | address calculation | O16 | unspecified | O14 | unspecified | 4 | `callsite(psm-function-sha256-v1-0e9a36ee751c5169073ed2ed88e49c887919cc376ecf35ccfc883756c06a0086,op=3) && (true)` | may | 11 |
| address expression / delta +8 bytes | address calculation | O38 | unspecified | O31 | unspecified | 2 | `true` | must | 19 |
| address expression / delta +8 bytes | address calculation | O38 | unspecified | O31 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 19 |
| address expression / delta +8 bytes | address calculation | O38 | unspecified | O31 | unspecified | 5 | `callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | may | 19 |
| address expression / delta +24 bytes | address calculation | O38 | unspecified | O34 | unspecified | 10 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 24 |
| address expression / delta +24 bytes | address calculation | O38 | unspecified | O34 | unspecified | 11 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 24 |
| address expression / delta +24 bytes | address calculation | O38 | unspecified | O34 | unspecified | 12 | `(callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | may | 24 |
| address expression / delta +16 bytes | address calculation | O38 | unspecified | O37 | unspecified | 14 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 27 |
| address expression / delta +16 bytes | address calculation | O38 | unspecified | O37 | unspecified | 15 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 27 |
| address expression / delta +16 bytes | address calculation | O38 | unspecified | O37 | unspecified | 16 | `(callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | may | 27 |
| subobject / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 4 | `callsite(psm-function-sha256-v1-0e9a36ee751c5169073ed2ed88e49c887919cc376ecf35ccfc883756c06a0086,op=3) && (true)` | may | 0 |
| subobject / delta +32 bytes | address calculation | O6 | unspecified | O4 | unspecified | 5 | `callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | may | 0 |
| subobject / delta +16 bytes | address calculation | O16 | unspecified | O14 | unspecified | 1 | `true` | must | 11 |
| subobject / delta +16 bytes | address calculation | O16 | unspecified | O14 | unspecified | 4 | `callsite(psm-function-sha256-v1-0e9a36ee751c5169073ed2ed88e49c887919cc376ecf35ccfc883756c06a0086,op=3) && (true)` | may | 11 |
| subobject / delta +8 bytes | address calculation | O38 | unspecified | O31 | unspecified | 2 | `true` | must | 19 |
| subobject / delta +8 bytes | address calculation | O38 | unspecified | O31 | unspecified | 3 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 19 |
| subobject / delta +8 bytes | address calculation | O38 | unspecified | O31 | unspecified | 5 | `callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)` | may | 19 |
| subobject / delta +24 bytes | address calculation | O38 | unspecified | O34 | unspecified | 10 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 24 |
| subobject / delta +24 bytes | address calculation | O38 | unspecified | O34 | unspecified | 11 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 24 |
| subobject / delta +24 bytes | address calculation | O38 | unspecified | O34 | unspecified | 12 | `(callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | may | 24 |
| subobject / delta +16 bytes | address calculation | O38 | unspecified | O37 | unspecified | 14 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 27 |
| subobject / delta +16 bytes | address calculation | O38 | unspecified | O37 | unspecified | 15 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 27 |
| subobject / delta +16 bytes | address calculation | O38 | unspecified | O37 | unspecified | 16 | `(callsite(psm-function-sha256-v1-3792079b3c7d5fc9226c28d728da5e1878969661f9f931e6e9b16953d443442a,op=11) && (value:v2[unique:slot1:4] == const:1:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | may | 27 |
| type assignability | unspecified | O36 | unspecified | O15 | unspecified | 17 | `(true && value:v2[unique:slot1:4] == const:1:4)` | may | - |

## Independent machine oracle

### MUST

- The writer's type==1 STORE constrains the reader's LOAD after two exact receiver-binding hops.
- The relation support includes both call operations and the leaf memory access.

### MAY

- The emitted relation is MAY type assignability under the writer context, not SameType or ExactBits.

### MUST NOT

- The field-slot constraint loses the guard or omits either callsite from its proof provenance.

## Unresolved frontiers

No unresolved frontiers were returned.

## Guarded field-slot constraint across two call boundaries

The writer's `type == 1` route stores an f32 value at `p+0x10`, then calls an unguarded relay. The relay forwards the same receiver to the reader, whose static LOAD supplies the destination type use. The MAY constraint retains the writer's guard and both exact callsite bindings.

```mermaid
flowchart LR
  guard["writer guard: type == 1"] --> store["STORE f32 at p+0x10"]
  store --> call_a["writer CALL relay(p)"]
  call_a --> call_b["relay CALL reader(p)"]
  call_b --> load["reader LOAD p+0x10"]
  store -.->|MAY assignability, caller context C17| load
```

Both call edges remain provenance. The relation does not assert `ExactBits` or `SameType`.