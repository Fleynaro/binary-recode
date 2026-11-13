# SharedCrossFunctionFieldSlotCarriesTypeUse

Two separate helpers access the same exact unguarded field through one caller-owned object view. The slot constraint carries the reader's floating-point use to the writer value while preserving separate machine values and operation provenance.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `shared-cross-function-field-type-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 3 / 15 / 24 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 1 |
| Current memory-state facts | 0 |
| Call input / return queries | 3 / 0 |
| Relations / fields / type uses / frontiers | 35 / 4 / 34 / 0 |
| Source instructions / exact encodings / observed bytes | 15 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `write_shared_float_field` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `use_shared_float_field` | 0 / 7 | 0 B | partial | `unavailable` | 0 |
| `read_shared_float_field` | 0 / 5 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `write_shared_float_field` at `ram:0x846900` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `use_shared_float_field` at `ram:0x846700` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `read_shared_float_field` at `ram:0x846800` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function read_shared_float_field

Entry: `ram:0x846800`; graph revision: 1; operations: 5; values: 9.

### Independent source-model oracle

```c
float read_shared_float_field(const Record *p) {
    return p->field_0x10 * 2.0f;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x846800 | 0 | INT_ADD | unique:0x846900:8 | register:0x8:8, const:0x10:8 |
| ram:0x846801 | 0 | LOAD | unique:0x846908:4 | const:0x1:8, unique:0x846900:8 |
| ram:0x846802 | 0 | FLOAT_MULT | unique:0x846910:4 | unique:0x846908:4, const:0x40000000:4 |
| ram:0x846803 | 0 | COPY | register:0x100:4 | unique:0x846910:4 |
| ram:0x846804 | 0 | RETURN | - | const:0x0:8 |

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

## Function write_shared_float_field

Entry: `ram:0x846900`; graph revision: 2; operations: 3; values: 6.

### Independent source-model oracle

```c
void write_shared_float_field(Record *p, float value) {
    p->field_0x10 = value;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x846900 | 0 | INT_ADD | unique:0x846a00:8 | register:0x8:8, const:0x10:8 |
| ram:0x846901 | 0 | STORE | - | const:0x1:8, unique:0x846a00:8, register:0x108:4 |
| ram:0x846902 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | write | 16 | no |

## Function use_shared_float_field

Entry: `ram:0x846700`; graph revision: 3; operations: 7; values: 9.

### Independent source-model oracle

```c
void use_shared_float_field(Record *p) {
    (void)read_shared_float_field(p);
    write_shared_float_field(p, 1.0f);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x846700 | 0 | COPY | unique:0x846800:8 | const:0x920000:8 |
| ram:0x846701 | 0 | COPY | register:0x8:8 | unique:0x846800:8 |
| ram:0x846702 | 0 | CALL | - | const:0x846800:8 |
| ram:0x846703 | 0 | COPY | register:0x8:8 | unique:0x846800:8 |
| ram:0x846704 | 0 | COPY | register:0x108:4 | const:0x3f800000:4 |
| ram:0x846705 | 0 | CALL | - | const:0x846900:8 |
| ram:0x846706 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  B_F2_2["block 2"]
  B_F2_3["block 3"]
  ENTRY_F2 -->|entry e1| B_F2_1
  B_F2_1 -->|e2 / unconditional| B_F2_2
  B_F2_2 -->|e3 / unconditional| B_F2_3
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |
| 3 | 2 | 3 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O16 (F1/V1), O17 (F1/V2), O18 (F1/V3), O20 (F1/V5) |
| 1 | O19 (F1/V4), O22 (F1/V7) |
| 2 | O32 (F2/V3), O33 (F2/V4) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O16, O17, O18, O20 | `copy.same-width.bits.v1` |
| 1 | O19, O22 | `copy.same-width.bits.v1` |
| 2 | O32, O33 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 4 bytes | whole access |  | write | floating point (32 bits, may) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | read | floating point (32 bits, must) | `true` | must | machine observation |
| G6 | 16 | 4 bytes | whole access |  | read | floating point (32 bits, must) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O3 / actual O2 / delta 0 |
| G6 | 16 | 4 bytes | whole access |  | write | floating point (32 bits, may) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O6 / actual O3 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x10/4B / W / floating point | F0 |
| S1 | G1 | 1 | yes | +0x10/4B / R / floating point | F1 |
| S2 | G6 | 1 | yes | +0x10/4B / RW / floating point | F2, F3 |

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
| `O4 (write_shared_float_field / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (write_shared_float_field / op2)` |
| `O4 (write_shared_float_field / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (write_shared_float_field / op2)` |
| `O3 (write_shared_float_field / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (write_shared_float_field / op2)` |
| `O3 (write_shared_float_field / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (write_shared_float_field / op2)` |
| `O34 (read_shared_float_field / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O26 (read_shared_float_field / op2)` |
| `O34 (read_shared_float_field / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O26 (read_shared_float_field / op2)` |
| `O30 (read_shared_float_field / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O26 (read_shared_float_field / op2)` |
| `O30 (read_shared_float_field / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O26 (read_shared_float_field / op2)` |
| `O32 (read_shared_float_field / V3)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O27 (read_shared_float_field / op3)` |
| `O31 (read_shared_float_field / V2)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O27 (read_shared_float_field / op3)` |
| `O3 (write_shared_float_field / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (write_shared_float_field / op2)` |
| `O21 (use_shared_float_field / V6)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O11 (use_shared_float_field / op3)` |
| `O23 (use_shared_float_field / V8)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O14 (use_shared_float_field / op6)` |
| `O30 (read_shared_float_field / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O26 (read_shared_float_field / op2)` |
| `O18 (use_shared_float_field / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-ab4681aa8f56d6eb4c4646b7d81cce399b147b732f521c6b2337076fa286a4c9,op=6) && (true)` | `O14 (use_shared_float_field / op6)` |
| `O17 (use_shared_float_field / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-ab4681aa8f56d6eb4c4646b7d81cce399b147b732f521c6b2337076fa286a4c9,op=3) && (true)` | `O11 (use_shared_float_field / op3)` |
| `O4 (write_shared_float_field / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (write_shared_float_field / op2)` |
| `O34 (read_shared_float_field / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O26 (read_shared_float_field / op2)` |
| `O16 (use_shared_float_field / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-ab4681aa8f56d6eb4c4646b7d81cce399b147b732f521c6b2337076fa286a4c9,op=6) && (true)` | `O12 (use_shared_float_field / op4)` |
| `O16 (use_shared_float_field / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-ab4681aa8f56d6eb4c4646b7d81cce399b147b732f521c6b2337076fa286a4c9,op=3) && (true)` | `O10 (use_shared_float_field / op2)` |
| `O18 (use_shared_float_field / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-ab4681aa8f56d6eb4c4646b7d81cce399b147b732f521c6b2337076fa286a4c9,op=6) && (true)` | `O14 (use_shared_float_field / op6)` |
| `O17 (use_shared_float_field / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-ab4681aa8f56d6eb4c4646b7d81cce399b147b732f521c6b2337076fa286a4c9,op=3) && (true)` | `O11 (use_shared_float_field / op3)` |
| `O20 (use_shared_float_field / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-ab4681aa8f56d6eb4c4646b7d81cce399b147b732f521c6b2337076fa286a4c9,op=6) && (true)` | `O9 (use_shared_float_field / op1)` |
| `O20 (use_shared_float_field / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-ab4681aa8f56d6eb4c4646b7d81cce399b147b732f521c6b2337076fa286a4c9,op=3) && (true)` | `O9 (use_shared_float_field / op1)` |
| `O16 (use_shared_float_field / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-ab4681aa8f56d6eb4c4646b7d81cce399b147b732f521c6b2337076fa286a4c9,op=6) && (true)` | `O12 (use_shared_float_field / op4)` |
| `O16 (use_shared_float_field / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-ab4681aa8f56d6eb4c4646b7d81cce399b147b732f521c6b2337076fa286a4c9,op=3) && (true)` | `O10 (use_shared_float_field / op2)` |
| `O20 (use_shared_float_field / V5)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-ab4681aa8f56d6eb4c4646b7d81cce399b147b732f521c6b2337076fa286a4c9,op=6) && (true)` | `O9 (use_shared_float_field / op1)` |
| `O20 (use_shared_float_field / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-ab4681aa8f56d6eb4c4646b7d81cce399b147b732f521c6b2337076fa286a4c9,op=3) && (true)` | `O9 (use_shared_float_field / op1)` |
| `O33 (read_shared_float_field / V4)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O28 (read_shared_float_field / op4)` |
| `O7 (write_shared_float_field / V5)` | floating point | 32 bits | whole value | upper requirement | none | may | - | `O1 (write_shared_float_field / op2)` |
| `O19 (use_shared_float_field / V4)` | floating point | 32 bits | whole value | upper requirement | none | may | - | `O19 (use_shared_float_field / V4)` |
| `O19 (use_shared_float_field / V4)` | floating point | 32 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-ab4681aa8f56d6eb4c4646b7d81cce399b147b732f521c6b2337076fa286a4c9,op=6) && (true)` | `O14 (use_shared_float_field / op6)` |
| `O22 (use_shared_float_field / V7)` | floating point | 32 bits | whole value | upper requirement | none | may | - | `O13 (use_shared_float_field / op5)` |
| `O22 (use_shared_float_field / V7)` | floating point | 32 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-ab4681aa8f56d6eb4c4646b7d81cce399b147b732f521c6b2337076fa286a4c9,op=6) && (true)` | `O13 (use_shared_float_field / op5)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / write_shared_float_field / G0 +0x10 / 4 bytes / operation write_shared_float_field O2 / constant address / original guard C0 `true` | field #2 / use_shared_float_field / G6 +0x10 / 4 bytes (delta +0x0, may; constant address; context C6: true) | use_shared_float_field O3 -> write_shared_float_field O2 | C3 / use_shared_float_field / `callsite(psm-function-sha256-v1-ab4681aa8f56d6eb4c4646b7d81cce399b147b732f521c6b2337076fa286a4c9,op=6) && (true)` |
| field #1 / local observation / read_shared_float_field / G1 +0x10 / 4 bytes / operation read_shared_float_field O2 / constant address / original guard C1 `true` | field #3 / use_shared_float_field / G6 +0x10 / 4 bytes (delta +0x0, may; constant address; context C7: true) | use_shared_float_field O2 -> read_shared_float_field O5 | C2 / use_shared_float_field / `callsite(psm-function-sha256-v1-ab4681aa8f56d6eb4c4646b7d81cce399b147b732f521c6b2337076fa286a4c9,op=3) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F1 | O34 | - | - | No typed atoms | - | - | - | - |
| C3 | 0 | yes | F1 | O4 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C6 | C0 | write_shared_float_field / F0 | `true` |
| C6 | C3 | use_shared_float_field / F1 | `callsite(psm-function-sha256-v1-ab4681aa8f56d6eb4c4646b7d81cce399b147b732f521c6b2337076fa286a4c9,op=6) && (true)` |
| C7 | C1 | read_shared_float_field / F2 | `true` |
| C7 | C2 | use_shared_float_field / F1 | `callsite(psm-function-sha256-v1-ab4681aa8f56d6eb4c4646b7d81cce399b147b732f521c6b2337076fa286a4c9,op=3) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O7["F0 / V5"]
  O16["F1 / V1"]
  O17["F1 / V2"]
  O18["F1 / V3"]
  O19["F1 / V4"]
  O20["F1 / V5"]
  O22["F1 / V7"]
  O30["F2 / V1"]
  O31["F2 / V2"]
  O32["F2 / V3"]
  O33["F2 / V4"]
  O34["F2 / V5"]
  O35["F2 / V6"]
  O36["F2 / V7"]
  O37["F2 / V8"]
  O4 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O34 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O26| O30
  O19 -.->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary none| O7
  O22 -.->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O13| O19
  O4 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O20 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O9| O16
  O16 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O10| O17
  O16 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O12| O18
  O22 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O13| O19
  O34 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O30
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O30
  O36 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O26| O31
  O30 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O26| O31
  O31 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O27| O32
  O37 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O27| O32
  O32 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O28| O33
  O17 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O11| O34
  O17 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O11| O34
  O18 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O14| O4
  O18 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O14| O4
  O19 -.->|call argument / call argument transfer / 0..32 to 0..32 / c3 / boundary O14| O7
  O19 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c3 / boundary O14| O7
  O20 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O9| O16
  O16 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O10| O17
  O16 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O12| O18
  O17 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O11| O34
  O18 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O14| O4
  O4 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O34 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O26| O30
  O4 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O34 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O25| O30
  O4 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O34 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O25| O30
  O7 -.->|type assignability / unspecified / unspecified to unspecified / c- / boundary none| O31
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O34 | unspecified | O30 | unspecified | 1 | `true` | must | 26 |
| exact bits | exact identity | O19 | [0,32) | O7 | [0,32) | - | `true` | may | - |
| exact bits | exact identity | O22 | [0,32) | O19 | [0,32) | - | `true` | may | 13 |
| computed dependency | address calculation | O4 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| exact bits | exact identity | O20 | [0,64) | O16 | [0,64) | - | `true` | must | 9 |
| exact bits | exact identity | O16 | [0,64) | O17 | [0,64) | - | `true` | must | 10 |
| exact bits | exact identity | O16 | [0,64) | O18 | [0,64) | - | `true` | must | 12 |
| exact bits | exact identity | O22 | [0,32) | O19 | [0,32) | - | `true` | must | 13 |
| computed dependency | address calculation | O34 | unspecified | O30 | unspecified | - | `true` | may | 25 |
| computed dependency | address calculation | O35 | unspecified | O30 | unspecified | - | `true` | may | 25 |
| computed dependency | memory load | O36 | unspecified | O31 | unspecified | - | `true` | may | 26 |
| computed dependency | memory load | O30 | unspecified | O31 | unspecified | - | `true` | may | 26 |
| computed dependency | computed | O31 | unspecified | O32 | unspecified | - | `true` | may | 27 |
| computed dependency | computed | O37 | unspecified | O32 | unspecified | - | `true` | may | 27 |
| exact bits | exact identity | O32 | [0,32) | O33 | [0,32) | - | `true` | must | 28 |
| call argument | call argument transfer | O17 | [0,64) | O34 | [0,64) | 2 | `true` | may | 11 |
| exact bits | call argument transfer | O17 | [0,64) | O34 | [0,64) | 2 | `true` | may | 11 |
| call argument | call argument transfer | O18 | [0,64) | O4 | [0,64) | 3 | `true` | may | 14 |
| exact bits | call argument transfer | O18 | [0,64) | O4 | [0,64) | 3 | `true` | may | 14 |
| call argument | call argument transfer | O19 | [0,32) | O7 | [0,32) | 3 | `true` | may | 14 |
| exact bits | call argument transfer | O19 | [0,32) | O7 | [0,32) | 3 | `true` | may | 14 |
| same object | exact identity | O20 | [0,64) | O16 | [0,64) | - | `true` | must | 9 |
| same object | exact identity | O16 | [0,64) | O17 | [0,64) | - | `true` | must | 10 |
| same object | exact identity | O16 | [0,64) | O18 | [0,64) | - | `true` | must | 12 |
| same object | call argument transfer | O17 | [0,64) | O34 | [0,64) | 2 | `true` | may | 11 |
| same object | call argument transfer | O18 | [0,64) | O4 | [0,64) | 3 | `true` | may | 14 |
| subobject / delta +16 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +16 bytes | address calculation | O34 | unspecified | O30 | unspecified | 1 | `true` | must | 26 |
| address expression / delta +16 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +16 bytes | address calculation | O34 | unspecified | O30 | unspecified | 1 | `true` | must | 25 |
| subobject / delta +16 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +16 bytes | address calculation | O34 | unspecified | O30 | unspecified | 1 | `true` | must | 25 |
| type assignability | unspecified | O7 | unspecified | O31 | unspecified | - | `true` | may | - |

## Independent machine oracle

### MUST

- The reader loads four bytes from offset +0x10 and uses the result in FLOAT_MULT.
- The writer stores its four-byte XMM1 value to the same projected field slot.
- The model emits a MAY compatible-type relation supported by the two memory operations; no ExactBits or SameType relation is introduced.

### MAY

- The fixture has no branch guard on either field access, so both callsite projections describe one unconditional field-slot interpretation.

### MUST NOT

- The field-slot relation is a type constraint only. It does not claim that the reader observes the writer's particular runtime value or that the two source values have nominally equal types.

## Unresolved frontiers

No unresolved frontiers were returned.
