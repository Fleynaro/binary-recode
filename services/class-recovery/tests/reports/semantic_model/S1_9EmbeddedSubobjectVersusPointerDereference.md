# S1_9EmbeddedSubobjectVersusPointerDereference

The fixture reads an inline Transform field through (owner+0x08)+0x10+0x04, reads a pointer slot at owner+0x28 and then dereferences child+0x14, and passes owner+0x08 to a separate callee that reads +0x10. The report must preserve reversible address steps, separate owner/pointee views, and the exact callsite adjustment rather than treating every offset as one flat object layout.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `s1-9-embedded-versus-pointer-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 3 / 19 / 30 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 4 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 1 / 0 |
| Relations / fields / type uses / frontiers | 64 / 5 / 46 / 0 |
| Source instructions / exact encodings / observed bytes | 6 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `s1_9_call_embedded_transform` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `s1_9_transform_reader` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `s1_9_embedded_pointer_reader` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `s1_9_call_embedded_transform` at `ram:0x826100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `s1_9_transform_reader` at `ram:0x826200` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `s1_9_embedded_pointer_reader` at `ram:0x826000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function s1_9_embedded_pointer_reader

Entry: `ram:0x826000`; graph revision: 1; operations: 11; values: 17.

### Independent source-model oracle

```c
struct fx_Vec3 { float x, y, z, pad; };
struct fx_Transform { fx_Vec3 position, rotation; };
struct fx_TransformOwner { unsigned long long id; fx_Transform inline_tx; fx_Transform *heap_tx; };
void read_both(fx_TransformOwner *owner) {
    float inline_value = *(float *)((unsigned char *)owner + 0x1c);
    float pointer_value = *(float *)((unsigned char *)*(void **)((unsigned char *)owner + 0x28) + 0x14);
    (void)(inline_value + pointer_value);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x826000 | 0 | INT_ADD | unique:0x826100:8 | register:0x8:8, const:0x8:8 |
| ram:0x826000 | 1 | INT_ADD | unique:0x826108:8 | unique:0x826100:8, const:0x10:8 |
| ram:0x826000 | 2 | INT_ADD | unique:0x826110:8 | unique:0x826108:8, const:0x4:8 |
| ram:0x826000 | 3 | LOAD | unique:0x826118:4 | const:0x1:8, unique:0x826110:8 |
| ram:0x826000 | 4 | INT_ADD | unique:0x826120:8 | register:0x8:8, const:0x28:8 |
| ram:0x826000 | 5 | LOAD | unique:0x826128:8 | const:0x1:8, unique:0x826120:8 |
| ram:0x826000 | 6 | INT_ADD | unique:0x826130:8 | unique:0x826128:8, const:0x10:8 |
| ram:0x826000 | 7 | INT_ADD | unique:0x826138:8 | unique:0x826130:8, const:0x4:8 |
| ram:0x826000 | 8 | LOAD | unique:0x826140:4 | const:0x1:8, unique:0x826138:8 |
| ram:0x826000 | 9 | FLOAT_ADD | unique:0x826148:4 | unique:0x826118:4, unique:0x826140:4 |
| ram:0x826000 | 10 | RETURN | - | const:0x0:8 |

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
| 1 | 4 | 4 bytes | read | 28 | no |
| 2 | 6 | 8 bytes | read | 40 | no |
| 3 | 9 | 4 bytes | read | 20 | no |

## Function s1_9_call_embedded_transform

Entry: `ram:0x826100`; graph revision: 2; operations: 4; values: 6.

### Independent source-model oracle

```c
void call_on_embedded(fx_TransformOwner *owner) {
    fx_use_transform((fx_Transform *)((unsigned char *)owner + 0x08));
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x826100 | 0 | INT_ADD | unique:0x826200:8 | register:0x8:8, const:0x8:8 |
| ram:0x826101 | 0 | COPY | register:0x8:8 | unique:0x826200:8 |
| ram:0x826102 | 0 | CALL | - | const:0x826200:8 |
| ram:0x826103 | 0 | RETURN | - | const:0x0:8 |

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

## Function s1_9_transform_reader

Entry: `ram:0x826200`; graph revision: 3; operations: 4; values: 7.

### Independent source-model oracle

```c
void fx_use_transform(fx_Transform *transform) {
    float field_value = *(float *)((unsigned char *)transform + 0x10);
    (void)(field_value + field_value);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x826200 | 0 | INT_ADD | unique:0x826300:8 | register:0x8:8, const:0x10:8 |
| ram:0x826200 | 1 | LOAD | unique:0x826308:4 | const:0x1:8, unique:0x826300:8 |
| ram:0x826200 | 2 | FLOAT_ADD | unique:0x826310:4 | unique:0x826308:4, unique:0x826308:4 |
| ram:0x826200 | 3 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 16 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O4 (F0/V1), O5 (F0/V2) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O4, O5 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 4 bytes | whole access |  | read | floating point (32 bits, must) | `true` | must | machine observation |
| G1 | 28 | 4 bytes | whole access |  | read | floating point (32 bits, must) | `true` | must | machine observation |
| G1 | 40 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C1: true)<br/>data pointer (unspecified width, must, C1: true) | `true` | must | machine observation |
| G2 | 20 | 4 bytes | whole access |  | read | floating point (32 bits, must) | `true` | must | machine observation |
| G5 | 24 | 4 bytes | whole access |  | read | floating point (32 bits, must) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O3 / actual O2 / delta 8 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x10/4B / R / floating point | F0 |
| S1 | G1 | 2 | yes | +0x1c/4B / R / floating point<br>+0x28/8B / R / data pointer | F1, F2 |
| S2 | G2 | 1 | yes | +0x14/4B / R / floating point | F3 |
| S3 | G5 | 1 | yes | +0x18/4B / R / floating point | F4 |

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
| G12 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O17 (s1_9_transform_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O11 (s1_9_transform_reader / op2)` |
| `O17 (s1_9_transform_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O11 (s1_9_transform_reader / op2)` |
| `O14 (s1_9_transform_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O11 (s1_9_transform_reader / op2)` |
| `O14 (s1_9_transform_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O11 (s1_9_transform_reader / op2)` |
| `O42 (s1_9_embedded_pointer_reader / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O24 (s1_9_embedded_pointer_reader / op4)` |
| `O42 (s1_9_embedded_pointer_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O24 (s1_9_embedded_pointer_reader / op4)` |
| `O34 (s1_9_embedded_pointer_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O24 (s1_9_embedded_pointer_reader / op4)` |
| `O34 (s1_9_embedded_pointer_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O24 (s1_9_embedded_pointer_reader / op4)` |
| `O42 (s1_9_embedded_pointer_reader / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O26 (s1_9_embedded_pointer_reader / op6)` |
| `O42 (s1_9_embedded_pointer_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O26 (s1_9_embedded_pointer_reader / op6)` |
| `O36 (s1_9_embedded_pointer_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O26 (s1_9_embedded_pointer_reader / op6)` |
| `O36 (s1_9_embedded_pointer_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O26 (s1_9_embedded_pointer_reader / op6)` |
| `O37 (s1_9_embedded_pointer_reader / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O29 (s1_9_embedded_pointer_reader / op9)` |
| `O37 (s1_9_embedded_pointer_reader / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O29 (s1_9_embedded_pointer_reader / op9)` |
| `O39 (s1_9_embedded_pointer_reader / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O29 (s1_9_embedded_pointer_reader / op9)` |
| `O39 (s1_9_embedded_pointer_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O29 (s1_9_embedded_pointer_reader / op9)` |
| `O16 (s1_9_transform_reader / V3)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O12 (s1_9_transform_reader / op3)` |
| `O15 (s1_9_transform_reader / V2)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O12 (s1_9_transform_reader / op3)` |
| `O41 (s1_9_embedded_pointer_reader / V10)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O30 (s1_9_embedded_pointer_reader / op10)` |
| `O35 (s1_9_embedded_pointer_reader / V4)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O30 (s1_9_embedded_pointer_reader / op10)` |
| `O40 (s1_9_embedded_pointer_reader / V9)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O30 (s1_9_embedded_pointer_reader / op10)` |
| `O8 (s1_9_call_embedded_transform / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O2 (s1_9_call_embedded_transform / op3)` |
| `O14 (s1_9_transform_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O11 (s1_9_transform_reader / op2)` |
| `O34 (s1_9_embedded_pointer_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O24 (s1_9_embedded_pointer_reader / op4)` |
| `O36 (s1_9_embedded_pointer_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O26 (s1_9_embedded_pointer_reader / op6)` |
| `O39 (s1_9_embedded_pointer_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O29 (s1_9_embedded_pointer_reader / op9)` |
| `O5 (s1_9_call_embedded_transform / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-2be24ad89641acc355b4437aaf88814cb6785cf054ef4bb2b735a9b61e6c9f2b,op=3) && (true)` | `O2 (s1_9_call_embedded_transform / op3)` |
| `O32 (s1_9_embedded_pointer_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O24 (s1_9_embedded_pointer_reader / op4)` |
| `O33 (s1_9_embedded_pointer_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O24 (s1_9_embedded_pointer_reader / op4)` |
| `O38 (s1_9_embedded_pointer_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O29 (s1_9_embedded_pointer_reader / op9)` |
| `O38 (s1_9_embedded_pointer_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O29 (s1_9_embedded_pointer_reader / op9)` |
| `O17 (s1_9_transform_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O11 (s1_9_transform_reader / op2)` |
| `O33 (s1_9_embedded_pointer_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O24 (s1_9_embedded_pointer_reader / op4)` |
| `O42 (s1_9_embedded_pointer_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O26 (s1_9_embedded_pointer_reader / op6)` |
| `O38 (s1_9_embedded_pointer_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O29 (s1_9_embedded_pointer_reader / op9)` |
| `O4 (s1_9_call_embedded_transform / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-2be24ad89641acc355b4437aaf88814cb6785cf054ef4bb2b735a9b61e6c9f2b,op=3) && (true)` | `O1 (s1_9_call_embedded_transform / op2)` |
| `O33 (s1_9_embedded_pointer_reader / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O24 (s1_9_embedded_pointer_reader / op4)` |
| `O32 (s1_9_embedded_pointer_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O24 (s1_9_embedded_pointer_reader / op4)` |
| `O5 (s1_9_call_embedded_transform / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-2be24ad89641acc355b4437aaf88814cb6785cf054ef4bb2b735a9b61e6c9f2b,op=3) && (true)` | `O2 (s1_9_call_embedded_transform / op3)` |
| `O32 (s1_9_embedded_pointer_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O24 (s1_9_embedded_pointer_reader / op4)` |
| `O37 (s1_9_embedded_pointer_reader / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O29 (s1_9_embedded_pointer_reader / op9)` |
| `O6 (s1_9_call_embedded_transform / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-2be24ad89641acc355b4437aaf88814cb6785cf054ef4bb2b735a9b61e6c9f2b,op=3) && (true)` | `O2 (s1_9_call_embedded_transform / op3)` |
| `O4 (s1_9_call_embedded_transform / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-2be24ad89641acc355b4437aaf88814cb6785cf054ef4bb2b735a9b61e6c9f2b,op=3) && (true)` | `O1 (s1_9_call_embedded_transform / op2)` |
| `O6 (s1_9_call_embedded_transform / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-2be24ad89641acc355b4437aaf88814cb6785cf054ef4bb2b735a9b61e6c9f2b,op=3) && (true)` | `O2 (s1_9_call_embedded_transform / op3)` |
| `O37 (s1_9_embedded_pointer_reader / V6)` | data pointer | unspecified | whole value | lower alternative | none | must | C1 / `true` | `O26 (s1_9_embedded_pointer_reader / op6)` |
| `O37 (s1_9_embedded_pointer_reader / V6)` | data pointer | unspecified | whole value | upper requirement | none | must | C1 / `true` | `O26 (s1_9_embedded_pointer_reader / op6)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / s1_9_transform_reader / G0 +0x10 / 4 bytes / operation s1_9_transform_reader O2 / constant address / original guard C0 `true` | field #4 / s1_9_call_embedded_transform / G5 +0x18 / 4 bytes (delta +0x8, may; constant address; context C11: true) | s1_9_call_embedded_transform O2 -> s1_9_transform_reader O4 | C2 / s1_9_call_embedded_transform / `callsite(psm-function-sha256-v1-2be24ad89641acc355b4437aaf88814cb6785cf054ef4bb2b735a9b61e6c9f2b,op=3) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F0 | O17 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C11 | C0 | s1_9_transform_reader / F1 | `true` |
| C11 | C2 | s1_9_call_embedded_transform / F0 | `callsite(psm-function-sha256-v1-2be24ad89641acc355b4437aaf88814cb6785cf054ef4bb2b735a9b61e6c9f2b,op=3) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O4["F0 / V1"]
  O5["F0 / V2"]
  O6["F0 / V3"]
  O7["F0 / V4"]
  O14["F1 / V1"]
  O15["F1 / V2"]
  O16["F1 / V3"]
  O17["F1 / V4"]
  O18["F1 / V5"]
  O19["F1 / V6"]
  O32["F2 / V1"]
  O33["F2 / V2"]
  O34["F2 / V3"]
  O35["F2 / V4"]
  O36["F2 / V5"]
  O37["F2 / V6"]
  O38["F2 / V7"]
  O39["F2 / V8"]
  O40["F2 / V9"]
  O41["F2 / V10"]
  O42["F2 / V11"]
  O43["F2 / V12"]
  O44["F2 / V13"]
  O45["F2 / V14"]
  O46["F2 / V15"]
  O47["F2 / V16"]
  O17 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O11| O14
  O42 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O24| O32
  O32 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O24| O33
  O33 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O24| O34
  O42 -->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c1 / boundary O26| O36
  O37 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O29| O38
  O38 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O29| O39
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O4
  O4 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O1| O5
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O14
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O14
  O19 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O11| O15
  O14 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O11| O15
  O15 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O12| O16
  O42 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O32
  O43 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O32
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O33
  O44 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O33
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O34
  O45 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O34
  O46 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O24| O35
  O34 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O24| O35
  O42 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O36
  O47 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O36
  O46 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O26| O37
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O26| O37
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O38
  O44 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O38
  O38 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O28| O39
  O45 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O28| O39
  O46 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O29| O40
  O39 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O29| O40
  O35 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O30| O41
  O40 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O30| O41
  O5 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O2| O17
  O5 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O2| O17
  O6 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O2| O4
  O4 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O1| O5
  O5 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O2| O17
  O17 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O11| O14
  O42 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O24| O32
  O32 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O24| O33
  O33 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O24| O34
  O42 -->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c1 / boundary O26| O36
  O37 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O29| O38
  O38 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O29| O39
  O6 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O2| O4
  O6 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O0| O4
  O17 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O14
  O42 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O21| O32
  O32 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O22| O33
  O33 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O23| O34
  O42 -->|address expression / delta +40 bytes / address calculation / unspecified to unspecified / c1 / boundary O25| O36
  O37 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O27| O38
  O38 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O28| O39
  O6 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O0| O4
  O17 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O14
  O42 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O21| O32
  O32 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O22| O33
  O33 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O23| O34
  O42 -->|subobject / delta +40 bytes / address calculation / unspecified to unspecified / c1 / boundary O25| O36
  O37 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O27| O38
  O38 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O28| O39
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O17 | unspecified | O14 | unspecified | 0 | `true` | must | 11 |
| address expression / delta +8 bytes | address calculation | O42 | unspecified | O32 | unspecified | 1 | `true` | must | 24 |
| address expression / delta +16 bytes | address calculation | O32 | unspecified | O33 | unspecified | 1 | `true` | must | 24 |
| address expression / delta +4 bytes | address calculation | O33 | unspecified | O34 | unspecified | 1 | `true` | must | 24 |
| address expression / delta +40 bytes | address calculation | O42 | unspecified | O36 | unspecified | 1 | `true` | must | 26 |
| address expression / delta +16 bytes | address calculation | O37 | unspecified | O38 | unspecified | 1 | `true` | must | 29 |
| address expression / delta +4 bytes | address calculation | O38 | unspecified | O39 | unspecified | 1 | `true` | must | 29 |
| computed dependency | address calculation | O6 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O7 | unspecified | O4 | unspecified | - | `true` | may | 0 |
| exact bits | exact identity | O4 | [0,64) | O5 | [0,64) | - | `true` | must | 1 |
| computed dependency | address calculation | O17 | unspecified | O14 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O18 | unspecified | O14 | unspecified | - | `true` | may | 10 |
| computed dependency | memory load | O19 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O14 | unspecified | O15 | unspecified | - | `true` | may | 11 |
| computed dependency | computed | O15 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O42 | unspecified | O32 | unspecified | - | `true` | may | 21 |
| computed dependency | address calculation | O43 | unspecified | O32 | unspecified | - | `true` | may | 21 |
| computed dependency | address calculation | O32 | unspecified | O33 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O44 | unspecified | O33 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O33 | unspecified | O34 | unspecified | - | `true` | may | 23 |
| computed dependency | address calculation | O45 | unspecified | O34 | unspecified | - | `true` | may | 23 |
| computed dependency | memory load | O46 | unspecified | O35 | unspecified | - | `true` | may | 24 |
| computed dependency | memory load | O34 | unspecified | O35 | unspecified | - | `true` | may | 24 |
| computed dependency | address calculation | O42 | unspecified | O36 | unspecified | - | `true` | may | 25 |
| computed dependency | address calculation | O47 | unspecified | O36 | unspecified | - | `true` | may | 25 |
| computed dependency | address calculation | O46 | unspecified | O37 | unspecified | - | `true` | may | 26 |
| computed dependency | address calculation | O36 | unspecified | O37 | unspecified | - | `true` | may | 26 |
| computed dependency | address calculation | O37 | unspecified | O38 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O44 | unspecified | O38 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O38 | unspecified | O39 | unspecified | - | `true` | may | 28 |
| computed dependency | address calculation | O45 | unspecified | O39 | unspecified | - | `true` | may | 28 |
| computed dependency | memory load | O46 | unspecified | O40 | unspecified | - | `true` | may | 29 |
| computed dependency | memory load | O39 | unspecified | O40 | unspecified | - | `true` | may | 29 |
| computed dependency | computed | O35 | unspecified | O41 | unspecified | - | `true` | may | 30 |
| computed dependency | computed | O40 | unspecified | O41 | unspecified | - | `true` | may | 30 |
| call argument | call argument transfer | O5 | [0,64) | O17 | [0,64) | 2 | `true` | may | 2 |
| exact bits | call argument transfer | O5 | [0,64) | O17 | [0,64) | 2 | `true` | may | 2 |
| address expression / delta +8 bytes | address calculation | O6 | unspecified | O4 | unspecified | 2 | `true` | may | 2 |
| same object | exact identity | O4 | [0,64) | O5 | [0,64) | - | `true` | must | 1 |
| same object | call argument transfer | O5 | [0,64) | O17 | [0,64) | 2 | `true` | may | 2 |
| subobject / delta +16 bytes | address calculation | O17 | unspecified | O14 | unspecified | 0 | `true` | must | 11 |
| subobject / delta +8 bytes | address calculation | O42 | unspecified | O32 | unspecified | 1 | `true` | must | 24 |
| subobject / delta +16 bytes | address calculation | O32 | unspecified | O33 | unspecified | 1 | `true` | must | 24 |
| subobject / delta +4 bytes | address calculation | O33 | unspecified | O34 | unspecified | 1 | `true` | must | 24 |
| subobject / delta +40 bytes | address calculation | O42 | unspecified | O36 | unspecified | 1 | `true` | must | 26 |
| subobject / delta +16 bytes | address calculation | O37 | unspecified | O38 | unspecified | 1 | `true` | must | 29 |
| subobject / delta +4 bytes | address calculation | O38 | unspecified | O39 | unspecified | 1 | `true` | must | 29 |
| subobject / delta +8 bytes | address calculation | O6 | unspecified | O4 | unspecified | 2 | `true` | may | 2 |
| address expression / delta +8 bytes | address calculation | O6 | unspecified | O4 | unspecified | 2 | `callsite(psm-function-sha256-v1-2be24ad89641acc355b4437aaf88814cb6785cf054ef4bb2b735a9b61e6c9f2b,op=3) && (true)` | may | 0 |
| address expression / delta +16 bytes | address calculation | O17 | unspecified | O14 | unspecified | 0 | `true` | must | 10 |
| address expression / delta +8 bytes | address calculation | O42 | unspecified | O32 | unspecified | 1 | `true` | must | 21 |
| address expression / delta +16 bytes | address calculation | O32 | unspecified | O33 | unspecified | 1 | `true` | must | 22 |
| address expression / delta +4 bytes | address calculation | O33 | unspecified | O34 | unspecified | 1 | `true` | must | 23 |
| address expression / delta +40 bytes | address calculation | O42 | unspecified | O36 | unspecified | 1 | `true` | must | 25 |
| address expression / delta +16 bytes | address calculation | O37 | unspecified | O38 | unspecified | 1 | `true` | must | 27 |
| address expression / delta +4 bytes | address calculation | O38 | unspecified | O39 | unspecified | 1 | `true` | must | 28 |
| subobject / delta +8 bytes | address calculation | O6 | unspecified | O4 | unspecified | 2 | `callsite(psm-function-sha256-v1-2be24ad89641acc355b4437aaf88814cb6785cf054ef4bb2b735a9b61e6c9f2b,op=3) && (true)` | may | 0 |
| subobject / delta +16 bytes | address calculation | O17 | unspecified | O14 | unspecified | 0 | `true` | must | 10 |
| subobject / delta +8 bytes | address calculation | O42 | unspecified | O32 | unspecified | 1 | `true` | must | 21 |
| subobject / delta +16 bytes | address calculation | O32 | unspecified | O33 | unspecified | 1 | `true` | must | 22 |
| subobject / delta +4 bytes | address calculation | O33 | unspecified | O34 | unspecified | 1 | `true` | must | 23 |
| subobject / delta +40 bytes | address calculation | O42 | unspecified | O36 | unspecified | 1 | `true` | must | 25 |
| subobject / delta +16 bytes | address calculation | O37 | unspecified | O38 | unspecified | 1 | `true` | must | 27 |
| subobject / delta +4 bytes | address calculation | O38 | unspecified | O39 | unspecified | 1 | `true` | must | 28 |

## Independent machine oracle

### MUST

- The embedded access is +0x1c on the owner view and the pointer field is +0x28/8; its child access is +0x14 relative to the value loaded from that slot.
- The exact call resolver binds RCX to owner+0x08; the callee retains +0x10 locally and a contextual caller projection is +0x18.
- Address-expression, call-argument, and field projection rows share the invocation context while the pointer child remains a separate owner group.

### MAY

- The embedded call's adjusted receiver is a useful subobject-view hypothesis with exact displacement and provenance; the source nesting itself is not proven by pointer addition alone.

### MUST NOT

- Do not equate the original owner pointer with owner+0x08 or the callee formal.
- Do not flatten child+0x14 into owner+0x3c or merge the inline Transform and pointer-referenced Transform as one runtime object.

## Unresolved frontiers

No unresolved frontiers were returned.
