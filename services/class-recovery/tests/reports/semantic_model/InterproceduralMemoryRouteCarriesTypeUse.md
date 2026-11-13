# InterproceduralMemoryRouteCarriesTypeUse

A callee writes one f32 field and returns; the caller then loads the same full-width field and uses it in floating multiplication. The report shows the memory-state route and exact value transfer across the matched call boundary.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `interprocedural-memory-type-flow-v1` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 2 / 9 / 16 |
| Symbolic implicit-entry ports | 1 |
| Memory accesses / transparent queries | 2 / 2 |
| Current memory-state facts | 1 |
| Call input / return queries | 2 / 0 |
| Relations / fields / type uses / frontiers | 27 / 3 / 27 / 1 |
| Source instructions / exact encodings / observed bytes | 9 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `call_writer_then_consume_field` | 0 / 6 | 0 B | partial | `unavailable` | 0 |
| `write_float_field` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `call_writer_then_consume_field` at `ram:0x846a00` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `write_float_field` at `ram:0x846b00` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function call_writer_then_consume_field

Entry: `ram:0x846a00`; graph revision: 2; operations: 6; values: 10.

### Independent source-model oracle

```c
struct Sample { float field_0x10; };
void write_float_field(Sample *p, float value);
float call_writer_then_consume_field(Sample *p, float value) {
    write_float_field(p, value);
    return p->field_0x10 * 2.0f;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x846a00 | 0 | COPY | unique:0x846b08:8 | register:0x8:8 |
| ram:0x846a01 | 0 | CALL | - | const:0x846b00:8 |
| ram:0x846a02 | 0 | INT_ADD | unique:0x846b00:8 | unique:0x846b08:8, const:0x10:8 |
| ram:0x846a03 | 0 | LOAD | unique:0x846b10:4 | const:0x1:8, unique:0x846b00:8 |
| ram:0x846a04 | 0 | FLOAT_MULT | unique:0x846b18:4 | unique:0x846b10:4, const:0x40000000:4 |
| ram:0x846a05 | 0 | RETURN | - | const:0x0:8 |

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

## Function write_float_field

Entry: `ram:0x846b00`; graph revision: 1; operations: 3; values: 6.

### Independent source-model oracle

```c
struct Sample { float field_0x10; };
void write_float_field(Sample *p, float value) {
    p->field_0x10 = value;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x846b00 | 0 | INT_ADD | unique:0x846c00:8 | register:0x8:8, const:0x10:8 |
| ram:0x846b01 | 0 | STORE | - | const:0x1:8, unique:0x846c00:8, register:0x100:4 |
| ram:0x846b02 | 0 | RETURN | - | const:0x0:8 |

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
| 0 | O6 (F0/V1), O10 (F0/V5) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O6, O10 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 4 bytes | whole access |  | read | floating point (32 bits, must) | `true` | must | machine observation |
| G0 | 16 | 4 bytes | whole access |  | write | floating point (32 bits, may)<br/>floating point (32 bits, may, C2: callsite(psm-function-sha256-v1-9e9220ce1c4715c74f2e90614e7b4038990569ed5bafff62457b9ad4c79a361c,op=2) && (true)) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O2 / actual O5 / delta 0 |
| G1 | 16 | 4 bytes | whole access |  | write | floating point (32 bits, may)<br/>floating point (32 bits, may, C2: callsite(psm-function-sha256-v1-9e9220ce1c4715c74f2e90614e7b4038990569ed5bafff62457b9ad4c79a361c,op=2) && (true)) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x10/4B / RW / floating point | F0, F2 |
| S1 | G1 | 1 | yes | +0x10/4B / W / floating point | F1 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| G0 | +0x10 / 4 bytes | `O3 (call_writer_then_consume_field / op4)` | complete alternatives | `O17 (write_float_field / op2)` = `O23 (write_float_field / V5)` / contexts C1 / source bits [0,32) &rarr; memory bits [0,32) / must / guard `target(write_float_field@ram:8678144) && true` | C0 / `true` | yes |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O3 (call_writer_then_consume_field / op4)` | `O17 (write_float_field / op2)` | `O1 (call_writer_then_consume_field / op2)` | `true` | C6 / `callsite(psm-function-sha256-v1-9e9220ce1c4715c74f2e90614e7b4038990569ed5bafff62457b9ad4c79a361c,op=2) && (true)` | - | memory base `unique:0x846b08:8` +0x10 &rarr; `register:0x8:8` +0x10 (same exact address)<br>R11: `O10 (call_writer_then_consume_field / V5)` &rarr; `O20 (write_float_field / V2)` / may | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O10 (call_writer_then_consume_field / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (call_writer_then_consume_field / op4)` |
| `O10 (call_writer_then_consume_field / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (call_writer_then_consume_field / op4)` |
| `O7 (call_writer_then_consume_field / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (call_writer_then_consume_field / op4)` |
| `O7 (call_writer_then_consume_field / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (call_writer_then_consume_field / op4)` |
| `O20 (write_float_field / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O17 (write_float_field / op2)` |
| `O20 (write_float_field / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O17 (write_float_field / op2)` |
| `O19 (write_float_field / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O17 (write_float_field / op2)` |
| `O19 (write_float_field / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O17 (write_float_field / op2)` |
| `O9 (call_writer_then_consume_field / V4)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O4 (call_writer_then_consume_field / op5)` |
| `O8 (call_writer_then_consume_field / V3)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O4 (call_writer_then_consume_field / op5)` |
| `O7 (call_writer_then_consume_field / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (call_writer_then_consume_field / op4)` |
| `O11 (call_writer_then_consume_field / V6)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O1 (call_writer_then_consume_field / op2)` |
| `O19 (write_float_field / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O17 (write_float_field / op2)` |
| `O6 (call_writer_then_consume_field / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O0 (call_writer_then_consume_field / op1)` |
| `O20 (write_float_field / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-9e9220ce1c4715c74f2e90614e7b4038990569ed5bafff62457b9ad4c79a361c,op=2) && (true)` | `O1 (call_writer_then_consume_field / op2)` |
| `O6 (call_writer_then_consume_field / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (call_writer_then_consume_field / op4)` |
| `O10 (call_writer_then_consume_field / V5)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-9e9220ce1c4715c74f2e90614e7b4038990569ed5bafff62457b9ad4c79a361c,op=2) && (true)` | `O1 (call_writer_then_consume_field / op2)` |
| `O6 (call_writer_then_consume_field / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (call_writer_then_consume_field / op4)` |
| `O20 (write_float_field / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O17 (write_float_field / op2)` |
| `O19 (write_float_field / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C1 / `true` | `O17 (write_float_field / op2)` |
| `O10 (call_writer_then_consume_field / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O0 (call_writer_then_consume_field / op1)` |
| `O10 (call_writer_then_consume_field / V5)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-9e9220ce1c4715c74f2e90614e7b4038990569ed5bafff62457b9ad4c79a361c,op=2) && (true)` | `O1 (call_writer_then_consume_field / op2)` |
| `O19 (write_float_field / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-9e9220ce1c4715c74f2e90614e7b4038990569ed5bafff62457b9ad4c79a361c,op=2) && (true)` | `O16 (write_float_field / op1)` |
| `O20 (write_float_field / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-9e9220ce1c4715c74f2e90614e7b4038990569ed5bafff62457b9ad4c79a361c,op=2) && (true)` | `O16 (write_float_field / op1)` |
| `O20 (write_float_field / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-9e9220ce1c4715c74f2e90614e7b4038990569ed5bafff62457b9ad4c79a361c,op=2) && (true)` | `O16 (write_float_field / op1)` |
| `O23 (write_float_field / V5)` | floating point | 32 bits | whole value | upper requirement | none | may | - | `O1 (call_writer_then_consume_field / op2)` |
| `O23 (write_float_field / V5)` | floating point | 32 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-9e9220ce1c4715c74f2e90614e7b4038990569ed5bafff62457b9ad4c79a361c,op=2) && (true)` | `O3 (call_writer_then_consume_field / op4)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #1 / local observation / write_float_field / G1 +0x10 / 4 bytes / operation write_float_field O2 / constant address / original guard C1 `true` | field #2 / call_writer_then_consume_field / G0 +0x10 / 4 bytes (delta +0x0, may; constant address; context C5: true) | call_writer_then_consume_field O5 -> write_float_field O2 | C2 / call_writer_then_consume_field / `callsite(psm-function-sha256-v1-9e9220ce1c4715c74f2e90614e7b4038990569ed5bafff62457b9ad4c79a361c,op=2) && (true)` |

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
| C5 | C1 | write_float_field / F1 | `true` |
| C5 | C2 | call_writer_then_consume_field / F0 | `callsite(psm-function-sha256-v1-9e9220ce1c4715c74f2e90614e7b4038990569ed5bafff62457b9ad4c79a361c,op=2) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O25 | F0 | `register:0x100:4` |
```mermaid
flowchart LR
  O6["F0 / V1"]
  O7["F0 / V2"]
  O8["F0 / V3"]
  O9["F0 / V4"]
  O10["F0 / V5"]
  O12["F0 / V7"]
  O13["F0 / V8"]
  O14["F0 / V9"]
  O19["F1 / V1"]
  O20["F1 / V2"]
  O21["F1 / V3"]
  O23["F1 / V5"]
  O25["F0 / implicit input register:0x100:4"]
  O6 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O7
  O20 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O17| O19
  O10 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O6
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O7
  O12 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O7
  O13 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O3| O8
  O7 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O3| O8
  O8 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O9
  O14 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O9
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O19
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O16| O19
  O10 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O1| O20
  O10 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O1| O20
  O25 -.->|call argument / call argument transfer / 0..32 to 0..32 / c2 / boundary O1| O23
  O25 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c2 / boundary O1| O23
  O10 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O0| O6
  O10 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O1| O20
  O6 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O7
  O20 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O17| O19
  O6 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O7
  O20 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O16| O19
  O20 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O16| O19
  O6 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O7
  O20 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O16| O19
  O20 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O16| O19
  O23 -.->|type assignability / unspecified / unspecified to unspecified / c- / boundary none| O8
  O23 -.->|exact bits / memory load / 0..32 to 0..32 / c2 / boundary O3| O8
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O6 | unspecified | O7 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +16 bytes | address calculation | O20 | unspecified | O19 | unspecified | 1 | `true` | must | 17 |
| exact bits | exact identity | O10 | [0,64) | O6 | [0,64) | - | `true` | must | 0 |
| computed dependency | address calculation | O6 | unspecified | O7 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O12 | unspecified | O7 | unspecified | - | `true` | may | 2 |
| computed dependency | memory load | O13 | unspecified | O8 | unspecified | - | `true` | may | 3 |
| computed dependency | memory load | O7 | unspecified | O8 | unspecified | - | `true` | may | 3 |
| computed dependency | computed | O8 | unspecified | O9 | unspecified | - | `true` | may | 4 |
| computed dependency | computed | O14 | unspecified | O9 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O20 | unspecified | O19 | unspecified | - | `true` | may | 16 |
| computed dependency | address calculation | O21 | unspecified | O19 | unspecified | - | `true` | may | 16 |
| call argument | call argument transfer | O10 | [0,64) | O20 | [0,64) | 2 | `true` | may | 1 |
| exact bits | call argument transfer | O10 | [0,64) | O20 | [0,64) | 2 | `true` | may | 1 |
| call argument | call argument transfer | O25 | [0,32) | O23 | [0,32) | 2 | `true` | may | 1 |
| exact bits | call argument transfer | O25 | [0,32) | O23 | [0,32) | 2 | `true` | may | 1 |
| same object | exact identity | O10 | [0,64) | O6 | [0,64) | - | `true` | must | 0 |
| same object | call argument transfer | O10 | [0,64) | O20 | [0,64) | 2 | `true` | may | 1 |
| subobject / delta +16 bytes | address calculation | O6 | unspecified | O7 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +16 bytes | address calculation | O20 | unspecified | O19 | unspecified | 1 | `true` | must | 17 |
| address expression / delta +16 bytes | address calculation | O6 | unspecified | O7 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +16 bytes | address calculation | O20 | unspecified | O19 | unspecified | 1 | `true` | must | 16 |
| address expression / delta +16 bytes | address calculation | O20 | unspecified | O19 | unspecified | 2 | `callsite(psm-function-sha256-v1-9e9220ce1c4715c74f2e90614e7b4038990569ed5bafff62457b9ad4c79a361c,op=2) && (true)` | may | 16 |
| subobject / delta +16 bytes | address calculation | O6 | unspecified | O7 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +16 bytes | address calculation | O20 | unspecified | O19 | unspecified | 1 | `true` | must | 16 |
| subobject / delta +16 bytes | address calculation | O20 | unspecified | O19 | unspecified | 2 | `callsite(psm-function-sha256-v1-9e9220ce1c4715c74f2e90614e7b4038990569ed5bafff62457b9ad4c79a361c,op=2) && (true)` | may | 16 |
| type assignability | unspecified | O23 | unspecified | O8 | unspecified | - | `true` | may | - |
| exact bits | memory load | O23 | [0,32) | O8 | [0,32) | 2 | `target(write_float_field@ram:8678144) && true` | may | 3 |

## Independent machine oracle

### MUST

- The memory-state fact has one complete must source, one full-width mapping, and a verified invocation binding.
- The caller FLOAT_MULT f32 upper requirement reaches the callee STORE value through a provenance-backed memory_load exact-bits relation whose certainty is capped by every call-binding premise.

### MAY

- The ABI call-argument route is MAY, so the projected exact-bits relation and propagated f32 requirement remain MAY and retain the callsite context.
- This case is restricted to one full-width callee-to-caller memory route with an exact ABI memory-base binding.

### MUST NOT

- Guarded, partial, multi-source, ambiguous-target, or incomplete memory paths remain excluded from unconditional exact-bits transfer.

## Unresolved frontiers

- **call_boundary_value_unmaterialized** at `write_float_field/O2`: Backward transparent value flow could not reach a complete source for the stored value.
