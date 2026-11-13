# OrdinaryFieldStoreWithResidualTarget

A caller reads a field after a call with one known writer and one unresolved target. The known STORE is retained as a guarded MAY source, and the state fact remains incomplete because another callee may write.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `ordinary-call-field-residual-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 2 / 9 / 16 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 2 |
| Current memory-state facts | 1 |
| Call input / return queries | 1 / 1 |
| Relations / fields / type uses / frontiers | 20 / 3 / 17 / 3 |
| Source instructions / exact encodings / observed bytes | 4 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `ordinary_memory_route_caller` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `ordinary_memory_route_writer` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `ordinary_memory_route_caller` at `ram:0x823000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | test.msvc_x64.rdi_preserved.v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x38:8; volatile: register:0x0:8, register:0x8:8, register:0x10:8, register:0x40:8, register:0x48:8; register writes: none |
| `ordinary_memory_route_writer` at `ram:0x823800` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function ordinary_memory_route_caller

Entry: `ram:0x823000`; graph revision: 2; operations: 6; values: 10.

### Independent source-model oracle

```c
unsigned int read_after_open_update(Record *p) {
    write_payload_or_unknown(p);
    return p->payload;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x823000 | 0 | COPY | register:0x8:8 | register:0x38:8 |
| ram:0x823001 | 0 | CALL | - | const:0x823800:8 |
| ram:0x823002 | 0 | INT_ADD | unique:0x823100:8 | register:0x38:8, const:0x10:8 |
| ram:0x823002 | 1 | LOAD | unique:0x823108:4 | const:0x1:8, unique:0x823100:8 |
| ram:0x823002 | 2 | COPY | register:0x0:4 | unique:0x823108:4 |
| ram:0x823002 | 3 | RETURN | - | const:0x0:8 |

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

Entry: `ram:0x823800`; graph revision: 1; operations: 3; values: 6.

### Independent source-model oracle

```c
void write_payload(Record *p) {
    p->payload = 0x5a6b7c8d;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x823800 | 0 | INT_ADD | unique:0x823900:8 | register:0x8:8, const:0x10:8 |
| ram:0x823800 | 1 | STORE | - | const:0x1:8, unique:0x823900:8, const:0x5a6b7c8d:4 |
| ram:0x823800 | 2 | RETURN | - | const:0x0:8 |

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
| 0 | O7 (F0/V2), O11 (F0/V6) |
| 1 | O9 (F0/V4), O10 (F0/V5) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O7, O11 | `copy.same-width.bits.v1` |
| 1 | O9, O10 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G4 | 16 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O2 / actual O2 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x10/4B / R | F0 |
| S1 | G1, G4 | 1 | yes | +0x10/4B / W | F1, F2 |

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
| G0 | +0x10 / 4 bytes | `O3 (ordinary_memory_route_caller / op4)` | partial alternatives | `O17 (ordinary_memory_route_writer / op2)` = `O23 (ordinary_memory_route_writer / V5)` / contexts C1 / source bits [0,32) &rarr; memory bits [0,32) (`0x5a6b7c8d`) / may / guard `target(ordinary_memory_route_writer@ram:8534016) && true` | C0 / `true` | no |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O3 (ordinary_memory_route_caller / op4)` | `O17 (ordinary_memory_route_writer / op2)` | `O1 (ordinary_memory_route_caller / op2)` | `true` | C6 / `callsite(psm-function-sha256-v1-11314625c3c2e71755ea845f65fb1c0856aa6c06038cc6349e687ba679e357d0,op=2) && (true)` | - | memory base `register:0x38:8` +0x10 &rarr; `register:0x8:8` +0x10 (same exact address)<br>R10: `O7 (ordinary_memory_route_caller / V2)` &rarr; `O20 (ordinary_memory_route_writer / V2)` / may | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O6 (ordinary_memory_route_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (ordinary_memory_route_caller / op4)` |
| `O6 (ordinary_memory_route_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (ordinary_memory_route_caller / op4)` |
| `O8 (ordinary_memory_route_caller / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (ordinary_memory_route_caller / op4)` |
| `O8 (ordinary_memory_route_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (ordinary_memory_route_caller / op4)` |
| `O20 (ordinary_memory_route_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O17 (ordinary_memory_route_writer / op2)` |
| `O20 (ordinary_memory_route_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O17 (ordinary_memory_route_writer / op2)` |
| `O19 (ordinary_memory_route_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O17 (ordinary_memory_route_writer / op2)` |
| `O19 (ordinary_memory_route_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O17 (ordinary_memory_route_writer / op2)` |
| `O8 (ordinary_memory_route_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (ordinary_memory_route_caller / op4)` |
| `O12 (ordinary_memory_route_caller / V7)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O1 (ordinary_memory_route_caller / op2)` |
| `O19 (ordinary_memory_route_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O17 (ordinary_memory_route_writer / op2)` |
| `O7 (ordinary_memory_route_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-11314625c3c2e71755ea845f65fb1c0856aa6c06038cc6349e687ba679e357d0,op=2) && (true)` | `O1 (ordinary_memory_route_caller / op2)` |
| `O6 (ordinary_memory_route_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (ordinary_memory_route_caller / op4)` |
| `O20 (ordinary_memory_route_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O17 (ordinary_memory_route_writer / op2)` |
| `O11 (ordinary_memory_route_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-11314625c3c2e71755ea845f65fb1c0856aa6c06038cc6349e687ba679e357d0,op=2) && (true)` | `O0 (ordinary_memory_route_caller / op1)` |
| `O7 (ordinary_memory_route_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-11314625c3c2e71755ea845f65fb1c0856aa6c06038cc6349e687ba679e357d0,op=2) && (true)` | `O1 (ordinary_memory_route_caller / op2)` |
| `O11 (ordinary_memory_route_caller / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-11314625c3c2e71755ea845f65fb1c0856aa6c06038cc6349e687ba679e357d0,op=2) && (true)` | `O0 (ordinary_memory_route_caller / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #1 / local observation / ordinary_memory_route_writer / G1 +0x10 / 4 bytes / operation ordinary_memory_route_writer O2 / constant address / original guard C1 `true` | field #2 / ordinary_memory_route_caller / G4 +0x10 / 4 bytes (delta +0x0, may; constant address; context C5: true) | ordinary_memory_route_caller O2 -> ordinary_memory_route_writer O2 | C2 / ordinary_memory_route_caller / `callsite(psm-function-sha256-v1-11314625c3c2e71755ea845f65fb1c0856aa6c06038cc6349e687ba679e357d0,op=2) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F0 | O20 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | yes | F0 | - | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C5 | C1 | ordinary_memory_route_writer / F1 | `true` |
| C5 | C2 | ordinary_memory_route_caller / F0 | `callsite(psm-function-sha256-v1-11314625c3c2e71755ea845f65fb1c0856aa6c06038cc6349e687ba679e357d0,op=2) && (true)` |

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
  O13["F0 / V8"]
  O14["F0 / V9"]
  O19["F1 / V1"]
  O20["F1 / V2"]
  O21["F1 / V3"]
  O6 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O8
  O20 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O17| O19
  O11 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O7
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O8
  O13 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O8
  O14 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O3| O9
  O8 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O3| O9
  O9 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O4| O10
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O19
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O19
  O7 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O1| O20
  O7 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O1| O20
  O11 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O0| O7
  O7 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O1| O20
  O6 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O8
  O20 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O17| O19
  O6 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O8
  O20 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O16| O19
  O6 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O8
  O20 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O16| O19
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O6 | unspecified | O8 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +16 bytes | address calculation | O20 | unspecified | O19 | unspecified | 1 | `true` | must | 17 |
| exact bits | exact identity | O11 | [0,64) | O7 | [0,64) | - | `true` | must | 0 |
| computed dependency | address calculation | O6 | unspecified | O8 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O13 | unspecified | O8 | unspecified | - | `true` | may | 2 |
| computed dependency | memory load | O14 | unspecified | O9 | unspecified | - | `true` | may | 3 |
| computed dependency | memory load | O8 | unspecified | O9 | unspecified | - | `true` | may | 3 |
| exact bits | exact identity | O9 | [0,32) | O10 | [0,32) | - | `true` | must | 4 |
| computed dependency | address calculation | O20 | unspecified | O19 | unspecified | - | `true` | may | 16 |
| computed dependency | address calculation | O21 | unspecified | O19 | unspecified | - | `true` | may | 16 |
| call argument | call argument transfer | O7 | [0,64) | O20 | [0,64) | 2 | `true` | may | 1 |
| exact bits | call argument transfer | O7 | [0,64) | O20 | [0,64) | 2 | `true` | may | 1 |
| same object | exact identity | O11 | [0,64) | O7 | [0,64) | - | `true` | must | 0 |
| same object | call argument transfer | O7 | [0,64) | O20 | [0,64) | 2 | `true` | may | 1 |
| subobject / delta +16 bytes | address calculation | O6 | unspecified | O8 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +16 bytes | address calculation | O20 | unspecified | O19 | unspecified | 1 | `true` | must | 17 |
| address expression / delta +16 bytes | address calculation | O6 | unspecified | O8 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +16 bytes | address calculation | O20 | unspecified | O19 | unspecified | 1 | `true` | must | 16 |
| subobject / delta +16 bytes | address calculation | O6 | unspecified | O8 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +16 bytes | address calculation | O20 | unspecified | O19 | unspecified | 1 | `true` | must | 16 |

## Independent machine oracle

### MUST

- The exact listed writer STORE remains linked to the post-call field LOAD.
- The known source is MAY and carries a complete binding for its listed call route.

### MAY

- The target set has a residual unknown alternative, so the memory fact remains incomplete.

### MUST NOT

- The known target is incorrectly treated as exhaustive or dropped with the unknown target.

## Unresolved frontiers

- **call_target_residual_unknown** at `ordinary_memory_route_caller/O2` / context C2: The call has an unresolved target alternative; known targets remain indexed separately.
- **residual_unknown_call_target** at `ordinary_memory_route_caller/V1` / context C0: Callee return binding includes an unresolved target, clobber, or execution path.
- **unknown_call_or_memory_history** at `ordinary_memory_route_caller/O4` / G0 / context C0: Some memory paths or STORE-to-container mappings remain unresolved; retained routes are exact only for the listed source bit intervals.
