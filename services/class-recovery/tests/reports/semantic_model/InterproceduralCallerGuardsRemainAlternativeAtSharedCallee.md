# InterproceduralCallerGuardsRemainAlternativeAtSharedCallee

Two functions call one shared callee with the same object argument under distinct type-field guards. The caller guards must remain separate route contexts attached to the callee's shared +0x10 field view.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `distinct-caller-guards-shared-callee-v1` |
| Global DFG target epoch | 5 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 3 / 17 / 25 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 0 |
| Relations / fields / type uses / frontiers | 42 / 5 / 41 / 0 |
| Source instructions / exact encodings / observed bytes | 17 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `guarded_pedestrian_caller` | 0 / 7 | 0 B | partial | `unavailable` | 0 |
| `guarded_vehicle_caller` | 0 / 7 | 0 B | partial | `unavailable` | 0 |
| `shared_guard_projection_callee` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `guarded_pedestrian_caller` at `ram:0x9d9000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `guarded_vehicle_caller` at `ram:0x9d8000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `shared_guard_projection_callee` at `ram:0x9d7000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function shared_guard_projection_callee

Entry: `ram:0x9d7000`; graph revision: 1; operations: 3; values: 5.

### Independent source-model oracle

```c
unsigned int shared_guard_projection_callee(Record *p) { return p->payload; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9d7000 | 0 | INT_ADD | unique:0x9d7100:8 | register:0x8:8, const:0x10:8 |
| ram:0x9d7001 | 0 | LOAD | unique:0x9d7108:4 | const:0x1:8, unique:0x9d7100:8 |
| ram:0x9d7002 | 0 | RETURN | - | unique:0x9d7108:4 |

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

## Function guarded_vehicle_caller

Entry: `ram:0x9d8000`; graph revision: 2; operations: 7; values: 10.

### Independent source-model oracle

```c
void guarded_vehicle_caller(Record *p) {
    if (p->type == 1) (void)shared_guard_projection_callee(p);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9d8000 | 0 | INT_ADD | unique:0x9d8100:8 | register:0x8:8, const:0x8:8 |
| ram:0x9d8001 | 0 | LOAD | unique:0x9d8108:4 | const:0x1:8, unique:0x9d8100:8 |
| ram:0x9d8002 | 0 | INT_EQUAL | unique:0x9d8110:1 | unique:0x9d8108:4, const:0x1:4 |
| ram:0x9d8003 | 0 | CBRANCH | - | const:0x9d8005:8, unique:0x9d8110:1 |
| ram:0x9d8004 | 0 | RETURN | - | const:0x0:8 |
| ram:0x9d8005 | 0 | CALL | - | const:0x9d7000:8 |
| ram:0x9d8006 | 0 | RETURN | - | const:0x0:8 |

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
| 2 | 1 | 3 | `value:v2[unique:10322184:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:10322184:4] != const:1:4` | no |
| 4 | 3 | 4 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |

## Function guarded_pedestrian_caller

Entry: `ram:0x9d9000`; graph revision: 3; operations: 7; values: 10.

### Independent source-model oracle

```c
void guarded_pedestrian_caller(Record *p) {
    if (p->type == 2) (void)shared_guard_projection_callee(p);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9d9000 | 0 | INT_ADD | unique:0x9d9100:8 | register:0x8:8, const:0x8:8 |
| ram:0x9d9001 | 0 | LOAD | unique:0x9d9108:4 | const:0x1:8, unique:0x9d9100:8 |
| ram:0x9d9002 | 0 | INT_EQUAL | unique:0x9d9110:1 | unique:0x9d9108:4, const:0x2:4 |
| ram:0x9d9003 | 0 | CBRANCH | - | const:0x9d9005:8, unique:0x9d9110:1 |
| ram:0x9d9004 | 0 | RETURN | - | const:0x0:8 |
| ram:0x9d9005 | 0 | CALL | - | const:0x9d7000:8 |
| ram:0x9d9006 | 0 | RETURN | - | const:0x0:8 |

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
| 2 | 1 | 3 | `value:v2[unique:10326280:4] == const:2:4` | no |
| 3 | 1 | 2 | `value:v2[unique:10326280:4] != const:2:4` | no |
| 4 | 3 | 4 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 8 | no |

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
| G0 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `value:v2[unique:10326280:4] == const:2:4` | may | prior row #2 / original machine field #2 / source guard context C2 `true` via call O6 / actual O4 / delta 0 |
| G1 | 8 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `value:v2[unique:10322184:4] == const:1:4` | may | prior row #2 / original machine field #2 / source guard context C2 `true` via call O6 / actual O4 / delta 0 |
| G2 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G1 | 2 | yes | +0x8/4B / R / integer<br>+0x10/4B / R | F0, F1, F3, F4 |
| S1 | G2 | 1 | yes | +0x10/4B / R | F2 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O10 (guarded_pedestrian_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (guarded_pedestrian_caller / op2)` |
| `O10 (guarded_pedestrian_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (guarded_pedestrian_caller / op2)` |
| `O7 (guarded_pedestrian_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (guarded_pedestrian_caller / op2)` |
| `O7 (guarded_pedestrian_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (guarded_pedestrian_caller / op2)` |
| `O27 (guarded_vehicle_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O18 (guarded_vehicle_caller / op2)` |
| `O27 (guarded_vehicle_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O18 (guarded_vehicle_caller / op2)` |
| `O24 (guarded_vehicle_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O18 (guarded_vehicle_caller / op2)` |
| `O24 (guarded_vehicle_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O18 (guarded_vehicle_caller / op2)` |
| `O39 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O35 (shared_guard_projection_callee / op2)` |
| `O39 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O35 (shared_guard_projection_callee / op2)` |
| `O37 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O35 (shared_guard_projection_callee / op2)` |
| `O37 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O35 (shared_guard_projection_callee / op2)` |
| `O9 (guarded_pedestrian_caller / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O2 (guarded_pedestrian_caller / op3)` |
| `O8 (guarded_pedestrian_caller / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O2 (guarded_pedestrian_caller / op3)` |
| `O9 (guarded_pedestrian_caller / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O3 (guarded_pedestrian_caller / op4)` |
| `O26 (guarded_vehicle_caller / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O19 (guarded_vehicle_caller / op3)` |
| `O25 (guarded_vehicle_caller / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O19 (guarded_vehicle_caller / op3)` |
| `O26 (guarded_vehicle_caller / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O20 (guarded_vehicle_caller / op4)` |
| `O7 (guarded_pedestrian_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (guarded_pedestrian_caller / op2)` |
| `O16 (guarded_pedestrian_caller / V10)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O5 (guarded_pedestrian_caller / op6)` |
| `O24 (guarded_vehicle_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O18 (guarded_vehicle_caller / op2)` |
| `O33 (guarded_vehicle_caller / V10)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O22 (guarded_vehicle_caller / op6)` |
| `O37 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O35 (shared_guard_projection_callee / op2)` |
| `O39 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-57d52484f974701de5f3e72f880dc956d7288be446e916bf39c9aa306c3c7311,op=6) && (value:v2[unique:slot1:4] == const:2:4)` | `O5 (guarded_pedestrian_caller / op6)` |
| `O39 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-b9c2a202e083963a5bd2bf40e26f7370fd4380dad98a93d638e3906069fed0ea,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O22 (guarded_vehicle_caller / op6)` |
| `O10 (guarded_pedestrian_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-57d52484f974701de5f3e72f880dc956d7288be446e916bf39c9aa306c3c7311,op=6) && (value:v2[unique:slot1:4] == const:2:4)` | `O5 (guarded_pedestrian_caller / op6)` |
| `O27 (guarded_vehicle_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-b9c2a202e083963a5bd2bf40e26f7370fd4380dad98a93d638e3906069fed0ea,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O22 (guarded_vehicle_caller / op6)` |
| `O10 (guarded_pedestrian_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (guarded_pedestrian_caller / op2)` |
| `O27 (guarded_vehicle_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O18 (guarded_vehicle_caller / op2)` |
| `O39 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O35 (shared_guard_projection_callee / op2)` |
| `O37 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `true` | `O35 (shared_guard_projection_callee / op2)` |
| `O10 (guarded_pedestrian_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-57d52484f974701de5f3e72f880dc956d7288be446e916bf39c9aa306c3c7311,op=6) && (value:v2[unique:slot1:4] == const:2:4)` | `O5 (guarded_pedestrian_caller / op6)` |
| `O27 (guarded_vehicle_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-b9c2a202e083963a5bd2bf40e26f7370fd4380dad98a93d638e3906069fed0ea,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O22 (guarded_vehicle_caller / op6)` |
| `O7 (guarded_pedestrian_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-57d52484f974701de5f3e72f880dc956d7288be446e916bf39c9aa306c3c7311,op=6) && (value:v2[unique:slot1:4] == const:2:4)` | `O0 (guarded_pedestrian_caller / op1)` |
| `O24 (guarded_vehicle_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-b9c2a202e083963a5bd2bf40e26f7370fd4380dad98a93d638e3906069fed0ea,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O17 (guarded_vehicle_caller / op1)` |
| `O37 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-57d52484f974701de5f3e72f880dc956d7288be446e916bf39c9aa306c3c7311,op=6) && (value:v2[unique:slot1:4] == const:2:4)` | `O34 (shared_guard_projection_callee / op1)` |
| `O37 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-b9c2a202e083963a5bd2bf40e26f7370fd4380dad98a93d638e3906069fed0ea,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O34 (shared_guard_projection_callee / op1)` |
| `O39 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-57d52484f974701de5f3e72f880dc956d7288be446e916bf39c9aa306c3c7311,op=6) && (value:v2[unique:slot1:4] == const:2:4)` | `O34 (shared_guard_projection_callee / op1)` |
| `O39 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-b9c2a202e083963a5bd2bf40e26f7370fd4380dad98a93d638e3906069fed0ea,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O34 (shared_guard_projection_callee / op1)` |
| `O39 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-57d52484f974701de5f3e72f880dc956d7288be446e916bf39c9aa306c3c7311,op=6) && (value:v2[unique:slot1:4] == const:2:4)` | `O34 (shared_guard_projection_callee / op1)` |
| `O39 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-b9c2a202e083963a5bd2bf40e26f7370fd4380dad98a93d638e3906069fed0ea,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | `O34 (shared_guard_projection_callee / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #2 / local observation / shared_guard_projection_callee / G2 +0x10 / 4 bytes / operation shared_guard_projection_callee O2 / constant address / original guard C2 `true` | field #3 / guarded_pedestrian_caller / G0 +0x10 / 4 bytes (delta +0x0, may; constant address; context C8: value:v2[unique:10326280:4] == const:2:4) | guarded_pedestrian_caller O4 -> shared_guard_projection_callee O3 | C3 / guarded_pedestrian_caller / `callsite(psm-function-sha256-v1-57d52484f974701de5f3e72f880dc956d7288be446e916bf39c9aa306c3c7311,op=6) && (value:v2[unique:slot1:4] == const:2:4)` |
| field #2 / local observation / shared_guard_projection_callee / G2 +0x10 / 4 bytes / operation shared_guard_projection_callee O2 / constant address / original guard C2 `true` | field #4 / guarded_vehicle_caller / G1 +0x10 / 4 bytes (delta +0x0, may; constant address; context C9: value:v2[unique:10322184:4] == const:1:4) | guarded_vehicle_caller O4 -> shared_guard_projection_callee O3 | C4 / guarded_vehicle_caller / `callsite(psm-function-sha256-v1-b9c2a202e083963a5bd2bf40e26f7370fd4380dad98a93d638e3906069fed0ea,op=6) && (value:v2[unique:slot1:4] == const:1:4)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F0 | O8 | B1 | e2 | `==` | O8 (32) | O13 (32) | O2 | may |
| C4 | 0 | yes | F1 | O25 | B1 | e2 | `==` | O25 (32) | O30 (32) | O19 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C8 | C2 | shared_guard_projection_callee / F2 | `true` |
| C8 | C3 | guarded_pedestrian_caller / F0 | `callsite(psm-function-sha256-v1-57d52484f974701de5f3e72f880dc956d7288be446e916bf39c9aa306c3c7311,op=6) && (value:v2[unique:slot1:4] == const:2:4)` |
| C9 | C2 | shared_guard_projection_callee / F2 | `true` |
| C9 | C4 | guarded_vehicle_caller / F1 | `callsite(psm-function-sha256-v1-b9c2a202e083963a5bd2bf40e26f7370fd4380dad98a93d638e3906069fed0ea,op=6) && (value:v2[unique:slot1:4] == const:1:4)` |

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
  O24["F1 / V1"]
  O25["F1 / V2"]
  O26["F1 / V3"]
  O27["F1 / V4"]
  O28["F1 / V5"]
  O29["F1 / V6"]
  O30["F1 / V7"]
  O37["F2 / V1"]
  O38["F2 / V2"]
  O39["F2 / V3"]
  O40["F2 / V4"]
  O41["F2 / V5"]
  O10 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O7
  O27 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O18| O24
  O39 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O35| O37
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O7
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O7
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O8
  O7 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O8
  O8 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O9
  O13 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O9
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O17| O24
  O28 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O17| O24
  O29 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O18| O25
  O24 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O18| O25
  O25 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O19| O26
  O30 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O19| O26
  O39 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O34| O37
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O34| O37
  O41 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O35| O38
  O37 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O35| O38
  O10 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O5| O39
  O10 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O5| O39
  O27 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O22| O39
  O27 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O22| O39
  O10 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O5| O39
  O27 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O22| O39
  O10 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O7
  O27 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O18| O24
  O39 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O35| O37
  O10 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O7
  O10 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O7
  O27 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O17| O24
  O27 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O17| O24
  O39 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O34| O37
  O39 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O34| O37
  O39 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O34| O37
  O10 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O7
  O10 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O7
  O27 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O17| O24
  O27 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O17| O24
  O39 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O34| O37
  O39 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O34| O37
  O39 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O34| O37
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O27 | unspecified | O24 | unspecified | 1 | `true` | must | 18 |
| address expression / delta +16 bytes | address calculation | O39 | unspecified | O37 | unspecified | 2 | `true` | must | 35 |
| computed dependency | address calculation | O10 | unspecified | O7 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O11 | unspecified | O7 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O12 | unspecified | O8 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O7 | unspecified | O8 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O8 | unspecified | O9 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O13 | unspecified | O9 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O27 | unspecified | O24 | unspecified | - | `true` | may | 17 |
| computed dependency | address calculation | O28 | unspecified | O24 | unspecified | - | `true` | may | 17 |
| computed dependency | memory load | O29 | unspecified | O25 | unspecified | - | `true` | may | 18 |
| computed dependency | memory load | O24 | unspecified | O25 | unspecified | - | `true` | may | 18 |
| computed dependency | computed | O25 | unspecified | O26 | unspecified | - | `true` | may | 19 |
| computed dependency | computed | O30 | unspecified | O26 | unspecified | - | `true` | may | 19 |
| computed dependency | address calculation | O39 | unspecified | O37 | unspecified | - | `true` | may | 34 |
| computed dependency | address calculation | O40 | unspecified | O37 | unspecified | - | `true` | may | 34 |
| computed dependency | memory load | O41 | unspecified | O38 | unspecified | - | `true` | may | 35 |
| computed dependency | memory load | O37 | unspecified | O38 | unspecified | - | `true` | may | 35 |
| call argument | call argument transfer | O10 | [0,64) | O39 | [0,64) | 3 | `value:v2[unique:slot1:4] == const:2:4` | may | 5 |
| exact bits | call argument transfer | O10 | [0,64) | O39 | [0,64) | 3 | `value:v2[unique:slot1:4] == const:2:4` | may | 5 |
| call argument | call argument transfer | O27 | [0,64) | O39 | [0,64) | 4 | `value:v2[unique:slot1:4] == const:1:4` | may | 22 |
| exact bits | call argument transfer | O27 | [0,64) | O39 | [0,64) | 4 | `value:v2[unique:slot1:4] == const:1:4` | may | 22 |
| same object | call argument transfer | O10 | [0,64) | O39 | [0,64) | 3 | `value:v2[unique:slot1:4] == const:2:4` | may | 5 |
| same object | call argument transfer | O27 | [0,64) | O39 | [0,64) | 4 | `value:v2[unique:slot1:4] == const:1:4` | may | 22 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O27 | unspecified | O24 | unspecified | 1 | `true` | must | 18 |
| subobject / delta +16 bytes | address calculation | O39 | unspecified | O37 | unspecified | 2 | `true` | must | 35 |
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 3 | `callsite(psm-function-sha256-v1-57d52484f974701de5f3e72f880dc956d7288be446e916bf39c9aa306c3c7311,op=6) && (value:v2[unique:slot1:4] == const:2:4)` | may | 0 |
| address expression / delta +8 bytes | address calculation | O27 | unspecified | O24 | unspecified | 1 | `true` | must | 17 |
| address expression / delta +8 bytes | address calculation | O27 | unspecified | O24 | unspecified | 4 | `callsite(psm-function-sha256-v1-b9c2a202e083963a5bd2bf40e26f7370fd4380dad98a93d638e3906069fed0ea,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | may | 17 |
| address expression / delta +16 bytes | address calculation | O39 | unspecified | O37 | unspecified | 2 | `true` | must | 34 |
| address expression / delta +16 bytes | address calculation | O39 | unspecified | O37 | unspecified | 3 | `callsite(psm-function-sha256-v1-57d52484f974701de5f3e72f880dc956d7288be446e916bf39c9aa306c3c7311,op=6) && (value:v2[unique:slot1:4] == const:2:4)` | may | 34 |
| address expression / delta +16 bytes | address calculation | O39 | unspecified | O37 | unspecified | 4 | `callsite(psm-function-sha256-v1-b9c2a202e083963a5bd2bf40e26f7370fd4380dad98a93d638e3906069fed0ea,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | may | 34 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O10 | unspecified | O7 | unspecified | 3 | `callsite(psm-function-sha256-v1-57d52484f974701de5f3e72f880dc956d7288be446e916bf39c9aa306c3c7311,op=6) && (value:v2[unique:slot1:4] == const:2:4)` | may | 0 |
| subobject / delta +8 bytes | address calculation | O27 | unspecified | O24 | unspecified | 1 | `true` | must | 17 |
| subobject / delta +8 bytes | address calculation | O27 | unspecified | O24 | unspecified | 4 | `callsite(psm-function-sha256-v1-b9c2a202e083963a5bd2bf40e26f7370fd4380dad98a93d638e3906069fed0ea,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | may | 17 |
| subobject / delta +16 bytes | address calculation | O39 | unspecified | O37 | unspecified | 2 | `true` | must | 34 |
| subobject / delta +16 bytes | address calculation | O39 | unspecified | O37 | unspecified | 3 | `callsite(psm-function-sha256-v1-57d52484f974701de5f3e72f880dc956d7288be446e916bf39c9aa306c3c7311,op=6) && (value:v2[unique:slot1:4] == const:2:4)` | may | 34 |
| subobject / delta +16 bytes | address calculation | O39 | unspecified | O37 | unspecified | 4 | `callsite(psm-function-sha256-v1-b9c2a202e083963a5bd2bf40e26f7370fd4380dad98a93d638e3906069fed0ea,op=6) && (value:v2[unique:slot1:4] == const:1:4)` | may | 34 |

## Independent machine oracle

### MUST

- The vehicle and pedestrian callers reach the same static callee field through separate exact call routes.
- Each route's typed guard predicate points to the caller's +0x08 field and the exact object argument root.
- The shared callee field remains locally unconditional; caller predicates retain their original scopes.

### MAY

- The two caller objects remain separate object groups despite entering one shared callee body.

### MUST NOT

- Do not conjoin `p->type == 1` with `p->type == 2` or assign either caller predicate to X's local CFG.

## Unresolved frontiers

No unresolved frontiers were returned.

## Caller guard alternatives at the shared callee

`find_node_views` returns separate exact routes from the two caller objects into X's RCX formal. Each edge carries a typed caller-local predicate and the exact call-argument binding. X has one static, locally unconditional `+0x10` field observation; its source row and function scope are not rewritten by either caller guard.

```mermaid
flowchart LR
  vehicle["Y: p.type equals 1"] -->|call context C4| formal["X: RCX object parameter"]
  pedestrian["Z: p.type equals 2"] -->|call context C3| formal
  formal --> field["X: one LOAD at +0x10"]
```

| Caller | Typed guard kept in caller scope | Exact binding into X | Shared field view |
|---|---|---|---|
| `guarded_pedestrian_caller` | `p->type == 2` in caller context `C3` | argument relation `R19` maps the exact object root into X | one shared X `+0x10` field observation |
| `guarded_vehicle_caller` | `p->type == 1` in caller context `C4` | argument relation `R21` maps the exact object root into X | one shared X `+0x10` field observation |
