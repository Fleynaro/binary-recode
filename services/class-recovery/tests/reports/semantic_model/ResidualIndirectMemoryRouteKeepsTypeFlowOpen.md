# ResidualIndirectMemoryRouteKeepsTypeFlowOpen

A known CALLIND target writes the reader's receiver-relative field, but the callsite also retains an unresolved target. The known STORE remains visible as a MAY memory alternative; it must not become an exact bit relation or carry the caller's f32 use as though the target set were exhaustive.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `residual-indirect-memory-type-flow-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 2 / 10 / 18 |
| Symbolic implicit-entry ports | 1 |
| Memory accesses / transparent queries | 2 / 2 |
| Current memory-state facts | 1 |
| Call input / return queries | 2 / 1 |
| Relations / fields / type uses / frontiers | 24 / 3 / 20 / 5 |
| Source instructions / exact encodings / observed bytes | 4 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `indirect_memory_type_reader` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `indirect_memory_type_writer` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `indirect_memory_type_reader` at `ram:0x831000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | test.msvc_x64.rdi_preserved.v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x38:8; volatile: register:0x0:8, register:0x8:8, register:0x10:8, register:0x40:8, register:0x48:8; register writes: none |
| `indirect_memory_type_writer` at `ram:0x831800` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F0/O2 | indirect_memory_type_writer | `ram:0x831800` | 0 | yes | no |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F0/O2"])
  STATIC_TARGET_0_0(["ram:0x831800"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
```

## Function indirect_memory_type_reader

Entry: `ram:0x831000`; graph revision: 2; operations: 7; values: 12.

### Independent source-model oracle

```c
struct Sample { float field_0x10; };
float read_after_open_indirect_write(Sample *p, float value) {
    indirect_writer_or_unknown(p, value);
    return p->field_0x10 * 2.0f;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x831000 | 0 | COPY | register:0x8:8 | register:0x38:8 |
| ram:0x831001 | 0 | CALLIND | - | register:0x50:8 |
| ram:0x831002 | 0 | INT_ADD | unique:0x831108:8 | register:0x38:8, const:0x10:8 |
| ram:0x831002 | 1 | LOAD | unique:0x831110:4 | const:0x1:8, unique:0x831108:8 |
| ram:0x831002 | 2 | FLOAT_MULT | unique:0x831118:4 | unique:0x831110:4, const:0x40000000:4 |
| ram:0x831002 | 3 | COPY | register:0x0:4 | unique:0x831118:4 |
| ram:0x831002 | 4 | RETURN | - | const:0x0:8 |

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

## Function indirect_memory_type_writer

Entry: `ram:0x831800`; graph revision: 1; operations: 3; values: 6.

### Independent source-model oracle

```c
struct Sample { float field_0x10; };
void known_indirect_writer(Sample *p, float value) {
    p->field_0x10 = value;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x831800 | 0 | INT_ADD | unique:0x831900:8 | register:0x8:8, const:0x10:8 |
| ram:0x831800 | 1 | STORE | - | const:0x1:8, unique:0x831900:8, register:0x100:4 |
| ram:0x831800 | 2 | RETURN | - | const:0x0:8 |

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
| 0 | O8 (F0/V2), O13 (F0/V7) |
| 1 | O11 (F0/V5), O12 (F0/V6) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O8, O13 | `copy.same-width.bits.v1` |
| 1 | O11, O12 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 4 bytes | whole access |  | read | floating point (32 bits, must) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G4 | 16 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O2 / actual O2 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x10/4B / R / floating point | F0 |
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
| G0 | +0x10 / 4 bytes | `O3 (indirect_memory_type_reader / op4)` | partial alternatives | `O20 (indirect_memory_type_writer / op2)` = `O26 (indirect_memory_type_writer / V5)` / contexts C1 / source bits [0,32) &rarr; memory bits [0,32) / may / guard `target(indirect_memory_type_writer@ram:8591360) && true` | C0 / `true` | no |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O3 (indirect_memory_type_reader / op4)` | `O20 (indirect_memory_type_writer / op2)` | `O1 (indirect_memory_type_reader / op2)` | `true` | C6 / `callsite(psm-function-sha256-v1-78e16ab66b39ab87683ebdd245e94a0aa91f10d51b8952f3014edd1c2baf1382,op=2) && (true)` | - | memory base `register:0x38:8` +0x10 &rarr; `register:0x8:8` +0x10 (same exact address)<br>R12: `O8 (indirect_memory_type_reader / V2)` &rarr; `O23 (indirect_memory_type_writer / V2)` / may | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O7 (indirect_memory_type_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (indirect_memory_type_reader / op4)` |
| `O7 (indirect_memory_type_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (indirect_memory_type_reader / op4)` |
| `O9 (indirect_memory_type_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (indirect_memory_type_reader / op4)` |
| `O9 (indirect_memory_type_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (indirect_memory_type_reader / op4)` |
| `O23 (indirect_memory_type_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O20 (indirect_memory_type_writer / op2)` |
| `O23 (indirect_memory_type_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O20 (indirect_memory_type_writer / op2)` |
| `O22 (indirect_memory_type_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O20 (indirect_memory_type_writer / op2)` |
| `O22 (indirect_memory_type_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O20 (indirect_memory_type_writer / op2)` |
| `O11 (indirect_memory_type_reader / V5)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O4 (indirect_memory_type_reader / op5)` |
| `O10 (indirect_memory_type_reader / V4)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O4 (indirect_memory_type_reader / op5)` |
| `O9 (indirect_memory_type_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (indirect_memory_type_reader / op4)` |
| `O14 (indirect_memory_type_reader / V8)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O1 (indirect_memory_type_reader / op2)` |
| `O22 (indirect_memory_type_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O20 (indirect_memory_type_writer / op2)` |
| `O8 (indirect_memory_type_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-78e16ab66b39ab87683ebdd245e94a0aa91f10d51b8952f3014edd1c2baf1382,op=2) && (true)` | `O1 (indirect_memory_type_reader / op2)` |
| `O7 (indirect_memory_type_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (indirect_memory_type_reader / op4)` |
| `O23 (indirect_memory_type_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O20 (indirect_memory_type_writer / op2)` |
| `O13 (indirect_memory_type_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-78e16ab66b39ab87683ebdd245e94a0aa91f10d51b8952f3014edd1c2baf1382,op=2) && (true)` | `O0 (indirect_memory_type_reader / op1)` |
| `O8 (indirect_memory_type_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-78e16ab66b39ab87683ebdd245e94a0aa91f10d51b8952f3014edd1c2baf1382,op=2) && (true)` | `O1 (indirect_memory_type_reader / op2)` |
| `O13 (indirect_memory_type_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-78e16ab66b39ab87683ebdd245e94a0aa91f10d51b8952f3014edd1c2baf1382,op=2) && (true)` | `O0 (indirect_memory_type_reader / op1)` |
| `O12 (indirect_memory_type_reader / V6)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O5 (indirect_memory_type_reader / op6)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #1 / local observation / indirect_memory_type_writer / G1 +0x10 / 4 bytes / operation indirect_memory_type_writer O2 / constant address / original guard C1 `true` | field #2 / indirect_memory_type_reader / G4 +0x10 / 4 bytes (delta +0x0, may; constant address; context C5: true) | indirect_memory_type_reader O2 -> indirect_memory_type_writer O2 | C2 / indirect_memory_type_reader / `callsite(psm-function-sha256-v1-78e16ab66b39ab87683ebdd245e94a0aa91f10d51b8952f3014edd1c2baf1382,op=2) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F0 | O23 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | yes | F0 | - | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C5 | C1 | indirect_memory_type_writer / F1 | `true` |
| C5 | C2 | indirect_memory_type_reader / F0 | `callsite(psm-function-sha256-v1-78e16ab66b39ab87683ebdd245e94a0aa91f10d51b8952f3014edd1c2baf1382,op=2) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O28 | F0 | `register:0x100:4` |
```mermaid
flowchart LR
  O7["F0 / V1"]
  O8["F0 / V2"]
  O9["F0 / V3"]
  O10["F0 / V4"]
  O11["F0 / V5"]
  O12["F0 / V6"]
  O13["F0 / V7"]
  O15["F0 / V9"]
  O16["F0 / V10"]
  O17["F0 / V11"]
  O22["F1 / V1"]
  O23["F1 / V2"]
  O24["F1 / V3"]
  O26["F1 / V5"]
  O28["F0 / implicit input register:0x100:4"]
  O7 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O9
  O23 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O20| O22
  O13 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O8
  O7 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O9
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O9
  O16 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O3| O10
  O9 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O3| O10
  O10 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O11
  O17 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O11
  O11 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O5| O12
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O19| O22
  O24 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O19| O22
  O8 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O1| O23
  O8 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O1| O23
  O28 -.->|call argument / call argument transfer / 0..32 to 0..32 / c2 / boundary O1| O26
  O28 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c2 / boundary O1| O26
  O13 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O0| O8
  O8 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O1| O23
  O7 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O9
  O23 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O20| O22
  O7 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O9
  O23 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O19| O22
  O7 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O9
  O23 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O19| O22
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O7 | unspecified | O9 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +16 bytes | address calculation | O23 | unspecified | O22 | unspecified | 1 | `true` | must | 20 |
| exact bits | exact identity | O13 | [0,64) | O8 | [0,64) | - | `true` | must | 0 |
| computed dependency | address calculation | O7 | unspecified | O9 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O15 | unspecified | O9 | unspecified | - | `true` | may | 2 |
| computed dependency | memory load | O16 | unspecified | O10 | unspecified | - | `true` | may | 3 |
| computed dependency | memory load | O9 | unspecified | O10 | unspecified | - | `true` | may | 3 |
| computed dependency | computed | O10 | unspecified | O11 | unspecified | - | `true` | may | 4 |
| computed dependency | computed | O17 | unspecified | O11 | unspecified | - | `true` | may | 4 |
| exact bits | exact identity | O11 | [0,32) | O12 | [0,32) | - | `true` | must | 5 |
| computed dependency | address calculation | O23 | unspecified | O22 | unspecified | - | `true` | may | 19 |
| computed dependency | address calculation | O24 | unspecified | O22 | unspecified | - | `true` | may | 19 |
| call argument | call argument transfer | O8 | [0,64) | O23 | [0,64) | 2 | `true` | may | 1 |
| exact bits | call argument transfer | O8 | [0,64) | O23 | [0,64) | 2 | `true` | may | 1 |
| call argument | call argument transfer | O28 | [0,32) | O26 | [0,32) | 2 | `true` | may | 1 |
| exact bits | call argument transfer | O28 | [0,32) | O26 | [0,32) | 2 | `true` | may | 1 |
| same object | exact identity | O13 | [0,64) | O8 | [0,64) | - | `true` | must | 0 |
| same object | call argument transfer | O8 | [0,64) | O23 | [0,64) | 2 | `true` | may | 1 |
| subobject / delta +16 bytes | address calculation | O7 | unspecified | O9 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +16 bytes | address calculation | O23 | unspecified | O22 | unspecified | 1 | `true` | must | 20 |
| address expression / delta +16 bytes | address calculation | O7 | unspecified | O9 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +16 bytes | address calculation | O23 | unspecified | O22 | unspecified | 1 | `true` | must | 19 |
| subobject / delta +16 bytes | address calculation | O7 | unspecified | O9 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +16 bytes | address calculation | O23 | unspecified | O22 | unspecified | 1 | `true` | must | 19 |

## Independent machine oracle

### MUST

- The known writer STORE remains a MAY alternative with its target and call provenance.

### MAY

- The target fact retains a residual unknown alternative and the post-call memory fact stays incomplete.
- No exact STORE-to-LOAD relation is emitted while the indirect target set remains open.

### MUST NOT

- A known CALLIND candidate suppresses its residual unknown target.
- The known STORE's value inherits the caller's f32 requirement through an exact memory relation.

## Unresolved frontiers

- **call_boundary_value_unmaterialized** at `indirect_memory_type_writer/O2`: Backward transparent value flow could not reach a complete source for the stored value.
- **static_dispatch_symbolic_input** at `indirect_memory_type_reader/O2` / context C2: Static image traversal retained its known candidates but could not resolve every target-expression path.
- **call_target_residual_unknown** at `indirect_memory_type_reader/O2` / context C2: The call has an unresolved target alternative; known targets remain indexed separately.
- **residual_unknown_call_target** at `indirect_memory_type_reader/V1` / context C0: Callee return binding includes an unresolved target, clobber, or execution path.
- **unknown_call_or_memory_history** at `indirect_memory_type_reader/O4` / G0 / context C0: Some memory paths or STORE-to-container mappings remain unresolved; retained routes are exact only for the listed source bit intervals.
