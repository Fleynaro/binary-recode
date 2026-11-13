# IndexedCallerGuardsProjectToExactSharedElement

Two independent callers widen an index, add one without bit-vector wrap, guard that affine array element's discriminator, then pass that exact computed element pointer to one shared callee. The caller guards and dynamic indexes must remain scoped to their own exact invocation and project onto the callee field without being rewritten as local predicates.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `indexed-caller-guards-shared-callee-v1` |
| Global DFG target epoch | 5 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 3 / 25 / 37 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 0 |
| Relations / fields / type uses / frontiers | 74 / 5 / 67 / 0 |
| Source instructions / exact encodings / observed bytes | 25 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `guarded_pedestrian_array_element` | 0 / 11 | 0 B | partial | `unavailable` | 0 |
| `shared_guard_projection_callee` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `guarded_vehicle_array_element` | 0 / 11 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `guarded_pedestrian_array_element` at `ram:0x9dc000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `shared_guard_projection_callee` at `ram:0x9da000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `guarded_vehicle_array_element` at `ram:0x9db000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function shared_guard_projection_callee

Entry: `ram:0x9da000`; graph revision: 1; operations: 3; values: 5.

### Independent source-model oracle

```c
unsigned int shared_guard_projection_callee(Element *p) { return p->payload; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9da000 | 0 | INT_ADD | unique:0x9da100:8 | register:0x8:8, const:0x10:8 |
| ram:0x9da001 | 0 | LOAD | unique:0x9da108:4 | const:0x1:8, unique:0x9da100:8 |
| ram:0x9da002 | 0 | RETURN | - | unique:0x9da108:4 |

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

## Function guarded_vehicle_array_element

Entry: `ram:0x9db000`; graph revision: 2; operations: 11; values: 16.

### Independent source-model oracle

```c
void guarded_vehicle_array_element(Element *items, unsigned int i) {
    if (items[(uint64_t)i + 1].type == 1) (void)shared_guard_projection_callee(&items[(uint64_t)i + 1]);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9db000 | 0 | INT_ZEXT | unique:0x9db200:8 | register:0x10:4 |
| ram:0x9db001 | 0 | INT_ADD | unique:0x9db208:8 | unique:0x9db200:8, const:0x1:8 |
| ram:0x9db002 | 0 | PTRADD | unique:0x9db100:8 | register:0x8:8, unique:0x9db208:8, const:0x20:8 |
| ram:0x9db003 | 0 | INT_ADD | unique:0x9db108:8 | unique:0x9db100:8, const:0x8:8 |
| ram:0x9db004 | 0 | LOAD | unique:0x9db110:4 | const:0x1:8, unique:0x9db108:8 |
| ram:0x9db005 | 0 | INT_EQUAL | unique:0x9db118:1 | unique:0x9db110:4, const:0x1:4 |
| ram:0x9db006 | 0 | CBRANCH | - | const:0x9db008:8, unique:0x9db118:1 |
| ram:0x9db007 | 0 | RETURN | - | const:0x0:8 |
| ram:0x9db008 | 0 | COPY | register:0x8:8 | unique:0x9db100:8 |
| ram:0x9db009 | 0 | CALL | - | const:0x9da000:8 |
| ram:0x9db00a | 0 | RETURN | - | const:0x0:8 |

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
| 2 | 1 | 3 | `value:v5[unique:10334480:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v5[unique:10334480:4] != const:1:4` | no |
| 4 | 3 | 4 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 5 | 4 bytes | read | 8 | no |

## Function guarded_pedestrian_array_element

Entry: `ram:0x9dc000`; graph revision: 3; operations: 11; values: 16.

### Independent source-model oracle

```c
void guarded_pedestrian_array_element(Element *items, unsigned int j) {
    if (items[(uint64_t)j + 1].type == 2) (void)shared_guard_projection_callee(&items[(uint64_t)j + 1]);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9dc000 | 0 | INT_ZEXT | unique:0x9dc200:8 | register:0x10:4 |
| ram:0x9dc001 | 0 | INT_ADD | unique:0x9dc208:8 | unique:0x9dc200:8, const:0x1:8 |
| ram:0x9dc002 | 0 | PTRADD | unique:0x9dc100:8 | register:0x8:8, unique:0x9dc208:8, const:0x20:8 |
| ram:0x9dc003 | 0 | INT_ADD | unique:0x9dc108:8 | unique:0x9dc100:8, const:0x8:8 |
| ram:0x9dc004 | 0 | LOAD | unique:0x9dc110:4 | const:0x1:8, unique:0x9dc108:8 |
| ram:0x9dc005 | 0 | INT_EQUAL | unique:0x9dc118:1 | unique:0x9dc110:4, const:0x2:4 |
| ram:0x9dc006 | 0 | CBRANCH | - | const:0x9dc008:8, unique:0x9dc118:1 |
| ram:0x9dc007 | 0 | RETURN | - | const:0x0:8 |
| ram:0x9dc008 | 0 | COPY | register:0x8:8 | unique:0x9dc100:8 |
| ram:0x9dc009 | 0 | CALL | - | const:0x9da000:8 |
| ram:0x9dc00a | 0 | RETURN | - | const:0x0:8 |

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
| 2 | 1 | 3 | `value:v5[unique:10338576:4] == const:2:4` | no |
| 3 | 1 | 2 | `value:v5[unique:10338576:4] != const:2:4` | no |
| 4 | 3 | 4 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 5 | 4 bytes | read | 8 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O13 (F0/V3), O17 (F0/V7) |
| 1 | O48 (F2/V3), O52 (F2/V7) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O13, O17 | `copy.same-width.bits.v1` |
| 1 | O48, O52 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 40 | 4 bytes | whole access | O18 * 32 | read | integer (32 bits, must) | `true` | must | machine observation |
| G0 | 48 | 4 bytes | whole access | O18 * 32 | read | unknown (no typed use) | `(true && value:v5[unique:10338576:4] == const:2:4)` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O10 / actual O7 / delta 32 |
| G1 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 40 | 4 bytes | whole access | O53 * 32 | read | integer (32 bits, must) | `true` | must | machine observation |
| G2 | 48 | 4 bytes | whole access | O53 * 32 | read | unknown (no typed use) | `(true && value:v5[unique:10334480:4] == const:1:4)` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O10 / actual O7 / delta 32 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G2 | 2 | yes | +0x28/4B strides{32} / R / integer<br>+0x30/4B strides{32} / R | F0, F2, F3, F4 |
| S1 | G1 | 1 | yes | +0x10/4B / R | F1 |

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
| `O20 (guarded_pedestrian_array_element / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O4 (guarded_pedestrian_array_element / op5)` |
| `O20 (guarded_pedestrian_array_element / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O4 (guarded_pedestrian_array_element / op5)` |
| `O14 (guarded_pedestrian_array_element / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O4 (guarded_pedestrian_array_element / op5)` |
| `O14 (guarded_pedestrian_array_element / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O4 (guarded_pedestrian_array_element / op5)` |
| `O32 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O28 (shared_guard_projection_callee / op2)` |
| `O32 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O28 (shared_guard_projection_callee / op2)` |
| `O30 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O28 (shared_guard_projection_callee / op2)` |
| `O30 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O28 (shared_guard_projection_callee / op2)` |
| `O55 (guarded_vehicle_array_element / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O39 (guarded_vehicle_array_element / op5)` |
| `O55 (guarded_vehicle_array_element / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O39 (guarded_vehicle_array_element / op5)` |
| `O49 (guarded_vehicle_array_element / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O39 (guarded_vehicle_array_element / op5)` |
| `O49 (guarded_vehicle_array_element / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O39 (guarded_vehicle_array_element / op5)` |
| `O16 (guarded_pedestrian_array_element / V6)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O5 (guarded_pedestrian_array_element / op6)` |
| `O15 (guarded_pedestrian_array_element / V5)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O5 (guarded_pedestrian_array_element / op6)` |
| `O16 (guarded_pedestrian_array_element / V6)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O6 (guarded_pedestrian_array_element / op7)` |
| `O51 (guarded_vehicle_array_element / V6)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O40 (guarded_vehicle_array_element / op6)` |
| `O50 (guarded_vehicle_array_element / V5)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O40 (guarded_vehicle_array_element / op6)` |
| `O51 (guarded_vehicle_array_element / V6)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O41 (guarded_vehicle_array_element / op7)` |
| `O14 (guarded_pedestrian_array_element / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O4 (guarded_pedestrian_array_element / op5)` |
| `O26 (guarded_pedestrian_array_element / V16)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O9 (guarded_pedestrian_array_element / op10)` |
| `O30 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O28 (shared_guard_projection_callee / op2)` |
| `O49 (guarded_vehicle_array_element / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O39 (guarded_vehicle_array_element / op5)` |
| `O61 (guarded_vehicle_array_element / V16)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O44 (guarded_vehicle_array_element / op10)` |
| `O13 (guarded_pedestrian_array_element / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O4 (guarded_pedestrian_array_element / op5)` |
| `O13 (guarded_pedestrian_array_element / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-33da739e9c43d9cc555702902f710cb53302609bd278da8634bcf192590a9e10,op=10) && ((true && value:v5[unique:slot4:4] == const:2:4))` | `O9 (guarded_pedestrian_array_element / op10)` |
| `O13 (guarded_pedestrian_array_element / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O4 (guarded_pedestrian_array_element / op5)` |
| `O17 (guarded_pedestrian_array_element / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-33da739e9c43d9cc555702902f710cb53302609bd278da8634bcf192590a9e10,op=10) && ((true && value:v5[unique:slot4:4] == const:2:4))` | `O9 (guarded_pedestrian_array_element / op10)` |
| `O52 (guarded_vehicle_array_element / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-c1507814d065125baa91c05bd611c4686563a9672a214a9835481b9002df194d,op=10) && ((true && value:v5[unique:slot4:4] == const:1:4))` | `O44 (guarded_vehicle_array_element / op10)` |
| `O48 (guarded_vehicle_array_element / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O39 (guarded_vehicle_array_element / op5)` |
| `O48 (guarded_vehicle_array_element / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-c1507814d065125baa91c05bd611c4686563a9672a214a9835481b9002df194d,op=10) && ((true && value:v5[unique:slot4:4] == const:1:4))` | `O44 (guarded_vehicle_array_element / op10)` |
| `O48 (guarded_vehicle_array_element / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O39 (guarded_vehicle_array_element / op5)` |
| `O13 (guarded_pedestrian_array_element / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O4 (guarded_pedestrian_array_element / op5)` |
| `O32 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O28 (shared_guard_projection_callee / op2)` |
| `O48 (guarded_vehicle_array_element / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O39 (guarded_vehicle_array_element / op5)` |
| `O17 (guarded_pedestrian_array_element / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O8 (guarded_pedestrian_array_element / op9)` |
| `O14 (guarded_pedestrian_array_element / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O4 (guarded_pedestrian_array_element / op5)` |
| `O17 (guarded_pedestrian_array_element / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-33da739e9c43d9cc555702902f710cb53302609bd278da8634bcf192590a9e10,op=10) && ((true && value:v5[unique:slot4:4] == const:2:4))` | `O8 (guarded_pedestrian_array_element / op9)` |
| `O20 (guarded_pedestrian_array_element / V10)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-33da739e9c43d9cc555702902f710cb53302609bd278da8634bcf192590a9e10,op=10) && ((true && value:v5[unique:slot4:4] == const:2:4))` | `O9 (guarded_pedestrian_array_element / op10)` |
| `O13 (guarded_pedestrian_array_element / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-33da739e9c43d9cc555702902f710cb53302609bd278da8634bcf192590a9e10,op=10) && ((true && value:v5[unique:slot4:4] == const:2:4))` | `O8 (guarded_pedestrian_array_element / op9)` |
| `O48 (guarded_vehicle_array_element / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-c1507814d065125baa91c05bd611c4686563a9672a214a9835481b9002df194d,op=10) && ((true && value:v5[unique:slot4:4] == const:1:4))` | `O43 (guarded_vehicle_array_element / op9)` |
| `O52 (guarded_vehicle_array_element / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O43 (guarded_vehicle_array_element / op9)` |
| `O49 (guarded_vehicle_array_element / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `true` | `O39 (guarded_vehicle_array_element / op5)` |
| `O52 (guarded_vehicle_array_element / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-c1507814d065125baa91c05bd611c4686563a9672a214a9835481b9002df194d,op=10) && ((true && value:v5[unique:slot4:4] == const:1:4))` | `O43 (guarded_vehicle_array_element / op9)` |
| `O55 (guarded_vehicle_array_element / V10)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-c1507814d065125baa91c05bd611c4686563a9672a214a9835481b9002df194d,op=10) && ((true && value:v5[unique:slot4:4] == const:1:4))` | `O44 (guarded_vehicle_array_element / op10)` |
| `O20 (guarded_pedestrian_array_element / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O4 (guarded_pedestrian_array_element / op5)` |
| `O20 (guarded_pedestrian_array_element / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-33da739e9c43d9cc555702902f710cb53302609bd278da8634bcf192590a9e10,op=10) && ((true && value:v5[unique:slot4:4] == const:2:4))` | `O9 (guarded_pedestrian_array_element / op10)` |
| `O17 (guarded_pedestrian_array_element / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-33da739e9c43d9cc555702902f710cb53302609bd278da8634bcf192590a9e10,op=10) && ((true && value:v5[unique:slot4:4] == const:2:4))` | `O9 (guarded_pedestrian_array_element / op10)` |
| `O52 (guarded_vehicle_array_element / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-c1507814d065125baa91c05bd611c4686563a9672a214a9835481b9002df194d,op=10) && ((true && value:v5[unique:slot4:4] == const:1:4))` | `O44 (guarded_vehicle_array_element / op10)` |
| `O55 (guarded_vehicle_array_element / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O39 (guarded_vehicle_array_element / op5)` |
| `O55 (guarded_vehicle_array_element / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-c1507814d065125baa91c05bd611c4686563a9672a214a9835481b9002df194d,op=10) && ((true && value:v5[unique:slot4:4] == const:1:4))` | `O44 (guarded_vehicle_array_element / op10)` |
| `O32 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-33da739e9c43d9cc555702902f710cb53302609bd278da8634bcf192590a9e10,op=10) && ((true && value:v5[unique:slot4:4] == const:2:4))` | `O9 (guarded_pedestrian_array_element / op10)` |
| `O20 (guarded_pedestrian_array_element / V10)` | data pointer | 64 bits | whole value | upper requirement | none | may | C0 / `true` | `O4 (guarded_pedestrian_array_element / op5)` |
| `O55 (guarded_vehicle_array_element / V10)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `true` | `O39 (guarded_vehicle_array_element / op5)` |
| `O32 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-c1507814d065125baa91c05bd611c4686563a9672a214a9835481b9002df194d,op=10) && ((true && value:v5[unique:slot4:4] == const:1:4))` | `O44 (guarded_vehicle_array_element / op10)` |
| `O13 (guarded_pedestrian_array_element / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-33da739e9c43d9cc555702902f710cb53302609bd278da8634bcf192590a9e10,op=10) && ((true && value:v5[unique:slot4:4] == const:2:4))` | `O8 (guarded_pedestrian_array_element / op9)` |
| `O48 (guarded_vehicle_array_element / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-c1507814d065125baa91c05bd611c4686563a9672a214a9835481b9002df194d,op=10) && ((true && value:v5[unique:slot4:4] == const:1:4))` | `O43 (guarded_vehicle_array_element / op9)` |
| `O30 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O28 (shared_guard_projection_callee / op2)` |
| `O20 (guarded_pedestrian_array_element / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C0 / `true` | `O4 (guarded_pedestrian_array_element / op5)` |
| `O55 (guarded_vehicle_array_element / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `true` | `O39 (guarded_vehicle_array_element / op5)` |
| `O30 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-33da739e9c43d9cc555702902f710cb53302609bd278da8634bcf192590a9e10,op=10) && ((true && value:v5[unique:slot4:4] == const:2:4))` | `O27 (shared_guard_projection_callee / op1)` |
| `O30 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-c1507814d065125baa91c05bd611c4686563a9672a214a9835481b9002df194d,op=10) && ((true && value:v5[unique:slot4:4] == const:1:4))` | `O27 (shared_guard_projection_callee / op1)` |
| `O32 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-33da739e9c43d9cc555702902f710cb53302609bd278da8634bcf192590a9e10,op=10) && ((true && value:v5[unique:slot4:4] == const:2:4))` | `O27 (shared_guard_projection_callee / op1)` |
| `O32 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-c1507814d065125baa91c05bd611c4686563a9672a214a9835481b9002df194d,op=10) && ((true && value:v5[unique:slot4:4] == const:1:4))` | `O27 (shared_guard_projection_callee / op1)` |
| `O32 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-33da739e9c43d9cc555702902f710cb53302609bd278da8634bcf192590a9e10,op=10) && ((true && value:v5[unique:slot4:4] == const:2:4))` | `O27 (shared_guard_projection_callee / op1)` |
| `O32 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-c1507814d065125baa91c05bd611c4686563a9672a214a9835481b9002df194d,op=10) && ((true && value:v5[unique:slot4:4] == const:1:4))` | `O27 (shared_guard_projection_callee / op1)` |
| `O14 (guarded_pedestrian_array_element / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-33da739e9c43d9cc555702902f710cb53302609bd278da8634bcf192590a9e10,op=10) && ((true && value:v5[unique:slot4:4] == const:2:4))` | `O3 (guarded_pedestrian_array_element / op4)` |
| `O49 (guarded_vehicle_array_element / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-c1507814d065125baa91c05bd611c4686563a9672a214a9835481b9002df194d,op=10) && ((true && value:v5[unique:slot4:4] == const:1:4))` | `O38 (guarded_vehicle_array_element / op4)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #1 / local observation / shared_guard_projection_callee / G1 +0x10 / 4 bytes / operation shared_guard_projection_callee O2 / constant address / original guard C1 `true` | field #3 / guarded_pedestrian_array_element / G0 +0x30 / 4 bytes (delta +0x20, may; index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O18 (guarded_pedestrian_array_element / V8)) * +0x20 bytes; context C10: (true && value:v5[unique:10338576:4] == const:2:4)) | guarded_pedestrian_array_element O7 -> shared_guard_projection_callee O3 | C3 / guarded_pedestrian_array_element / `callsite(psm-function-sha256-v1-33da739e9c43d9cc555702902f710cb53302609bd278da8634bcf192590a9e10,op=10) && ((true && value:v5[unique:slot4:4] == const:2:4))` |
| field #1 / local observation / shared_guard_projection_callee / G1 +0x10 / 4 bytes / operation shared_guard_projection_callee O2 / constant address / original guard C1 `true` | field #4 / guarded_vehicle_array_element / G2 +0x30 / 4 bytes (delta +0x20, may; index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O53 (guarded_vehicle_array_element / V8)) * +0x20 bytes; context C11: (true && value:v5[unique:10334480:4] == const:1:4)) | guarded_vehicle_array_element O7 -> shared_guard_projection_callee O3 | C4 / guarded_vehicle_array_element / `callsite(psm-function-sha256-v1-c1507814d065125baa91c05bd611c4686563a9672a214a9835481b9002df194d,op=10) && ((true && value:v5[unique:slot4:4] == const:1:4))` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F0 | O15 | B1 | e2 | `==` | O15 (32) | O23 (32) | O5 | may |
| C4 | 0 | yes | F2 | O50 | B1 | e2 | `==` | O50 (32) | O58 (32) | O40 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C10 | C1 | shared_guard_projection_callee / F1 | `true` |
| C10 | C3 | guarded_pedestrian_array_element / F0 | `callsite(psm-function-sha256-v1-33da739e9c43d9cc555702902f710cb53302609bd278da8634bcf192590a9e10,op=10) && ((true && value:v5[unique:slot4:4] == const:2:4))` |
| C11 | C1 | shared_guard_projection_callee / F1 | `true` |
| C11 | C4 | guarded_vehicle_array_element / F2 | `callsite(psm-function-sha256-v1-c1507814d065125baa91c05bd611c4686563a9672a214a9835481b9002df194d,op=10) && ((true && value:v5[unique:slot4:4] == const:1:4))` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O11["F0 / V1"]
  O12["F0 / V2"]
  O13["F0 / V3"]
  O14["F0 / V4"]
  O15["F0 / V5"]
  O16["F0 / V6"]
  O17["F0 / V7"]
  O18["F0 / V8"]
  O19["F0 / V9"]
  O20["F0 / V10"]
  O21["F0 / V11"]
  O22["F0 / V12"]
  O23["F0 / V13"]
  O30["F1 / V1"]
  O31["F1 / V2"]
  O32["F1 / V3"]
  O33["F1 / V4"]
  O34["F1 / V5"]
  O46["F2 / V1"]
  O47["F2 / V2"]
  O48["F2 / V3"]
  O49["F2 / V4"]
  O50["F2 / V5"]
  O51["F2 / V6"]
  O52["F2 / V7"]
  O53["F2 / V8"]
  O54["F2 / V9"]
  O55["F2 / V10"]
  O56["F2 / V11"]
  O57["F2 / V12"]
  O58["F2 / V13"]
  O20 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O13
  O13 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O14
  O32 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O28| O30
  O55 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O39| O48
  O48 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O39| O49
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O11
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O12
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O12
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O13
  O12 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O13
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O13
  O13 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O14
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O14
  O19 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O15
  O14 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O15
  O15 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O16
  O23 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O16
  O13 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O8| O17
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O30
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O30
  O34 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O28| O31
  O30 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O28| O31
  O53 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O35| O46
  O46 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O36| O47
  O54 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O36| O47
  O55 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O37| O48
  O47 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O37| O48
  O56 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O37| O48
  O48 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O38| O49
  O57 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O38| O49
  O54 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O39| O50
  O49 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O39| O50
  O50 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O40| O51
  O58 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O40| O51
  O48 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O43| O52
  O17 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O9| O32
  O17 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O9| O32
  O20 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O9| O13
  O52 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O44| O32
  O52 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O44| O32
  O55 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O44| O48
  O13 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O8| O17
  O48 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O43| O52
  O17 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O9| O32
  O52 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O44| O32
  O20 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O13
  O13 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O14
  O32 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O28| O30
  O55 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O39| O48
  O48 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O39| O49
  O20 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O9| O13
  O55 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O44| O48
  O20 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O13
  O20 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O2| O13
  O13 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O14
  O13 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O3| O14
  O32 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O27| O30
  O32 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O27| O30
  O32 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O27| O30
  O55 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O37| O48
  O55 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O37| O48
  O48 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O38| O49
  O48 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O38| O49
  O20 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O13
  O20 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O2| O13
  O13 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O14
  O13 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O3| O14
  O32 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O27| O30
  O32 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O27| O30
  O32 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O27| O30
  O55 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O37| O48
  O55 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O37| O48
  O48 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O38| O49
  O48 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O38| O49
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O20 | unspecified | O13 | unspecified | 0 | `true` | must | 4 |
| address expression / delta +8 bytes | address calculation | O13 | unspecified | O14 | unspecified | 0 | `true` | must | 4 |
| address expression / delta +16 bytes | address calculation | O32 | unspecified | O30 | unspecified | 1 | `true` | must | 28 |
| address expression / delta +32 bytes | address calculation | O55 | unspecified | O48 | unspecified | 2 | `true` | must | 39 |
| address expression / delta +8 bytes | address calculation | O48 | unspecified | O49 | unspecified | 2 | `true` | must | 39 |
| computed dependency | address calculation | O18 | unspecified | O11 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O11 | unspecified | O12 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O19 | unspecified | O12 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O20 | unspecified | O13 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O12 | unspecified | O13 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O21 | unspecified | O13 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O13 | unspecified | O14 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O22 | unspecified | O14 | unspecified | - | `true` | may | 3 |
| computed dependency | memory load | O19 | unspecified | O15 | unspecified | - | `true` | may | 4 |
| computed dependency | memory load | O14 | unspecified | O15 | unspecified | - | `true` | may | 4 |
| computed dependency | computed | O15 | unspecified | O16 | unspecified | - | `true` | may | 5 |
| computed dependency | computed | O23 | unspecified | O16 | unspecified | - | `true` | may | 5 |
| exact bits | exact identity | O13 | [0,64) | O17 | [0,64) | - | `true` | must | 8 |
| computed dependency | address calculation | O32 | unspecified | O30 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O33 | unspecified | O30 | unspecified | - | `true` | may | 27 |
| computed dependency | memory load | O34 | unspecified | O31 | unspecified | - | `true` | may | 28 |
| computed dependency | memory load | O30 | unspecified | O31 | unspecified | - | `true` | may | 28 |
| computed dependency | address calculation | O53 | unspecified | O46 | unspecified | - | `true` | may | 35 |
| computed dependency | address calculation | O46 | unspecified | O47 | unspecified | - | `true` | may | 36 |
| computed dependency | address calculation | O54 | unspecified | O47 | unspecified | - | `true` | may | 36 |
| computed dependency | address calculation | O55 | unspecified | O48 | unspecified | - | `true` | may | 37 |
| computed dependency | address calculation | O47 | unspecified | O48 | unspecified | - | `true` | may | 37 |
| computed dependency | address calculation | O56 | unspecified | O48 | unspecified | - | `true` | may | 37 |
| computed dependency | address calculation | O48 | unspecified | O49 | unspecified | - | `true` | may | 38 |
| computed dependency | address calculation | O57 | unspecified | O49 | unspecified | - | `true` | may | 38 |
| computed dependency | memory load | O54 | unspecified | O50 | unspecified | - | `true` | may | 39 |
| computed dependency | memory load | O49 | unspecified | O50 | unspecified | - | `true` | may | 39 |
| computed dependency | computed | O50 | unspecified | O51 | unspecified | - | `true` | may | 40 |
| computed dependency | computed | O58 | unspecified | O51 | unspecified | - | `true` | may | 40 |
| exact bits | exact identity | O48 | [0,64) | O52 | [0,64) | - | `true` | must | 43 |
| call argument | call argument transfer | O17 | [0,64) | O32 | [0,64) | 3 | `(true && value:v5[unique:slot4:4] == const:2:4)` | may | 9 |
| exact bits | call argument transfer | O17 | [0,64) | O32 | [0,64) | 3 | `(true && value:v5[unique:slot4:4] == const:2:4)` | may | 9 |
| address expression / delta +32 bytes | address calculation | O20 | unspecified | O13 | unspecified | 3 | `(true && value:v5[unique:slot4:4] == const:2:4)` | may | 9 |
| call argument | call argument transfer | O52 | [0,64) | O32 | [0,64) | 4 | `(true && value:v5[unique:slot4:4] == const:1:4)` | may | 44 |
| exact bits | call argument transfer | O52 | [0,64) | O32 | [0,64) | 4 | `(true && value:v5[unique:slot4:4] == const:1:4)` | may | 44 |
| address expression / delta +32 bytes | address calculation | O55 | unspecified | O48 | unspecified | 4 | `(true && value:v5[unique:slot4:4] == const:1:4)` | may | 44 |
| same object | exact identity | O13 | [0,64) | O17 | [0,64) | - | `true` | must | 8 |
| same object | exact identity | O48 | [0,64) | O52 | [0,64) | - | `true` | must | 43 |
| same object | call argument transfer | O17 | [0,64) | O32 | [0,64) | 3 | `(true && value:v5[unique:slot4:4] == const:2:4)` | may | 9 |
| same object | call argument transfer | O52 | [0,64) | O32 | [0,64) | 4 | `(true && value:v5[unique:slot4:4] == const:1:4)` | may | 44 |
| subobject / delta +32 bytes | address calculation | O20 | unspecified | O13 | unspecified | 0 | `true` | must | 4 |
| subobject / delta +8 bytes | address calculation | O13 | unspecified | O14 | unspecified | 0 | `true` | must | 4 |
| subobject / delta +16 bytes | address calculation | O32 | unspecified | O30 | unspecified | 1 | `true` | must | 28 |
| subobject / delta +32 bytes | address calculation | O55 | unspecified | O48 | unspecified | 2 | `true` | must | 39 |
| subobject / delta +8 bytes | address calculation | O48 | unspecified | O49 | unspecified | 2 | `true` | must | 39 |
| subobject / delta +32 bytes | address calculation | O20 | unspecified | O13 | unspecified | 3 | `(true && value:v5[unique:slot4:4] == const:2:4)` | may | 9 |
| subobject / delta +32 bytes | address calculation | O55 | unspecified | O48 | unspecified | 4 | `(true && value:v5[unique:slot4:4] == const:1:4)` | may | 44 |
| address expression / delta +32 bytes | address calculation | O20 | unspecified | O13 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +32 bytes | address calculation | O20 | unspecified | O13 | unspecified | 3 | `callsite(psm-function-sha256-v1-33da739e9c43d9cc555702902f710cb53302609bd278da8634bcf192590a9e10,op=10) && ((true && value:v5[unique:slot4:4] == const:2:4))` | may | 2 |
| address expression / delta +8 bytes | address calculation | O13 | unspecified | O14 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +8 bytes | address calculation | O13 | unspecified | O14 | unspecified | 3 | `callsite(psm-function-sha256-v1-33da739e9c43d9cc555702902f710cb53302609bd278da8634bcf192590a9e10,op=10) && ((true && value:v5[unique:slot4:4] == const:2:4))` | may | 3 |
| address expression / delta +16 bytes | address calculation | O32 | unspecified | O30 | unspecified | 1 | `true` | must | 27 |
| address expression / delta +16 bytes | address calculation | O32 | unspecified | O30 | unspecified | 3 | `callsite(psm-function-sha256-v1-33da739e9c43d9cc555702902f710cb53302609bd278da8634bcf192590a9e10,op=10) && ((true && value:v5[unique:slot4:4] == const:2:4))` | may | 27 |
| address expression / delta +16 bytes | address calculation | O32 | unspecified | O30 | unspecified | 4 | `callsite(psm-function-sha256-v1-c1507814d065125baa91c05bd611c4686563a9672a214a9835481b9002df194d,op=10) && ((true && value:v5[unique:slot4:4] == const:1:4))` | may | 27 |
| address expression / delta +32 bytes | address calculation | O55 | unspecified | O48 | unspecified | 2 | `true` | must | 37 |
| address expression / delta +32 bytes | address calculation | O55 | unspecified | O48 | unspecified | 4 | `callsite(psm-function-sha256-v1-c1507814d065125baa91c05bd611c4686563a9672a214a9835481b9002df194d,op=10) && ((true && value:v5[unique:slot4:4] == const:1:4))` | may | 37 |
| address expression / delta +8 bytes | address calculation | O48 | unspecified | O49 | unspecified | 2 | `true` | must | 38 |
| address expression / delta +8 bytes | address calculation | O48 | unspecified | O49 | unspecified | 4 | `callsite(psm-function-sha256-v1-c1507814d065125baa91c05bd611c4686563a9672a214a9835481b9002df194d,op=10) && ((true && value:v5[unique:slot4:4] == const:1:4))` | may | 38 |
| subobject / delta +32 bytes | address calculation | O20 | unspecified | O13 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +32 bytes | address calculation | O20 | unspecified | O13 | unspecified | 3 | `callsite(psm-function-sha256-v1-33da739e9c43d9cc555702902f710cb53302609bd278da8634bcf192590a9e10,op=10) && ((true && value:v5[unique:slot4:4] == const:2:4))` | may | 2 |
| subobject / delta +8 bytes | address calculation | O13 | unspecified | O14 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +8 bytes | address calculation | O13 | unspecified | O14 | unspecified | 3 | `callsite(psm-function-sha256-v1-33da739e9c43d9cc555702902f710cb53302609bd278da8634bcf192590a9e10,op=10) && ((true && value:v5[unique:slot4:4] == const:2:4))` | may | 3 |
| subobject / delta +16 bytes | address calculation | O32 | unspecified | O30 | unspecified | 1 | `true` | must | 27 |
| subobject / delta +16 bytes | address calculation | O32 | unspecified | O30 | unspecified | 3 | `callsite(psm-function-sha256-v1-33da739e9c43d9cc555702902f710cb53302609bd278da8634bcf192590a9e10,op=10) && ((true && value:v5[unique:slot4:4] == const:2:4))` | may | 27 |
| subobject / delta +16 bytes | address calculation | O32 | unspecified | O30 | unspecified | 4 | `callsite(psm-function-sha256-v1-c1507814d065125baa91c05bd611c4686563a9672a214a9835481b9002df194d,op=10) && ((true && value:v5[unique:slot4:4] == const:1:4))` | may | 27 |
| subobject / delta +32 bytes | address calculation | O55 | unspecified | O48 | unspecified | 2 | `true` | must | 37 |
| subobject / delta +32 bytes | address calculation | O55 | unspecified | O48 | unspecified | 4 | `callsite(psm-function-sha256-v1-c1507814d065125baa91c05bd611c4686563a9672a214a9835481b9002df194d,op=10) && ((true && value:v5[unique:slot4:4] == const:1:4))` | may | 37 |
| subobject / delta +8 bytes | address calculation | O48 | unspecified | O49 | unspecified | 2 | `true` | must | 38 |
| subobject / delta +8 bytes | address calculation | O48 | unspecified | O49 | unspecified | 4 | `callsite(psm-function-sha256-v1-c1507814d065125baa91c05bd611c4686563a9672a214a9835481b9002df194d,op=10) && ((true && value:v5[unique:slot4:4] == const:1:4))` | may | 38 |

## Independent machine oracle

### MUST

- Each invocation route carries its caller's typed discriminator constant and a full-width element pointer.
- The callee's +0x10 field projects to the caller's `(index + 1) * 0x20 + 0x10` coordinate after proving the 32-to-64-bit widening is nonwrapping.
- The two caller guards, index occurrences, and object groups remain separate.

### MAY

- The fixture does not establish array bounds or a nominal C++ inheritance relationship.

### MUST NOT

- Equal element strides do not merge the two caller object groups. The local PTRADD stays a computed address dependency; any exact pointer transport is represented by its own call argument and local COPY relations, not inferred from matching array layout.

## Unresolved frontiers

No unresolved frontiers were returned.
