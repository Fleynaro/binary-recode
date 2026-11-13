# RegularTypeGraphGuardedAffineArrayTwoHopCallProjection

A caller guards and stores element i, then invokes an unguarded relay with i and j. The relay forwards its index unchanged to a guarded reader. Only the i route may compose the caller discriminator across both call hops; the j route keeps its independent reader guard and a visible type-constraint frontier.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `guarded-affine-array-two-hop-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 3 / 26 / 39 |
| Symbolic implicit-entry ports | 2 |
| Memory accesses / transparent queries | 4 / 1 |
| Current memory-state facts | 0 |
| Call input / return queries | 6 / 1 |
| Relations / fields / type uses / frontiers | 73 / 10 / 59 / 2 |
| Source instructions / exact encodings / observed bytes | 16 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `guarded_affine_array_payload_relay` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `guarded_affine_array_projection_caller` | 0 / 11 | 0 B | partial | `unavailable` | 0 |
| `guarded_affine_array_payload_reader` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `guarded_affine_array_payload_relay` at `ram:0x9ec000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `guarded_affine_array_projection_caller` at `ram:0x9eb000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `guarded_affine_array_payload_reader` at `ram:0x9ed000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function guarded_affine_array_projection_caller

Entry: `ram:0x9eb000`; graph revision: 1; operations: 15; values: 22.

### Independent source-model oracle

```c
struct Element { unsigned int reserved[2]; unsigned int tag; unsigned int payload; };
void caller(Element *base, unsigned int i, unsigned int j, unsigned int value) {
    if (base[i].tag == 1) {
        base[i].payload = value;
        payload_relay(base, i);
        payload_relay(base, j);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9eb000 | 0 | COPY | register:0x30:8 | register:0x8:8 |
| ram:0x9eb001 | 0 | COPY | unique:0x9eb100:4 | register:0x40:4 |
| ram:0x9eb002 | 0 | PTRADD | unique:0x9eb108:8 | register:0x8:8, register:0x10:4, const:0x20:8 |
| ram:0x9eb002 | 1 | INT_ADD | unique:0x9eb110:8 | unique:0x9eb108:8, const:0x8:8 |
| ram:0x9eb002 | 2 | LOAD | unique:0x9eb118:4 | const:0x1:8, unique:0x9eb110:8 |
| ram:0x9eb002 | 3 | INT_EQUAL | unique:0x9eb120:1 | unique:0x9eb118:4, const:0x1:4 |
| ram:0x9eb002 | 4 | CBRANCH | - | const:0x9eb005:8, unique:0x9eb120:1 |
| ram:0x9eb003 | 0 | RETURN | - | const:0x0:4 |
| ram:0x9eb005 | 0 | INT_ADD | unique:0x9eb128:8 | unique:0x9eb108:8, const:0xc:8 |
| ram:0x9eb006 | 0 | STORE | - | const:0x1:8, unique:0x9eb128:8, register:0x48:4 |
| ram:0x9eb007 | 0 | CALL | - | const:0x9ec000:8 |
| ram:0x9eb008 | 0 | COPY | register:0x8:8 | register:0x30:8 |
| ram:0x9eb009 | 0 | COPY | register:0x10:4 | unique:0x9eb100:4 |
| ram:0x9eb00a | 0 | CALL | - | const:0x9ec000:8 |
| ram:0x9eb00b | 0 | RETURN | - | const:0x0:4 |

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
  B_F0_3 -->|e4 / unconditional| B_F0_4
  B_F0_4 -->|e5 / unconditional| B_F0_5
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v6[unique:10400024:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v6[unique:10400024:4] != const:1:4` | no |
| 4 | 3 | 4 | `true` | no |
| 5 | 4 | 5 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 5 | 4 bytes | read | 8 | no |
| 2 | 10 | 4 bytes | write | 12 | no |

## Function guarded_affine_array_payload_relay

Entry: `ram:0x9ec000`; graph revision: 2; operations: 2; values: 2.

### Independent source-model oracle

