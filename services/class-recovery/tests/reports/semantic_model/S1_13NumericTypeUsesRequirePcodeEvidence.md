# S1_13NumericTypeUsesRequirePcodeEvidence

Scalar type candidates come from typed Low P-code uses. Signed and unsigned comparisons keep one integer-bit candidate, a loaded payload becomes a pointer only where a guarded downstream access dereferences it, and a 128-bit memory container exposes only the scalar lanes actually consumed. A separate exact XMM0 vector return supplies vector-value evidence without implying a homogeneous vec4 layout.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `S1.13_scalar_type_uses_v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 3 / 37 / 59 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 7 / 1 |
| Current memory-state facts | 0 |
| Call input / return queries | 1 / 1 |
| Relations / fields / type uses / frontiers | 110 / 16 / 95 / 0 |
| Source instructions / exact encodings / observed bytes | 5 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `fx_numeric_uses` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `fx_numeric_simd` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `fx_vector_source` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `fx_numeric_uses` at `ram:0x832000` | little-endian | unknown | unknown |
| `fx_numeric_simd` at `ram:0x833000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `fx_vector_source` at `ram:0x834000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function fx_numeric_uses

Entry: `ram:0x832000`; graph revision: 1; operations: 20; values: 29.

### Independent source-model oracle

```c
struct NumericRecord { unsigned int raw_flags; float mass; double velocity; unsigned long long payload; };
void fx_numeric_uses(NumericRecord *p) {
    unsigned int flags = p->raw_flags;
    float mass = p->mass * 9.81f;
    double adjusted = p->velocity + 1.5;
    unsigned long long bits_plus_one = bit_cast<unsigned long long>(adjusted) + 1;
    (void)((int)flags < 0); (void)(flags < 7);
    if (p->payload != 0) { unsigned int child = *(unsigned int *)(p->payload + 4) + 1; (void)child; }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x832000 | 0 | INT_ADD | unique:0x832100:8 | register:0x8:8, const:0x0:8 |
| ram:0x832000 | 1 | LOAD | unique:0x832108:4 | const:0x1:8, unique:0x832100:8 |
| ram:0x832000 | 2 | INT_ADD | unique:0x832110:8 | register:0x8:8, const:0x4:8 |
| ram:0x832000 | 3 | LOAD | unique:0x832118:4 | const:0x1:8, unique:0x832110:8 |
| ram:0x832000 | 4 | INT_ADD | unique:0x832120:8 | register:0x8:8, const:0x8:8 |
| ram:0x832000 | 5 | LOAD | unique:0x832128:8 | const:0x1:8, unique:0x832120:8 |
| ram:0x832000 | 6 | INT_ADD | unique:0x832130:8 | register:0x8:8, const:0x10:8 |
| ram:0x832000 | 7 | LOAD | unique:0x832138:8 | const:0x1:8, unique:0x832130:8 |
| ram:0x832000 | 8 | FLOAT_MULT | unique:0x832140:4 | unique:0x832118:4, const:0x411cf5c3:4 |
| ram:0x832000 | 9 | FLOAT_ADD | unique:0x832148:8 | unique:0x832128:8, const:0x3ff8000000000000:8 |
| ram:0x832000 | 10 | INT_ADD | unique:0x832150:8 | unique:0x832148:8, const:0x1:8 |
| ram:0x832000 | 11 | INT_SLESS | unique:0x832158:1 | unique:0x832108:4, const:0x0:4 |
| ram:0x832000 | 12 | INT_LESS | unique:0x832160:1 | unique:0x832108:4, const:0x7:4 |
| ram:0x832000 | 13 | INT_NOTEQUAL | unique:0x832168:1 | unique:0x832138:8, const:0x0:8 |
| ram:0x832000 | 14 | CBRANCH | - | const:0x832002:8, unique:0x832168:1 |
| ram:0x832001 | 0 | RETURN | - | const:0x0:4 |
| ram:0x832002 | 0 | INT_ADD | unique:0x832170:8 | unique:0x832138:8, const:0x4:8 |
| ram:0x832002 | 1 | LOAD | unique:0x832178:4 | const:0x1:8, unique:0x832170:8 |
| ram:0x832002 | 2 | INT_ADD | unique:0x832180:4 | unique:0x832178:4, const:0x1:4 |
| ram:0x832002 | 3 | RETURN | - | const:0x0:4 |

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
| 2 | 1 | 3 | `value:v8[unique:8593720:8] != const:0:8` | no |
| 3 | 1 | 2 | `value:v8[unique:8593720:8] == const:0:8` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 0 | no |
| 2 | 4 | 4 bytes | read | 4 | no |
| 3 | 6 | 8 bytes | read | 8 | no |
| 4 | 8 | 8 bytes | read | 16 | no |
| 5 | 18 | 4 bytes | read | 4 | no |

## Function fx_numeric_simd

Entry: `ram:0x833000`; graph revision: 3; operations: 9; values: 16.

### Independent source-model oracle

```c
void fx_numeric_simd(unsigned char *p) {
    unsigned __int128 opaque = load128(p + 0x30); (void)opaque;
    unsigned __int128 returned = fx_vector_source(p);
    float lane0 = bit_cast<float>((unsigned int)returned) * 2.0f;
    unsigned int lane1 = (unsigned int)(returned >> 32) + 1;
    observe(lane0, lane1);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x833000 | 0 | INT_ADD | unique:0x833138:8 | register:0x8:8, const:0x30:8 |
| ram:0x833000 | 1 | LOAD | unique:0x833140:16 | const:0x1:8, unique:0x833138:8 |
| ram:0x833000 | 2 | CALL | - | const:0x834000:8 |
| ram:0x833000 | 3 | COPY | unique:0x833108:16 | register:0x100:16 |
| ram:0x833000 | 4 | SUBPIECE | unique:0x833118:4 | unique:0x833108:16, const:0x0:4 |
| ram:0x833000 | 5 | SUBPIECE | unique:0x833120:4 | unique:0x833108:16, const:0x4:4 |
| ram:0x833000 | 6 | FLOAT_MULT | unique:0x833128:4 | unique:0x833118:4, const:0x40000000:4 |
| ram:0x833000 | 7 | INT_ADD | unique:0x833130:4 | unique:0x833120:4, const:0x1:4 |
| ram:0x833000 | 8 | RETURN | - | const:0x0:4 |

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
| 1 | 2 | 16 bytes | read | 48 | no |

## Function fx_vector_source

Entry: `ram:0x834000`; graph revision: 2; operations: 8; values: 14.

### Independent source-model oracle

```c
vector_bits_128 fx_vector_source(unsigned char *p) {
    vector_bits_128 raw = load128(p + 0x20);
    float lane0 = bit_cast<float>((unsigned int)raw) * 2.0f;
    unsigned int lane1 = (unsigned int)(raw >> 32) + 1;
    observe(lane0, lane1);
    return raw;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x834000 | 0 | INT_ADD | unique:0x834100:8 | register:0x8:8, const:0x20:8 |
| ram:0x834000 | 1 | LOAD | unique:0x834108:16 | const:0x1:8, unique:0x834100:8 |
| ram:0x834000 | 2 | SUBPIECE | unique:0x834118:4 | unique:0x834108:16, const:0x0:4 |
| ram:0x834000 | 3 | SUBPIECE | unique:0x834120:4 | unique:0x834108:16, const:0x4:4 |
| ram:0x834000 | 4 | FLOAT_MULT | unique:0x834128:4 | unique:0x834118:4, const:0x40000000:4 |
| ram:0x834000 | 5 | INT_ADD | unique:0x834130:4 | unique:0x834120:4, const:0x1:4 |
| ram:0x834000 | 6 | COPY | register:0x100:16 | unique:0x834108:16 |
| ram:0x834000 | 7 | RETURN | - | const:0x0:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  ENTRY_F2 -->|entry e1| B_F2_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 16 bytes | read | 32 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O58 (F1/V1), O61 (F1/V4) |
| 1 | O83 (F2/V2), O88 (F2/V7) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O25, O29, O30 | `float.constant.quantity_update.v1`, `integer.constant.quantity_update.v1` |
| 1 | O35, O36 | `integer.constant.quantity_update.v1` |
| 2 | O58, O61 | `copy.same-width.bits.v1` |
| 3 | O63, O65 | `integer.constant.quantity_update.v1` |
| 4 | O83, O88 | `copy.same-width.bits.v1` |
| 5 | O85, O87 | `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 0 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G0 | 4 | 4 bytes | whole access |  | read | floating point (32 bits, must) | `true` | must | machine observation |
| G0 | 8 | 8 bytes | whole access |  | read | floating point (64 bits, must) | `true` | must | machine observation |
| G0 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C11: (true && value:v8[unique:slot7:8] != const:0:8))<br/>data pointer (64 bits, must, C1: (true && value:v8[unique:slot7:8] != const:0:8))<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G1 | 4 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(true && value:v8[unique:slot7:8] != const:0:8)` | must | machine observation |
| G2 | 32 | 16 bytes | whole access |  | read | floating point (subject bits [0,32), 32 bits, may, C5: callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600)))<br/>floating point (subject bits [0,32), 32 bits, must)<br/>integer (subject bits [32,64), 32 bits, may, C5: callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600)))<br/>integer (subject bits [32,64), 32 bits, must)<br/>vector value (128 bits, may, C5: callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600))) | `true` | may | prior row #6 / original machine field #6 / source guard context C3 `true` via call O3 / actual O9 / delta 0 |
| G2 | 32 | 16 bytes | memory[0,32) |  | read | floating point (32 logical bits, must)<br/>vector value (subject bits [0,32), 32 logical bits, 128-bit carrier, may, C5: callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600))) | `true` | may | prior row #8 / original machine field #8 / source guard context C3 `true` via call O3 / actual O9 / delta 0 |
| G2 | 32 | 16 bytes | memory[0,32) |  | read | floating point (32 logical bits, must) | `true` | may | prior row #10 / original machine field #10 / source guard context C3 `true` via call O3 / actual O9 / delta 0 |
| G2 | 32 | 16 bytes | value[0,32) -> memory[32,64) |  | read | integer (32 logical bits, must)<br/>vector value (subject bits [0,32), 32 logical bits, 128-bit carrier, may, C5: callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600))) | `true` | may | prior row #7 / original machine field #7 / source guard context C3 `true` via call O3 / actual O9 / delta 0 |
| G2 | 32 | 16 bytes | value[0,32) -> memory[32,64) |  | read | integer (32 logical bits, must) | `true` | may | prior row #9 / original machine field #9 / source guard context C3 `true` via call O3 / actual O9 / delta 0 |
| G2 | 48 | 16 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G3 | 32 | 16 bytes | whole access |  | read | floating point (subject bits [0,32), 32 bits, may, C5: callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600)))<br/>floating point (subject bits [0,32), 32 bits, must)<br/>integer (subject bits [32,64), 32 bits, may, C5: callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600)))<br/>integer (subject bits [32,64), 32 bits, must)<br/>vector value (128 bits, may, C5: callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600))) | `true` | must | machine observation |
| G3 | 32 | 16 bytes | memory[0,32) |  | read | floating point (32 logical bits, must)<br/>vector value (subject bits [0,32), 32 logical bits, 128-bit carrier, may, C5: callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600))) | `true` | may | machine observation |
| G3 | 32 | 16 bytes | memory[0,32) |  | read | floating point (32 logical bits, must) | `true` | must | machine observation |
| G3 | 32 | 16 bytes | value[0,32) -> memory[32,64) |  | read | integer (32 logical bits, must)<br/>vector value (subject bits [0,32), 32 logical bits, 128-bit carrier, may, C5: callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600))) | `true` | may | machine observation |
| G3 | 32 | 16 bytes | value[0,32) -> memory[32,64) |  | read | integer (32 logical bits, must) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 4 | yes | +0x0/4B / R / integer<br>+0x4/4B / R / floating point<br>+0x8/8B / R / floating point<br>+0x10/8B / R / data pointer | F0, F1, F2, F3 |
| S1 | G1 | 1 | yes | +0x4/4B / R / integer | F4 |
| S2 | G2 | 4 | yes | +0x20/16B / R / vector value<br>+0x20/16B memory[0,32) / R / floating point<br>+0x20/16B map{V[0,32)->M[32,64)} / R / integer<br>+0x30/16B / R | F5, F11, F12, F13, F14, F15 |
| S3 | G3 | 3 | yes | +0x20/16B / R / vector value<br>+0x20/16B memory[0,32) / R / floating point<br>+0x20/16B map{V[0,32)->M[32,64)} / R / integer | F6, F7, F8, F9, F10 |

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
| `O37 (fx_numeric_uses / V18)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (fx_numeric_uses / op2)` |
| `O37 (fx_numeric_uses / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (fx_numeric_uses / op2)` |
| `O20 (fx_numeric_uses / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (fx_numeric_uses / op2)` |
| `O20 (fx_numeric_uses / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (fx_numeric_uses / op2)` |
| `O37 (fx_numeric_uses / V18)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (fx_numeric_uses / op4)` |
| `O37 (fx_numeric_uses / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (fx_numeric_uses / op4)` |
| `O22 (fx_numeric_uses / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (fx_numeric_uses / op4)` |
| `O22 (fx_numeric_uses / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (fx_numeric_uses / op4)` |
| `O37 (fx_numeric_uses / V18)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O5 (fx_numeric_uses / op6)` |
| `O37 (fx_numeric_uses / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O5 (fx_numeric_uses / op6)` |
| `O24 (fx_numeric_uses / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O5 (fx_numeric_uses / op6)` |
| `O24 (fx_numeric_uses / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O5 (fx_numeric_uses / op6)` |
| `O37 (fx_numeric_uses / V18)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O7 (fx_numeric_uses / op8)` |
| `O37 (fx_numeric_uses / V18)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O7 (fx_numeric_uses / op8)` |
| `O26 (fx_numeric_uses / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O7 (fx_numeric_uses / op8)` |
| `O26 (fx_numeric_uses / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O7 (fx_numeric_uses / op8)` |
| `O27 (fx_numeric_uses / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v8[unique:slot7:8] != const:0:8)` | `O17 (fx_numeric_uses / op18)` |
| `O27 (fx_numeric_uses / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v8[unique:slot7:8] != const:0:8)` | `O17 (fx_numeric_uses / op18)` |
| `O34 (fx_numeric_uses / V15)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v8[unique:slot7:8] != const:0:8)` | `O17 (fx_numeric_uses / op18)` |
| `O34 (fx_numeric_uses / V15)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v8[unique:slot7:8] != const:0:8)` | `O17 (fx_numeric_uses / op18)` |
| `O66 (fx_numeric_simd / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O50 (fx_numeric_simd / op2)` |
| `O66 (fx_numeric_simd / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O50 (fx_numeric_simd / op2)` |
| `O59 (fx_numeric_simd / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O50 (fx_numeric_simd / op2)` |
| `O59 (fx_numeric_simd / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O50 (fx_numeric_simd / op2)` |
| `O89 (fx_vector_source / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O75 (fx_vector_source / op2)` |
| `O89 (fx_vector_source / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O75 (fx_vector_source / op2)` |
| `O82 (fx_vector_source / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O75 (fx_vector_source / op2)` |
| `O82 (fx_vector_source / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O75 (fx_vector_source / op2)` |
| `O28 (fx_numeric_uses / V9)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O8 (fx_numeric_uses / op9)` |
| `O23 (fx_numeric_uses / V4)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O8 (fx_numeric_uses / op9)` |
| `O29 (fx_numeric_uses / V10)` | floating point | 64 bits | whole value | lower alternative | none | must | - | `O9 (fx_numeric_uses / op10)` |
| `O25 (fx_numeric_uses / V6)` | floating point | 64 bits | whole value | upper requirement | none | must | - | `O9 (fx_numeric_uses / op10)` |
| `O30 (fx_numeric_uses / V11)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O10 (fx_numeric_uses / op11)` |
| `O29 (fx_numeric_uses / V10)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O10 (fx_numeric_uses / op11)` |
| `O31 (fx_numeric_uses / V12)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O11 (fx_numeric_uses / op12)` |
| `O21 (fx_numeric_uses / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O11 (fx_numeric_uses / op12)` |
| `O32 (fx_numeric_uses / V13)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O12 (fx_numeric_uses / op13)` |
| `O21 (fx_numeric_uses / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O12 (fx_numeric_uses / op13)` |
| `O33 (fx_numeric_uses / V14)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O13 (fx_numeric_uses / op14)` |
| `O33 (fx_numeric_uses / V14)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O14 (fx_numeric_uses / op15)` |
| `O36 (fx_numeric_uses / V17)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O18 (fx_numeric_uses / op19)` |
| `O35 (fx_numeric_uses / V16)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O18 (fx_numeric_uses / op19)` |
| `O64 (fx_numeric_simd / V7)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O55 (fx_numeric_simd / op7)` |
| `O62 (fx_numeric_simd / V5)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O55 (fx_numeric_simd / op7)` |
| `O65 (fx_numeric_simd / V8)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O56 (fx_numeric_simd / op8)` |
| `O63 (fx_numeric_simd / V6)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O56 (fx_numeric_simd / op8)` |
| `O86 (fx_vector_source / V5)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O78 (fx_vector_source / op5)` |
| `O84 (fx_vector_source / V3)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O78 (fx_vector_source / op5)` |
| `O87 (fx_vector_source / V6)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O79 (fx_vector_source / op6)` |
| `O85 (fx_vector_source / V4)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O79 (fx_vector_source / op6)` |
| `O20 (fx_numeric_uses / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (fx_numeric_uses / op2)` |
| `O22 (fx_numeric_uses / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (fx_numeric_uses / op4)` |
| `O24 (fx_numeric_uses / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O5 (fx_numeric_uses / op6)` |
| `O26 (fx_numeric_uses / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O7 (fx_numeric_uses / op8)` |
| `O34 (fx_numeric_uses / V15)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v8[unique:slot7:8] != const:0:8)` | `O17 (fx_numeric_uses / op18)` |
| `O59 (fx_numeric_simd / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O50 (fx_numeric_simd / op2)` |
| `O69 (fx_numeric_simd / V12)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O51 (fx_numeric_simd / op3)` |
| `O82 (fx_vector_source / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O75 (fx_vector_source / op2)` |
| `O88 (fx_vector_source / V7)` | vector value | 128 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600))` | `O51 (fx_numeric_simd / op3)` |
| `O58 (fx_numeric_simd / V1)` | vector value | 128 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600))` | `O51 (fx_numeric_simd / op3)` |
| `O89 (fx_vector_source / V8)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (true)` | `O51 (fx_numeric_simd / op3)` |
| `O66 (fx_numeric_simd / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (true)` | `O51 (fx_numeric_simd / op3)` |
| `O37 (fx_numeric_uses / V18)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (fx_numeric_uses / op2)` |
| `O27 (fx_numeric_uses / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v8[unique:slot7:8] != const:0:8)` | `O17 (fx_numeric_uses / op18)` |
| `O66 (fx_numeric_simd / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O50 (fx_numeric_simd / op2)` |
| `O89 (fx_vector_source / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O75 (fx_vector_source / op2)` |
| `O82 (fx_vector_source / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `true` | `O75 (fx_vector_source / op2)` |
| `O66 (fx_numeric_simd / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (true)` | `O51 (fx_numeric_simd / op3)` |
| `O88 (fx_vector_source / V7)` | vector value | 128 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600))` | `O51 (fx_numeric_simd / op3)` |
| `O61 (fx_numeric_simd / V4)` | floating point | 32 bits | [0,32) | upper requirement | none | may | - | `O53 (fx_numeric_simd / op5)` |
| `O61 (fx_numeric_simd / V4)` | integer | 32 bits | [32,64) | upper requirement | none | may | - | `O54 (fx_numeric_simd / op6)` |
| `O83 (fx_vector_source / V2)` | floating point | 32 bits | [0,32) | upper requirement | none | must | - | `O76 (fx_vector_source / op3)` |
| `O83 (fx_vector_source / V2)` | integer | 32 bits | [32,64) | upper requirement | none | must | - | `O77 (fx_vector_source / op4)` |
| `O58 (fx_numeric_simd / V1)` | vector value | 128 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600))` | `O51 (fx_numeric_simd / op3)` |
| `O83 (fx_vector_source / V2)` | vector value | 128 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600))` | `O80 (fx_vector_source / op7)` |
| `O58 (fx_numeric_simd / V1)` | floating point | 32 bits | [0,32) | upper requirement | none | may | - | `O52 (fx_numeric_simd / op4)` |
| `O58 (fx_numeric_simd / V1)` | integer | 32 bits | [32,64) | upper requirement | none | may | - | `O52 (fx_numeric_simd / op4)` |
| `O61 (fx_numeric_simd / V4)` | vector value | 128 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600))` | `O52 (fx_numeric_simd / op4)` |
| `O88 (fx_vector_source / V7)` | floating point | 32 bits | [0,32) | upper requirement | none | may | - | `O51 (fx_numeric_simd / op3)` |
| `O88 (fx_vector_source / V7)` | floating point | 32 bits | [0,32) | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600))` | `O51 (fx_numeric_simd / op3)` |
| `O88 (fx_vector_source / V7)` | integer | 32 bits | [32,64) | upper requirement | none | may | - | `O51 (fx_numeric_simd / op3)` |
| `O88 (fx_vector_source / V7)` | integer | 32 bits | [32,64) | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600))` | `O51 (fx_numeric_simd / op3)` |
| `O62 (fx_numeric_simd / V5)` | vector value | 128 bits | [0,32); logical view `O61 (fx_numeric_simd / V4)` [0,32) | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600))` | `O53 (fx_numeric_simd / op5)` |
| `O63 (fx_numeric_simd / V6)` | vector value | 128 bits | [0,32); logical view `O61 (fx_numeric_simd / V4)` [32,64) | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600))` | `O54 (fx_numeric_simd / op6)` |
| `O83 (fx_vector_source / V2)` | floating point | 32 bits | [0,32) | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600))` | `O80 (fx_vector_source / op7)` |
| `O83 (fx_vector_source / V2)` | integer | 32 bits | [32,64) | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (target(fx_vector_source@ram:8601600))` | `O80 (fx_vector_source / op7)` |
| `O34 (fx_numeric_uses / V15)` | data pointer | 64 bits | whole value | lower alternative | none | must | C11 / `(true && value:v8[unique:slot7:8] != const:0:8)` | `O16 (fx_numeric_uses / op17)` |
| `O27 (fx_numeric_uses / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C11 / `(true && value:v8[unique:slot7:8] != const:0:8)` | `O16 (fx_numeric_uses / op17)` |
| `O59 (fx_numeric_simd / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (true)` | `O49 (fx_numeric_simd / op1)` |
| `O82 (fx_vector_source / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (true)` | `O74 (fx_vector_source / op1)` |
| `O89 (fx_vector_source / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (true)` | `O74 (fx_vector_source / op1)` |
| `O27 (fx_numeric_uses / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C11 / `(true && value:v8[unique:slot7:8] != const:0:8)` | `O16 (fx_numeric_uses / op17)` |
| `O89 (fx_vector_source / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (true)` | `O74 (fx_vector_source / op1)` |
| `O27 (fx_numeric_uses / V8)` | data pointer | unspecified | whole value | lower alternative | none | must | C0 / `true` | `O7 (fx_numeric_uses / op8)` |
| `O27 (fx_numeric_uses / V8)` | data pointer | unspecified | whole value | upper requirement | none | must | C0 / `true` | `O7 (fx_numeric_uses / op8)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #6 / local observation / fx_vector_source / G3 +0x20 / 16 bytes / operation fx_vector_source O2 / constant address / original guard C3 `true` | field #11 / fx_numeric_simd / G2 +0x20 / 16 bytes (delta +0x0, may; constant address; context C14: true) | fx_numeric_simd O9 -> fx_vector_source O8 | C4 / fx_numeric_simd / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (true)` |
| field #7 / local observation / fx_vector_source / G3 +0x20 / 16 bytes / operation fx_vector_source O2 / constant address / original guard C3 `true` | field #12 / fx_numeric_simd / G2 +0x20 / 16 bytes (delta +0x0, may; constant address; context C14: true) | fx_numeric_simd O9 -> fx_vector_source O8 | C4 / fx_numeric_simd / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (true)` |
| field #8 / local observation / fx_vector_source / G3 +0x20 / 16 bytes / operation fx_vector_source O2 / constant address / original guard C3 `true` | field #13 / fx_numeric_simd / G2 +0x20 / 16 bytes (delta +0x0, may; constant address; context C14: true) | fx_numeric_simd O9 -> fx_vector_source O8 | C4 / fx_numeric_simd / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (true)` |
| field #9 / local observation / fx_vector_source / G3 +0x20 / 16 bytes / operation fx_vector_source O2 / constant address / original guard C3 `true` | field #14 / fx_numeric_simd / G2 +0x20 / 16 bytes (delta +0x0, may; constant address; context C14: true) | fx_numeric_simd O9 -> fx_vector_source O8 | C4 / fx_numeric_simd / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (true)` |
| field #10 / local observation / fx_vector_source / G3 +0x20 / 16 bytes / operation fx_vector_source O2 / constant address / original guard C3 `true` | field #15 / fx_numeric_simd / G2 +0x20 / 16 bytes (delta +0x0, may; constant address; context C14: true) | fx_numeric_simd O9 -> fx_vector_source O8 | C4 / fx_numeric_simd / `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e2 | `!=` | O27 (64) | O38 (64) | O13 | may |
| C4 | 0 | yes | F1 | O89 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F1 | O58 | - | - | No typed atoms | - | - | - | - |
| C10 | 0 | yes | F0 | - | B1 | e2 | `!=` | O27 (64) | O38 (64) | O13 | may |
| C11 | 0 | yes | F0 | - | B1 | e2 | `!=` | O27 (64) | O38 (64) | O13 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C14 | C3 | fx_vector_source / F2 | `true` |
| C14 | C4 | fx_numeric_simd / F1 | `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O20["F0 / V1"]
  O21["F0 / V2"]
  O22["F0 / V3"]
  O23["F0 / V4"]
  O24["F0 / V5"]
  O25["F0 / V6"]
  O26["F0 / V7"]
  O27["F0 / V8"]
  O28["F0 / V9"]
  O29["F0 / V10"]
  O30["F0 / V11"]
  O31["F0 / V12"]
  O32["F0 / V13"]
  O33["F0 / V14"]
  O34["F0 / V15"]
  O35["F0 / V16"]
  O36["F0 / V17"]
  O37["F0 / V18"]
  O38["F0 / V19"]
  O39["F0 / V20"]
  O40["F0 / V21"]
  O41["F0 / V22"]
  O42["F0 / V23"]
  O43["F0 / V24"]
  O44["F0 / V25"]
  O45["F0 / V26"]
  O46["F0 / V27"]
  O48["F0 / V29"]
  O58["F1 / V1"]
  O59["F1 / V2"]
  O60["F1 / V3"]
  O61["F1 / V4"]
  O62["F1 / V5"]
  O63["F1 / V6"]
  O64["F1 / V7"]
  O65["F1 / V8"]
  O66["F1 / V9"]
  O67["F1 / V10"]
  O68["F1 / V11"]
  O70["F1 / V13"]
  O71["F1 / V14"]
  O72["F1 / V15"]
  O73["F1 / V16"]
  O82["F2 / V1"]
  O83["F2 / V2"]
  O84["F2 / V3"]
  O85["F2 / V4"]
  O86["F2 / V5"]
  O87["F2 / V6"]
  O88["F2 / V7"]
  O89["F2 / V8"]
  O90["F2 / V9"]
  O91["F2 / V10"]
  O92["F2 / V11"]
  O93["F2 / V12"]
  O94["F2 / V13"]
  O95["F2 / V14"]
  O37 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O20
  O37 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O22
  O37 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O24
  O37 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O7| O26
  O27 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O17| O34
  O66 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c2 / boundary O50| O59
  O89 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O75| O82
  O58 -.->|exact bits / exact identity / 0..128 to 0..128 / c- / boundary O52| O61
  O61 -.->|exact bits / extraction / 0..32 to 0..32 / c- / boundary O53| O62
  O61 -.->|exact bits / extraction / 32..64 to 0..32 / c- / boundary O54| O63
  O62 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O55| O64
  O63 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O56| O65
  O83 -->|exact bits / extraction / 0..32 to 0..32 / c- / boundary O76| O84
  O83 -->|exact bits / extraction / 32..64 to 0..32 / c- / boundary O77| O85
  O83 -->|exact bits / exact identity / 0..128 to 0..128 / c- / boundary O80| O88
  O84 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O78| O86
  O85 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O79| O87
  O88 -.->|exact bits / exact identity / 0..128 to 0..128 / c- / boundary O51| O58
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O20
  O38 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O20
  O39 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O21
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O21
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O22
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O22
  O39 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O3| O23
  O22 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O3| O23
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O24
  O41 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O24
  O39 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O5| O25
  O24 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O5| O25
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O26
  O42 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O26
  O39 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O27
  O26 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O27
  O23 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O8| O28
  O43 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O8| O28
  O25 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O29
  O25 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O9| O29
  O44 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O29
  O29 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O10| O30
  O29 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O10| O30
  O39 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O10| O30
  O21 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O11| O31
  O45 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O11| O31
  O21 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O12| O32
  O46 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O12| O32
  O27 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O13| O33
  O38 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O13| O33
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O34
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O34
  O39 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O17| O35
  O34 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O17| O35
  O35 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O18| O36
  O35 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O18| O36
  O48 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O18| O36
  O66 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O49| O59
  O67 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O49| O59
  O68 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O50| O60
  O59 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O50| O60
  O58 -->|exact bits / exact identity / 0..128 to 0..128 / c- / boundary O52| O61
  O61 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O53| O62
  O70 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O53| O62
  O61 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O54| O63
  O71 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O54| O63
  O62 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O55| O64
  O72 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O55| O64
  O63 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O56| O65
  O63 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O56| O65
  O73 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O56| O65
  O89 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O74| O82
  O90 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O74| O82
  O91 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O75| O83
  O82 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O75| O83
  O83 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O76| O84
  O92 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O76| O84
  O83 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O77| O85
  O93 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O77| O85
  O84 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O78| O86
  O94 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O78| O86
  O85 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O79| O87
  O85 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O79| O87
  O95 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O79| O87
  O66 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O51| O89
  O66 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O51| O89
  O88 -.->|call return / call return transfer / 0..128 to 0..128 / c5 / boundary O51| O58
  O88 -.->|exact bits / call return transfer / 0..128 to 0..128 / c5 / boundary O51| O58
  O66 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O51| O89
  O37 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O22
  O37 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O24
  O37 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O7| O26
  O27 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O17| O34
  O66 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c2 / boundary O50| O59
  O89 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O75| O82
  O37 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O20
  O37 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O22
  O37 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O24
  O37 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O26
  O27 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c11 / boundary O16| O34
  O66 -->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c2 / boundary O49| O59
  O66 -.->|address expression / delta +48 bytes / address calculation / unspecified to unspecified / c4 / boundary O49| O59
  O89 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O74| O82
  O89 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O74| O82
  O37 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O22
  O37 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O24
  O37 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O26
  O27 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c11 / boundary O16| O34
  O66 -->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c2 / boundary O49| O59
  O66 -.->|subobject / delta +48 bytes / address calculation / unspecified to unspecified / c4 / boundary O49| O59
  O89 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c3 / boundary O74| O82
  O89 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O74| O82
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +0 bytes | address calculation | O37 | unspecified | O20 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +4 bytes | address calculation | O37 | unspecified | O22 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +8 bytes | address calculation | O37 | unspecified | O24 | unspecified | 0 | `true` | must | 5 |
| address expression / delta +16 bytes | address calculation | O37 | unspecified | O26 | unspecified | 0 | `true` | must | 7 |
| address expression / delta +4 bytes | address calculation | O27 | unspecified | O34 | unspecified | 1 | `(true && value:v8[unique:slot7:8] != const:0:8)` | must | 17 |
| address expression / delta +48 bytes | address calculation | O66 | unspecified | O59 | unspecified | 2 | `true` | must | 50 |
| address expression / delta +32 bytes | address calculation | O89 | unspecified | O82 | unspecified | 3 | `true` | must | 75 |
| exact bits | exact identity | O58 | [0,128) | O61 | [0,128) | - | `true` | may | 52 |
| exact bits | extraction | O61 | [0,32) | O62 | [0,32) | - | `true` | may | 53 |
| exact bits | extraction | O61 | [32,64) | O63 | [0,32) | - | `true` | may | 54 |
| computed dependency | computed | O62 | [0,32) | O64 | [0,32) | - | `true` | may | 55 |
| computed dependency | computed | O63 | [0,32) | O65 | [0,32) | - | `true` | may | 56 |
| exact bits | extraction | O83 | [0,32) | O84 | [0,32) | - | `true` | must | 76 |
| exact bits | extraction | O83 | [32,64) | O85 | [0,32) | - | `true` | must | 77 |
| exact bits | exact identity | O83 | [0,128) | O88 | [0,128) | - | `true` | must | 80 |
| computed dependency | computed | O84 | [0,32) | O86 | [0,32) | - | `true` | must | 78 |
| computed dependency | computed | O85 | [0,32) | O87 | [0,32) | - | `true` | must | 79 |
| exact bits | exact identity | O88 | [0,128) | O58 | [0,128) | - | `true` | may | 51 |
| computed dependency | address calculation | O37 | unspecified | O20 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O38 | unspecified | O20 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O39 | unspecified | O21 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O20 | unspecified | O21 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O37 | unspecified | O22 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O40 | unspecified | O22 | unspecified | - | `true` | may | 2 |
| computed dependency | memory load | O39 | unspecified | O23 | unspecified | - | `true` | may | 3 |
| computed dependency | memory load | O22 | unspecified | O23 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O37 | unspecified | O24 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O41 | unspecified | O24 | unspecified | - | `true` | may | 4 |
| computed dependency | memory load | O39 | unspecified | O25 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O24 | unspecified | O25 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O37 | unspecified | O26 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O42 | unspecified | O26 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O39 | unspecified | O27 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O26 | unspecified | O27 | unspecified | - | `true` | may | 7 |
| computed dependency | computed | O23 | unspecified | O28 | unspecified | - | `true` | may | 8 |
| computed dependency | computed | O43 | unspecified | O28 | unspecified | - | `true` | may | 8 |
| computed dependency | computed | O25 | unspecified | O29 | unspecified | - | `true` | may | 9 |
| semantic quantity | computed | O25 | unspecified | O29 | unspecified | - | `true` | hypothesis | 9 |
| computed dependency | computed | O44 | unspecified | O29 | unspecified | - | `true` | may | 9 |
| computed dependency | computed | O29 | unspecified | O30 | unspecified | - | `true` | may | 10 |
| semantic quantity | computed | O29 | unspecified | O30 | unspecified | - | `true` | hypothesis | 10 |
| computed dependency | computed | O39 | unspecified | O30 | unspecified | - | `true` | may | 10 |
| computed dependency | computed | O21 | unspecified | O31 | unspecified | - | `true` | may | 11 |
| computed dependency | computed | O45 | unspecified | O31 | unspecified | - | `true` | may | 11 |
| computed dependency | computed | O21 | unspecified | O32 | unspecified | - | `true` | may | 12 |
| computed dependency | computed | O46 | unspecified | O32 | unspecified | - | `true` | may | 12 |
| computed dependency | computed | O27 | unspecified | O33 | unspecified | - | `true` | may | 13 |
| computed dependency | computed | O38 | unspecified | O33 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O27 | unspecified | O34 | unspecified | - | `true` | may | 16 |
| computed dependency | address calculation | O40 | unspecified | O34 | unspecified | - | `true` | may | 16 |
| computed dependency | memory load | O39 | unspecified | O35 | unspecified | - | `true` | may | 17 |
| computed dependency | memory load | O34 | unspecified | O35 | unspecified | - | `true` | may | 17 |
| computed dependency | computed | O35 | unspecified | O36 | unspecified | - | `true` | may | 18 |
| semantic quantity | computed | O35 | unspecified | O36 | unspecified | - | `true` | hypothesis | 18 |
| computed dependency | computed | O48 | unspecified | O36 | unspecified | - | `true` | may | 18 |
| computed dependency | address calculation | O66 | unspecified | O59 | unspecified | - | `true` | may | 49 |
| computed dependency | address calculation | O67 | unspecified | O59 | unspecified | - | `true` | may | 49 |
| computed dependency | memory load | O68 | unspecified | O60 | unspecified | - | `true` | may | 50 |
| computed dependency | memory load | O59 | unspecified | O60 | unspecified | - | `true` | may | 50 |
| exact bits | exact identity | O58 | [0,128) | O61 | [0,128) | - | `true` | must | 52 |
| computed dependency | extraction | O61 | unspecified | O62 | unspecified | - | `true` | may | 53 |
| computed dependency | extraction | O70 | unspecified | O62 | unspecified | - | `true` | may | 53 |
| computed dependency | extraction | O61 | unspecified | O63 | unspecified | - | `true` | may | 54 |
| computed dependency | extraction | O71 | unspecified | O63 | unspecified | - | `true` | may | 54 |
| computed dependency | computed | O62 | unspecified | O64 | unspecified | - | `true` | may | 55 |
| computed dependency | computed | O72 | unspecified | O64 | unspecified | - | `true` | may | 55 |
| computed dependency | computed | O63 | unspecified | O65 | unspecified | - | `true` | may | 56 |
| semantic quantity | computed | O63 | unspecified | O65 | unspecified | - | `true` | hypothesis | 56 |
| computed dependency | computed | O73 | unspecified | O65 | unspecified | - | `true` | may | 56 |
| computed dependency | address calculation | O89 | unspecified | O82 | unspecified | - | `true` | may | 74 |
| computed dependency | address calculation | O90 | unspecified | O82 | unspecified | - | `true` | may | 74 |
| computed dependency | memory load | O91 | unspecified | O83 | unspecified | - | `true` | may | 75 |
| computed dependency | memory load | O82 | unspecified | O83 | unspecified | - | `true` | may | 75 |
| computed dependency | extraction | O83 | unspecified | O84 | unspecified | - | `true` | may | 76 |
| computed dependency | extraction | O92 | unspecified | O84 | unspecified | - | `true` | may | 76 |
| computed dependency | extraction | O83 | unspecified | O85 | unspecified | - | `true` | may | 77 |
| computed dependency | extraction | O93 | unspecified | O85 | unspecified | - | `true` | may | 77 |
| computed dependency | computed | O84 | unspecified | O86 | unspecified | - | `true` | may | 78 |
| computed dependency | computed | O94 | unspecified | O86 | unspecified | - | `true` | may | 78 |
| computed dependency | computed | O85 | unspecified | O87 | unspecified | - | `true` | may | 79 |
| semantic quantity | computed | O85 | unspecified | O87 | unspecified | - | `true` | hypothesis | 79 |
| computed dependency | computed | O95 | unspecified | O87 | unspecified | - | `true` | may | 79 |
| call argument | call argument transfer | O66 | [0,64) | O89 | [0,64) | 4 | `true` | may | 51 |
| exact bits | call argument transfer | O66 | [0,64) | O89 | [0,64) | 4 | `true` | may | 51 |
| call return | call return transfer | O88 | [0,128) | O58 | [0,128) | 5 | `target(fx_vector_source@ram:8601600)` | may | 51 |
| exact bits | call return transfer | O88 | [0,128) | O58 | [0,128) | 5 | `target(fx_vector_source@ram:8601600)` | may | 51 |
| same object | call argument transfer | O66 | [0,64) | O89 | [0,64) | 4 | `true` | may | 51 |
| subobject / delta +4 bytes | address calculation | O37 | unspecified | O22 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +8 bytes | address calculation | O37 | unspecified | O24 | unspecified | 0 | `true` | must | 5 |
| subobject / delta +16 bytes | address calculation | O37 | unspecified | O26 | unspecified | 0 | `true` | must | 7 |
| subobject / delta +4 bytes | address calculation | O27 | unspecified | O34 | unspecified | 1 | `(true && value:v8[unique:slot7:8] != const:0:8)` | must | 17 |
| subobject / delta +48 bytes | address calculation | O66 | unspecified | O59 | unspecified | 2 | `true` | must | 50 |
| subobject / delta +32 bytes | address calculation | O89 | unspecified | O82 | unspecified | 3 | `true` | must | 75 |
| address expression / delta +0 bytes | address calculation | O37 | unspecified | O20 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +4 bytes | address calculation | O37 | unspecified | O22 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +8 bytes | address calculation | O37 | unspecified | O24 | unspecified | 0 | `true` | must | 4 |
| address expression / delta +16 bytes | address calculation | O37 | unspecified | O26 | unspecified | 0 | `true` | must | 6 |
| address expression / delta +4 bytes | address calculation | O27 | unspecified | O34 | unspecified | 11 | `(true && value:v8[unique:slot7:8] != const:0:8)` | must | 16 |
| address expression / delta +48 bytes | address calculation | O66 | unspecified | O59 | unspecified | 2 | `true` | must | 49 |
| address expression / delta +48 bytes | address calculation | O66 | unspecified | O59 | unspecified | 4 | `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (true)` | may | 49 |
| address expression / delta +32 bytes | address calculation | O89 | unspecified | O82 | unspecified | 3 | `true` | must | 74 |
| address expression / delta +32 bytes | address calculation | O89 | unspecified | O82 | unspecified | 4 | `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (true)` | may | 74 |
| subobject / delta +4 bytes | address calculation | O37 | unspecified | O22 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +8 bytes | address calculation | O37 | unspecified | O24 | unspecified | 0 | `true` | must | 4 |
| subobject / delta +16 bytes | address calculation | O37 | unspecified | O26 | unspecified | 0 | `true` | must | 6 |
| subobject / delta +4 bytes | address calculation | O27 | unspecified | O34 | unspecified | 11 | `(true && value:v8[unique:slot7:8] != const:0:8)` | must | 16 |
| subobject / delta +48 bytes | address calculation | O66 | unspecified | O59 | unspecified | 2 | `true` | must | 49 |
| subobject / delta +48 bytes | address calculation | O66 | unspecified | O59 | unspecified | 4 | `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (true)` | may | 49 |
| subobject / delta +32 bytes | address calculation | O89 | unspecified | O82 | unspecified | 3 | `true` | must | 74 |
| subobject / delta +32 bytes | address calculation | O89 | unspecified | O82 | unspecified | 4 | `callsite(psm-function-sha256-v1-586088f35188d36bb421f368d6b76a09d016fd97817e90fd11085db30bf93a57,op=3) && (true)` | may | 74 |

## Independent machine oracle

### MUST

- The numeric record keeps exact reads at +0/4B, +4/4B, +8/8B, and +0x10/8B.
- FLOAT_MULT constrains the +4 lane as a 32-bit floating use, and FLOAT_ADD constrains the +8 lane as 64-bit floating use.
- Both signed and unsigned comparisons constrain raw_flags as integer bits without selecting a source signedness.
- The +0x10 payload receives a 64-bit pointer candidate at its guarded +4 pointee dereference, whose owner is distinct from the record.
- A 16-byte memory access remains one physical span while its selected SUBPIECE lanes [0,32) and [32,64) have float and integer uses.
- The full XMM0 vector ABI return adds vector-value evidence to the callee result and caller call-effect without choosing lane element types.

### MAY

- The 128-bit memory region may contain multiple source fields; only the two consumed lane ranges have scalar element-type evidence.

### MUST NOT

- A single INT_SLESS use fixes the source declaration as signed, or INT_LESS fixes it as unsigned.
- Every eight-byte LOAD is a data pointer, including the f64 velocity field.
- A standalone 16-byte LOAD alone proves vector use, or an ABI vector use proves a homogeneous vec4 layout for its unused lanes.
- The nested payload's +4 child access is flattened into the outer record's +0x14 field.

## Unresolved frontiers

No unresolved frontiers were returned.
