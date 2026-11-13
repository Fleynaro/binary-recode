# RegularTypeGraphComputedScalarIndexCallArgumentProjection

One helper computes `index + 1` before applying a 0x20-byte PTRADD. The callsite projection must normalize that expression to the exact caller actual plus a 0x20-byte element displacement, retaining the field's +0x08 offset and keeping the two independent callsite indexes separate.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `computed-affine-index-callsite-rebase-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 2 / 17 / 26 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 4 / 1 |
| Relations / fields / type uses / frontiers | 59 / 4 / 50 / 0 |
| Source instructions / exact encodings / observed bytes | 17 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `affine_scalar_index_field_reader` | 0 / 6 | 0 B | partial | `unavailable` | 0 |
| `affine_scalar_index_two_callsite_caller` | 0 / 11 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `affine_scalar_index_field_reader` at `ram:0x9e5000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `affine_scalar_index_two_callsite_caller` at `ram:0x9e4000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function affine_scalar_index_two_callsite_caller

Entry: `ram:0x9e4000`; graph revision: 1; operations: 11; values: 16.

### Independent source-model oracle

```c
struct Element { unsigned int reserved; unsigned int marker; unsigned int value; unsigned char tail[0x14]; };
unsigned int use_elements(Element *base, unsigned int i, unsigned int j) {
    (void)base->marker;
    unsigned int first = read_next_element_value(base, i);
    unsigned int second = read_next_element_value(base, j);
    return first + second;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e4000 | 0 | INT_ADD | unique:0x9e4100:8 | register:0x8:8, const:0x4:8 |
| ram:0x9e4001 | 0 | LOAD | unique:0x9e4108:4 | const:0x1:8, unique:0x9e4100:8 |
| ram:0x9e4002 | 0 | COPY | register:0x30:8 | register:0x8:8 |
| ram:0x9e4003 | 0 | COPY | unique:0x9e4118:4 | register:0x40:4 |
| ram:0x9e4004 | 0 | COPY | unique:0x9e4110:4 | register:0x10:4 |
| ram:0x9e4005 | 0 | COPY | register:0x10:4 | unique:0x9e4110:4 |
| ram:0x9e4006 | 0 | CALL | - | const:0x9e5000:8 |
| ram:0x9e4007 | 0 | COPY | register:0x8:8 | register:0x30:8 |
| ram:0x9e4008 | 0 | COPY | register:0x10:4 | unique:0x9e4118:4 |
| ram:0x9e4009 | 0 | CALL | - | const:0x9e5000:8 |
| ram:0x9e400a | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / unconditional| B_F0_2
  B_F0_2 -->|e3 / unconditional| B_F0_3
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |
| 3 | 2 | 3 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 4 | no |

## Function affine_scalar_index_field_reader

Entry: `ram:0x9e5000`; graph revision: 2; operations: 6; values: 10.

### Independent source-model oracle

```c
unsigned int read_next_element_value(Element *base, unsigned int index) {
    return base[(unsigned long long)index + 1].value;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e5000 | 0 | INT_ZEXT | unique:0x9e5100:8 | register:0x10:4 |
| ram:0x9e5001 | 0 | INT_ADD | unique:0x9e5108:8 | unique:0x9e5100:8, const:0x1:8 |
| ram:0x9e5002 | 0 | PTRADD | unique:0x9e5110:8 | register:0x8:8, unique:0x9e5108:8, const:0x20:8 |
| ram:0x9e5003 | 0 | INT_ADD | unique:0x9e5118:8 | unique:0x9e5110:8, const:0x8:8 |
| ram:0x9e5004 | 0 | LOAD | unique:0x9e5120:4 | const:0x1:8, unique:0x9e5118:8 |
| ram:0x9e5005 | 0 | RETURN | - | unique:0x9e5120:4 |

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
| 1 | 5 | 4 bytes | read | 8 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O27 (F1/V1), O34 (F1/V8) |
| 1 | O30 (F1/V4), O36 (F1/V10) |
| 2 | O31 (F1/V5), O35 (F1/V9), O39 (F1/V13) |
| 3 | O32 (F1/V6), O33 (F1/V7), O40 (F1/V14) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O27, O34 | `copy.same-width.bits.v1` |
| 1 | O30, O36 | `copy.same-width.bits.v1` |
| 2 | O31, O35, O39 | `copy.same-width.bits.v1` |
| 3 | O32, O33, O40 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 40 | 4 bytes | whole access | O11 * 32 | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 4 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 40 | 4 bytes | whole access | O33 * 32 | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O7 / actual O10 / delta 0 |
| G1 | 40 | 4 bytes | whole access | O35 * 32 | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O10 / actual O8 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x28/4B strides{32} / R | F0 |
| S1 | G1 | 2 | yes | +0x4/4B / R<br>+0x28/4B strides{32} / R | F1, F2, F3 |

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
| `O13 (affine_scalar_index_field_reader / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O4 (affine_scalar_index_field_reader / op5)` |
| `O13 (affine_scalar_index_field_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O4 (affine_scalar_index_field_reader / op5)` |
| `O9 (affine_scalar_index_field_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O4 (affine_scalar_index_field_reader / op5)` |
| `O9 (affine_scalar_index_field_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O4 (affine_scalar_index_field_reader / op5)` |
| `O36 (affine_scalar_index_two_callsite_caller / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O17 (affine_scalar_index_two_callsite_caller / op2)` |
| `O36 (affine_scalar_index_two_callsite_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O17 (affine_scalar_index_two_callsite_caller / op2)` |
| `O28 (affine_scalar_index_two_callsite_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O17 (affine_scalar_index_two_callsite_caller / op2)` |
| `O28 (affine_scalar_index_two_callsite_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O17 (affine_scalar_index_two_callsite_caller / op2)` |
| `O9 (affine_scalar_index_field_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O4 (affine_scalar_index_field_reader / op5)` |
| `O28 (affine_scalar_index_two_callsite_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O17 (affine_scalar_index_two_callsite_caller / op2)` |
| `O41 (affine_scalar_index_two_callsite_caller / V15)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O22 (affine_scalar_index_two_callsite_caller / op7)` |
| `O41 (affine_scalar_index_two_callsite_caller / V15)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O25 (affine_scalar_index_two_callsite_caller / op10)` |
| `O8 (affine_scalar_index_field_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O4 (affine_scalar_index_field_reader / op5)` |
| `O36 (affine_scalar_index_two_callsite_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (true)` | `O22 (affine_scalar_index_two_callsite_caller / op7)` |
| `O34 (affine_scalar_index_two_callsite_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=10) && (true)` | `O25 (affine_scalar_index_two_callsite_caller / op10)` |
| `O8 (affine_scalar_index_field_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O4 (affine_scalar_index_field_reader / op5)` |
| `O30 (affine_scalar_index_two_callsite_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O18 (affine_scalar_index_two_callsite_caller / op3)` |
| `O13 (affine_scalar_index_field_reader / V8)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (true)` | `O22 (affine_scalar_index_two_callsite_caller / op7)` |
| `O8 (affine_scalar_index_field_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O4 (affine_scalar_index_field_reader / op5)` |
| `O36 (affine_scalar_index_two_callsite_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O17 (affine_scalar_index_two_callsite_caller / op2)` |
| `O27 (affine_scalar_index_two_callsite_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=10) && (true)` | `O23 (affine_scalar_index_two_callsite_caller / op8)` |
| `O27 (affine_scalar_index_two_callsite_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (target(affine_scalar_index_field_reader@ram:10375168) && true)` | `O22 (affine_scalar_index_two_callsite_caller / op7)` |
| `O8 (affine_scalar_index_field_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O4 (affine_scalar_index_field_reader / op5)` |
| `O13 (affine_scalar_index_field_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O4 (affine_scalar_index_field_reader / op5)` |
| `O30 (affine_scalar_index_two_callsite_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (target(affine_scalar_index_field_reader@ram:10375168) && true)` | `O22 (affine_scalar_index_two_callsite_caller / op7)` |
| `O34 (affine_scalar_index_two_callsite_caller / V8)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (target(affine_scalar_index_field_reader@ram:10375168) && true)` | `O23 (affine_scalar_index_two_callsite_caller / op8)` |
| `O9 (affine_scalar_index_field_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O4 (affine_scalar_index_field_reader / op5)` |
| `O36 (affine_scalar_index_two_callsite_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (true)` | `O22 (affine_scalar_index_two_callsite_caller / op7)` |
| `O34 (affine_scalar_index_two_callsite_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=10) && (true)` | `O25 (affine_scalar_index_two_callsite_caller / op10)` |
| `O36 (affine_scalar_index_two_callsite_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (target(affine_scalar_index_field_reader@ram:10375168) && true)` | `O18 (affine_scalar_index_two_callsite_caller / op3)` |
| `O13 (affine_scalar_index_field_reader / V8)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=10) && (true)` | `O25 (affine_scalar_index_two_callsite_caller / op10)` |
| `O27 (affine_scalar_index_two_callsite_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=10) && (true)` | `O23 (affine_scalar_index_two_callsite_caller / op8)` |
| `O30 (affine_scalar_index_two_callsite_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (target(affine_scalar_index_field_reader@ram:10375168) && true)` | `O22 (affine_scalar_index_two_callsite_caller / op7)` |
| `O36 (affine_scalar_index_two_callsite_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (target(affine_scalar_index_field_reader@ram:10375168) && true)` | `O18 (affine_scalar_index_two_callsite_caller / op3)` |
| `O8 (affine_scalar_index_field_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (true)` | `O2 (affine_scalar_index_field_reader / op3)` |
| `O8 (affine_scalar_index_field_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=10) && (true)` | `O2 (affine_scalar_index_field_reader / op3)` |
| `O8 (affine_scalar_index_field_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (true)` | `O3 (affine_scalar_index_field_reader / op4)` |
| `O8 (affine_scalar_index_field_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=10) && (true)` | `O3 (affine_scalar_index_field_reader / op4)` |
| `O28 (affine_scalar_index_two_callsite_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (true)` | `O16 (affine_scalar_index_two_callsite_caller / op1)` |
| `O28 (affine_scalar_index_two_callsite_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (target(affine_scalar_index_field_reader@ram:10375168) && true)` | `O16 (affine_scalar_index_two_callsite_caller / op1)` |
| `O8 (affine_scalar_index_field_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (true)` | `O3 (affine_scalar_index_field_reader / op4)` |
| `O8 (affine_scalar_index_field_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=10) && (true)` | `O3 (affine_scalar_index_field_reader / op4)` |
| `O9 (affine_scalar_index_field_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (true)` | `O3 (affine_scalar_index_field_reader / op4)` |
| `O9 (affine_scalar_index_field_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=10) && (true)` | `O3 (affine_scalar_index_field_reader / op4)` |
| `O13 (affine_scalar_index_field_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (true)` | `O2 (affine_scalar_index_field_reader / op3)` |
| `O13 (affine_scalar_index_field_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=10) && (true)` | `O2 (affine_scalar_index_field_reader / op3)` |
| `O13 (affine_scalar_index_field_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (true)` | `O2 (affine_scalar_index_field_reader / op3)` |
| `O13 (affine_scalar_index_field_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C4 / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=10) && (true)` | `O2 (affine_scalar_index_field_reader / op3)` |
| `O13 (affine_scalar_index_field_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C0 / `true` | `O4 (affine_scalar_index_field_reader / op5)` |
| `O13 (affine_scalar_index_field_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C0 / `true` | `O4 (affine_scalar_index_field_reader / op5)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / affine_scalar_index_field_reader / G0 +0x28 / 4 bytes / operation affine_scalar_index_field_reader O5 / index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O11 (affine_scalar_index_field_reader / V6)) * +0x20 bytes / original guard C0 `true` | field #2 / affine_scalar_index_two_callsite_caller / G1 +0x28 / 4 bytes (delta +0x0, may; index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O33 (affine_scalar_index_two_callsite_caller / V7)) * +0x20 bytes; context C8: true) | affine_scalar_index_two_callsite_caller O10 -> affine_scalar_index_field_reader O8 | C2 / affine_scalar_index_two_callsite_caller / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (true)` |
| field #0 / local observation / affine_scalar_index_field_reader / G0 +0x28 / 4 bytes / operation affine_scalar_index_field_reader O5 / index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O11 (affine_scalar_index_field_reader / V6)) * +0x20 bytes / original guard C0 `true` | field #3 / affine_scalar_index_two_callsite_caller / G1 +0x28 / 4 bytes (delta +0x0, may; index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O35 (affine_scalar_index_two_callsite_caller / V9)) * +0x20 bytes; context C9: true) | affine_scalar_index_two_callsite_caller O8 -> affine_scalar_index_field_reader O8 | C4 / affine_scalar_index_two_callsite_caller / `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=10) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F1 | O13 | - | - | No typed atoms | - | - | - | - |
| C3 | 0 | yes | F1 | O27 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F1 | O13 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C8 | C0 | affine_scalar_index_field_reader / F0 | `true` |
| C8 | C2 | affine_scalar_index_two_callsite_caller / F1 | `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (true)` |
| C9 | C0 | affine_scalar_index_field_reader / F0 | `true` |
| C9 | C4 | affine_scalar_index_two_callsite_caller / F1 | `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=10) && (true)` |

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
  O13["F0 / V8"]
  O14["F0 / V9"]
  O15["F0 / V10"]
  O27["F1 / V1"]
  O28["F1 / V2"]
  O29["F1 / V3"]
  O30["F1 / V4"]
  O31["F1 / V5"]
  O32["F1 / V6"]
  O33["F1 / V7"]
  O34["F1 / V8"]
  O35["F1 / V9"]
  O36["F1 / V10"]
  O37["F1 / V11"]
  O38["F1 / V12"]
  O39["F1 / V13"]
  O40["F1 / V14"]
  O13 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O8
  O8 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O9
  O36 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O17| O28
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O6
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O7
  O12 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O7
  O13 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O8
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O8
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O8
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O9
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O9
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O10
  O9 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O10
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O28
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O28
  O38 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O17| O29
  O28 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O17| O29
  O36 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O18| O30
  O39 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O19| O31
  O40 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O20| O32
  O32 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O21| O33
  O27 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O23| O34
  O31 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O24| O35
  O36 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O22| O13
  O36 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O22| O13
  O33 -.->|call argument / call argument transfer / 0..32 to 0..32 / c2 / boundary O22| O11
  O33 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c2 / boundary O22| O11
  O30 -.->|call return / call return transfer / 0..64 to 0..64 / c3 / boundary O22| O27
  O30 -.->|exact bits / call return transfer / 0..64 to 0..64 / c3 / boundary O22| O27
  O34 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O25| O13
  O34 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O25| O13
  O35 -.->|call argument / call argument transfer / 0..32 to 0..32 / c4 / boundary O25| O11
  O35 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c4 / boundary O25| O11
  O36 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O18| O30
  O27 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O23| O34
  O36 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O22| O13
  O30 -.->|same object / call return transfer / 0..64 to 0..64 / c3 / boundary O22| O27
  O34 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O25| O13
  O13 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O8
  O8 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O9
  O36 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O17| O28
  O13 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O8
  O13 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O2| O8
  O13 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O2| O8
  O8 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O9
  O8 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O3| O9
  O8 -.->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O3| O9
  O36 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O16| O28
  O36 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c2 / boundary O16| O28
  O36 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c3 / boundary O16| O28
  O13 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O8
  O13 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O2| O8
  O13 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c4 / boundary O2| O8
  O8 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O9
  O8 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O3| O9
  O8 -.->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O3| O9
  O36 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O16| O28
  O36 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c2 / boundary O16| O28
  O36 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c3 / boundary O16| O28
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O13 | unspecified | O8 | unspecified | 0 | `true` | must | 4 |
| address expression / delta +8 bytes | address calculation | O8 | unspecified | O9 | unspecified | 0 | `true` | must | 4 |
| address expression / delta +4 bytes | address calculation | O36 | unspecified | O28 | unspecified | 1 | `true` | must | 17 |
| computed dependency | address calculation | O11 | unspecified | O6 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O6 | unspecified | O7 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O12 | unspecified | O7 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O13 | unspecified | O8 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O7 | unspecified | O8 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O14 | unspecified | O8 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O8 | unspecified | O9 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O15 | unspecified | O9 | unspecified | - | `true` | may | 3 |
| computed dependency | memory load | O12 | unspecified | O10 | unspecified | - | `true` | may | 4 |
| computed dependency | memory load | O9 | unspecified | O10 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O36 | unspecified | O28 | unspecified | - | `true` | may | 16 |
| computed dependency | address calculation | O37 | unspecified | O28 | unspecified | - | `true` | may | 16 |
| computed dependency | memory load | O38 | unspecified | O29 | unspecified | - | `true` | may | 17 |
| computed dependency | memory load | O28 | unspecified | O29 | unspecified | - | `true` | may | 17 |
| exact bits | exact identity | O36 | [0,64) | O30 | [0,64) | - | `true` | must | 18 |
| exact bits | exact identity | O39 | [0,32) | O31 | [0,32) | - | `true` | must | 19 |
| exact bits | exact identity | O40 | [0,32) | O32 | [0,32) | - | `true` | must | 20 |
| exact bits | exact identity | O32 | [0,32) | O33 | [0,32) | - | `true` | must | 21 |
| exact bits | exact identity | O27 | [0,64) | O34 | [0,64) | - | `true` | must | 23 |
| exact bits | exact identity | O31 | [0,32) | O35 | [0,32) | - | `true` | must | 24 |
| call argument | call argument transfer | O36 | [0,64) | O13 | [0,64) | 2 | `true` | may | 22 |
| exact bits | call argument transfer | O36 | [0,64) | O13 | [0,64) | 2 | `true` | may | 22 |
| call argument | call argument transfer | O33 | [0,32) | O11 | [0,32) | 2 | `true` | may | 22 |
| exact bits | call argument transfer | O33 | [0,32) | O11 | [0,32) | 2 | `true` | may | 22 |
| call return | call return transfer | O30 | [0,64) | O27 | [0,64) | 3 | `target(affine_scalar_index_field_reader@ram:10375168) && true` | may | 22 |
| exact bits | call return transfer | O30 | [0,64) | O27 | [0,64) | 3 | `target(affine_scalar_index_field_reader@ram:10375168) && true` | may | 22 |
| call argument | call argument transfer | O34 | [0,64) | O13 | [0,64) | 4 | `true` | may | 25 |
| exact bits | call argument transfer | O34 | [0,64) | O13 | [0,64) | 4 | `true` | may | 25 |
| call argument | call argument transfer | O35 | [0,32) | O11 | [0,32) | 4 | `true` | may | 25 |
| exact bits | call argument transfer | O35 | [0,32) | O11 | [0,32) | 4 | `true` | may | 25 |
| same object | exact identity | O36 | [0,64) | O30 | [0,64) | - | `true` | must | 18 |
| same object | exact identity | O27 | [0,64) | O34 | [0,64) | - | `true` | must | 23 |
| same object | call argument transfer | O36 | [0,64) | O13 | [0,64) | 2 | `true` | may | 22 |
| same object | call return transfer | O30 | [0,64) | O27 | [0,64) | 3 | `target(affine_scalar_index_field_reader@ram:10375168) && true` | may | 22 |
| same object | call argument transfer | O34 | [0,64) | O13 | [0,64) | 4 | `true` | may | 25 |
| subobject / delta +32 bytes | address calculation | O13 | unspecified | O8 | unspecified | 0 | `true` | must | 4 |
| subobject / delta +8 bytes | address calculation | O8 | unspecified | O9 | unspecified | 0 | `true` | must | 4 |
| subobject / delta +4 bytes | address calculation | O36 | unspecified | O28 | unspecified | 1 | `true` | must | 17 |
| address expression / delta +32 bytes | address calculation | O13 | unspecified | O8 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +32 bytes | address calculation | O13 | unspecified | O8 | unspecified | 2 | `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (true)` | may | 2 |
| address expression / delta +32 bytes | address calculation | O13 | unspecified | O8 | unspecified | 4 | `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=10) && (true)` | may | 2 |
| address expression / delta +8 bytes | address calculation | O8 | unspecified | O9 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +8 bytes | address calculation | O8 | unspecified | O9 | unspecified | 2 | `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (true)` | may | 3 |
| address expression / delta +8 bytes | address calculation | O8 | unspecified | O9 | unspecified | 4 | `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=10) && (true)` | may | 3 |
| address expression / delta +4 bytes | address calculation | O36 | unspecified | O28 | unspecified | 1 | `true` | must | 16 |
| address expression / delta +4 bytes | address calculation | O36 | unspecified | O28 | unspecified | 2 | `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (true)` | may | 16 |
| address expression / delta +4 bytes | address calculation | O36 | unspecified | O28 | unspecified | 3 | `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (target(affine_scalar_index_field_reader@ram:10375168) && true)` | may | 16 |
| subobject / delta +32 bytes | address calculation | O13 | unspecified | O8 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +32 bytes | address calculation | O13 | unspecified | O8 | unspecified | 2 | `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (true)` | may | 2 |
| subobject / delta +32 bytes | address calculation | O13 | unspecified | O8 | unspecified | 4 | `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=10) && (true)` | may | 2 |
| subobject / delta +8 bytes | address calculation | O8 | unspecified | O9 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +8 bytes | address calculation | O8 | unspecified | O9 | unspecified | 2 | `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (true)` | may | 3 |
| subobject / delta +8 bytes | address calculation | O8 | unspecified | O9 | unspecified | 4 | `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=10) && (true)` | may | 3 |
| subobject / delta +4 bytes | address calculation | O36 | unspecified | O28 | unspecified | 1 | `true` | must | 16 |
| subobject / delta +4 bytes | address calculation | O36 | unspecified | O28 | unspecified | 2 | `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (true)` | may | 16 |
| subobject / delta +4 bytes | address calculation | O36 | unspecified | O28 | unspecified | 3 | `callsite(psm-function-sha256-v1-d16b58ae8d571748291dbda7a6efd7ae0738e77fa855469cc364cd6a56e8aa99,op=7) && (target(affine_scalar_index_field_reader@ram:10375168) && true)` | may | 16 |

## Independent machine oracle

### MUST

- The helper's original LOAD remains the provenance source for both caller-specific field views.
- Each projected equation uses its own caller actual as the dynamic index and retains stride 0x20.
- The helper's `index + 1` contributes a constant 0x20-byte adjustment, so the observed field offset is 0x28.

### MAY

- Equal helper code and element stride do not prove the two runtime index values equal.

### MUST NOT

- The index actuals are not unified with each other and are not treated as exact copies.

## Unresolved frontiers

No unresolved frontiers were returned.
