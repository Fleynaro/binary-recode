# OrdinaryFieldStoreAcrossTransitiveCalls

A reader calls a forwarding helper, which calls a leaf writer. The reader then loads the same 32-bit field that the leaf stored; the model must retain the complete two-hop route and exact bit mapping.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `ordinary-transitive-call-field-v1` |
| Global DFG target epoch | 5 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 3 / 11 / 18 |
| Symbolic implicit-entry ports | 1 |
| Memory accesses / transparent queries | 2 / 2 |
| Current memory-state facts | 1 |
| Call input / return queries | 2 / 1 |
| Relations / fields / type uses / frontiers | 23 / 4 / 20 / 0 |
| Source instructions / exact encodings / observed bytes | 6 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `ordinary_transitive_memory_relay` | 0 / 2 | 0 B | partial | `unavailable` | 0 |
| `ordinary_transitive_memory_reader` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `ordinary_transitive_memory_writer` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `ordinary_transitive_memory_relay` at `ram:0x824800` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `ordinary_transitive_memory_reader` at `ram:0x824000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | test.msvc_x64.rdi_preserved.v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x38:8; volatile: register:0x0:8, register:0x8:8, register:0x10:8, register:0x40:8, register:0x48:8; register writes: none |
| `ordinary_transitive_memory_writer` at `ram:0x825000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function ordinary_transitive_memory_reader

Entry: `ram:0x824000`; graph revision: 3; operations: 6; values: 10.

### Independent source-model oracle

