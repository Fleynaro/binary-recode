# RegularTypeGraphAffineCallReceiverProjection

The caller selects an element using `base + index * 0x20`, copies that computed pointer into RCX, and invokes a helper that reads four bytes at receiver offset +0x08. The semantic index must expose the caller-relative field equation while keeping the arithmetic dependency distinct from value identity.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `affine-call-receiver-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 2 / 9 / 17 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 1 / 0 |
| Relations / fields / type uses / frontiers | 24 / 3 / 17 / 0 |
| Source instructions / exact encodings / observed bytes | 9 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `affine_receiver_indexed_caller` | 0 / 6 | 0 B | partial | `unavailable` | 0 |
| `affine_receiver_field_reader` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `affine_receiver_indexed_caller` at `ram:0x9e0000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `affine_receiver_field_reader` at `ram:0x9e1000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function affine_receiver_indexed_caller

Entry: `ram:0x9e0000`; graph revision: 1; operations: 6; values: 11.

### Independent source-model oracle

```c
struct Record { unsigned int reserved; unsigned int marker; unsigned int payload; unsigned char tail[0x14]; };
void affine_receiver_indexed_caller(Record *base, unsigned int index) {
    (void)base->marker;
    affine_receiver_field_reader((Record *)((char *)base + index * 0x20));
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e0000 | 0 | INT_ADD | unique:0x9e0100:8 | register:0x8:8, const:0x4:8 |
| ram:0x9e0001 | 0 | LOAD | unique:0x9e0108:4 | const:0x1:8, unique:0x9e0100:8 |
| ram:0x9e0002 | 0 | PTRADD | unique:0x9e0110:8 | register:0x8:8, register:0x10:4, const:0x20:8 |
| ram:0x9e0003 | 0 | COPY | register:0x8:8 | unique:0x9e0110:8 |
| ram:0x9e0004 | 0 | CALL | - | const:0x9e1000:8 |
| ram:0x9e0005 | 0 | RETURN | - | const:0x0:8 |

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

## Function affine_receiver_field_reader

Entry: `ram:0x9e1000`; graph revision: 2; operations: 3; values: 6.

### Independent source-model oracle

```c
unsigned int affine_receiver_field_reader(Record *receiver) {
    return receiver->payload;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e1000 | 0 | INT_ADD | unique:0x9e1100:8 | register:0x8:8, const:0x8:8 |
| ram:0x9e1001 | 0 | LOAD | unique:0x9e1108:4 | const:0x1:8, unique:0x9e1100:8 |
| ram:0x9e1002 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 8 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O8 (F0/V3), O9 (F0/V4) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O8, O9 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 4 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G0 | 8 | 4 bytes | whole access | O13 * 32 | read | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O5 / actual O4 / delta 0 |
| G1 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 2 | yes | +0x4/4B / R<br>+0x8/4B strides{32} / R | F0, F2 |
| S1 | G1 | 1 | yes | +0x8/4B / R | F1 |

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
| `O10 (affine_receiver_indexed_caller / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (affine_receiver_indexed_caller / op2)` |
| `O10 (affine_receiver_indexed_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (affine_receiver_indexed_caller / op2)` |
| `O6 (affine_receiver_indexed_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (affine_receiver_indexed_caller / op2)` |
| `O6 (affine_receiver_indexed_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (affine_receiver_indexed_caller / op2)` |
| `O22 (affine_receiver_field_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O18 (affine_receiver_field_reader / op2)` |
| `O22 (affine_receiver_field_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O18 (affine_receiver_field_reader / op2)` |
| `O20 (affine_receiver_field_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O18 (affine_receiver_field_reader / op2)` |
| `O20 (affine_receiver_field_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O18 (affine_receiver_field_reader / op2)` |
| `O6 (affine_receiver_indexed_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (affine_receiver_indexed_caller / op2)` |
| `O15 (affine_receiver_indexed_caller / V10)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O4 (affine_receiver_indexed_caller / op5)` |
| `O20 (affine_receiver_field_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O18 (affine_receiver_field_reader / op2)` |
| `O9 (affine_receiver_indexed_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-496c9a640486233f42bf8054053b829ef55b54a8d7794ca6df530f2f43e3f62a,op=5) && (true)` | `O4 (affine_receiver_indexed_caller / op5)` |
| `O10 (affine_receiver_indexed_caller / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (affine_receiver_indexed_caller / op2)` |
| `O22 (affine_receiver_field_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O18 (affine_receiver_field_reader / op2)` |
| `O8 (affine_receiver_indexed_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-496c9a640486233f42bf8054053b829ef55b54a8d7794ca6df530f2f43e3f62a,op=5) && (true)` | `O3 (affine_receiver_indexed_caller / op4)` |
| `O9 (affine_receiver_indexed_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-496c9a640486233f42bf8054053b829ef55b54a8d7794ca6df530f2f43e3f62a,op=5) && (true)` | `O4 (affine_receiver_indexed_caller / op5)` |
| `O8 (affine_receiver_indexed_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-496c9a640486233f42bf8054053b829ef55b54a8d7794ca6df530f2f43e3f62a,op=5) && (true)` | `O3 (affine_receiver_indexed_caller / op4)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #1 / local observation / affine_receiver_field_reader / G1 +0x8 / 4 bytes / operation affine_receiver_field_reader O2 / constant address / original guard C1 `true` | field #2 / affine_receiver_indexed_caller / G0 +0x8 / 4 bytes (delta +0x0, may; index terms: RDX slice at byte +0 (register offset 0x10, 4 bytes) (O13 (affine_receiver_indexed_caller / V8)) * +0x20 bytes; context C5: true) | affine_receiver_indexed_caller O4 -> affine_receiver_field_reader O3 | C2 / affine_receiver_indexed_caller / `callsite(psm-function-sha256-v1-496c9a640486233f42bf8054053b829ef55b54a8d7794ca6df530f2f43e3f62a,op=5) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F0 | O22 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C5 | C1 | affine_receiver_field_reader / F1 | `true` |
| C5 | C2 | affine_receiver_indexed_caller / F0 | `callsite(psm-function-sha256-v1-496c9a640486233f42bf8054053b829ef55b54a8d7794ca6df530f2f43e3f62a,op=5) && (true)` |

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
  O20["F1 / V1"]
  O21["F1 / V2"]
  O22["F1 / V3"]
  O23["F1 / V4"]
  O24["F1 / V5"]
  O10 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O6
  O22 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O18| O20
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O6
  O11 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O6
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O7
  O6 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O7
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O8
  O13 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O8
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O8
  O8 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O3| O9
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O17| O20
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O17| O20
  O24 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O18| O21
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O18| O21
  O9 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O4| O22
  O9 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O4| O22
  O8 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O3| O9
  O9 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O4| O22
  O10 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O6
  O22 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O18| O20
  O10 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O6
  O22 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O17| O20
  O10 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O6
  O22 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O17| O20
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +4 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +8 bytes | address calculation | O22 | unspecified | O20 | unspecified | 1 | `true` | must | 18 |
| computed dependency | address calculation | O10 | unspecified | O6 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O11 | unspecified | O6 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O12 | unspecified | O7 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O6 | unspecified | O7 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O10 | unspecified | O8 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O13 | unspecified | O8 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O14 | unspecified | O8 | unspecified | - | `true` | may | 2 |
| exact bits | exact identity | O8 | [0,64) | O9 | [0,64) | - | `true` | must | 3 |
| computed dependency | address calculation | O22 | unspecified | O20 | unspecified | - | `true` | may | 17 |
| computed dependency | address calculation | O23 | unspecified | O20 | unspecified | - | `true` | may | 17 |
| computed dependency | memory load | O24 | unspecified | O21 | unspecified | - | `true` | may | 18 |
| computed dependency | memory load | O20 | unspecified | O21 | unspecified | - | `true` | may | 18 |
| call argument | call argument transfer | O9 | [0,64) | O22 | [0,64) | 2 | `true` | may | 4 |
| exact bits | call argument transfer | O9 | [0,64) | O22 | [0,64) | 2 | `true` | may | 4 |
| same object | exact identity | O8 | [0,64) | O9 | [0,64) | - | `true` | must | 3 |
| same object | call argument transfer | O9 | [0,64) | O22 | [0,64) | 2 | `true` | may | 4 |
| subobject / delta +4 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +8 bytes | address calculation | O22 | unspecified | O20 | unspecified | 1 | `true` | must | 18 |
| address expression / delta +4 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +8 bytes | address calculation | O22 | unspecified | O20 | unspecified | 1 | `true` | must | 17 |
| subobject / delta +4 bytes | address calculation | O10 | unspecified | O6 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +8 bytes | address calculation | O22 | unspecified | O20 | unspecified | 1 | `true` | must | 17 |

## Independent machine oracle

### MUST

- The helper's original +0x08 LOAD remains the provenance source for the caller field view.
- The caller projection preserves its RDX index occurrence and exact 0x20-byte element stride.
- The regular type-shape query and snapshot round-trip retain the affine field coordinates.
- No ExactBits or SameObject relation equates the base pointer with the computed indexed receiver.

### MAY

- The projected byte offset is +0x08 and its address equation includes the caller's symbolic index.

### MUST NOT

- An affine receiver formula is coordinate evidence only; it is not a nominal type or object-identity proof.

## Unresolved frontiers

No unresolved frontiers were returned.

## Finite recursive type-shape graph

Each box is a candidate object view, not a nominal type declaration. Field nodes retain the exact memory observation; value nodes retain the stored or loaded contents; points-to arrows refer to candidate views without merging their identity. Dashed type-use arrows are annotations on a value, not value transfers; the connected field route supplies their context and certainty. Projected routes display caller and callee source contexts separately because their predicates belong to different function scopes. An annotation may use a different context ID when it duplicates the source field's exact local CFG route; it is never joined by display text alone. A cycle is represented by a reference to an already drawn node, so recursive shapes remain finite.

Graph status: **complete evidence slice**; nodes: 1; field routes: 1; type-use fact links: 0; recursive components: 0.

```mermaid
graph TD
  G0["candidate object view G0<br/>context C5"]
  F0["field +8 B / 4 B access<br/>READ / occurrence O18 / function F1 / local O2<br/>context C5 / may<br/>affine indexes RDX slice at byte +0 (register offset 0x10, 4 bytes) (occurrence O13 / function F0 / local V8) * +32 B<br/>callee source context C1"]
  G0 -->|owns| F0
  V21["contents occurrence O21 / function F1 / local V2"]
  F0 -->|contents| V21
```

Repeated field routes retain separate operation and context provenance; they are not silently collapsed into one declaration. The graph is a finite representation of observed shape and inclusion evidence. Recursive edges do not by themselves prove that every object in the candidate views has one source-language class type.
