# RegularTypeGraphGuardedAffineArrayCallProjection

The caller guards and writes element i, then invokes one helper with i and another time with j. The semantic report must show the exact affine-index substitutions, retain the matching guarded field-slot relation, and leave the unrelated j route explicitly unresolved rather than importing i's guard.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `guarded-affine-array-call-projection-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 2 / 24 / 37 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 4 / 1 |
| Current memory-state facts | 0 |
| Call input / return queries | 4 / 1 |
| Relations / fields / type uses / frontiers | 68 / 8 / 56 / 2 |
| Source instructions / exact encodings / observed bytes | 14 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `guarded_affine_array_projection_caller` | 0 / 11 | 0 B | partial | `unavailable` | 0 |
| `guarded_affine_array_payload_reader` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `guarded_affine_array_projection_caller` at `ram:0x9e6000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `guarded_affine_array_payload_reader` at `ram:0x9e7000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function guarded_affine_array_projection_caller

Entry: `ram:0x9e6000`; graph revision: 1; operations: 15; values: 22.

### Independent source-model oracle

```c
struct Element { unsigned int reserved[2]; unsigned int tag; unsigned int payload; };
unsigned int caller(Element *base, unsigned int i, unsigned int j, unsigned int value) {
    if (base[i].tag == 1) {
        base[i].payload = value;
        unsigned int a = read_guarded_payload(base, i);
        unsigned int b = read_guarded_payload(base, j);
        return a + b;
    }
    return 0;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e6000 | 0 | COPY | register:0x30:8 | register:0x8:8 |
| ram:0x9e6001 | 0 | COPY | unique:0x9e6100:4 | register:0x40:4 |
| ram:0x9e6002 | 0 | PTRADD | unique:0x9e6108:8 | register:0x8:8, register:0x10:4, const:0x20:8 |
| ram:0x9e6002 | 1 | INT_ADD | unique:0x9e6110:8 | unique:0x9e6108:8, const:0x8:8 |
| ram:0x9e6002 | 2 | LOAD | unique:0x9e6118:4 | const:0x1:8, unique:0x9e6110:8 |
| ram:0x9e6002 | 3 | INT_EQUAL | unique:0x9e6120:1 | unique:0x9e6118:4, const:0x1:4 |
| ram:0x9e6002 | 4 | CBRANCH | - | const:0x9e6005:8, unique:0x9e6120:1 |
| ram:0x9e6003 | 0 | RETURN | - | const:0x0:4 |
| ram:0x9e6005 | 0 | INT_ADD | unique:0x9e6128:8 | unique:0x9e6108:8, const:0xc:8 |
| ram:0x9e6006 | 0 | STORE | - | const:0x1:8, unique:0x9e6128:8, register:0x48:4 |
| ram:0x9e6007 | 0 | CALL | - | const:0x9e7000:8 |
| ram:0x9e6008 | 0 | COPY | register:0x8:8 | register:0x30:8 |
| ram:0x9e6009 | 0 | COPY | register:0x10:4 | unique:0x9e6100:4 |
| ram:0x9e600a | 0 | CALL | - | const:0x9e7000:8 |
| ram:0x9e600b | 0 | RETURN | - | const:0x0:4 |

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
| 2 | 1 | 3 | `value:v6[unique:10379544:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v6[unique:10379544:4] != const:1:4` | no |
| 4 | 3 | 4 | `true` | no |
| 5 | 4 | 5 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 5 | 4 bytes | read | 8 | no |
| 2 | 10 | 4 bytes | write | 12 | no |

## Function guarded_affine_array_payload_reader

Entry: `ram:0x9e7000`; graph revision: 2; operations: 9; values: 15.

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
| ram:0x9e7000 | 0 | PTRADD | unique:0x9e7100:8 | register:0x8:8, register:0x10:4, const:0x20:8 |
| ram:0x9e7000 | 1 | INT_ADD | unique:0x9e7108:8 | unique:0x9e7100:8, const:0x8:8 |
| ram:0x9e7000 | 2 | LOAD | unique:0x9e7110:4 | const:0x1:8, unique:0x9e7108:8 |
| ram:0x9e7000 | 3 | INT_EQUAL | unique:0x9e7118:1 | unique:0x9e7110:4, const:0x1:4 |
| ram:0x9e7000 | 4 | CBRANCH | - | const:0x9e7002:8, unique:0x9e7118:1 |
| ram:0x9e7001 | 0 | RETURN | - | const:0x0:4 |
| ram:0x9e7002 | 0 | INT_ADD | unique:0x9e7120:8 | unique:0x9e7100:8, const:0xc:8 |
| ram:0x9e7002 | 1 | LOAD | unique:0x9e7128:4 | const:0x1:8, unique:0x9e7120:8 |
| ram:0x9e7002 | 2 | RETURN | - | unique:0x9e7128:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F1([function entry])
  B_F1_1["block 1"]
  B_F1_2["block 2"]
  B_F1_3["block 3"]
  ENTRY_F1 -->|entry e1| B_F1_1
  B_F1_1 -->|e2 / guarded| B_F1_3
  B_F1_1 -->|e3 / guarded| B_F1_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v3[unique:10383632:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v3[unique:10383632:4] != const:1:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 4 bytes | read | 8 | no |
| 2 | 8 | 4 bytes | read | 12 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O15 (F0/V1), O23 (F0/V9) |
| 1 | O16 (F0/V2), O25 (F0/V11) |
| 2 | O17 (F0/V3), O24 (F0/V10), O26 (F0/V12) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O15, O23 | `copy.same-width.bits.v1` |
| 1 | O16, O25 | `copy.same-width.bits.v1` |
| 2 | O17, O24, O26 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access | O27 * 32 | read | integer (32 bits, must) | `true` | must | machine observation |
| G0 | 8 | 4 bytes | whole access | O27 * 32 | read | integer (32 bits, must) | `value:v6[unique:10379544:4] == const:1:4` | may | prior row #2 / original machine field #2 / source guard context C2 `true` via call O11 / actual O11 / delta 0 |
| G0 | 8 | 4 bytes | whole access | O24 * 32 | read | integer (32 bits, must) | `(true && value:v6[unique:10379544:4] == const:1:4)` | may | prior row #2 / original machine field #2 / source guard context C2 `true` via call O14 / actual O9 / delta 0 |
| G0 | 12 | 4 bytes | whole access | O27 * 32 | read | unknown (no typed use) | `(value:v6[unique:10379544:4] == const:1:4) && ((true && value:v3[unique:slot2:4] == const:1:4))` | may | prior row #3 / original machine field #3 / source guard context C16 `(true && value:v3[unique:slot2:4] == const:1:4)` via call O11 / actual O11 / delta 0 |
| G0 | 12 | 4 bytes | whole access | O24 * 32 | read | unknown (no typed use) | `((true && value:v6[unique:10379544:4] == const:1:4)) && ((true && value:v3[unique:slot2:4] == const:1:4))` | may | prior row #3 / original machine field #3 / source guard context C16 `(true && value:v3[unique:slot2:4] == const:1:4)` via call O14 / actual O9 / delta 0 |
| G0 | 12 | 4 bytes | whole access | O27 * 32 | write | unknown (no typed use) | `(true && value:v6[unique:slot3:4] == const:1:4)` | must | machine observation |
| G1 | 8 | 4 bytes | whole access | O53 * 32 | read | integer (32 bits, must) | `true` | must | machine observation |
| G1 | 12 | 4 bytes | whole access | O53 * 32 | read | unknown (no typed use) | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 2 | yes | +0x8/4B strides{32} / R / integer<br>+0xc/4B strides{32} / RW | F0, F1, F4, F5, F6, F7 |
| S1 | G1 | 2 | yes | +0x8/4B strides{32} / R / integer<br>+0xc/4B strides{32} / R | F2, F3 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O25 (guarded_affine_array_projection_caller / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O4 (guarded_affine_array_projection_caller / op5)` |
| `O25 (guarded_affine_array_projection_caller / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O4 (guarded_affine_array_projection_caller / op5)` |
| `O19 (guarded_affine_array_projection_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O4 (guarded_affine_array_projection_caller / op5)` |
| `O19 (guarded_affine_array_projection_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O4 (guarded_affine_array_projection_caller / op5)` |
| `O25 (guarded_affine_array_projection_caller / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O9 (guarded_affine_array_projection_caller / op10)` |
| `O25 (guarded_affine_array_projection_caller / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O9 (guarded_affine_array_projection_caller / op10)` |
| `O22 (guarded_affine_array_projection_caller / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O9 (guarded_affine_array_projection_caller / op10)` |
| `O22 (guarded_affine_array_projection_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O9 (guarded_affine_array_projection_caller / op10)` |
| `O52 (guarded_affine_array_payload_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O39 (guarded_affine_array_payload_reader / op3)` |
| `O52 (guarded_affine_array_payload_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O39 (guarded_affine_array_payload_reader / op3)` |
| `O47 (guarded_affine_array_payload_reader / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O39 (guarded_affine_array_payload_reader / op3)` |
| `O47 (guarded_affine_array_payload_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O39 (guarded_affine_array_payload_reader / op3)` |
| `O52 (guarded_affine_array_payload_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O44 (guarded_affine_array_payload_reader / op8)` |
| `O52 (guarded_affine_array_payload_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O44 (guarded_affine_array_payload_reader / op8)` |
| `O50 (guarded_affine_array_payload_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O44 (guarded_affine_array_payload_reader / op8)` |
| `O50 (guarded_affine_array_payload_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O44 (guarded_affine_array_payload_reader / op8)` |
| `O21 (guarded_affine_array_projection_caller / V7)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O5 (guarded_affine_array_projection_caller / op6)` |
| `O20 (guarded_affine_array_projection_caller / V6)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O5 (guarded_affine_array_projection_caller / op6)` |
| `O21 (guarded_affine_array_projection_caller / V7)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O6 (guarded_affine_array_projection_caller / op7)` |
| `O49 (guarded_affine_array_payload_reader / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O40 (guarded_affine_array_payload_reader / op4)` |
| `O48 (guarded_affine_array_payload_reader / V3)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O40 (guarded_affine_array_payload_reader / op4)` |
| `O49 (guarded_affine_array_payload_reader / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O41 (guarded_affine_array_payload_reader / op5)` |
| `O19 (guarded_affine_array_projection_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O4 (guarded_affine_array_projection_caller / op5)` |
| `O22 (guarded_affine_array_projection_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O9 (guarded_affine_array_projection_caller / op10)` |
| `O36 (guarded_affine_array_projection_caller / V22)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O10 (guarded_affine_array_projection_caller / op11)` |
| `O36 (guarded_affine_array_projection_caller / V22)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O13 (guarded_affine_array_projection_caller / op14)` |
| `O47 (guarded_affine_array_payload_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O39 (guarded_affine_array_payload_reader / op3)` |
| `O50 (guarded_affine_array_payload_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O44 (guarded_affine_array_payload_reader / op8)` |
| `O16 (guarded_affine_array_projection_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O0 (guarded_affine_array_projection_caller / op1)` |
| `O52 (guarded_affine_array_payload_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-2f240b4b1b09f3d7b6bf310854fc33ee76496900c037aa5d40aa553609da1d52,op=11) && (value:v6[unique:slot3:4] == const:1:4)` | `O10 (guarded_affine_array_projection_caller / op11)` |
| `O18 (guarded_affine_array_projection_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O4 (guarded_affine_array_projection_caller / op5)` |
| `O16 (guarded_affine_array_projection_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O0 (guarded_affine_array_projection_caller / op1)` |
| `O18 (guarded_affine_array_projection_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O9 (guarded_affine_array_projection_caller / op10)` |
| `O25 (guarded_affine_array_projection_caller / V11)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-2f240b4b1b09f3d7b6bf310854fc33ee76496900c037aa5d40aa553609da1d52,op=11) && (value:v6[unique:slot3:4] == const:1:4)` | `O10 (guarded_affine_array_projection_caller / op11)` |
| `O23 (guarded_affine_array_projection_caller / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-2f240b4b1b09f3d7b6bf310854fc33ee76496900c037aa5d40aa553609da1d52,op=14) && ((true && value:v6[unique:slot3:4] == const:1:4))` | `O13 (guarded_affine_array_projection_caller / op14)` |
| `O46 (guarded_affine_array_payload_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O39 (guarded_affine_array_payload_reader / op3)` |
| `O46 (guarded_affine_array_payload_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O44 (guarded_affine_array_payload_reader / op8)` |
| `O18 (guarded_affine_array_projection_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O4 (guarded_affine_array_projection_caller / op5)` |
| `O18 (guarded_affine_array_projection_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O9 (guarded_affine_array_projection_caller / op10)` |
| `O46 (guarded_affine_array_payload_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O39 (guarded_affine_array_payload_reader / op3)` |
| `O46 (guarded_affine_array_payload_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O44 (guarded_affine_array_payload_reader / op8)` |
| `O15 (guarded_affine_array_projection_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-2f240b4b1b09f3d7b6bf310854fc33ee76496900c037aa5d40aa553609da1d52,op=11) && ((target(guarded_affine_array_payload_reader@ram:10383360) && value:v6[unique:slot3:4] == const:1:4))` | `O10 (guarded_affine_array_projection_caller / op11)` |
| `O15 (guarded_affine_array_projection_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C6 / `callsite(psm-function-sha256-v1-2f240b4b1b09f3d7b6bf310854fc33ee76496900c037aa5d40aa553609da1d52,op=14) && ((true && value:v6[unique:slot3:4] == const:1:4))` | `O11 (guarded_affine_array_projection_caller / op12)` |
| `O23 (guarded_affine_array_projection_caller / V9)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-2f240b4b1b09f3d7b6bf310854fc33ee76496900c037aa5d40aa553609da1d52,op=11) && ((target(guarded_affine_array_payload_reader@ram:10383360) && value:v6[unique:slot3:4] == const:1:4))` | `O11 (guarded_affine_array_projection_caller / op12)` |
| `O16 (guarded_affine_array_projection_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-2f240b4b1b09f3d7b6bf310854fc33ee76496900c037aa5d40aa553609da1d52,op=11) && ((target(guarded_affine_array_payload_reader@ram:10383360) && value:v6[unique:slot3:4] == const:1:4))` | `O10 (guarded_affine_array_projection_caller / op11)` |
| `O52 (guarded_affine_array_payload_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | may | C6 / `callsite(psm-function-sha256-v1-2f240b4b1b09f3d7b6bf310854fc33ee76496900c037aa5d40aa553609da1d52,op=14) && ((true && value:v6[unique:slot3:4] == const:1:4))` | `O13 (guarded_affine_array_projection_caller / op14)` |
| `O25 (guarded_affine_array_projection_caller / V11)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-2f240b4b1b09f3d7b6bf310854fc33ee76496900c037aa5d40aa553609da1d52,op=11) && ((target(guarded_affine_array_payload_reader@ram:10383360) && value:v6[unique:slot3:4] == const:1:4))` | `O0 (guarded_affine_array_projection_caller / op1)` |
| `O18 (guarded_affine_array_projection_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C9 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O8 (guarded_affine_array_projection_caller / op9)` |
| `O18 (guarded_affine_array_projection_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C10 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O8 (guarded_affine_array_projection_caller / op9)` |
| `O46 (guarded_affine_array_payload_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O43 (guarded_affine_array_payload_reader / op7)` |
| `O46 (guarded_affine_array_payload_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C14 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O43 (guarded_affine_array_payload_reader / op7)` |
| `O18 (guarded_affine_array_projection_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O3 (guarded_affine_array_projection_caller / op4)` |
| `O18 (guarded_affine_array_projection_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C9 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O8 (guarded_affine_array_projection_caller / op9)` |
| `O18 (guarded_affine_array_projection_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C10 / `(true && value:v6[unique:slot3:4] == const:1:4)` | `O8 (guarded_affine_array_projection_caller / op9)` |
| `O46 (guarded_affine_array_payload_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C13 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O43 (guarded_affine_array_payload_reader / op7)` |
| `O46 (guarded_affine_array_payload_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C14 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O43 (guarded_affine_array_payload_reader / op7)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #2 / local observation / guarded_affine_array_payload_reader / G1 +0x8 / 4 bytes / operation guarded_affine_array_payload_reader O3 / index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O53 (guarded_affine_array_payload_reader / V8)) * +0x20 bytes / original guard C2 `true` | field #4 / guarded_affine_array_projection_caller / G0 +0x8 / 4 bytes (delta +0x0, may; index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O27 (guarded_affine_array_projection_caller / V13)) * +0x20 bytes; context C17: value:v6[unique:10379544:4] == const:1:4) | guarded_affine_array_projection_caller O11 -> guarded_affine_array_payload_reader O7 | C4 / guarded_affine_array_projection_caller / `callsite(psm-function-sha256-v1-2f240b4b1b09f3d7b6bf310854fc33ee76496900c037aa5d40aa553609da1d52,op=11) && (value:v6[unique:slot3:4] == const:1:4)` |
| field #2 / local observation / guarded_affine_array_payload_reader / G1 +0x8 / 4 bytes / operation guarded_affine_array_payload_reader O3 / index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O53 (guarded_affine_array_payload_reader / V8)) * +0x20 bytes / original guard C2 `true` | field #5 / guarded_affine_array_projection_caller / G0 +0x8 / 4 bytes (delta +0x0, may; index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O24 (guarded_affine_array_projection_caller / V10)) * +0x20 bytes; context C18: (true && value:v6[unique:10379544:4] == const:1:4)) | guarded_affine_array_projection_caller O9 -> guarded_affine_array_payload_reader O7 | C6 / guarded_affine_array_projection_caller / `callsite(psm-function-sha256-v1-2f240b4b1b09f3d7b6bf310854fc33ee76496900c037aa5d40aa553609da1d52,op=14) && ((true && value:v6[unique:slot3:4] == const:1:4))` |
| field #3 / local observation / guarded_affine_array_payload_reader / G1 +0xc / 4 bytes / operation guarded_affine_array_payload_reader O8 / index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O53 (guarded_affine_array_payload_reader / V8)) * +0x20 bytes / original guard C16 `(true && value:v3[unique:slot2:4] == const:1:4)` | field #6 / guarded_affine_array_projection_caller / G0 +0xc / 4 bytes (delta +0x0, may; index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O27 (guarded_affine_array_projection_caller / V13)) * +0x20 bytes; context C19: (value:v6[unique:10379544:4] == const:1:4) && ((true && value:v3[unique:slot2:4] == const:1:4))) | guarded_affine_array_projection_caller O11 -> guarded_affine_array_payload_reader O7 | C4 / guarded_affine_array_projection_caller / `callsite(psm-function-sha256-v1-2f240b4b1b09f3d7b6bf310854fc33ee76496900c037aa5d40aa553609da1d52,op=11) && (value:v6[unique:slot3:4] == const:1:4)` |
| field #3 / local observation / guarded_affine_array_payload_reader / G1 +0xc / 4 bytes / operation guarded_affine_array_payload_reader O8 / index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O53 (guarded_affine_array_payload_reader / V8)) * +0x20 bytes / original guard C16 `(true && value:v3[unique:slot2:4] == const:1:4)` | field #7 / guarded_affine_array_projection_caller / G0 +0xc / 4 bytes (delta +0x0, may; index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O24 (guarded_affine_array_projection_caller / V10)) * +0x20 bytes; context C20: ((true && value:v6[unique:10379544:4] == const:1:4)) && ((true && value:v3[unique:slot2:4] == const:1:4))) | guarded_affine_array_projection_caller O9 -> guarded_affine_array_payload_reader O7 | C6 / guarded_affine_array_projection_caller / `callsite(psm-function-sha256-v1-2f240b4b1b09f3d7b6bf310854fc33ee76496900c037aa5d40aa553609da1d52,op=14) && ((true && value:v6[unique:slot3:4] == const:1:4))` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e2 | `==` | O20 (32) | O31 (32) | O5 | may |
| C3 | 0 | yes | F1 | - | B1 | e2 | `==` | O48 (32) | O57 (32) | O40 | may |
| C4 | 0 | yes | F0 | O20 | B1 | e2 | `==` | O20 (32) | O31 (32) | O5 | may |
| C5 | 0 | yes | F0 | O20 | B1 | e2 | `==` | O20 (32) | O31 (32) | O5 | may |
| C6 | 0 | yes | F0 | O20 | B1 | e2 | `==` | O20 (32) | O31 (32) | O5 | may |
| C8 | 0 | yes | F0 | - | B1 | e2 | `==` | O20 (32) | O31 (32) | O5 | may |
| C9 | 0 | yes | F0 | - | B1 | e2 | `==` | O20 (32) | O31 (32) | O5 | may |
| C10 | 0 | yes | F0 | - | B1 | e2 | `==` | O20 (32) | O31 (32) | O5 | may |
| C12 | 0 | yes | F1 | - | B1 | e2 | `==` | O48 (32) | O57 (32) | O40 | may |
| C13 | 0 | yes | F1 | - | B1 | e2 | `==` | O48 (32) | O57 (32) | O40 | may |
| C14 | 0 | yes | F1 | - | B1 | e2 | `==` | O48 (32) | O57 (32) | O40 | may |
| C15 | 0 | yes | F0 | O25 | B1 | e2 | `==` | O20 (32) | O31 (32) | O5 | may |
| C16 | 0 | yes | F1 | O52 | B1 | e2 | `==` | O48 (32) | O57 (32) | O40 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C17 | C2 | guarded_affine_array_payload_reader / F1 | `true` |
| C17 | C4 | guarded_affine_array_projection_caller / F0 | `callsite(psm-function-sha256-v1-2f240b4b1b09f3d7b6bf310854fc33ee76496900c037aa5d40aa553609da1d52,op=11) && (value:v6[unique:slot3:4] == const:1:4)` |
| C18 | C2 | guarded_affine_array_payload_reader / F1 | `true` |
| C18 | C6 | guarded_affine_array_projection_caller / F0 | `callsite(psm-function-sha256-v1-2f240b4b1b09f3d7b6bf310854fc33ee76496900c037aa5d40aa553609da1d52,op=14) && ((true && value:v6[unique:slot3:4] == const:1:4))` |
| C19 | C4 | guarded_affine_array_projection_caller / F0 | `callsite(psm-function-sha256-v1-2f240b4b1b09f3d7b6bf310854fc33ee76496900c037aa5d40aa553609da1d52,op=11) && (value:v6[unique:slot3:4] == const:1:4)` |
| C19 | C16 | guarded_affine_array_payload_reader / F1 | `(true && value:v3[unique:slot2:4] == const:1:4)` |
| C20 | C6 | guarded_affine_array_projection_caller / F0 | `callsite(psm-function-sha256-v1-2f240b4b1b09f3d7b6bf310854fc33ee76496900c037aa5d40aa553609da1d52,op=14) && ((true && value:v6[unique:slot3:4] == const:1:4))` |
| C20 | C16 | guarded_affine_array_payload_reader / F1 | `(true && value:v3[unique:slot2:4] == const:1:4)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O15["F0 / V1"]
  O16["F0 / V2"]
  O17["F0 / V3"]
  O18["F0 / V4"]
  O19["F0 / V5"]
  O20["F0 / V6"]
  O21["F0 / V7"]
  O22["F0 / V8"]
  O23["F0 / V9"]
  O24["F0 / V10"]
  O25["F0 / V11"]
  O26["F0 / V12"]
  O27["F0 / V13"]
  O28["F0 / V14"]
  O29["F0 / V15"]
  O30["F0 / V16"]
  O31["F0 / V17"]
  O34["F0 / V20"]
  O35["F0 / V21"]
  O46["F1 / V1"]
  O47["F1 / V2"]
  O48["F1 / V3"]
  O49["F1 / V4"]
  O50["F1 / V5"]
  O51["F1 / V6"]
  O52["F1 / V7"]
  O53["F1 / V8"]
  O54["F1 / V9"]
  O55["F1 / V10"]
  O56["F1 / V11"]
  O57["F1 / V12"]
  O60["F1 / V15"]
  O18 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O19
  O18 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O22
  O46 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O39| O47
  O46 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c3 / boundary O44| O50
  O25 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O16
  O26 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O1| O17
  O25 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O18
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O18
  O28 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O18
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O19
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O19
  O30 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O20
  O19 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O20
  O20 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O21
  O31 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O5| O21
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O22
  O34 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O22
  O15 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O11| O23
  O17 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O12| O24
  O52 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O37| O46
  O53 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O37| O46
  O54 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O37| O46
  O46 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O38| O47
  O55 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O38| O47
  O56 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O39| O48
  O47 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O39| O48
  O48 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O40| O49
  O57 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O40| O49
  O46 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O43| O50
  O60 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O43| O50
  O56 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O44| O51
  O50 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O44| O51
  O25 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O10| O52
  O25 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O10| O52
  O27 -.->|call argument / call argument transfer / 0..32 to 0..32 / c4 / boundary O10| O53
  O27 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c4 / boundary O10| O53
  O16 -.->|call return / call return transfer / 0..64 to 0..64 / c5 / boundary O10| O15
  O16 -.->|exact bits / call return transfer / 0..64 to 0..64 / c5 / boundary O10| O15
  O23 -.->|call argument / call argument transfer / 0..64 to 0..64 / c6 / boundary O13| O52
  O23 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c6 / boundary O13| O52
  O24 -.->|call argument / call argument transfer / 0..32 to 0..32 / c6 / boundary O13| O53
  O24 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c6 / boundary O13| O53
  O25 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O0| O16
  O15 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O11| O23
  O25 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O10| O52
  O16 -.->|same object / call return transfer / 0..64 to 0..64 / c5 / boundary O10| O15
  O23 -.->|same object / call argument transfer / 0..64 to 0..64 / c6 / boundary O13| O52
  O18 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O19
  O18 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O22
  O46 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O39| O47
  O46 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c3 / boundary O44| O50
  O18 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O19
  O18 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O3| O19
  O18 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c9 / boundary O8| O22
  O18 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c10 / boundary O8| O22
  O46 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O38| O47
  O46 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O38| O47
  O46 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c13 / boundary O43| O50
  O46 -->|address expression / delta +12 bytes / address calculation / unspecified to unspecified / c14 / boundary O43| O50
  O18 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O19
  O18 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O3| O19
  O18 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c9 / boundary O8| O22
  O18 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c10 / boundary O8| O22
  O46 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O38| O47
  O46 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c3 / boundary O38| O47
  O46 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c13 / boundary O43| O50
  O46 -->|subobject / delta +12 bytes / address calculation / unspecified to unspecified / c14 / boundary O43| O50
  O35 -.->|type assignability / unspecified / unspecified to unspecified / c15 / boundary none| O51
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O18 | unspecified | O19 | unspecified | 0 | `true` | must | 4 |
| address expression / delta +12 bytes | address calculation | O18 | unspecified | O22 | unspecified | 1 | `(true && value:v6[unique:slot3:4] == const:1:4)` | must | 9 |
| address expression / delta +8 bytes | address calculation | O46 | unspecified | O47 | unspecified | 2 | `true` | must | 39 |
| address expression / delta +12 bytes | address calculation | O46 | unspecified | O50 | unspecified | 3 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 44 |
| exact bits | exact identity | O25 | [0,64) | O16 | [0,64) | - | `true` | must | 0 |
| exact bits | exact identity | O26 | [0,32) | O17 | [0,32) | - | `true` | must | 1 |
| computed dependency | address calculation | O25 | unspecified | O18 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O27 | unspecified | O18 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O28 | unspecified | O18 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O18 | unspecified | O19 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O29 | unspecified | O19 | unspecified | - | `true` | may | 3 |
| computed dependency | memory load | O30 | unspecified | O20 | unspecified | - | `true` | may | 4 |
| computed dependency | memory load | O19 | unspecified | O20 | unspecified | - | `true` | may | 4 |
| computed dependency | computed | O20 | unspecified | O21 | unspecified | - | `true` | may | 5 |
| computed dependency | computed | O31 | unspecified | O21 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O18 | unspecified | O22 | unspecified | - | `true` | may | 8 |
| computed dependency | address calculation | O34 | unspecified | O22 | unspecified | - | `true` | may | 8 |
| exact bits | exact identity | O15 | [0,64) | O23 | [0,64) | - | `true` | must | 11 |
| exact bits | exact identity | O17 | [0,32) | O24 | [0,32) | - | `true` | must | 12 |
| computed dependency | address calculation | O52 | unspecified | O46 | unspecified | - | `true` | may | 37 |
| computed dependency | address calculation | O53 | unspecified | O46 | unspecified | - | `true` | may | 37 |
| computed dependency | address calculation | O54 | unspecified | O46 | unspecified | - | `true` | may | 37 |
| computed dependency | address calculation | O46 | unspecified | O47 | unspecified | - | `true` | may | 38 |
| computed dependency | address calculation | O55 | unspecified | O47 | unspecified | - | `true` | may | 38 |
| computed dependency | memory load | O56 | unspecified | O48 | unspecified | - | `true` | may | 39 |
| computed dependency | memory load | O47 | unspecified | O48 | unspecified | - | `true` | may | 39 |
| computed dependency | computed | O48 | unspecified | O49 | unspecified | - | `true` | may | 40 |
| computed dependency | computed | O57 | unspecified | O49 | unspecified | - | `true` | may | 40 |
| computed dependency | address calculation | O46 | unspecified | O50 | unspecified | - | `true` | may | 43 |
| computed dependency | address calculation | O60 | unspecified | O50 | unspecified | - | `true` | may | 43 |
| computed dependency | memory load | O56 | unspecified | O51 | unspecified | - | `true` | may | 44 |
| computed dependency | memory load | O50 | unspecified | O51 | unspecified | - | `true` | may | 44 |
| call argument | call argument transfer | O25 | [0,64) | O52 | [0,64) | 4 | `value:v6[unique:slot3:4] == const:1:4` | may | 10 |
| exact bits | call argument transfer | O25 | [0,64) | O52 | [0,64) | 4 | `value:v6[unique:slot3:4] == const:1:4` | may | 10 |
| call argument | call argument transfer | O27 | [0,32) | O53 | [0,32) | 4 | `value:v6[unique:slot3:4] == const:1:4` | may | 10 |
| exact bits | call argument transfer | O27 | [0,32) | O53 | [0,32) | 4 | `value:v6[unique:slot3:4] == const:1:4` | may | 10 |
| call return | call return transfer | O16 | [0,64) | O15 | [0,64) | 5 | `(target(guarded_affine_array_payload_reader@ram:10383360) && value:v6[unique:slot3:4] == const:1:4)` | may | 10 |
| exact bits | call return transfer | O16 | [0,64) | O15 | [0,64) | 5 | `(target(guarded_affine_array_payload_reader@ram:10383360) && value:v6[unique:slot3:4] == const:1:4)` | may | 10 |
| call argument | call argument transfer | O23 | [0,64) | O52 | [0,64) | 6 | `(true && value:v6[unique:slot3:4] == const:1:4)` | may | 13 |
| exact bits | call argument transfer | O23 | [0,64) | O52 | [0,64) | 6 | `(true && value:v6[unique:slot3:4] == const:1:4)` | may | 13 |
| call argument | call argument transfer | O24 | [0,32) | O53 | [0,32) | 6 | `(true && value:v6[unique:slot3:4] == const:1:4)` | may | 13 |
| exact bits | call argument transfer | O24 | [0,32) | O53 | [0,32) | 6 | `(true && value:v6[unique:slot3:4] == const:1:4)` | may | 13 |
| same object | exact identity | O25 | [0,64) | O16 | [0,64) | - | `true` | must | 0 |
| same object | exact identity | O15 | [0,64) | O23 | [0,64) | - | `true` | must | 11 |
| same object | call argument transfer | O25 | [0,64) | O52 | [0,64) | 4 | `value:v6[unique:slot3:4] == const:1:4` | may | 10 |
| same object | call return transfer | O16 | [0,64) | O15 | [0,64) | 5 | `(target(guarded_affine_array_payload_reader@ram:10383360) && value:v6[unique:slot3:4] == const:1:4)` | may | 10 |
| same object | call argument transfer | O23 | [0,64) | O52 | [0,64) | 6 | `(true && value:v6[unique:slot3:4] == const:1:4)` | may | 13 |
| subobject / delta +8 bytes | address calculation | O18 | unspecified | O19 | unspecified | 0 | `true` | must | 4 |
| subobject / delta +12 bytes | address calculation | O18 | unspecified | O22 | unspecified | 1 | `(true && value:v6[unique:slot3:4] == const:1:4)` | must | 9 |
| subobject / delta +8 bytes | address calculation | O46 | unspecified | O47 | unspecified | 2 | `true` | must | 39 |
| subobject / delta +12 bytes | address calculation | O46 | unspecified | O50 | unspecified | 3 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 44 |
| address expression / delta +8 bytes | address calculation | O18 | unspecified | O19 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +8 bytes | address calculation | O18 | unspecified | O19 | unspecified | 1 | `(true && value:v6[unique:slot3:4] == const:1:4)` | must | 3 |
| address expression / delta +12 bytes | address calculation | O18 | unspecified | O22 | unspecified | 9 | `(true && value:v6[unique:slot3:4] == const:1:4)` | must | 8 |
| address expression / delta +12 bytes | address calculation | O18 | unspecified | O22 | unspecified | 10 | `(true && value:v6[unique:slot3:4] == const:1:4)` | must | 8 |
| address expression / delta +8 bytes | address calculation | O46 | unspecified | O47 | unspecified | 2 | `true` | must | 38 |
| address expression / delta +8 bytes | address calculation | O46 | unspecified | O47 | unspecified | 3 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 38 |
| address expression / delta +12 bytes | address calculation | O46 | unspecified | O50 | unspecified | 13 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 43 |
| address expression / delta +12 bytes | address calculation | O46 | unspecified | O50 | unspecified | 14 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 43 |
| subobject / delta +8 bytes | address calculation | O18 | unspecified | O19 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +8 bytes | address calculation | O18 | unspecified | O19 | unspecified | 1 | `(true && value:v6[unique:slot3:4] == const:1:4)` | must | 3 |
| subobject / delta +12 bytes | address calculation | O18 | unspecified | O22 | unspecified | 9 | `(true && value:v6[unique:slot3:4] == const:1:4)` | must | 8 |
| subobject / delta +12 bytes | address calculation | O18 | unspecified | O22 | unspecified | 10 | `(true && value:v6[unique:slot3:4] == const:1:4)` | must | 8 |
| subobject / delta +8 bytes | address calculation | O46 | unspecified | O47 | unspecified | 2 | `true` | must | 38 |
| subobject / delta +8 bytes | address calculation | O46 | unspecified | O47 | unspecified | 3 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 38 |
| subobject / delta +12 bytes | address calculation | O46 | unspecified | O50 | unspecified | 13 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 43 |
| subobject / delta +12 bytes | address calculation | O46 | unspecified | O50 | unspecified | 14 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 43 |
| type assignability | unspecified | O35 | unspecified | O51 | unspecified | 15 | `(true && value:v6[unique:slot3:4] == const:1:4)` | may | - |

## Independent machine oracle

### MUST

- The callee's tag and payload reads use the same formal index and 0x20-byte element stride.
- The first call projects the helper payload onto caller element i and keeps the MAY STORE-to-LOAD type relation.
- The second call projects to element j but receives no field-slot relation from the caller's i-guard.

### MAY

- Equal array stride does not make i and j the same runtime element or discriminator value.

### MUST NOT

- No SameObject, SameType, or ExactBits fact is inferred from compatible guarded field shapes.

## Unresolved frontiers

- **no_caller_for_implicit_entry** at `guarded_affine_array_projection_caller/O10`: Backward transparent value flow could not reach a complete source for the stored value.
- **guarded_interprocedural_field_slot_type_constraint_unsupported** at `guarded_affine_array_payload_reader/V6` / G0: An exact projected field crosses a function-local guard that the complete typed caller context does not prove after rebasing exact field operands and full-width scalar ABI operands across every call hop. Scalar argument mappings must be unique for the exact callsite and invocation context. Field and call-boundary provenance remain available, but field-slot type compatibility is withheld. Guard normalization detail: rebased guard field belongs to another receiver or affine array element.
