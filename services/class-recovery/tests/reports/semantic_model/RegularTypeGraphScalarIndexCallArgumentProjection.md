# RegularTypeGraphScalarIndexCallArgumentProjection

The caller invokes one helper twice with the same base pointer but distinct scalar indices. The helper computes base + index * 0x20 + 8 locally. Its projected field equations must substitute the callee's RDX formal with the exact caller actual at each callsite, preserving the distinct `i` and `j` coordinates.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `affine-scalar-index-callsite-rebase-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 2 / 15 / 24 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 4 / 1 |
| Relations / fields / type uses / frontiers | 44 / 4 / 29 / 0 |
| Source instructions / exact encodings / observed bytes | 15 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `affine_scalar_index_two_callsite_caller` | 0 / 11 | 0 B | partial | `unavailable` | 0 |
| `affine_scalar_index_field_reader` | 0 / 4 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `affine_scalar_index_two_callsite_caller` at `ram:0x9e2000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `affine_scalar_index_field_reader` at `ram:0x9e3000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function affine_scalar_index_two_callsite_caller

Entry: `ram:0x9e2000`; graph revision: 1; operations: 11; values: 16.

### Independent source-model oracle

```c
struct Element { unsigned int reserved; unsigned int marker; unsigned int value; unsigned char tail[0x14]; };
unsigned int use_elements(Element *base, unsigned int i, unsigned int j) {
    (void)base->marker;
    unsigned int first = read_element_value(base, i);
    unsigned int second = read_element_value(base, j);
    return first + second;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e2000 | 0 | INT_ADD | unique:0x9e2100:8 | register:0x8:8, const:0x4:8 |
| ram:0x9e2001 | 0 | LOAD | unique:0x9e2108:4 | const:0x1:8, unique:0x9e2100:8 |
| ram:0x9e2002 | 0 | COPY | register:0x30:8 | register:0x8:8 |
| ram:0x9e2003 | 0 | COPY | unique:0x9e2118:4 | register:0x40:4 |
| ram:0x9e2004 | 0 | COPY | unique:0x9e2110:4 | register:0x10:4 |
| ram:0x9e2005 | 0 | COPY | register:0x10:4 | unique:0x9e2110:4 |
| ram:0x9e2006 | 0 | CALL | - | const:0x9e3000:8 |
| ram:0x9e2007 | 0 | COPY | register:0x8:8 | register:0x30:8 |
| ram:0x9e2008 | 0 | COPY | register:0x10:4 | unique:0x9e2118:4 |
| ram:0x9e2009 | 0 | CALL | - | const:0x9e3000:8 |
| ram:0x9e200a | 0 | RETURN | - | const:0x0:8 |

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

Entry: `ram:0x9e3000`; graph revision: 2; operations: 4; values: 8.

### Independent source-model oracle

```c
unsigned int read_element_value(Element *base, unsigned int index) {
    return base[index].value;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e3000 | 0 | PTRADD | unique:0x9e3100:8 | register:0x8:8, register:0x10:4, const:0x20:8 |
| ram:0x9e3001 | 0 | INT_ADD | unique:0x9e3108:8 | unique:0x9e3100:8, const:0x8:8 |
| ram:0x9e3002 | 0 | LOAD | unique:0x9e3110:4 | const:0x1:8, unique:0x9e3108:8 |
| ram:0x9e3003 | 0 | RETURN | - | unique:0x9e3110:4 |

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
| 1 | 3 | 4 bytes | read | 8 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O11 (F0/V1), O18 (F0/V8) |
| 1 | O14 (F0/V4), O20 (F0/V10) |
| 2 | O15 (F0/V5), O19 (F0/V9), O23 (F0/V13) |
| 3 | O16 (F0/V6), O17 (F0/V7), O24 (F0/V14) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O11, O18 | `copy.same-width.bits.v1` |
| 1 | O14, O20 | `copy.same-width.bits.v1` |
| 2 | O15, O19, O23 | `copy.same-width.bits.v1` |
| 3 | O16, O17, O24 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 4 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G0 | 8 | 4 bytes | whole access | O17 * 32 | read | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O7 / actual O10 / delta 0 |
| G0 | 8 | 4 bytes | whole access | O19 * 32 | read | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O10 / actual O8 / delta 0 |
| G1 | 8 | 4 bytes | whole access | O35 * 32 | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 2 | yes | +0x4/4B / R<br>+0x8/4B strides{32} / R | F0, F2, F3 |
| S1 | G1 | 1 | yes | +0x8/4B strides{32} / R | F1 |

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
| `O20 (affine_scalar_index_two_callsite_caller / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (affine_scalar_index_two_callsite_caller / op2)` |
| `O20 (affine_scalar_index_two_callsite_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (affine_scalar_index_two_callsite_caller / op2)` |
| `O12 (affine_scalar_index_two_callsite_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (affine_scalar_index_two_callsite_caller / op2)` |
| `O12 (affine_scalar_index_two_callsite_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (affine_scalar_index_two_callsite_caller / op2)` |
| `O34 (affine_scalar_index_field_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O29 (affine_scalar_index_field_reader / op3)` |
| `O34 (affine_scalar_index_field_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O29 (affine_scalar_index_field_reader / op3)` |
| `O32 (affine_scalar_index_field_reader / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O29 (affine_scalar_index_field_reader / op3)` |
| `O32 (affine_scalar_index_field_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O29 (affine_scalar_index_field_reader / op3)` |
| `O12 (affine_scalar_index_two_callsite_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (affine_scalar_index_two_callsite_caller / op2)` |
| `O25 (affine_scalar_index_two_callsite_caller / V15)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O6 (affine_scalar_index_two_callsite_caller / op7)` |
| `O25 (affine_scalar_index_two_callsite_caller / V15)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O9 (affine_scalar_index_two_callsite_caller / op10)` |
| `O32 (affine_scalar_index_field_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O29 (affine_scalar_index_field_reader / op3)` |
| `O14 (affine_scalar_index_two_callsite_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (affine_scalar_index_two_callsite_caller / op3)` |
| `O34 (affine_scalar_index_field_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-32249fd00d879de1659e6ca61d854dc86e7150a387a1122f69cf8b5a7a0ae2bc,op=7) && (true)` | `O6 (affine_scalar_index_two_callsite_caller / op7)` |
| `O20 (affine_scalar_index_two_callsite_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-32249fd00d879de1659e6ca61d854dc86e7150a387a1122f69cf8b5a7a0ae2bc,op=7) && (true)` | `O6 (affine_scalar_index_two_callsite_caller / op7)` |
| `O18 (affine_scalar_index_two_callsite_caller / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-32249fd00d879de1659e6ca61d854dc86e7150a387a1122f69cf8b5a7a0ae2bc,op=10) && (true)` | `O9 (affine_scalar_index_two_callsite_caller / op10)` |
| `O31 (affine_scalar_index_field_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O29 (affine_scalar_index_field_reader / op3)` |
| `O20 (affine_scalar_index_two_callsite_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (affine_scalar_index_two_callsite_caller / op2)` |
| `O31 (affine_scalar_index_field_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O29 (affine_scalar_index_field_reader / op3)` |
| `O11 (affine_scalar_index_two_callsite_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-32249fd00d879de1659e6ca61d854dc86e7150a387a1122f69cf8b5a7a0ae2bc,op=7) && (target(affine_scalar_index_field_reader@ram:10366976) && true)` | `O6 (affine_scalar_index_two_callsite_caller / op7)` |
| `O11 (affine_scalar_index_two_callsite_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-32249fd00d879de1659e6ca61d854dc86e7150a387a1122f69cf8b5a7a0ae2bc,op=10) && (true)` | `O7 (affine_scalar_index_two_callsite_caller / op8)` |
| `O18 (affine_scalar_index_two_callsite_caller / V8)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-32249fd00d879de1659e6ca61d854dc86e7150a387a1122f69cf8b5a7a0ae2bc,op=7) && (target(affine_scalar_index_field_reader@ram:10366976) && true)` | `O7 (affine_scalar_index_two_callsite_caller / op8)` |
| `O14 (affine_scalar_index_two_callsite_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-32249fd00d879de1659e6ca61d854dc86e7150a387a1122f69cf8b5a7a0ae2bc,op=7) && (target(affine_scalar_index_field_reader@ram:10366976) && true)` | `O6 (affine_scalar_index_two_callsite_caller / op7)` |
| `O34 (affine_scalar_index_field_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-32249fd00d879de1659e6ca61d854dc86e7150a387a1122f69cf8b5a7a0ae2bc,op=10) && (true)` | `O9 (affine_scalar_index_two_callsite_caller / op10)` |
| `O20 (affine_scalar_index_two_callsite_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-32249fd00d879de1659e6ca61d854dc86e7150a387a1122f69cf8b5a7a0ae2bc,op=7) && (target(affine_scalar_index_field_reader@ram:10366976) && true)` | `O2 (affine_scalar_index_two_callsite_caller / op3)` |
| `O12 (affine_scalar_index_two_callsite_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-32249fd00d879de1659e6ca61d854dc86e7150a387a1122f69cf8b5a7a0ae2bc,op=7) && (true)` | `O0 (affine_scalar_index_two_callsite_caller / op1)` |
| `O12 (affine_scalar_index_two_callsite_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-32249fd00d879de1659e6ca61d854dc86e7150a387a1122f69cf8b5a7a0ae2bc,op=7) && (target(affine_scalar_index_field_reader@ram:10366976) && true)` | `O0 (affine_scalar_index_two_callsite_caller / op1)` |
| `O20 (affine_scalar_index_two_callsite_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-32249fd00d879de1659e6ca61d854dc86e7150a387a1122f69cf8b5a7a0ae2bc,op=7) && (true)` | `O0 (affine_scalar_index_two_callsite_caller / op1)` |
| `O20 (affine_scalar_index_two_callsite_caller / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-32249fd00d879de1659e6ca61d854dc86e7150a387a1122f69cf8b5a7a0ae2bc,op=7) && (target(affine_scalar_index_field_reader@ram:10366976) && true)` | `O0 (affine_scalar_index_two_callsite_caller / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #1 / local observation / affine_scalar_index_field_reader / G1 +0x8 / 4 bytes / operation affine_scalar_index_field_reader O3 / index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O35 (affine_scalar_index_field_reader / V5)) * +0x20 bytes / original guard C1 `true` | field #2 / affine_scalar_index_two_callsite_caller / G0 +0x8 / 4 bytes (delta +0x0, may; index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O17 (affine_scalar_index_two_callsite_caller / V7)) * +0x20 bytes; context C7: true) | affine_scalar_index_two_callsite_caller O10 -> affine_scalar_index_field_reader O4 | C2 / affine_scalar_index_two_callsite_caller / `callsite(psm-function-sha256-v1-32249fd00d879de1659e6ca61d854dc86e7150a387a1122f69cf8b5a7a0ae2bc,op=7) && (true)` |
| field #1 / local observation / affine_scalar_index_field_reader / G1 +0x8 / 4 bytes / operation affine_scalar_index_field_reader O3 / index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O35 (affine_scalar_index_field_reader / V5)) * +0x20 bytes / original guard C1 `true` | field #3 / affine_scalar_index_two_callsite_caller / G0 +0x8 / 4 bytes (delta +0x0, may; index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O19 (affine_scalar_index_two_callsite_caller / V9)) * +0x20 bytes; context C8: true) | affine_scalar_index_two_callsite_caller O8 -> affine_scalar_index_field_reader O4 | C4 / affine_scalar_index_two_callsite_caller / `callsite(psm-function-sha256-v1-32249fd00d879de1659e6ca61d854dc86e7150a387a1122f69cf8b5a7a0ae2bc,op=10) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F0 | O34 | - | - | No typed atoms | - | - | - | - |
| C3 | 0 | yes | F0 | O11 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F0 | O34 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C7 | C1 | affine_scalar_index_field_reader / F1 | `true` |
| C7 | C2 | affine_scalar_index_two_callsite_caller / F0 | `callsite(psm-function-sha256-v1-32249fd00d879de1659e6ca61d854dc86e7150a387a1122f69cf8b5a7a0ae2bc,op=7) && (true)` |
| C8 | C1 | affine_scalar_index_field_reader / F1 | `true` |
| C8 | C4 | affine_scalar_index_two_callsite_caller / F0 | `callsite(psm-function-sha256-v1-32249fd00d879de1659e6ca61d854dc86e7150a387a1122f69cf8b5a7a0ae2bc,op=10) && (true)` |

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
  O24["F0 / V14"]
  O31["F1 / V1"]
  O32["F1 / V2"]
  O33["F1 / V3"]
  O34["F1 / V4"]
  O35["F1 / V5"]
  O36["F1 / V6"]
  O37["F1 / V7"]
  O38["F1 / V8"]
  O20 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O12
  O31 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O29| O32
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O12
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O12
  O22 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O13
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O13
  O20 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O2| O14
  O23 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O3| O15
  O24 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O4| O16
  O16 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O5| O17
  O11 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O7| O18
  O15 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O8| O19
  O34 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O31
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O31
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O27| O31
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O28| O32
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O28| O32
  O38 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O29| O33
  O32 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O29| O33
  O20 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O6| O34
  O20 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O6| O34
  O17 -.->|call argument / call argument transfer / 0..32 to 0..32 / c2 / boundary O6| O35
  O17 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c2 / boundary O6| O35
  O14 -.->|call return / call return transfer / 0..64 to 0..64 / c3 / boundary O6| O11
  O14 -.->|exact bits / call return transfer / 0..64 to 0..64 / c3 / boundary O6| O11
  O18 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O9| O34
  O18 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O9| O34
  O19 -.->|call argument / call argument transfer / 0..32 to 0..32 / c4 / boundary O9| O35
  O19 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c4 / boundary O9| O35
  O20 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O2| O14
  O11 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O7| O18
  O20 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O6| O34
  O14 -.->|same object / call return transfer / 0..64 to 0..64 / c3 / boundary O6| O11
  O18 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O9| O34
  O20 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O12
  O31 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O29| O32
  O20 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O12
  O20 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c2 / boundary O0| O12
  O20 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O12
  O31 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O28| O32
  O20 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O12
  O20 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c2 / boundary O0| O12
  O20 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O12
  O31 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O28| O32
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +4 bytes | address calculation | O20 | unspecified | O12 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O31 | unspecified | O32 | unspecified | 1 | `true` | must | 29 |
| computed dependency | address calculation | O20 | unspecified | O12 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O21 | unspecified | O12 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O22 | unspecified | O13 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O12 | unspecified | O13 | unspecified | - | `true` | may | 1 |
| exact bits | exact identity | O20 | [0,64) | O14 | [0,64) | - | `true` | must | 2 |
| exact bits | exact identity | O23 | [0,32) | O15 | [0,32) | - | `true` | must | 3 |
| exact bits | exact identity | O24 | [0,32) | O16 | [0,32) | - | `true` | must | 4 |
| exact bits | exact identity | O16 | [0,32) | O17 | [0,32) | - | `true` | must | 5 |
| exact bits | exact identity | O11 | [0,64) | O18 | [0,64) | - | `true` | must | 7 |
| exact bits | exact identity | O15 | [0,32) | O19 | [0,32) | - | `true` | must | 8 |
| computed dependency | address calculation | O34 | unspecified | O31 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O35 | unspecified | O31 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O36 | unspecified | O31 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O31 | unspecified | O32 | unspecified | - | `true` | may | 28 |
| computed dependency | address calculation | O37 | unspecified | O32 | unspecified | - | `true` | may | 28 |
| computed dependency | memory load | O38 | unspecified | O33 | unspecified | - | `true` | may | 29 |
| computed dependency | memory load | O32 | unspecified | O33 | unspecified | - | `true` | may | 29 |
| call argument | call argument transfer | O20 | [0,64) | O34 | [0,64) | 2 | `true` | may | 6 |
| exact bits | call argument transfer | O20 | [0,64) | O34 | [0,64) | 2 | `true` | may | 6 |
| call argument | call argument transfer | O17 | [0,32) | O35 | [0,32) | 2 | `true` | may | 6 |
| exact bits | call argument transfer | O17 | [0,32) | O35 | [0,32) | 2 | `true` | may | 6 |
| call return | call return transfer | O14 | [0,64) | O11 | [0,64) | 3 | `target(affine_scalar_index_field_reader@ram:10366976) && true` | may | 6 |
| exact bits | call return transfer | O14 | [0,64) | O11 | [0,64) | 3 | `target(affine_scalar_index_field_reader@ram:10366976) && true` | may | 6 |
| call argument | call argument transfer | O18 | [0,64) | O34 | [0,64) | 4 | `true` | may | 9 |
| exact bits | call argument transfer | O18 | [0,64) | O34 | [0,64) | 4 | `true` | may | 9 |
| call argument | call argument transfer | O19 | [0,32) | O35 | [0,32) | 4 | `true` | may | 9 |
| exact bits | call argument transfer | O19 | [0,32) | O35 | [0,32) | 4 | `true` | may | 9 |
| same object | exact identity | O20 | [0,64) | O14 | [0,64) | - | `true` | must | 2 |
| same object | exact identity | O11 | [0,64) | O18 | [0,64) | - | `true` | must | 7 |
| same object | call argument transfer | O20 | [0,64) | O34 | [0,64) | 2 | `true` | may | 6 |
| same object | call return transfer | O14 | [0,64) | O11 | [0,64) | 3 | `target(affine_scalar_index_field_reader@ram:10366976) && true` | may | 6 |
| same object | call argument transfer | O18 | [0,64) | O34 | [0,64) | 4 | `true` | may | 9 |
| subobject / delta +4 bytes | address calculation | O20 | unspecified | O12 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O31 | unspecified | O32 | unspecified | 1 | `true` | must | 29 |
| address expression / delta +4 bytes | address calculation | O20 | unspecified | O12 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +4 bytes | address calculation | O20 | unspecified | O12 | unspecified | 2 | `callsite(psm-function-sha256-v1-32249fd00d879de1659e6ca61d854dc86e7150a387a1122f69cf8b5a7a0ae2bc,op=7) && (true)` | may | 0 |
| address expression / delta +4 bytes | address calculation | O20 | unspecified | O12 | unspecified | 3 | `callsite(psm-function-sha256-v1-32249fd00d879de1659e6ca61d854dc86e7150a387a1122f69cf8b5a7a0ae2bc,op=7) && (target(affine_scalar_index_field_reader@ram:10366976) && true)` | may | 0 |
| address expression / delta +8 bytes | address calculation | O31 | unspecified | O32 | unspecified | 1 | `true` | must | 28 |
| subobject / delta +4 bytes | address calculation | O20 | unspecified | O12 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +4 bytes | address calculation | O20 | unspecified | O12 | unspecified | 2 | `callsite(psm-function-sha256-v1-32249fd00d879de1659e6ca61d854dc86e7150a387a1122f69cf8b5a7a0ae2bc,op=7) && (true)` | may | 0 |
| subobject / delta +4 bytes | address calculation | O20 | unspecified | O12 | unspecified | 3 | `callsite(psm-function-sha256-v1-32249fd00d879de1659e6ca61d854dc86e7150a387a1122f69cf8b5a7a0ae2bc,op=7) && (target(affine_scalar_index_field_reader@ram:10366976) && true)` | may | 0 |
| subobject / delta +8 bytes | address calculation | O31 | unspecified | O32 | unspecified | 1 | `true` | must | 28 |

## Independent machine oracle

### MUST

- The helper's original indexed LOAD remains the provenance source for both caller views.
- The first projected field uses the actual index passed at the first callsite; the second uses the value copied from R8 into RDX at the second callsite.
- Each projected field retains the helper's 0x20-byte stride and +0x08 field offset.

### MAY

- The two callsite-specific field views have the same element shape but retain distinct runtime index values.

### MUST NOT

- The projection does not claim that the two actual index values differ at runtime or that their loaded values are equal.

## Unresolved frontiers

No unresolved frontiers were returned.