```c
void payload_relay(Element *base, unsigned int index) {
    (void)read_guarded_payload(base, index);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9ec000 | 0 | CALL | - | const:0x9ed000:8 |
| ram:0x9ec001 | 0 | RETURN | - | const:0x0:4 |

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

## Function guarded_affine_array_payload_reader

Entry: `ram:0x9ed000`; graph revision: 3; operations: 9; values: 15.

### Independent source-model oracle

```c
unsigned int read_guarded_payload(Element *base, unsigned int index) {
    if (base[index].tag != 1) return 0;
    return base[index].payload;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9ed000 | 0 | PTRADD | unique:0x9ed100:8 | register:0x8:8, register:0x10:4, const:0x20:8 |
| ram:0x9ed000 | 1 | INT_ADD | unique:0x9ed108:8 | unique:0x9ed100:8, const:0x8:8 |
| ram:0x9ed000 | 2 | LOAD | unique:0x9ed110:4 | const:0x1:8, unique:0x9ed108:8 |
| ram:0x9ed000 | 3 | INT_EQUAL | unique:0x9ed118:1 | unique:0x9ed110:4, const:0x1:4 |
| ram:0x9ed000 | 4 | CBRANCH | - | const:0x9ed002:8, unique:0x9ed118:1 |
| ram:0x9ed001 | 0 | RETURN | - | const:0x0:4 |
| ram:0x9ed002 | 0 | INT_ADD | unique:0x9ed120:8 | unique:0x9ed100:8, const:0xc:8 |
| ram:0x9ed002 | 1 | LOAD | unique:0x9ed128:4 | const:0x1:8, unique:0x9ed120:8 |
| ram:0x9ed002 | 2 | RETURN | - | unique:0x9ed128:4 |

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
| 2 | 1 | 3 | `value:v3[unique:10408208:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v3[unique:10408208:4] != const:1:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 4 bytes | read | 8 | no |
| 2 | 8 | 4 bytes | read | 12 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O19 (F1/V1), O27 (F1/V9) |
| 1 | O20 (F1/V2), O29 (F1/V11) |
| 2 | O21 (F1/V3), O28 (F1/V10), O30 (F1/V12) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O19, O27 | `copy.same-width.bits.v1` |
| 1 | O20, O29 | `copy.same-width.bits.v1` |
| 2 | O21, O28, O30 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access | O31 * 32 | read | integer (32 bits, must) | `true` | must | machine observation |
| G0 | 8 | 4 bytes | whole access | O31 * 32 | read | integer (32 bits, must) | `value:v6[unique:10400024:4] == const:1:4` | may | prior row #4 / original machine field #2 / source guard context C2 `true` via call O11 / actual O11 / delta 0 |
| G0 | 8 | 4 bytes | whole access | O28 * 32 | read | integer (32 bits, must) | `(true && value:v6[unique:10400024:4] == const:1:4)` | may | prior row #4 / original machine field #2 / source guard context C2 `true` via call O14 / actual O9 / delta 0 |
| G0 | 12 | 4 bytes | whole access | O31 * 32 | read | unknown (no typed use) | `(value:v6[unique:10400024:4] == const:1:4) && ((true && value:v3[unique:slot2:4] == const:1:4))` | may | prior row #5 / original machine field #3 / source guard context C17 `(true && value:v3[unique:slot2:4] == const:1:4)` via call O11 / actual O11 / delta 0 |
| G0 | 12 | 4 bytes | whole access | O28 * 32 | read | unknown (no typed use) | `((true && value:v6[unique:10400024:4] == const:1:4)) && ((true && value:v3[unique:slot2:4] == const:1:4))` | may | prior row #5 / original machine field #3 / source guard context C17 `(true && value:v3[unique:slot2:4] == const:1:4)` via call O14 / actual O9 / delta 0 |
| G0 | 12 | 4 bytes | whole access | O31 * 32 | write | unknown (no typed use) | `(true && value:v6[unique:slot3:4] == const:1:4)` | must | machine observation |
| G1 | 8 | 4 bytes | whole access | O57 * 32 | read | integer (32 bits, must) | `true` | must | machine observation |
| G1 | 12 | 4 bytes | whole access | O57 * 32 | read | unknown (no typed use) | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | machine observation |
| G11 | 8 | 4 bytes | whole access | O66 * 32 | read | integer (32 bits, must) | `true` | may | prior row #2 / original machine field #2 / source guard context C2 `true` via call O1 / actual O9223372036854775873 / delta 0 |
| G11 | 12 | 4 bytes | whole access | O66 * 32 | read | unknown (no typed use) | `(true && value:v3[unique:slot2:4] == const:1:4)` | may | prior row #3 / original machine field #3 / source guard context C17 `(true && value:v3[unique:slot2:4] == const:1:4)` via call O1 / actual O9223372036854775873 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 2 | yes | +0x8/4B strides{32} / R / integer<br>+0xc/4B strides{32} / RW | F0, F1, F6, F7, F8, F9 |
| S1 | G1, G11 | 2 | yes | +0x8/4B strides{32} / R / integer<br>+0xc/4B strides{32} / R | F2, F3, F4, F5 |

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
| `O29 (guarded_affine_array_projection_caller / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O8 (guarded_affine_array_projection_caller / op5)` |
| `O29 (guarded_affine_array_projection_caller / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O8 (guarded_affine_array_projection_caller / op5)` |
| `O23 (guarded_affine_array_projection_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O8 (guarded_affine_array_projection_caller / op5)` |
| `O23 (guarded_affine_array_projection_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O8 (guarded_affine_array_projection_caller / op5)` |
| `O29 (guarded_affine_array_projection_caller / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O13 (guarded_affine_array_projection_caller / op10)` |
| `O29 (guarded_affine_array_projection_caller / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O13 (guarded_affine_array_projection_caller / op10)` |
| `O26 (guarded_affine_array_projection_caller / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O13 (guarded_affine_array_projection_caller / op10)` |
| `O26 (guarded_affine_array_projection_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O13 (guarded_affine_array_projection_caller / op10)` |
| `O56 (guarded_affine_array_payload_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O43 (guarded_affine_array_payload_reader / op3)` |
| `O56 (guarded_affine_array_payload_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O43 (guarded_affine_array_payload_reader / op3)` |
| `O51 (guarded_affine_array_payload_reader / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O43 (guarded_affine_array_payload_reader / op3)` |
| `O51 (guarded_affine_array_payload_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O43 (guarded_affine_array_payload_reader / op3)` |
| `O56 (guarded_affine_array_payload_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O48 (guarded_affine_array_payload_reader / op8)` |
| `O56 (guarded_affine_array_payload_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O48 (guarded_affine_array_payload_reader / op8)` |
| `O54 (guarded_affine_array_payload_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O48 (guarded_affine_array_payload_reader / op8)` |
| `O54 (guarded_affine_array_payload_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O48 (guarded_affine_array_payload_reader / op8)` |
| `O25 (guarded_affine_array_projection_caller / V7)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O9 (guarded_affine_array_projection_caller / op6)` |
| `O24 (guarded_affine_array_projection_caller / V6)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O9 (guarded_affine_array_projection_caller / op6)` |
| `O25 (guarded_affine_array_projection_caller / V7)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O10 (guarded_affine_array_projection_caller / op7)` |
| `O53 (guarded_affine_array_payload_reader / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O44 (guarded_affine_array_payload_reader / op4)` |
| `O52 (guarded_affine_array_payload_reader / V3)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O44 (guarded_affine_array_payload_reader / op4)` |
| `O53 (guarded_affine_array_payload_reader / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O45 (guarded_affine_array_payload_reader / op5)` |
| `O2 (guarded_affine_array_payload_relay / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O0 (guarded_affine_array_payload_relay / op1)` |
| `O23 (guarded_affine_array_projection_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O8 (guarded_affine_array_projection_caller / op5)` |
| `O26 (guarded_affine_array_projection_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O13 (guarded_affine_array_projection_caller / op10)` |
| `O40 (guarded_affine_array_projection_caller / V22)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O14 (guarded_affine_array_projection_caller / op11)` |
| `O40 (guarded_affine_array_projection_caller / V22)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O17 (guarded_affine_array_projection_caller / op14)` |
| `O51 (guarded_affine_array_payload_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O43 (guarded_affine_array_payload_reader / op3)` |
| `O54 (guarded_affine_array_payload_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O48 (guarded_affine_array_payload_reader / op8)` |
| `O20 (guarded_affine_array_projection_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O4 (guarded_affine_array_projection_caller / op1)` |
| `O65 (guarded_affine_array_payload_relay / V9223372036854775873)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-4160c8fc54a2d4cf6bc8378ec3c955b84a1378ddef64229482c4155f30aad00f,op=11) && (value:v6[unique:slot3:4] == const:1:4)` | `O14 (guarded_affine_array_projection_caller / op11)` |
| `O22 (guarded_affine_array_projection_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O8 (guarded_affine_array_projection_caller / op5)` |
| `O20 (guarded_affine_array_projection_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O4 (guarded_affine_array_projection_caller / op1)` |
| `O22 (guarded_affine_array_projection_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O13 (guarded_affine_array_projection_caller / op10)` |
| `O65 (guarded_affine_array_payload_relay / V9223372036854775873)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-2464cac81c34c961a9bdd21646ed4b112a1fca6d908243b11703e6f94d78d3e3,op=1) && (true)` | `O0 (guarded_affine_array_payload_relay / op1)` |
| `O50 (guarded_affine_array_payload_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O43 (guarded_affine_array_payload_reader / op3)` |
| `O50 (guarded_affine_array_payload_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O48 (guarded_affine_array_payload_reader / op8)` |
| `O22 (guarded_affine_array_projection_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O8 (guarded_affine_array_projection_caller / op5)` |
| `O22 (guarded_affine_array_projection_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O13 (guarded_affine_array_projection_caller / op10)` |
| `O50 (guarded_affine_array_payload_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O43 (guarded_affine_array_payload_reader / op3)` |
| `O50 (guarded_affine_array_payload_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O48 (guarded_affine_array_payload_reader / op8)` |
| `O19 (guarded_affine_array_projection_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-4160c8fc54a2d4cf6bc8378ec3c955b84a1378ddef64229482c4155f30aad00f,op=11) && ((target(guarded_affine_array_payload_relay@ram:10403840) && value:v6[unique:slot3:4] == const:1:4))` | `O14 (guarded_affine_array_projection_caller / op11)` |
| `O56 (guarded_affine_array_payload_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-2464cac81c34c961a9bdd21646ed4b112a1fca6d908243b11703e6f94d78d3e3,op=1) && (true)` | `O0 (guarded_affine_array_payload_relay / op1)` |
| `O29 (guarded_affine_array_projection_caller / V11)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-4160c8fc54a2d4cf6bc8378ec3c955b84a1378ddef64229482c4155f30aad00f,op=11) && (value:v6[unique:slot3:4] == const:1:4)` | `O14 (guarded_affine_array_projection_caller / op11)` |
| `O27 (guarded_affine_array_projection_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-4160c8fc54a2d4cf6bc8378ec3c955b84a1378ddef64229482c4155f30aad00f,op=14) && ((true && value:v6[unique:slot3:4] == const:1:4))` | `O17 (guarded_affine_array_projection_caller / op14)` |
| `O27 (guarded_affine_array_projection_caller / V9)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-4160c8fc54a2d4cf6bc8378ec3c955b84a1378ddef64229482c4155f30aad00f,op=11) && ((target(guarded_affine_array_payload_relay@ram:10403840) && value:v6[unique:slot3:4] == const:1:4))` | `O15 (guarded_affine_array_projection_caller / op12)` |
| `O19 (guarded_affine_array_projection_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C7 / `callsite(psm-function-sha256-v1-4160c8fc54a2d4cf6bc8378ec3c955b84a1378ddef64229482c4155f30aad00f,op=14) && ((true && value:v6[unique:slot3:4] == const:1:4))` | `O15 (guarded_affine_array_projection_caller / op12)` |
| `O65 (guarded_affine_array_payload_relay / V9223372036854775873)` | data pointer | 64 bits | whole value | lower alternative | none | may | C7 / `callsite(psm-function-sha256-v1-4160c8fc54a2d4cf6bc8378ec3c955b84a1378ddef64229482c4155f30aad00f,op=14) && ((true && value:v6[unique:slot3:4] == const:1:4))` | `O17 (guarded_affine_array_projection_caller / op14)` |
| `O20 (guarded_affine_array_projection_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-4160c8fc54a2d4cf6bc8378ec3c955b84a1378ddef64229482c4155f30aad00f,op=11) && ((target(guarded_affine_array_payload_relay@ram:10403840) && value:v6[unique:slot3:4] == const:1:4))` | `O14 (guarded_affine_array_projection_caller / op11)` |
| `O29 (guarded_affine_array_projection_caller / V11)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-4160c8fc54a2d4cf6bc8378ec3c955b84a1378ddef64229482c4155f30aad00f,op=11) && ((target(guarded_affine_array_payload_relay@ram:10403840) && value:v6[unique:slot3:4] == const:1:4))` | `O4 (guarded_affine_array_projection_caller / op1)` |
| `O22 (guarded_affine_array_projection_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C10 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O12 (guarded_affine_array_projection_caller / op9)` |
| `O22 (guarded_affine_array_projection_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C11 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O12 (guarded_affine_array_projection_caller / op9)` |
| `O50 (guarded_affine_array_payload_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C14 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O47 (guarded_affine_array_payload_reader / op7)` |
| `O50 (guarded_affine_array_payload_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C15 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O47 (guarded_affine_array_payload_reader / op7)` |
| `O22 (guarded_affine_array_projection_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O7 (guarded_affine_array_projection_caller / op4)` |
| `O22 (guarded_affine_array_projection_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C10 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O12 (guarded_affine_array_projection_caller / op9)` |
| `O22 (guarded_affine_array_projection_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C11 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O12 (guarded_affine_array_projection_caller / op9)` |
| `O50 (guarded_affine_array_payload_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C14 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O47 (guarded_affine_array_payload_reader / op7)` |
| `O50 (guarded_affine_array_payload_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C15 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O47 (guarded_affine_array_payload_reader / op7)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #2 / local observation / guarded_affine_array_payload_reader / G1 +0x8 / 4 bytes / operation guarded_affine_array_payload_reader O3 / index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O57 (guarded_affine_array_payload_reader / V8)) * +0x20 bytes / original guard C2 `true` | field #4 / guarded_affine_array_payload_relay / G11 +0x8 / 4 bytes (delta +0x0, may; index terms: O66 (guarded_affine_array_payload_relay / V9223372036854775874) * +0x20 bytes; context C18: true) | guarded_affine_array_payload_relay O9223372036854775873 -> guarded_affine_array_payload_reader O7 | C4 / guarded_affine_array_payload_relay / `callsite(psm-function-sha256-v1-2464cac81c34c961a9bdd21646ed4b112a1fca6d908243b11703e6f94d78d3e3,op=1) && (true)` |
| field #3 / local observation / guarded_affine_array_payload_reader / G1 +0xc / 4 bytes / operation guarded_affine_array_payload_reader O8 / index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O57 (guarded_affine_array_payload_reader / V8)) * +0x20 bytes / original guard C17 `(true && value:v3[unique:slot2:4] == const:1:4)` | field #5 / guarded_affine_array_payload_relay / G11 +0xc / 4 bytes (delta +0x0, may; index terms: O66 (guarded_affine_array_payload_relay / V9223372036854775874) * +0x20 bytes; context C19: (true && value:v3[unique:slot2:4] == const:1:4)) | guarded_affine_array_payload_relay O9223372036854775873 -> guarded_affine_array_payload_reader O7 | C4 / guarded_affine_array_payload_relay / `callsite(psm-function-sha256-v1-2464cac81c34c961a9bdd21646ed4b112a1fca6d908243b11703e6f94d78d3e3,op=1) && (true)` |
| field #4 / immediate parent #2 / guarded_affine_array_payload_relay / G11 +0x8 / 4 bytes / operation guarded_affine_array_payload_reader O3 / index terms: O66 (guarded_affine_array_payload_relay / V9223372036854775874) * +0x20 bytes / original guard C2 `true` | field #6 / guarded_affine_array_projection_caller / G0 +0x8 / 4 bytes (delta +0x0, may; index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O31 (guarded_affine_array_projection_caller / V13)) * +0x20 bytes; context C20: value:v6[unique:10400024:4] == const:1:4) | guarded_affine_array_projection_caller O11 -> guarded_affine_array_payload_relay O9223372036854775873 | C5 / guarded_affine_array_projection_caller / `callsite(psm-function-sha256-v1-4160c8fc54a2d4cf6bc8378ec3c955b84a1378ddef64229482c4155f30aad00f,op=11) && (value:v6[unique:slot3:4] == const:1:4)` |
| field #4 / immediate parent #2 / guarded_affine_array_payload_relay / G11 +0x8 / 4 bytes / operation guarded_affine_array_payload_reader O3 / index terms: O66 (guarded_affine_array_payload_relay / V9223372036854775874) * +0x20 bytes / original guard C2 `true` | field #7 / guarded_affine_array_projection_caller / G0 +0x8 / 4 bytes (delta +0x0, may; index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O28 (guarded_affine_array_projection_caller / V10)) * +0x20 bytes; context C21: (true && value:v6[unique:10400024:4] == const:1:4)) | guarded_affine_array_projection_caller O9 -> guarded_affine_array_payload_relay O9223372036854775873 | C7 / guarded_affine_array_projection_caller / `callsite(psm-function-sha256-v1-4160c8fc54a2d4cf6bc8378ec3c955b84a1378ddef64229482c4155f30aad00f,op=14) && ((true && value:v6[unique:slot3:4] == const:1:4))` |
| field #5 / immediate parent #3 / guarded_affine_array_payload_relay / G11 +0xc / 4 bytes / operation guarded_affine_array_payload_reader O8 / index terms: O66 (guarded_affine_array_payload_relay / V9223372036854775874) * +0x20 bytes / original guard C17 `(true && value:v3[unique:slot2:4] == const:1:4)` | field #8 / guarded_affine_array_projection_caller / G0 +0xc / 4 bytes (delta +0x0, may; index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O31 (guarded_affine_array_projection_caller / V13)) * +0x20 bytes; context C22: (value:v6[unique:10400024:4] == const:1:4) && ((true && value:v3[unique:slot2:4] == const:1:4))) | guarded_affine_array_projection_caller O11 -> guarded_affine_array_payload_relay O9223372036854775873 | C5 / guarded_affine_array_projection_caller / `callsite(psm-function-sha256-v1-4160c8fc54a2d4cf6bc8378ec3c955b84a1378ddef64229482c4155f30aad00f,op=11) && (value:v6[unique:slot3:4] == const:1:4)` |
| field #5 / immediate parent #3 / guarded_affine_array_payload_relay / G11 +0xc / 4 bytes / operation guarded_affine_array_payload_reader O8 / index terms: O66 (guarded_affine_array_payload_relay / V9223372036854775874) * +0x20 bytes / original guard C17 `(true && value:v3[unique:slot2:4] == const:1:4)` | field #9 / guarded_affine_array_projection_caller / G0 +0xc / 4 bytes (delta +0x0, may; index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O28 (guarded_affine_array_projection_caller / V10)) * +0x20 bytes; context C23: ((true && value:v6[unique:10400024:4] == const:1:4)) && ((true && value:v3[unique:slot2:4] == const:1:4))) | guarded_affine_array_projection_caller O9 -> guarded_affine_array_payload_relay O9223372036854775873 | C7 / guarded_affine_array_projection_caller / `callsite(psm-function-sha256-v1-4160c8fc54a2d4cf6bc8378ec3c955b84a1378ddef64229482c4155f30aad00f,op=14) && ((true && value:v6[unique:slot3:4] == const:1:4))` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F1 | - | B1 | e2 | `==` | O24 (32) | O35 (32) | O9 | may |
| C3 | 0 | yes | F2 | - | B1 | e2 | `==` | O52 (32) | O61 (32) | O44 | may |
| C4 | 0 | yes | F0 | O56 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F1 | O24 | B1 | e2 | `==` | O24 (32) | O35 (32) | O9 | may |
| C6 | 0 | yes | F1 | O24 | B1 | e2 | `==` | O24 (32) | O35 (32) | O9 | may |
| C7 | 0 | yes | F1 | O24 | B1 | e2 | `==` | O24 (32) | O35 (32) | O9 | may |
| C9 | 0 | yes | F1 | - | B1 | e2 | `==` | O24 (32) | O35 (32) | O9 | may |
| C10 | 0 | yes | F1 | - | B1 | e2 | `==` | O24 (32) | O35 (32) | O9 | may |
| C11 | 0 | yes | F1 | - | B1 | e2 | `==` | O24 (32) | O35 (32) | O9 | may |
| C13 | 0 | yes | F2 | - | B1 | e2 | `==` | O52 (32) | O61 (32) | O44 | may |
| C14 | 0 | yes | F2 | - | B1 | e2 | `==` | O52 (32) | O61 (32) | O44 | may |
| C15 | 0 | yes | F2 | - | B1 | e2 | `==` | O52 (32) | O61 (32) | O44 | may |
| C16 | 0 | yes | F1 | O29 | B1 | e2 | `==` | O24 (32) | O35 (32) | O9 | may |
| C17 | 0 | yes | F2 | O56 | B1 | e2 | `==` | O52 (32) | O61 (32) | O44 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C18 | C2 | guarded_affine_array_payload_reader / F2 | `true` |
| C18 | C4 | guarded_affine_array_payload_relay / F0 | `callsite(psm-function-sha256-v1-2464cac81c34c961a9bdd21646ed4b112a1fca6d908243b11703e6f94d78d3e3,op=1) && (true)` |
| C19 | C4 | guarded_affine_array_payload_relay / F0 | `callsite(psm-function-sha256-v1-2464cac81c34c961a9bdd21646ed4b112a1fca6d908243b11703e6f94d78d3e3,op=1) && (true)` |
| C19 | C17 | guarded_affine_array_payload_reader / F2 | `(true && value:v3[unique:slot2:4] == const:1:4)` |
| C20 | C5 | guarded_affine_array_projection_caller / F1 | `callsite(psm-function-sha256-v1-4160c8fc54a2d4cf6bc8378ec3c955b84a1378ddef64229482c4155f30aad00f,op=11) && (value:v6[unique:slot3:4] == const:1:4)` |
| C20 | C18 | function-neutral | `projected F0 AND(context#4, context#2)` |
| C21 | C7 | guarded_affine_array_projection_caller / F1 | `callsite(psm-function-sha256-v1-4160c8fc54a2d4cf6bc8378ec3c955b84a1378ddef64229482c4155f30aad00f,op=14) && ((true && value:v6[unique:slot3:4] == const:1:4))` |
| C21 | C18 | function-neutral | `projected F0 AND(context#4, context#2)` |
| C22 | C5 | guarded_affine_array_projection_caller / F1 | `callsite(psm-function-sha256-v1-4160c8fc54a2d4cf6bc8378ec3c955b84a1378ddef64229482c4155f30aad00f,op=11) && (value:v6[unique:slot3:4] == const:1:4)` |
| C22 | C19 | function-neutral | `projected F0 AND(context#4, context#17)` |
| C23 | C7 | guarded_affine_array_projection_caller / F1 | `callsite(psm-function-sha256-v1-4160c8fc54a2d4cf6bc8378ec3c955b84a1378ddef64229482c4155f30aad00f,op=14) && ((true && value:v6[unique:slot3:4] == const:1:4))` |
| C23 | C19 | function-neutral | `projected F0 AND(context#4, context#17)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O65 | F0 | `register:0x8:8` |
| O66 | F0 | `register:0x10:4` |
```mermaid
flowchart LR
  O19["F1 / V1"]
  O20["F1 / V2"]
  O21["F1 / V3"]
  O22["F1 / V4"]
  O23["F1 / V5"]
  O24["F1 / V6"]
  O25["F1 / V7"]
  O26["F1 / V8"]
  O27["F1 / V9"]
  O28["F1 / V10"]
  O29["F1 / V11"]
  O30["F1 / V12"]
  O31["F1 / V13"]
  O32["F1 / V14"]
  O33["F1 / V15"]
  O34["F1 / V16"]
  O35["F1 / V17"]
  O38["F1 / V20"]
  O39["F1 / V21"]
  O50["F2 / V1"]
  O51["F2 / V2"]
  O52["F2 / V3"]
  O53["F2 / V4"]
  O54["F2 / V5"]
  O55["F2 / V6"]
  O56["F2 / V7"]
  O57["F2 / V8"]
  O58["F2 / V9"]
  O59["F2 / V10"]
  O60["F2 / V11"]
  O61["F2 / V12"]
  O64["F2 / V15"]
  O65["F0 / implicit input register:0x8:8"]
  O66["F0 / implicit input register:0x10:4"]
  O22 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O8| O23
  O22 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c1 / boundary O13| O26
  O50 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O43| O51
  O50 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c3 / boundary O48| O54
  O29 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O4| O20
  O30 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O5| O21
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O22
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O22
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O22
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O23
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O23
  O34 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O24
  O23 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O24
  O24 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O25
  O35 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O25
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O26
  O38 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O26
  O19 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O15| O27
  O21 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O16| O28
  O56 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O41| O50
  O57 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O41| O50
  O58 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O41| O50
  O50 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O42| O51
  O59 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O42| O51
  O60 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O43| O52
  O51 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O43| O52
  O52 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O44| O53
  O61 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O44| O53
  O50 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O47| O54
  O64 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O47| O54
  O60 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O48| O55
  O54 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O48| O55
  O65 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O0| O56
  O65 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O0| O56
  O66 -.->|call argument / call argument transfer / 0..32 to 0..32 / c4 / boundary O0| O57
  O66 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c4 / boundary O0| O57
  O29 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5 / boundary O14| O65
  O29 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5 / boundary O14| O65
  O31 -.->|call argument / call argument transfer / 0..32 to 0..32 / c5 / boundary O14| O66
  O31 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c5 / boundary O14| O66
  O20 -.->|call return / call return transfer / 0..64 to 0..64 / c6 / boundary O14| O19
  O20 -.->|exact bits / call return transfer / 0..64 to 0..64 / c6 / boundary O14| O19
  O27 -.->|call argument / call argument transfer / 0..64 to 0..64 / c7 / boundary O17| O65
  O27 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c7 / boundary O17| O65
  O28 -.->|call argument / call argument transfer / 0..32 to 0..32 / c7 / boundary O17| O66
  O28 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c7 / boundary O17| O66
  O29 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O4| O20
  O19 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O15| O27
  O65 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O0| O56
  O29 -.->|same object / call argument transfer / 0..64 to 0..64 / c5 / boundary O14| O65
  O20 -.->|same object / call return transfer / 0..64 to 0..64 / c6 / boundary O14| O19
  O27 -.->|same object / call argument transfer / 0..64 to 0..64 / c7 / boundary O17| O65
  O22 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O8| O23
  O22 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c1 / boundary O13| O26
  O50 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O43| O51
  O50 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c3 / boundary O48| O54
  O22 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O7| O23
  O22 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O7| O23
  O22 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c10 / boundary O12| O26
  O22 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c11 / boundary O12| O26
  O50 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O42| O51
  O50 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O42| O51
  O50 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c14 / boundary O47| O54
  O50 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c15 / boundary O47| O54
  O22 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O7| O23
  O22 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O7| O23
  O22 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c10 / boundary O12| O26
  O22 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c11 / boundary O12| O26
  O50 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O42| O51
  O50 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O42| O51
  O50 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c14 / boundary O47| O54
  O50 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c15 / boundary O47| O54
  O39 -.->|type assignability / unspecified / unspecified to unspecified / c16 / boundary none| O55
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O22 | unspecified | O23 | unspecified | 0 | `true` | must | 8 |
| address expression / delta +12 bytes | address calculation | O22 | unspecified | O26 | unspecified | 1 | `(true && value:v6[unique:slot3:4] == const:1:4)` | must | 13 |
| address expression / delta +8 bytes | address calculation | O50 | unspecified | O51 | unspecified | 2 | `true` | must | 43 |
| address expression / delta +12 bytes | address calculation | O50 | unspecified | O54 | unspecified | 3 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 48 |
| exact bits | exact identity | O29 | [0,64) | O20 | [0,64) | - | `true` | must | 4 |
| exact bits | exact identity | O30 | [0,32) | O21 | [0,32) | - | `true` | must | 5 |
| computed dependency | address calculation | O29 | unspecified | O22 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O31 | unspecified | O22 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O32 | unspecified | O22 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O22 | unspecified | O23 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O33 | unspecified | O23 | unspecified | - | `true` | may | 7 |
| computed dependency | memory load | O34 | unspecified | O24 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O23 | unspecified | O24 | unspecified | - | `true` | may | 8 |
| computed dependency | computed | O24 | unspecified | O25 | unspecified | - | `true` | may | 9 |
| computed dependency | computed | O35 | unspecified | O25 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O22 | unspecified | O26 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O38 | unspecified | O26 | unspecified | - | `true` | may | 12 |
| exact bits | exact identity | O19 | [0,64) | O27 | [0,64) | - | `true` | must | 15 |
| exact bits | exact identity | O21 | [0,32) | O28 | [0,32) | - | `true` | must | 16 |
| computed dependency | address calculation | O56 | unspecified | O50 | unspecified | - | `true` | may | 41 |
| computed dependency | address calculation | O57 | unspecified | O50 | unspecified | - | `true` | may | 41 |
| computed dependency | address calculation | O58 | unspecified | O50 | unspecified | - | `true` | may | 41 |
| computed dependency | address calculation | O50 | unspecified | O51 | unspecified | - | `true` | may | 42 |
| computed dependency | address calculation | O59 | unspecified | O51 | unspecified | - | `true` | may | 42 |
| computed dependency | memory load | O60 | unspecified | O52 | unspecified | - | `true` | may | 43 |
| computed dependency | memory load | O51 | unspecified | O52 | unspecified | - | `true` | may | 43 |
| computed dependency | computed | O52 | unspecified | O53 | unspecified | - | `true` | may | 44 |
| computed dependency | computed | O61 | unspecified | O53 | unspecified | - | `true` | may | 44 |
| computed dependency | address calculation | O50 | unspecified | O54 | unspecified | - | `true` | may | 47 |
| computed dependency | address calculation | O64 | unspecified | O54 | unspecified | - | `true` | may | 47 |
| computed dependency | memory load | O60 | unspecified | O55 | unspecified | - | `true` | may | 48 |
| computed dependency | memory load | O54 | unspecified | O55 | unspecified | - | `true` | may | 48 |
| call argument | call argument transfer | O65 | [0,64) | O56 | [0,64) | 4 | `true` | may | 0 |
| exact bits | call argument transfer | O65 | [0,64) | O56 | [0,64) | 4 | `true` | may | 0 |
| call argument | call argument transfer | O66 | [0,32) | O57 | [0,32) | 4 | `true` | may | 0 |
| exact bits | call argument transfer | O66 | [0,32) | O57 | [0,32) | 4 | `true` | may | 0 |
| call argument | call argument transfer | O29 | [0,64) | O65 | [0,64) | 5 | `value:v6[unique:slot3:4] == const:1:4` | may | 14 |
| exact bits | call argument transfer | O29 | [0,64) | O65 | [0,64) | 5 | `value:v6[unique:slot3:4] == const:1:4` | may | 14 |
| call argument | call argument transfer | O31 | [0,32) | O66 | [0,32) | 5 | `value:v6[unique:slot3:4] == const:1:4` | may | 14 |
| exact bits | call argument transfer | O31 | [0,32) | O66 | [0,32) | 5 | `value:v6[unique:slot3:4] == const:1:4` | may | 14 |
| call return | call return transfer | O20 | [0,64) | O19 | [0,64) | 6 | `(target(guarded_affine_array_payload_relay@ram:10403840) && value:v6[unique:slot3:4] == const:1:4)` | may | 14 |
| exact bits | call return transfer | O20 | [0,64) | O19 | [0,64) | 6 | `(target(guarded_affine_array_payload_relay@ram:10403840) && value:v6[unique:slot3:4] == const:1:4)` | may | 14 |
| call argument | call argument transfer | O27 | [0,64) | O65 | [0,64) | 7 | `(true && value:v6[unique:slot3:4] == const:1:4)` | may | 17 |
| exact bits | call argument transfer | O27 | [0,64) | O65 | [0,64) | 7 | `(true && value:v6[unique:slot3:4] == const:1:4)` | may | 17 |
| call argument | call argument transfer | O28 | [0,32) | O66 | [0,32) | 7 | `(true && value:v6[unique:slot3:4] == const:1:4)` | may | 17 |
| exact bits | call argument transfer | O28 | [0,32) | O66 | [0,32) | 7 | `(true && value:v6[unique:slot3:4] == const:1:4)` | may | 17 |
| same object | exact identity | O29 | [0,64) | O20 | [0,64) | - | `true` | must | 4 |
| same object | exact identity | O19 | [0,64) | O27 | [0,64) | - | `true` | must | 15 |
| same object | call argument transfer | O65 | [0,64) | O56 | [0,64) | 4 | `true` | may | 0 |
| same object | call argument transfer | O29 | [0,64) | O65 | [0,64) | 5 | `value:v6[unique:slot3:4] == const:1:4` | may | 14 |
| same object | call return transfer | O20 | [0,64) | O19 | [0,64) | 6 | `(target(guarded_affine_array_payload_relay@ram:10403840) && value:v6[unique:slot3:4] == const:1:4)` | may | 14 |
| same object | call argument transfer | O27 | [0,64) | O65 | [0,64) | 7 | `(true && value:v6[unique:slot3:4] == const:1:4)` | may | 17 |
| subobject / delta +8 bytes | address calculation | O22 | unspecified | O23 | unspecified | 0 | `true` | must | 8 |
| subobject / delta +12 bytes | address calculation | O22 | unspecified | O26 | unspecified | 1 | `(true && value:v6[unique:slot3:4] == const:1:4)` | must | 13 |
| subobject / delta +8 bytes | address calculation | O50 | unspecified | O51 | unspecified | 2 | `true` | must | 43 |
| subobject / delta +12 bytes | address calculation | O50 | unspecified | O54 | unspecified | 3 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 48 |
| address expression / delta +8 bytes | address calculation | O22 | unspecified | O23 | unspecified | 0 | `true` | must | 7 |
| address expression / delta +8 bytes | address calculation | O22 | unspecified | O23 | unspecified | 1 | `(true && value:v6[unique:slot3:4] == const:1:4)` | must | 7 |
| address expression / delta +12 bytes | address calculation | O22 | unspecified | O26 | unspecified | 10 | `(true && value:v6[unique:slot3:4] == const:1:4)` | must | 12 |
| address expression / delta +12 bytes | address calculation | O22 | unspecified | O26 | unspecified | 11 | `(true && value:v6[unique:slot3:4] == const:1:4)` | must | 12 |
| address expression / delta +8 bytes | address calculation | O50 | unspecified | O51 | unspecified | 2 | `true` | must | 42 |
| address expression / delta +8 bytes | address calculation | O50 | unspecified | O51 | unspecified | 3 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 42 |
| address expression / delta +12 bytes | address calculation | O50 | unspecified | O54 | unspecified | 14 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 47 |
| address expression / delta +12 bytes | address calculation | O50 | unspecified | O54 | unspecified | 15 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 47 |
| subobject / delta +8 bytes | address calculation | O22 | unspecified | O23 | unspecified | 0 | `true` | must | 7 |
| subobject / delta +8 bytes | address calculation | O22 | unspecified | O23 | unspecified | 1 | `(true && value:v6[unique:slot3:4] == const:1:4)` | must | 7 |
| subobject / delta +12 bytes | address calculation | O22 | unspecified | O26 | unspecified | 10 | `(true && value:v6[unique:slot3:4] == const:1:4)` | must | 12 |
| subobject / delta +12 bytes | address calculation | O22 | unspecified | O26 | unspecified | 11 | `(true && value:v6[unique:slot3:4] == const:1:4)` | must | 12 |
| subobject / delta +8 bytes | address calculation | O50 | unspecified | O51 | unspecified | 2 | `true` | must | 42 |
| subobject / delta +8 bytes | address calculation | O50 | unspecified | O51 | unspecified | 3 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 42 |
| subobject / delta +12 bytes | address calculation | O50 | unspecified | O54 | unspecified | 14 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 47 |
| subobject / delta +12 bytes | address calculation | O50 | unspecified | O54 | unspecified | 15 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 47 |
| type assignability | unspecified | O39 | unspecified | O55 | unspecified | 16 | `(true && value:v6[unique:slot3:4] == const:1:4)` | may | - |

## Independent machine oracle

### MUST

- The reader's tag and payload accesses use one formal index and 0x20-byte element stride.
- The relay and caller projections retain each exact callsite index occurrence and both call hops.
- Only the i route has MAY type-assignability support from the caller STORE to the reader LOAD.

### MAY

- The j invocation occurs under the caller's i branch, but equal stride does not prove that j selects i.

### MUST NOT

- The composed route creates no SameObject, SameType, or ExactBits fact.

## Unresolved frontiers

- **no_caller_for_implicit_entry** at `guarded_affine_array_projection_caller/O10`: Backward transparent value flow could not reach a complete source for the stored value.
- **guarded_interprocedural_field_slot_type_constraint_unsupported** at `guarded_affine_array_payload_reader/V6` / G11: An exact projected field crosses a function-local guard that the complete typed caller context does not prove after rebasing exact field operands and full-width scalar ABI operands across every call hop. Scalar argument mappings must be unique for the exact callsite and invocation context. Field and call-boundary provenance remain available, but field-slot type compatibility is withheld. Guard normalization detail: caller context does not imply a required source guard.