```c
unsigned int read_after_update(Record *p) {
    relay_update(p);
    return p->payload;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x824000 | 0 | COPY | register:0x8:8 | register:0x38:8 |
| ram:0x824001 | 0 | CALL | - | const:0x824800:8 |
| ram:0x824002 | 0 | INT_ADD | unique:0x824100:8 | register:0x38:8, const:0x10:8 |
| ram:0x824002 | 1 | LOAD | unique:0x824108:4 | const:0x1:8, unique:0x824100:8 |
| ram:0x824002 | 2 | COPY | register:0x0:4 | unique:0x824108:4 |
| ram:0x824002 | 3 | RETURN | - | const:0x0:8 |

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

## Function ordinary_transitive_memory_relay

Entry: `ram:0x824800`; graph revision: 2; operations: 2; values: 2.

### Independent source-model oracle

```c
void relay_update(Record *p) {
    write_payload(p);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x824800 | 0 | CALL | - | const:0x825000:8 |
| ram:0x824801 | 0 | RETURN | - | const:0x0:8 |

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

## Function ordinary_transitive_memory_writer

Entry: `ram:0x825000`; graph revision: 1; operations: 3; values: 6.

### Independent source-model oracle

```c
void write_payload(Record *p) {
    p->payload = 0x4c3b2a19;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x825000 | 0 | INT_ADD | unique:0x825100:8 | register:0x8:8, const:0x10:8 |
| ram:0x825000 | 1 | STORE | - | const:0x1:8, unique:0x825100:8, const:0x4c3b2a19:4 |
| ram:0x825000 | 2 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | write | 16 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O11 (F1/V2), O15 (F1/V6) |
| 1 | O13 (F1/V4), O14 (F1/V5) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O11, O15 | `copy.same-width.bits.v1` |
| 1 | O13, O14 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G4 | 16 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #2 / original machine field #1 / source guard context C1 `true` via call O2 / actual O2 / delta 0 |
| G6 | 16 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O1 / actual O9223372036854775837 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x10/4B / R | F0 |
| S1 | G1, G4, G6 | 1 | yes | +0x10/4B / W | F1, F2, F3 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| G0 | +0x10 / 4 bytes | `O7 (ordinary_transitive_memory_reader / op4)` | must value `0x4c3b2a19` | `O21 (ordinary_transitive_memory_writer / op2)` = `O27 (ordinary_transitive_memory_writer / V5)` / contexts C1 / source bits [0,32) &rarr; memory bits [0,32) (`0x4c3b2a19`) / must / guard `target(ordinary_transitive_memory_relay@ram:8538112) && target(ordinary_transitive_memory_writer@ram:8540160) && true` | C0 / `true` | yes |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O7 (ordinary_transitive_memory_reader / op4)` | `O21 (ordinary_transitive_memory_writer / op2)` | `O5 (ordinary_transitive_memory_reader / op2)` | `true` | C8 / `callsite(psm-function-sha256-v1-c204074c5df740c6264bc8d4c31c32f63d668c243f1ed99a3506d557d01168f4,op=2) && (true)` | - | memory base `register:0x38:8` +0x10 &rarr; `register:0x8:8` +0x10 (same exact address)<br>R12: `O11 (ordinary_transitive_memory_reader / V2)` &rarr; `O29 (ordinary_transitive_memory_relay / V9223372036854775837)` / may | yes | yes |
| `O7 (ordinary_transitive_memory_reader / op4)` | `O21 (ordinary_transitive_memory_writer / op2)` | `O0 (ordinary_transitive_memory_relay / op1)` | `true` | C9 / `callsite(psm-function-sha256-v1-6172530f06edaff6d4cebb57c3719d8b54fc8f97067ab7817733db7fbe8e1eb0,op=1) && (true)` | - | memory base `register:0x8:8` +0x10 &rarr; `register:0x8:8` +0x10 (same exact address)<br>R10: `O29 (ordinary_transitive_memory_relay / V9223372036854775837)` &rarr; `O24 (ordinary_transitive_memory_writer / V2)` / may | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|
| `O10 (ordinary_transitive_memory_reader / V1)` | data pointer | 64 bits | lower alternative | none | must | C0 / `true` | `O7 (ordinary_transitive_memory_reader / op4)` |
| `O10 (ordinary_transitive_memory_reader / V1)` | data pointer | 64 bits | upper requirement | none | must | C0 / `true` | `O7 (ordinary_transitive_memory_reader / op4)` |
| `O12 (ordinary_transitive_memory_reader / V3)` | data pointer | 64 bits | lower alternative | none | must | C0 / `true` | `O7 (ordinary_transitive_memory_reader / op4)` |
| `O12 (ordinary_transitive_memory_reader / V3)` | data pointer | 64 bits | upper requirement | none | must | C0 / `true` | `O7 (ordinary_transitive_memory_reader / op4)` |
| `O24 (ordinary_transitive_memory_writer / V2)` | data pointer | 64 bits | lower alternative | none | must | C1 / `true` | `O21 (ordinary_transitive_memory_writer / op2)` |
| `O24 (ordinary_transitive_memory_writer / V2)` | data pointer | 64 bits | upper requirement | none | must | C1 / `true` | `O21 (ordinary_transitive_memory_writer / op2)` |
| `O23 (ordinary_transitive_memory_writer / V1)` | data pointer | 64 bits | lower alternative | none | must | C1 / `true` | `O21 (ordinary_transitive_memory_writer / op2)` |
| `O23 (ordinary_transitive_memory_writer / V1)` | data pointer | 64 bits | upper requirement | none | must | C1 / `true` | `O21 (ordinary_transitive_memory_writer / op2)` |
| `O2 (ordinary_transitive_memory_relay / V1)` | code pointer | unspecified | upper requirement | none | must | - | `O0 (ordinary_transitive_memory_relay / op1)` |
| `O12 (ordinary_transitive_memory_reader / V3)` | data pointer | 64 bits | upper requirement | read pointee | must | C0 / `true` | `O7 (ordinary_transitive_memory_reader / op4)` |
| `O16 (ordinary_transitive_memory_reader / V7)` | code pointer | unspecified | upper requirement | none | must | - | `O5 (ordinary_transitive_memory_reader / op2)` |
| `O23 (ordinary_transitive_memory_writer / V1)` | data pointer | 64 bits | upper requirement | write pointee | must | C1 / `true` | `O21 (ordinary_transitive_memory_writer / op2)` |
| `O29 (ordinary_transitive_memory_relay / V9223372036854775837)` | data pointer | 64 bits | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-6172530f06edaff6d4cebb57c3719d8b54fc8f97067ab7817733db7fbe8e1eb0,op=1) && (true)` | `O0 (ordinary_transitive_memory_relay / op1)` |
| `O10 (ordinary_transitive_memory_reader / V1)` | data pointer | 64 bits | upper requirement | read pointee | must | C0 / `true` | `O7 (ordinary_transitive_memory_reader / op4)` |
| `O24 (ordinary_transitive_memory_writer / V2)` | data pointer | 64 bits | upper requirement | write pointee | must | C1 / `true` | `O21 (ordinary_transitive_memory_writer / op2)` |
| `O11 (ordinary_transitive_memory_reader / V2)` | data pointer | 64 bits | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-c204074c5df740c6264bc8d4c31c32f63d668c243f1ed99a3506d557d01168f4,op=2) && (true)` | `O5 (ordinary_transitive_memory_reader / op2)` |
| `O29 (ordinary_transitive_memory_relay / V9223372036854775837)` | data pointer | 64 bits | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-6172530f06edaff6d4cebb57c3719d8b54fc8f97067ab7817733db7fbe8e1eb0,op=1) && (true)` | `O0 (ordinary_transitive_memory_relay / op1)` |
| `O15 (ordinary_transitive_memory_reader / V6)` | data pointer | 64 bits | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-c204074c5df740c6264bc8d4c31c32f63d668c243f1ed99a3506d557d01168f4,op=2) && (true)` | `O4 (ordinary_transitive_memory_reader / op1)` |
| `O11 (ordinary_transitive_memory_reader / V2)` | data pointer | 64 bits | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-c204074c5df740c6264bc8d4c31c32f63d668c243f1ed99a3506d557d01168f4,op=2) && (true)` | `O5 (ordinary_transitive_memory_reader / op2)` |
| `O15 (ordinary_transitive_memory_reader / V6)` | data pointer | 64 bits | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-c204074c5df740c6264bc8d4c31c32f63d668c243f1ed99a3506d557d01168f4,op=2) && (true)` | `O4 (ordinary_transitive_memory_reader / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #1 / local observation / ordinary_transitive_memory_writer / G1 +0x10 / 4 bytes / operation ordinary_transitive_memory_writer O2 / constant address / original guard C1 `true` | field #2 / ordinary_transitive_memory_relay / G6 +0x10 / 4 bytes (delta +0x0, may; constant address; context C6: true) | ordinary_transitive_memory_relay O9223372036854775837 -> ordinary_transitive_memory_writer O2 | C2 / ordinary_transitive_memory_relay / `callsite(psm-function-sha256-v1-6172530f06edaff6d4cebb57c3719d8b54fc8f97067ab7817733db7fbe8e1eb0,op=1) && (true)` |
| field #2 / immediate parent #1 / ordinary_transitive_memory_relay / G6 +0x10 / 4 bytes / operation ordinary_transitive_memory_writer O2 / constant address / original guard C1 `true` | field #3 / ordinary_transitive_memory_reader / G4 +0x10 / 4 bytes (delta +0x0, may; constant address; context C7: true) | ordinary_transitive_memory_reader O2 -> ordinary_transitive_memory_relay O9223372036854775837 | C3 / ordinary_transitive_memory_reader / `callsite(psm-function-sha256-v1-c204074c5df740c6264bc8d4c31c32f63d668c243f1ed99a3506d557d01168f4,op=2) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F0 | O24 | - | - | No typed atoms | - | - | - | - |
| C3 | 0 | yes | F1 | O29 | - | - | No typed atoms | - | - | - | - |
| C8 | 0 | yes | F1 | - | - | - | No typed atoms | - | - | - | - |
| C9 | 0 | yes | F0 | - | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C6 | C1 | ordinary_transitive_memory_writer / F2 | `true` |
| C6 | C2 | ordinary_transitive_memory_relay / F0 | `callsite(psm-function-sha256-v1-6172530f06edaff6d4cebb57c3719d8b54fc8f97067ab7817733db7fbe8e1eb0,op=1) && (true)` |
| C7 | C3 | ordinary_transitive_memory_reader / F1 | `callsite(psm-function-sha256-v1-c204074c5df740c6264bc8d4c31c32f63d668c243f1ed99a3506d557d01168f4,op=2) && (true)` |
| C7 | C6 | function-neutral | `projected F0 AND(context#2, context#1)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O29 | F0 | `register:0x8:8` |
```mermaid
flowchart LR
  O10["F1 / V1"]
  O11["F1 / V2"]
  O12["F1 / V3"]
  O13["F1 / V4"]
  O14["F1 / V5"]
  O15["F1 / V6"]
  O17["F1 / V8"]
  O18["F1 / V9"]
  O23["F2 / V1"]
  O24["F2 / V2"]
  O25["F2 / V3"]
  O29["F0 / implicit input register:0x8:8"]
  O10 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O7| O12
  O24 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O21| O23
  O15 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O4| O11
  O10 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O12
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O12
  O18 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O7| O13
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O7| O13
  O13 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O8| O14
  O24 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O20| O23
  O25 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O20| O23
  O29 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O0| O24
  O29 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O0| O24
  O11 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O5| O29
  O11 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O5| O29
  O15 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O4| O11
  O29 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O0| O24
  O11 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O5| O29
  O10 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O7| O12
  O24 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O21| O23
  O10 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O12
  O24 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O20| O23
  O10 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O12
  O24 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O20| O23
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O10 | unspecified | O12 | unspecified | 0 | `true` | must | 7 |
| address expression / delta +16 bytes | address calculation | O24 | unspecified | O23 | unspecified | 1 | `true` | must | 21 |
| exact bits | exact identity | O15 | [0,64) | O11 | [0,64) | - | `true` | must | 4 |
| computed dependency | address calculation | O10 | unspecified | O12 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O17 | unspecified | O12 | unspecified | - | `true` | may | 6 |
| computed dependency | memory load | O18 | unspecified | O13 | unspecified | - | `true` | may | 7 |
| computed dependency | memory load | O12 | unspecified | O13 | unspecified | - | `true` | may | 7 |
| exact bits | exact identity | O13 | [0,32) | O14 | [0,32) | - | `true` | must | 8 |
| computed dependency | address calculation | O24 | unspecified | O23 | unspecified | - | `true` | may | 20 |
| computed dependency | address calculation | O25 | unspecified | O23 | unspecified | - | `true` | may | 20 |
| call argument | call argument transfer | O29 | [0,64) | O24 | [0,64) | 2 | `true` | may | 0 |
| exact bits | call argument transfer | O29 | [0,64) | O24 | [0,64) | 2 | `true` | may | 0 |
| call argument | call argument transfer | O11 | [0,64) | O29 | [0,64) | 3 | `true` | may | 5 |
| exact bits | call argument transfer | O11 | [0,64) | O29 | [0,64) | 3 | `true` | may | 5 |
| same object | exact identity | O15 | [0,64) | O11 | [0,64) | - | `true` | must | 4 |
| same object | call argument transfer | O29 | [0,64) | O24 | [0,64) | 2 | `true` | may | 0 |
| same object | call argument transfer | O11 | [0,64) | O29 | [0,64) | 3 | `true` | may | 5 |
| subobject / delta +16 bytes | address calculation | O10 | unspecified | O12 | unspecified | 0 | `true` | must | 7 |
| subobject / delta +16 bytes | address calculation | O24 | unspecified | O23 | unspecified | 1 | `true` | must | 21 |
| address expression / delta +16 bytes | address calculation | O10 | unspecified | O12 | unspecified | 0 | `true` | must | 6 |
| address expression / delta +16 bytes | address calculation | O24 | unspecified | O23 | unspecified | 1 | `true` | must | 20 |
| subobject / delta +16 bytes | address calculation | O10 | unspecified | O12 | unspecified | 0 | `true` | must | 6 |
| subobject / delta +16 bytes | address calculation | O24 | unspecified | O23 | unspecified | 1 | `true` | must | 20 |

## Independent machine oracle

### MUST

- The reader LOAD resolves to the exact STORE in the leaf writer.
- Both receiver-relative +0x10 routes and the full 32-bit source-to-memory mapping are preserved.
- Forward transparent traversal from the leaf value reaches the reader LOAD through both call sites.
- Snapshot reload retains the ordered reader-to-relay and relay-to-writer invocation bindings.

### MAY

- No candidate projection expected.

### MUST NOT

- The resolver stops at the forwarding function or replaces the source with entry memory.
- Either invocation hop, its typed caller context, or exact source bit range is lost.

## Unresolved frontiers

No unresolved frontiers were returned.
