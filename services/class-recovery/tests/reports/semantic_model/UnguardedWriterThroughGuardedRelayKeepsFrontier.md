# UnguardedWriterThroughGuardedRelayKeepsFrontier

A guarded field reader is reached through an intermediate relay, but the outer caller is unconditional. The intermediate discriminator guard must not be discarded to create an unconditional field-slot type constraint.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `unguarded-writer-guarded-relay-v1` |
| Global DFG target epoch | 5 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 3 / 16 / 24 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 4 / 1 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 0 |
| Relations / fields / type uses / frontiers | 48 / 7 / 47 / 1 |
| Source instructions / exact encodings / observed bytes | 16 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `unguarded_writer_through_guarded_relay` | 0 / 6 | 0 B | partial | `unavailable` | 0 |
| `shared_guard_projection_callee` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `guarded_field_slot_relay_to_reader` | 0 / 7 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `unguarded_writer_through_guarded_relay` at `ram:0x9f5000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `shared_guard_projection_callee` at `ram:0x9f3000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `guarded_field_slot_relay_to_reader` at `ram:0x9f4000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function shared_guard_projection_callee

Entry: `ram:0x9f3000`; graph revision: 1; operations: 3; values: 5.

### Independent source-model oracle

```c
unsigned int field_reader(Record *p) {
    return p->field_0x10;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9f3000 | 0 | INT_ADD | unique:0x9f3100:8 | register:0x8:8, const:0x10:8 |
| ram:0x9f3001 | 0 | LOAD | unique:0x9f3108:4 | const:0x1:8, unique:0x9f3100:8 |
| ram:0x9f3002 | 0 | RETURN | - | unique:0x9f3108:4 |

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

## Function guarded_field_slot_relay_to_reader

Entry: `ram:0x9f4000`; graph revision: 2; operations: 7; values: 10.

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
| ram:0x9f4000 | 0 | INT_ADD | unique:0x9f4100:8 | register:0x8:8, const:0x8:8 |
| ram:0x9f4001 | 0 | LOAD | unique:0x9f4108:4 | const:0x1:8, unique:0x9f4100:8 |
| ram:0x9f4002 | 0 | INT_EQUAL | unique:0x9f4110:1 | unique:0x9f4108:4, const:0x1:4 |
| ram:0x9f4003 | 0 | CBRANCH | - | const:0x9f4005:8, unique:0x9f4110:1 |
| ram:0x9f4004 | 0 | RETURN | - | const:0x0:8 |
| ram:0x9f4005 | 0 | CALL | - | const:0x9f3000:8 |
| ram:0x9f4006 | 0 | RETURN | - | const:0x0:8 |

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
| 2 | 1 | 3 | `value:v2[unique:10436872:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:10436872:4] != const:1:4` | no |
| 4 | 3 | 4 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |

## Function unguarded_writer_through_guarded_relay

Entry: `ram:0x9f5000`; graph revision: 3; operations: 6; values: 9.

### Independent source-model oracle

```c
void unguarded_writer(Record *p) {
    p->field_0x10 = p->source_0x18;
    guarded_relay(p);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9f5000 | 0 | INT_ADD | unique:0x9f5100:8 | register:0x8:8, const:0x18:8 |
| ram:0x9f5001 | 0 | LOAD | unique:0x9f5108:4 | const:0x1:8, unique:0x9f5100:8 |
| ram:0x9f5002 | 0 | INT_ADD | unique:0x9f5110:8 | register:0x8:8, const:0x10:8 |
| ram:0x9f5003 | 0 | STORE | - | const:0x1:8, unique:0x9f5110:8, unique:0x9f5108:4 |
| ram:0x9f5004 | 0 | CALL | - | const:0x9f4000:8 |
| ram:0x9f5005 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 24 | no |
| 2 | 4 | 4 bytes | write | 16 | no |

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
| G0 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | may | prior row #3 / original machine field #3 / source guard context C2 `true` via call O5 / actual O4 / delta 0 |
| G0 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `value:v2[unique:10436872:4] == const:1:4` | may | prior row #4 / original machine field #2 / source guard context C1 `true` via call O5 / actual O4 / delta 0 |
| G0 | 16 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G0 | 24 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G2 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `value:v2[unique:10436872:4] == const:1:4` | may | prior row #2 / original machine field #2 / source guard context C1 `true` via call O6 / actual O4 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 3 | yes | +0x8/4B / R / integer<br>+0x10/4B / RW<br>+0x18/4B / R | F0, F1, F5, F6 |
| S1 | G1 | 1 | yes | +0x10/4B / R | F2 |
| S2 | G2 | 2 | yes | +0x8/4B / R / integer<br>+0x10/4B / R | F3, F4 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O9 (unguarded_writer_through_guarded_relay / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (unguarded_writer_through_guarded_relay / op2)` |
| `O9 (unguarded_writer_through_guarded_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (unguarded_writer_through_guarded_relay / op2)` |
| `O6 (unguarded_writer_through_guarded_relay / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (unguarded_writer_through_guarded_relay / op2)` |
| `O6 (unguarded_writer_through_guarded_relay / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (unguarded_writer_through_guarded_relay / op2)` |
| `O9 (unguarded_writer_through_guarded_relay / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (unguarded_writer_through_guarded_relay / op4)` |
| `O9 (unguarded_writer_through_guarded_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (unguarded_writer_through_guarded_relay / op4)` |
| `O8 (unguarded_writer_through_guarded_relay / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (unguarded_writer_through_guarded_relay / op4)` |
| `O8 (unguarded_writer_through_guarded_relay / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (unguarded_writer_through_guarded_relay / op4)` |
| `O20 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O16 (shared_guard_projection_callee / op2)` |
| `O20 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O16 (shared_guard_projection_callee / op2)` |
| `O18 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O16 (shared_guard_projection_callee / op2)` |
| `O18 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O16 (shared_guard_projection_callee / op2)` |
| `O33 (guarded_field_slot_relay_to_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O24 (guarded_field_slot_relay_to_reader / op2)` |
| `O33 (guarded_field_slot_relay_to_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O24 (guarded_field_slot_relay_to_reader / op2)` |
| `O30 (guarded_field_slot_relay_to_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O24 (guarded_field_slot_relay_to_reader / op2)` |
| `O30 (guarded_field_slot_relay_to_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O24 (guarded_field_slot_relay_to_reader / op2)` |
| `O32 (guarded_field_slot_relay_to_reader / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O25 (guarded_field_slot_relay_to_reader / op3)` |
| `O31 (guarded_field_slot_relay_to_reader / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O25 (guarded_field_slot_relay_to_reader / op3)` |
| `O32 (guarded_field_slot_relay_to_reader / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O26 (guarded_field_slot_relay_to_reader / op4)` |
| `O6 (unguarded_writer_through_guarded_relay / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (unguarded_writer_through_guarded_relay / op2)` |
| `O8 (unguarded_writer_through_guarded_relay / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O3 (unguarded_writer_through_guarded_relay / op4)` |
| `O13 (unguarded_writer_through_guarded_relay / V8)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O4 (unguarded_writer_through_guarded_relay / op5)` |
| `O18 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O16 (shared_guard_projection_callee / op2)` |
| `O30 (guarded_field_slot_relay_to_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O24 (guarded_field_slot_relay_to_reader / op2)` |
| `O39 (guarded_field_slot_relay_to_reader / V10)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O28 (guarded_field_slot_relay_to_reader / op6)` |
| `O33 (guarded_field_slot_relay_to_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-c4276c3cf65f9b3f065d8b97f7beef9ab5752350b9439b8f4354fdf4a80a7125,op=5) && (true)` | `O4 (unguarded_writer_through_guarded_relay / op5)` |
| `O33 (guarded_field_slot_relay_to_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-f5291ecf24b02dee47ae3a9946def0404fe54e0649628a4d0f9b8035726961de,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O28 (guarded_field_slot_relay_to_reader / op6)` |
| `O20 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-f5291ecf24b02dee47ae3a9946def0404fe54e0649628a4d0f9b8035726961de,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O28 (guarded_field_slot_relay_to_reader / op6)` |
| `O9 (unguarded_writer_through_guarded_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-c4276c3cf65f9b3f065d8b97f7beef9ab5752350b9439b8f4354fdf4a80a7125,op=5) && (true)` | `O4 (unguarded_writer_through_guarded_relay / op5)` |
| `O9 (unguarded_writer_through_guarded_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (unguarded_writer_through_guarded_relay / op2)` |
| `O9 (unguarded_writer_through_guarded_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O3 (unguarded_writer_through_guarded_relay / op4)` |
| `O20 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O16 (shared_guard_projection_callee / op2)` |
| `O33 (guarded_field_slot_relay_to_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O24 (guarded_field_slot_relay_to_reader / op2)` |
| `O30 (guarded_field_slot_relay_to_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `true` | `O24 (guarded_field_slot_relay_to_reader / op2)` |
| `O18 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O16 (shared_guard_projection_callee / op2)` |
| `O33 (guarded_field_slot_relay_to_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-f5291ecf24b02dee47ae3a9946def0404fe54e0649628a4d0f9b8035726961de,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O28 (guarded_field_slot_relay_to_reader / op6)` |
| `O9 (unguarded_writer_through_guarded_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-c4276c3cf65f9b3f065d8b97f7beef9ab5752350b9439b8f4354fdf4a80a7125,op=5) && (true)` | `O4 (unguarded_writer_through_guarded_relay / op5)` |
| `O6 (unguarded_writer_through_guarded_relay / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-c4276c3cf65f9b3f065d8b97f7beef9ab5752350b9439b8f4354fdf4a80a7125,op=5) && (true)` | `O0 (unguarded_writer_through_guarded_relay / op1)` |
| `O8 (unguarded_writer_through_guarded_relay / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-c4276c3cf65f9b3f065d8b97f7beef9ab5752350b9439b8f4354fdf4a80a7125,op=5) && (true)` | `O2 (unguarded_writer_through_guarded_relay / op3)` |
| `O18 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-f5291ecf24b02dee47ae3a9946def0404fe54e0649628a4d0f9b8035726961de,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O15 (shared_guard_projection_callee / op1)` |
| `O20 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-f5291ecf24b02dee47ae3a9946def0404fe54e0649628a4d0f9b8035726961de,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O15 (shared_guard_projection_callee / op1)` |
| `O30 (guarded_field_slot_relay_to_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-c4276c3cf65f9b3f065d8b97f7beef9ab5752350b9439b8f4354fdf4a80a7125,op=5) && (true)` | `O23 (guarded_field_slot_relay_to_reader / op1)` |
| `O30 (guarded_field_slot_relay_to_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-f5291ecf24b02dee47ae3a9946def0404fe54e0649628a4d0f9b8035726961de,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O23 (guarded_field_slot_relay_to_reader / op1)` |
| `O33 (guarded_field_slot_relay_to_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-c4276c3cf65f9b3f065d8b97f7beef9ab5752350b9439b8f4354fdf4a80a7125,op=5) && (true)` | `O23 (guarded_field_slot_relay_to_reader / op1)` |
| `O9 (unguarded_writer_through_guarded_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-c4276c3cf65f9b3f065d8b97f7beef9ab5752350b9439b8f4354fdf4a80a7125,op=5) && (true)` | `O2 (unguarded_writer_through_guarded_relay / op3)` |
| `O20 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-f5291ecf24b02dee47ae3a9946def0404fe54e0649628a4d0f9b8035726961de,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O15 (shared_guard_projection_callee / op1)` |
| `O33 (guarded_field_slot_relay_to_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-c4276c3cf65f9b3f065d8b97f7beef9ab5752350b9439b8f4354fdf4a80a7125,op=5) && (true)` | `O23 (guarded_field_slot_relay_to_reader / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #2 / local observation / shared_guard_projection_callee / G1 +0x10 / 4 bytes / operation shared_guard_projection_callee O2 / constant address / original guard C1 `true` | field #4 / guarded_field_slot_relay_to_reader / G2 +0x10 / 4 bytes (delta +0x0, may; constant address; context C9: value:v2[unique:10436872:4] == const:1:4) | guarded_field_slot_relay_to_reader O4 -> shared_guard_projection_callee O3 | C4 / guarded_field_slot_relay_to_reader / `callsite(psm-function-sha256-v1-f5291ecf24b02dee47ae3a9946def0404fe54e0649628a4d0f9b8035726961de,op=6) && (value:v2[unique:slot1:4] == const:1:4)` |
| field #3 / local observation / guarded_field_slot_relay_to_reader / G2 +0x8 / 4 bytes / operation guarded_field_slot_relay_to_reader O2 / constant address / original guard C2 `true` | field #5 / unguarded_writer_through_guarded_relay / G0 +0x8 / 4 bytes (delta +0x0, may; constant address; context C10: true) | unguarded_writer_through_guarded_relay O4 -> guarded_field_slot_relay_to_reader O4 | C3 / unguarded_writer_through_guarded_relay / `callsite(psm-function-sha256-v1-c4276c3cf65f9b3f065d8b97f7beef9ab5752350b9439b8f4354fdf4a80a7125,op=5) && (true)` |
| field #4 / immediate parent #2 / guarded_field_slot_relay_to_reader / G2 +0x10 / 4 bytes / operation shared_guard_projection_callee O2 / constant address / original guard C1 `true` | field #6 / unguarded_writer_through_guarded_relay / G0 +0x10 / 4 bytes (delta +0x0, may; constant address; context C11: value:v2[unique:10436872:4] == const:1:4) | unguarded_writer_through_guarded_relay O4 -> guarded_field_slot_relay_to_reader O4 | C3 / unguarded_writer_through_guarded_relay / `callsite(psm-function-sha256-v1-c4276c3cf65f9b3f065d8b97f7beef9ab5752350b9439b8f4354fdf4a80a7125,op=5) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F0 | O33 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F2 | O31 | B1 | e2 | `==` | O31 (32) | O36 (32) | O25 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C9 | C1 | shared_guard_projection_callee / F1 | `true` |
| C9 | C4 | guarded_field_slot_relay_to_reader / F2 | `callsite(psm-function-sha256-v1-f5291ecf24b02dee47ae3a9946def0404fe54e0649628a4d0f9b8035726961de,op=6) && (value:v2[unique:slot1:4] == const:1:4)` |
| C10 | C2 | guarded_field_slot_relay_to_reader / F2 | `true` |
| C10 | C3 | unguarded_writer_through_guarded_relay / F0 | `callsite(psm-function-sha256-v1-c4276c3cf65f9b3f065d8b97f7beef9ab5752350b9439b8f4354fdf4a80a7125,op=5) && (true)` |
| C11 | C3 | unguarded_writer_through_guarded_relay / F0 | `callsite(psm-function-sha256-v1-c4276c3cf65f9b3f065d8b97f7beef9ab5752350b9439b8f4354fdf4a80a7125,op=5) && (true)` |
| C11 | C9 | function-neutral | `projected F2 AND(context#4, context#1)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O6["F0 / V1"]
  O7["F0 / V2"]
  O8["F0 / V3"]
  O9["F0 / V4"]
  O10["F0 / V5"]
  O11["F0 / V6"]
  O12["F0 / V7"]
  O18["F1 / V1"]
  O19["F1 / V2"]
  O20["F1 / V3"]
  O21["F1 / V4"]
  O22["F1 / V5"]
  O30["F2 / V1"]
  O31["F2 / V2"]
  O32["F2 / V3"]
  O33["F2 / V4"]
  O34["F2 / V5"]
  O35["F2 / V6"]
  O36["F2 / V7"]
  O9 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O6
  O9 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O8
  O20 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O16| O18
  O33 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O24| O30
  O9 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O6
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O6
  O11 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O7
  O6 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O7
  O9 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O8
  O12 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O8
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O18
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O18
  O22 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O16| O19
  O18 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O16| O19
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O30
  O34 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O30
  O35 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O24| O31
  O30 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O24| O31
  O31 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O25| O32
  O36 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O25| O32
  O9 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O33
  O9 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O33
  O33 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O28| O20
  O33 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O28| O20
  O9 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O33
  O33 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O28| O20
  O9 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O6
  O9 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O8
  O20 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O16| O18
  O33 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O24| O30
  O9 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O6
  O9 -.->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O6
  O9 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O8
  O9 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O2| O8
  O20 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O18
  O20 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O15| O18
  O33 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O30
  O33 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O23| O30
  O33 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O23| O30
  O9 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O6
  O9 -.->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O6
  O9 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O8
  O9 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O2| O8
  O20 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O18
  O20 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O15| O18
  O33 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O23| O30
  O33 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O23| O30
  O33 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O23| O30
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +24 bytes | address calculation | O9 | unspecified | O6 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O9 | unspecified | O8 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +16 bytes | address calculation | O20 | unspecified | O18 | unspecified | 1 | `true` | must | 16 |
| address expression / delta +8 bytes | address calculation | O33 | unspecified | O30 | unspecified | 2 | `true` | must | 24 |
| computed dependency | address calculation | O9 | unspecified | O6 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O10 | unspecified | O6 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O11 | unspecified | O7 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O6 | unspecified | O7 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O9 | unspecified | O8 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O12 | unspecified | O8 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O20 | unspecified | O18 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O21 | unspecified | O18 | unspecified | - | `true` | may | 15 |
| computed dependency | memory load | O22 | unspecified | O19 | unspecified | - | `true` | may | 16 |
| computed dependency | memory load | O18 | unspecified | O19 | unspecified | - | `true` | may | 16 |
| computed dependency | address calculation | O33 | unspecified | O30 | unspecified | - | `true` | may | 23 |
| computed dependency | address calculation | O34 | unspecified | O30 | unspecified | - | `true` | may | 23 |
| computed dependency | memory load | O35 | unspecified | O31 | unspecified | - | `true` | may | 24 |
| computed dependency | memory load | O30 | unspecified | O31 | unspecified | - | `true` | may | 24 |
| computed dependency | computed | O31 | unspecified | O32 | unspecified | - | `true` | may | 25 |
| computed dependency | computed | O36 | unspecified | O32 | unspecified | - | `true` | may | 25 |
| call argument | call argument transfer | O9 | [0,64) | O33 | [0,64) | 3 | `true` | may | 4 |
| exact bits | call argument transfer | O9 | [0,64) | O33 | [0,64) | 3 | `true` | may | 4 |
| call argument | call argument transfer | O33 | [0,64) | O20 | [0,64) | 4 | `value:v2[unique:slot1:4] == const:1:4` | may | 28 |
| exact bits | call argument transfer | O33 | [0,64) | O20 | [0,64) | 4 | `value:v2[unique:slot1:4] == const:1:4` | may | 28 |
| same object | call argument transfer | O9 | [0,64) | O33 | [0,64) | 3 | `true` | may | 4 |
| same object | call argument transfer | O33 | [0,64) | O20 | [0,64) | 4 | `value:v2[unique:slot1:4] == const:1:4` | may | 28 |
| subobject / delta +24 bytes | address calculation | O9 | unspecified | O6 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +16 bytes | address calculation | O9 | unspecified | O8 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +16 bytes | address calculation | O20 | unspecified | O18 | unspecified | 1 | `true` | must | 16 |
| subobject / delta +8 bytes | address calculation | O33 | unspecified | O30 | unspecified | 2 | `true` | must | 24 |
| address expression / delta +24 bytes | address calculation | O9 | unspecified | O6 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +24 bytes | address calculation | O9 | unspecified | O6 | unspecified | 3 | `callsite(psm-function-sha256-v1-c4276c3cf65f9b3f065d8b97f7beef9ab5752350b9439b8f4354fdf4a80a7125,op=5) && (true)` | may | 0 |
| address expression / delta +16 bytes | address calculation | O9 | unspecified | O8 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +16 bytes | address calculation | O9 | unspecified | O8 | unspecified | 3 | `callsite(psm-function-sha256-v1-c4276c3cf65f9b3f065d8b97f7beef9ab5752350b9439b8f4354fdf4a80a7125,op=5) && (true)` | may | 2 |
| address expression / delta +16 bytes | address calculation | O20 | unspecified | O18 | unspecified | 1 | `true` | must | 15 |
| address expression / delta +16 bytes | address calculation | O20 | unspecified | O18 | unspecified | 4 | `callsite(psm-function-sha256-v1-f5291ecf24b02dee47ae3a9946def0404fe54e0649628a4d0f9b8035726961de,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | may | 15 |
| address expression / delta +8 bytes | address calculation | O33 | unspecified | O30 | unspecified | 2 | `true` | must | 23 |
| address expression / delta +8 bytes | address calculation | O33 | unspecified | O30 | unspecified | 3 | `callsite(psm-function-sha256-v1-c4276c3cf65f9b3f065d8b97f7beef9ab5752350b9439b8f4354fdf4a80a7125,op=5) && (true)` | may | 23 |
| address expression / delta +8 bytes | address calculation | O33 | unspecified | O30 | unspecified | 4 | `callsite(psm-function-sha256-v1-f5291ecf24b02dee47ae3a9946def0404fe54e0649628a4d0f9b8035726961de,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | may | 23 |
| subobject / delta +24 bytes | address calculation | O9 | unspecified | O6 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +24 bytes | address calculation | O9 | unspecified | O6 | unspecified | 3 | `callsite(psm-function-sha256-v1-c4276c3cf65f9b3f065d8b97f7beef9ab5752350b9439b8f4354fdf4a80a7125,op=5) && (true)` | may | 0 |
| subobject / delta +16 bytes | address calculation | O9 | unspecified | O8 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +16 bytes | address calculation | O9 | unspecified | O8 | unspecified | 3 | `callsite(psm-function-sha256-v1-c4276c3cf65f9b3f065d8b97f7beef9ab5752350b9439b8f4354fdf4a80a7125,op=5) && (true)` | may | 2 |
| subobject / delta +16 bytes | address calculation | O20 | unspecified | O18 | unspecified | 1 | `true` | must | 15 |
| subobject / delta +16 bytes | address calculation | O20 | unspecified | O18 | unspecified | 4 | `callsite(psm-function-sha256-v1-f5291ecf24b02dee47ae3a9946def0404fe54e0649628a4d0f9b8035726961de,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | may | 15 |
| subobject / delta +8 bytes | address calculation | O33 | unspecified | O30 | unspecified | 2 | `true` | must | 23 |
| subobject / delta +8 bytes | address calculation | O33 | unspecified | O30 | unspecified | 3 | `callsite(psm-function-sha256-v1-c4276c3cf65f9b3f065d8b97f7beef9ab5752350b9439b8f4354fdf4a80a7125,op=5) && (true)` | may | 23 |
| subobject / delta +8 bytes | address calculation | O33 | unspecified | O30 | unspecified | 4 | `callsite(psm-function-sha256-v1-f5291ecf24b02dee47ae3a9946def0404fe54e0649628a4d0f9b8035726961de,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | may | 23 |

## Independent machine oracle

### MUST

- Both exact call boundaries and the projected field row remain represented.

### MAY

- The intermediate guard is visible as an explicit unsupported-composition frontier.

### MUST NOT

- No unconditional assignability or compatibility relation is emitted for the writer and projected read.

## Unresolved frontiers

- **guarded_interprocedural_field_slot_type_constraint_unsupported** at `shared_guard_projection_callee/V2` / G0: An exact projected field crosses a function-local guard that the complete typed caller context does not prove after rebasing exact field operands and full-width scalar ABI operands across every call hop. Scalar argument mappings must be unique for the exact callsite and invocation context. Field and call-boundary provenance remain available, but field-slot type compatibility is withheld. Guard normalization detail: caller context does not imply a required source guard.

## Guarded relay uncertainty must survive an unconditional outer call

The outer writer calls the relay without a local condition. The relay calls the field reader only when the object's tag equals one. The reader's field access therefore cannot be treated as an unconditional type-slot observation in the writer.

```mermaid
flowchart LR
  writer_store["unconditional STORE at +0x10"] --> writer_call["unconditional CALL relay"]
  writer_call --> relay_guard["relay guard: tag equals 1"]
  relay_guard --> relay_call["guarded CALL reader"]
  relay_call --> reader_load["reader LOAD at +0x10"]
  relay_guard -.->|retained uncertainty| frontier["No unconditional type relation"]
```

The projected read and exact call provenance remain in the model, while the type-slot relation is withheld.