# OrdinaryFieldStoreAcrossDirectCall

A direct callee stores a 32-bit field at object offset +0x10. After return, the caller reads that same field; the semantic memory fact must retain the source STORE, byte mapping, and exact call binding.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `ordinary-call-field-source-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 2 / 9 / 16 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 2 |
| Current memory-state facts | 1 |
| Call input / return queries | 1 / 1 |
| Relations / fields / type uses / frontiers | 21 / 3 / 17 / 0 |
| Source instructions / exact encodings / observed bytes | 4 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `ordinary_memory_route_writer` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `ordinary_memory_route_caller` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `ordinary_memory_route_writer` at `ram:0x822800` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `ordinary_memory_route_caller` at `ram:0x822000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | test.msvc_x64.rdi_preserved.v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x38:8; volatile: register:0x0:8, register:0x8:8, register:0x10:8, register:0x40:8, register:0x48:8; register writes: none |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function ordinary_memory_route_caller

Entry: `ram:0x822000`; graph revision: 2; operations: 6; values: 10.

### Independent source-model oracle

```c
unsigned int read_after_update(Record *p) {
    write_payload(p);
    return p->payload;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x822000 | 0 | COPY | register:0x8:8 | register:0x38:8 |
| ram:0x822001 | 0 | CALL | - | const:0x822800:8 |
| ram:0x822002 | 0 | INT_ADD | unique:0x822100:8 | register:0x38:8, const:0x10:8 |
| ram:0x822002 | 1 | LOAD | unique:0x822108:4 | const:0x1:8, unique:0x822100:8 |
| ram:0x822002 | 2 | COPY | register:0x0:4 | unique:0x822108:4 |
| ram:0x822002 | 3 | RETURN | - | const:0x0:8 |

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
| 1 | 4 | 4 bytes | read | 16 | yes |

## Function ordinary_memory_route_writer

Entry: `ram:0x822800`; graph revision: 1; operations: 3; values: 6.

### Independent source-model oracle

```c
void write_payload(Record *p) {
    p->payload = 0x5a6b7c8d;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x822800 | 0 | INT_ADD | unique:0x822900:8 | register:0x8:8, const:0x10:8 |
| ram:0x822800 | 1 | STORE | - | const:0x1:8, unique:0x822900:8, const:0x5a6b7c8d:4 |
| ram:0x822800 | 2 | RETURN | - | const:0x0:8 |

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

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O16 (F1/V2), O20 (F1/V6) |
| 1 | O18 (F1/V4), O19 (F1/V5) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O16, O20 | `copy.same-width.bits.v1` |
| 1 | O18, O19 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G5 | 16 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G5 | 1 | yes | +0x10/4B / W | F0, F2 |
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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| G1 | +0x10 / 4 bytes | `O12 (ordinary_memory_route_caller / op4)` | must value `0x5a6b7c8d` | `O1 (ordinary_memory_route_writer / op2)` = `O7 (ordinary_memory_route_writer / V5)` / contexts C0 / source bits [0,32) &rarr; memory bits [0,32) (`0x5a6b7c8d`) / must / guard `target(ordinary_memory_route_writer@ram:8529920) && true` | C1 / `true` | yes |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O12 (ordinary_memory_route_caller / op4)` | `O1 (ordinary_memory_route_writer / op2)` | `O10 (ordinary_memory_route_caller / op2)` | `true` | C6 / `callsite(psm-function-sha256-v1-c25d6bd55b704fd80d6b94e7cc173309065529fb0fa3dbdaa04738be7813c77c,op=2) && (true)` | - | memory base `register:0x38:8` +0x10 &rarr; `register:0x8:8` +0x10 (same exact address)<br>R10: `O16 (ordinary_memory_route_caller / V2)` &rarr; `O4 (ordinary_memory_route_writer / V2)` / may | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O4 (ordinary_memory_route_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (ordinary_memory_route_writer / op2)` |
| `O4 (ordinary_memory_route_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (ordinary_memory_route_writer / op2)` |
| `O3 (ordinary_memory_route_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (ordinary_memory_route_writer / op2)` |
| `O3 (ordinary_memory_route_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (ordinary_memory_route_writer / op2)` |
| `O15 (ordinary_memory_route_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (ordinary_memory_route_caller / op4)` |
| `O15 (ordinary_memory_route_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (ordinary_memory_route_caller / op4)` |
| `O17 (ordinary_memory_route_caller / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (ordinary_memory_route_caller / op4)` |
| `O17 (ordinary_memory_route_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (ordinary_memory_route_caller / op4)` |
| `O3 (ordinary_memory_route_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (ordinary_memory_route_writer / op2)` |
| `O17 (ordinary_memory_route_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O12 (ordinary_memory_route_caller / op4)` |
| `O21 (ordinary_memory_route_caller / V7)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O10 (ordinary_memory_route_caller / op2)` |
| `O16 (ordinary_memory_route_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-c25d6bd55b704fd80d6b94e7cc173309065529fb0fa3dbdaa04738be7813c77c,op=2) && (true)` | `O10 (ordinary_memory_route_caller / op2)` |
| `O4 (ordinary_memory_route_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (ordinary_memory_route_writer / op2)` |
| `O15 (ordinary_memory_route_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O12 (ordinary_memory_route_caller / op4)` |
| `O20 (ordinary_memory_route_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-c25d6bd55b704fd80d6b94e7cc173309065529fb0fa3dbdaa04738be7813c77c,op=2) && (true)` | `O9 (ordinary_memory_route_caller / op1)` |
| `O16 (ordinary_memory_route_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-c25d6bd55b704fd80d6b94e7cc173309065529fb0fa3dbdaa04738be7813c77c,op=2) && (true)` | `O10 (ordinary_memory_route_caller / op2)` |
| `O20 (ordinary_memory_route_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-c25d6bd55b704fd80d6b94e7cc173309065529fb0fa3dbdaa04738be7813c77c,op=2) && (true)` | `O9 (ordinary_memory_route_caller / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / ordinary_memory_route_writer / G0 +0x10 / 4 bytes / operation ordinary_memory_route_writer O2 / constant address / original guard C0 `true` | field #2 / ordinary_memory_route_caller / G5 +0x10 / 4 bytes (delta +0x0, may; constant address; context C5: true) | ordinary_memory_route_caller O2 -> ordinary_memory_route_writer O2 | C2 / ordinary_memory_route_caller / `callsite(psm-function-sha256-v1-c25d6bd55b704fd80d6b94e7cc173309065529fb0fa3dbdaa04738be7813c77c,op=2) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F1 | O4 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | yes | F1 | - | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C5 | C0 | ordinary_memory_route_writer / F0 | `true` |
| C5 | C2 | ordinary_memory_route_caller / F1 | `callsite(psm-function-sha256-v1-c25d6bd55b704fd80d6b94e7cc173309065529fb0fa3dbdaa04738be7813c77c,op=2) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O7["F0 / V5"]
  O15["F1 / V1"]
  O16["F1 / V2"]
  O17["F1 / V3"]
  O18["F1 / V4"]
  O19["F1 / V5"]
  O20["F1 / V6"]
  O22["F1 / V8"]
  O23["F1 / V9"]
  O4 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O15 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O17
  O4 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O20 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O9| O16
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O17
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O17
  O23 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O18
  O17 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O18
  O18 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O13| O19
  O16 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O10| O4
  O16 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O10| O4
  O20 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O9| O16
  O16 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O10| O4
  O4 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O15 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O17
  O4 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O15 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O17
  O4 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O15 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O17
  O7 -.->|exact bits / memory load / 0..32 to 0..32 / c2 / boundary O12| O18
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O15 | unspecified | O17 | unspecified | 1 | `true` | must | 12 |
| computed dependency | address calculation | O4 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| exact bits | exact identity | O20 | [0,64) | O16 | [0,64) | - | `true` | must | 9 |
| computed dependency | address calculation | O15 | unspecified | O17 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O22 | unspecified | O17 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O23 | unspecified | O18 | unspecified | - | `true` | may | 12 |
| computed dependency | memory load | O17 | unspecified | O18 | unspecified | - | `true` | may | 12 |
| exact bits | exact identity | O18 | [0,32) | O19 | [0,32) | - | `true` | must | 13 |
| call argument | call argument transfer | O16 | [0,64) | O4 | [0,64) | 2 | `true` | may | 10 |
| exact bits | call argument transfer | O16 | [0,64) | O4 | [0,64) | 2 | `true` | may | 10 |
| same object | exact identity | O20 | [0,64) | O16 | [0,64) | - | `true` | must | 9 |
| same object | call argument transfer | O16 | [0,64) | O4 | [0,64) | 2 | `true` | may | 10 |
| subobject / delta +16 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +16 bytes | address calculation | O15 | unspecified | O17 | unspecified | 1 | `true` | must | 12 |
| address expression / delta +16 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +16 bytes | address calculation | O15 | unspecified | O17 | unspecified | 1 | `true` | must | 11 |
| subobject / delta +16 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +16 bytes | address calculation | O15 | unspecified | O17 | unspecified | 1 | `true` | must | 11 |
| exact bits | memory load | O7 | [0,32) | O18 | [0,32) | 2 | `target(ordinary_memory_route_writer@ram:8529920) && true` | may | 12 |

## Independent machine oracle

### MUST

- The caller LOAD is linked to the callee's exact full-width STORE operand.
- Caller/callee address substitution, callsite context, and source-to-memory bit mapping are retained.

### MAY

- No candidate projection expected.

### MUST NOT

- The callee value is replaced with caller entry memory or an invented COPY.
- The exact caller/callee offset pair or source bit map is lost.

## Unresolved frontiers

No unresolved frontiers were returned.
