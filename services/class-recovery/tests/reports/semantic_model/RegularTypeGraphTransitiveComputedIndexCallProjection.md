# RegularTypeGraphTransitiveComputedIndexCallProjection

A relay widens its 16-bit index and computes `index + 1` before calling a leaf that reads an element at stride 0x20 and field offset +0x08. The leaf-to-relay projection must retain the computed value; the next projection must recover the relay formal and compose the affine constant into the caller field offset.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `transitive-computed-index-call-projection-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 3 / 15 / 25 |
| Symbolic implicit-entry ports | 1 |
| Memory accesses / transparent queries | 2 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 4 / 0 |
| Relations / fields / type uses / frontiers | 39 / 4 / 30 / 0 |
| Source instructions / exact encodings / observed bytes | 15 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `transitive_affine_index_relay` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `affine_scalar_index_field_reader` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `transitive_affine_index_caller` | 0 / 6 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `transitive_affine_index_relay` at `ram:0x9e9000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `affine_scalar_index_field_reader` at `ram:0x9ea000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `transitive_affine_index_caller` at `ram:0x9e8000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function transitive_affine_index_caller

Entry: `ram:0x9e8000`; graph revision: 1; operations: 6; values: 10.

### Independent source-model oracle

```c
struct Element { unsigned int reserved; unsigned int marker; unsigned int value; unsigned char tail[0x14]; };
unsigned int read_transitively(Element *base, uint16_t index);
unsigned int caller(Element *base, uint16_t index) {
    (void)base->marker;
    return read_transitively(base, index);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e8000 | 0 | INT_ADD | unique:0x9e8100:8 | register:0x8:8, const:0x4:8 |
| ram:0x9e8001 | 0 | LOAD | unique:0x9e8108:4 | const:0x1:8, unique:0x9e8100:8 |
| ram:0x9e8002 | 0 | COPY | unique:0x9e8110:2 | register:0x10:2 |
| ram:0x9e8003 | 0 | COPY | register:0x10:2 | unique:0x9e8110:2 |
| ram:0x9e8004 | 0 | CALL | - | const:0x9e9000:8 |
| ram:0x9e8005 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / unconditional| B_F0_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 4 | no |

## Function transitive_affine_index_relay

Entry: `ram:0x9e9000`; graph revision: 2; operations: 5; values: 7.

### Independent source-model oracle

```c
unsigned int relay(Element *base, uint16_t index) {
    return read_leaf_value(base, (uint32_t)index + 1);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e9000 | 0 | INT_ZEXT | unique:0x9e9100:4 | register:0x10:2 |
| ram:0x9e9001 | 0 | INT_ADD | unique:0x9e9108:4 | unique:0x9e9100:4, const:0x1:4 |
| ram:0x9e9002 | 0 | COPY | register:0x10:4 | unique:0x9e9108:4 |
| ram:0x9e9003 | 0 | CALL | - | const:0x9ea000:8 |
| ram:0x9e9004 | 0 | RETURN | - | const:0x0:8 |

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

## Function affine_scalar_index_field_reader

Entry: `ram:0x9ea000`; graph revision: 3; operations: 4; values: 8.

### Independent source-model oracle

```c
unsigned int read_leaf_value(Element *base, uint32_t index) {
    return base[index].value;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9ea000 | 0 | PTRADD | unique:0x9ea100:8 | register:0x8:8, register:0x10:4, const:0x20:8 |
| ram:0x9ea001 | 0 | INT_ADD | unique:0x9ea108:8 | unique:0x9ea100:8, const:0x8:8 |
| ram:0x9ea002 | 0 | LOAD | unique:0x9ea110:4 | const:0x1:8, unique:0x9ea108:8 |
| ram:0x9ea003 | 0 | RETURN | - | unique:0x9ea110:4 |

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
| 1 | 3 | 4 bytes | read | 8 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O6 (F0/V2), O7 (F0/V3) |
| 1 | O32 (F2/V3), O33 (F2/V4), O37 (F2/V8) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O5, O6, O7 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 1 | O32, O33, O37 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access | O20 * 32 | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 4 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 40 | 4 bytes | whole access | O33 * 32 | read | unknown (no typed use) | `true` | may | prior row #2 / original machine field #0 / source guard context C0 `true` via call O5 / actual O5 / delta 0 |
| G5 | 8 | 4 bytes | whole access | O7 * 32 | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O4 / actual O9223372036854775848 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G5 | 1 | yes | +0x8/4B strides{32} / R | F0, F2 |
| S1 | G1 | 2 | yes | +0x4/4B / R<br>+0x28/4B strides{32} / R | F1, F3 |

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
| `O19 (affine_scalar_index_field_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O14 (affine_scalar_index_field_reader / op3)` |
| `O19 (affine_scalar_index_field_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O14 (affine_scalar_index_field_reader / op3)` |
| `O17 (affine_scalar_index_field_reader / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O14 (affine_scalar_index_field_reader / op3)` |
| `O17 (affine_scalar_index_field_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O14 (affine_scalar_index_field_reader / op3)` |
| `O34 (transitive_affine_index_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O25 (transitive_affine_index_caller / op2)` |
| `O34 (transitive_affine_index_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O25 (transitive_affine_index_caller / op2)` |
| `O30 (transitive_affine_index_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O25 (transitive_affine_index_caller / op2)` |
| `O30 (transitive_affine_index_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O25 (transitive_affine_index_caller / op2)` |
| `O5 (transitive_affine_index_relay / V1)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O0 (transitive_affine_index_relay / op1)` |
| `O8 (transitive_affine_index_relay / V4)` | integer | 16 bits | whole value | upper requirement | none | must | - | `O0 (transitive_affine_index_relay / op1)` |
| `O6 (transitive_affine_index_relay / V2)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O1 (transitive_affine_index_relay / op2)` |
| `O5 (transitive_affine_index_relay / V1)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O1 (transitive_affine_index_relay / op2)` |
| `O10 (transitive_affine_index_relay / V6)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O3 (transitive_affine_index_relay / op4)` |
| `O17 (affine_scalar_index_field_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O14 (affine_scalar_index_field_reader / op3)` |
| `O30 (transitive_affine_index_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O25 (transitive_affine_index_caller / op2)` |
| `O38 (transitive_affine_index_caller / V9)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O28 (transitive_affine_index_caller / op5)` |
| `O40 (transitive_affine_index_relay / V9223372036854775848)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-5819d1b376cb02268ad5f19470b423eb5a09a670e16d69dacd32953eae026f57,op=4) && (true)` | `O3 (transitive_affine_index_relay / op4)` |
| `O16 (affine_scalar_index_field_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O14 (affine_scalar_index_field_reader / op3)` |
| `O40 (transitive_affine_index_relay / V9223372036854775848)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-be053ccbc11d0726e87f6d2ce85f8ed85fa19371076da55428e66ff7489e3950,op=5) && (true)` | `O28 (transitive_affine_index_caller / op5)` |
| `O16 (affine_scalar_index_field_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O14 (affine_scalar_index_field_reader / op3)` |
| `O34 (transitive_affine_index_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O25 (transitive_affine_index_caller / op2)` |
| `O34 (transitive_affine_index_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-be053ccbc11d0726e87f6d2ce85f8ed85fa19371076da55428e66ff7489e3950,op=5) && (true)` | `O28 (transitive_affine_index_caller / op5)` |
| `O19 (affine_scalar_index_field_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-5819d1b376cb02268ad5f19470b423eb5a09a670e16d69dacd32953eae026f57,op=4) && (true)` | `O3 (transitive_affine_index_relay / op4)` |
| `O7 (transitive_affine_index_relay / V3)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O2 (transitive_affine_index_relay / op3)` |
| `O33 (transitive_affine_index_caller / V4)` | integer | 16 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-be053ccbc11d0726e87f6d2ce85f8ed85fa19371076da55428e66ff7489e3950,op=5) && (true)` | `O28 (transitive_affine_index_caller / op5)` |
| `O20 (affine_scalar_index_field_reader / V5)` | integer | 32 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-5819d1b376cb02268ad5f19470b423eb5a09a670e16d69dacd32953eae026f57,op=4) && (true)` | `O3 (transitive_affine_index_relay / op4)` |
| `O32 (transitive_affine_index_caller / V3)` | integer | 16 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-be053ccbc11d0726e87f6d2ce85f8ed85fa19371076da55428e66ff7489e3950,op=5) && (true)` | `O27 (transitive_affine_index_caller / op4)` |
| `O37 (transitive_affine_index_caller / V8)` | integer | 16 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-be053ccbc11d0726e87f6d2ce85f8ed85fa19371076da55428e66ff7489e3950,op=5) && (true)` | `O26 (transitive_affine_index_caller / op3)` |
| `O30 (transitive_affine_index_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-be053ccbc11d0726e87f6d2ce85f8ed85fa19371076da55428e66ff7489e3950,op=5) && (true)` | `O24 (transitive_affine_index_caller / op1)` |
| `O34 (transitive_affine_index_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-be053ccbc11d0726e87f6d2ce85f8ed85fa19371076da55428e66ff7489e3950,op=5) && (true)` | `O24 (transitive_affine_index_caller / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / affine_scalar_index_field_reader / G0 +0x8 / 4 bytes / operation affine_scalar_index_field_reader O3 / index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O20 (affine_scalar_index_field_reader / V5)) * +0x20 bytes / original guard C0 `true` | field #2 / transitive_affine_index_relay / G5 +0x8 / 4 bytes (delta +0x0, may; index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O7 (transitive_affine_index_relay / V3)) * +0x20 bytes; context C6: true) | transitive_affine_index_relay O9223372036854775848 -> affine_scalar_index_field_reader O4 | C2 / transitive_affine_index_relay / `callsite(psm-function-sha256-v1-5819d1b376cb02268ad5f19470b423eb5a09a670e16d69dacd32953eae026f57,op=4) && (true)` |
| field #2 / immediate parent #0 / transitive_affine_index_relay / G5 +0x8 / 4 bytes / operation affine_scalar_index_field_reader O3 / index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O7 (transitive_affine_index_relay / V3)) * +0x20 bytes / original guard C0 `true` | field #3 / transitive_affine_index_caller / G1 +0x28 / 4 bytes (delta +0x0, may; index terms: RDX slice at byte +0 (register offset 0x10, 2 bytes) (O33 (transitive_affine_index_caller / V4)) * +0x20 bytes; context C7: true) | transitive_affine_index_caller O5 -> transitive_affine_index_relay O9223372036854775848 | C3 / transitive_affine_index_caller / `callsite(psm-function-sha256-v1-be053ccbc11d0726e87f6d2ce85f8ed85fa19371076da55428e66ff7489e3950,op=5) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F0 | O19 | - | - | No typed atoms | - | - | - | - |
| C3 | 0 | yes | F2 | O40 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C6 | C0 | affine_scalar_index_field_reader / F1 | `true` |
| C6 | C2 | transitive_affine_index_relay / F0 | `callsite(psm-function-sha256-v1-5819d1b376cb02268ad5f19470b423eb5a09a670e16d69dacd32953eae026f57,op=4) && (true)` |
| C7 | C3 | transitive_affine_index_caller / F2 | `callsite(psm-function-sha256-v1-be053ccbc11d0726e87f6d2ce85f8ed85fa19371076da55428e66ff7489e3950,op=5) && (true)` |
| C7 | C6 | function-neutral | `projected F0 AND(context#2, context#0)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O40 | F0 | `register:0x8:8` |
```mermaid
flowchart LR
  O5["F0 / V1"]
  O6["F0 / V2"]
  O7["F0 / V3"]
  O8["F0 / V4"]
  O9["F0 / V5"]
  O16["F1 / V1"]
  O17["F1 / V2"]
  O18["F1 / V3"]
  O19["F1 / V4"]
  O20["F1 / V5"]
  O21["F1 / V6"]
  O22["F1 / V7"]
  O23["F1 / V8"]
  O30["F2 / V1"]
  O31["F2 / V2"]
  O32["F2 / V3"]
  O33["F2 / V4"]
  O34["F2 / V5"]
  O35["F2 / V6"]
  O36["F2 / V7"]
  O37["F2 / V8"]
  O40["F0 / implicit input register:0x8:8"]
  O16 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O14| O17
  O34 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O25| O30
  O8 -.->|computed dependency / zero extension / unspecified to unspecified / c- / boundary O0| O5
  O5 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O1| O6
  O5 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O1| O6
  O9 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O1| O6
  O6 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O2| O7
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O16
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O16
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O16
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O17
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O17
  O23 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O14| O18
  O17 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O14| O18
  O34 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O24| O30
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O24| O30
  O36 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O25| O31
  O30 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O25| O31
  O37 -->|exact bits / exact identity / 0..16 to 0..16 / c- / boundary O26| O32
  O32 -->|exact bits / exact identity / 0..16 to 0..16 / c- / boundary O27| O33
  O40 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O3| O19
  O40 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O3| O19
  O7 -.->|call argument / call argument transfer / 0..32 to 0..32 / c2 / boundary O3| O20
  O7 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c2 / boundary O3| O20
  O5 -.->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c2 / boundary O3| O6
  O34 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O28| O40
  O34 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O28| O40
  O33 -.->|call argument / call argument transfer / 0..16 to 0..16 / c3 / boundary O28| O8
  O33 -.->|exact bits / call argument transfer / 0..16 to 0..16 / c3 / boundary O28| O8
  O40 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O3| O19
  O34 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O28| O40
  O16 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O14| O17
  O34 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O25| O30
  O16 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O13| O17
  O34 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O24| O30
  O34 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c3 / boundary O24| O30
  O16 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O13| O17
  O34 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O24| O30
  O34 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c3 / boundary O24| O30
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O16 | unspecified | O17 | unspecified | 0 | `true` | must | 14 |
| address expression / delta +4 bytes | address calculation | O34 | unspecified | O30 | unspecified | 1 | `true` | must | 25 |
| computed dependency | zero extension | O8 | unspecified | O5 | unspecified | - | `true` | may | 0 |
| computed dependency | computed | O5 | unspecified | O6 | unspecified | - | `true` | may | 1 |
| semantic quantity | computed | O5 | unspecified | O6 | unspecified | - | `true` | hypothesis | 1 |
| computed dependency | computed | O9 | unspecified | O6 | unspecified | - | `true` | may | 1 |
| exact bits | exact identity | O6 | [0,32) | O7 | [0,32) | - | `true` | must | 2 |
| computed dependency | address calculation | O19 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O20 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O21 | unspecified | O16 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O16 | unspecified | O17 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O22 | unspecified | O17 | unspecified | - | `true` | may | 13 |
| computed dependency | memory load | O23 | unspecified | O18 | unspecified | - | `true` | may | 14 |
| computed dependency | memory load | O17 | unspecified | O18 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O34 | unspecified | O30 | unspecified | - | `true` | may | 24 |
| computed dependency | address calculation | O35 | unspecified | O30 | unspecified | - | `true` | may | 24 |
| computed dependency | memory load | O36 | unspecified | O31 | unspecified | - | `true` | may | 25 |
| computed dependency | memory load | O30 | unspecified | O31 | unspecified | - | `true` | may | 25 |
| exact bits | exact identity | O37 | [0,16) | O32 | [0,16) | - | `true` | must | 26 |
| exact bits | exact identity | O32 | [0,16) | O33 | [0,16) | - | `true` | must | 27 |
| call argument | call argument transfer | O40 | [0,64) | O19 | [0,64) | 2 | `true` | may | 3 |
| exact bits | call argument transfer | O40 | [0,64) | O19 | [0,64) | 2 | `true` | may | 3 |
| call argument | call argument transfer | O7 | [0,32) | O20 | [0,32) | 2 | `true` | may | 3 |
| exact bits | call argument transfer | O7 | [0,32) | O20 | [0,32) | 2 | `true` | may | 3 |
| address expression / delta +1 bytes | address calculation | O5 | unspecified | O6 | unspecified | 2 | `true` | may | 3 |
| call argument | call argument transfer | O34 | [0,64) | O40 | [0,64) | 3 | `true` | may | 28 |
| exact bits | call argument transfer | O34 | [0,64) | O40 | [0,64) | 3 | `true` | may | 28 |
| call argument | call argument transfer | O33 | [0,16) | O8 | [0,16) | 3 | `true` | may | 28 |
| exact bits | call argument transfer | O33 | [0,16) | O8 | [0,16) | 3 | `true` | may | 28 |
| same object | call argument transfer | O40 | [0,64) | O19 | [0,64) | 2 | `true` | may | 3 |
| same object | call argument transfer | O34 | [0,64) | O40 | [0,64) | 3 | `true` | may | 28 |
| subobject / delta +8 bytes | address calculation | O16 | unspecified | O17 | unspecified | 0 | `true` | must | 14 |
| subobject / delta +4 bytes | address calculation | O34 | unspecified | O30 | unspecified | 1 | `true` | must | 25 |
| address expression / delta +8 bytes | address calculation | O16 | unspecified | O17 | unspecified | 0 | `true` | must | 13 |
| address expression / delta +4 bytes | address calculation | O34 | unspecified | O30 | unspecified | 1 | `true` | must | 24 |
| address expression / delta +4 bytes | address calculation | O34 | unspecified | O30 | unspecified | 3 | `callsite(psm-function-sha256-v1-be053ccbc11d0726e87f6d2ce85f8ed85fa19371076da55428e66ff7489e3950,op=5) && (true)` | may | 24 |
| subobject / delta +8 bytes | address calculation | O16 | unspecified | O17 | unspecified | 0 | `true` | must | 13 |
| subobject / delta +4 bytes | address calculation | O34 | unspecified | O30 | unspecified | 1 | `true` | must | 24 |
| subobject / delta +4 bytes | address calculation | O34 | unspecified | O30 | unspecified | 3 | `callsite(psm-function-sha256-v1-be053ccbc11d0726e87f6d2ce85f8ed85fa19371076da55428e66ff7489e3950,op=5) && (true)` | may | 24 |

## Independent machine oracle

### MUST

- The leaf field remains the machine-evidence source and the relay projection keeps the computed index value.
- The outer view is represented as `base + 0x28 + index * 0x20` with the original 16-bit caller index, preserved through its exact local COPY aliases.
- Both call boundaries remain explicit in the field-projection parent chain.

### MAY

- Different caller or relay index values are not unified by sharing the same element stride.

### MUST NOT

- No ExactBits, SameType, or SameObject relation is inferred from the affine address equation.

## Unresolved frontiers

No unresolved frontiers were returned.
