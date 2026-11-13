# InterproceduralMemoryRoutePreservesCallPathGuard

The caller invokes a direct field writer and then loads the field only on the same complete branch path. The derived exact bit mapping and f32 use must retain that local caller guard and remain MAY because the ABI argument relation is MAY.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `guarded-interprocedural-memory-type-flow-v1` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 2 / 12 / 19 |
| Symbolic implicit-entry ports | 1 |
| Memory accesses / transparent queries | 2 / 2 |
| Current memory-state facts | 1 |
| Call input / return queries | 2 / 0 |
| Relations / fields / type uses / frontiers | 28 / 3 / 34 / 1 |
| Source instructions / exact encodings / observed bytes | 10 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `guarded_memory_field_writer` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `guarded_memory_field_consumer` | 0 / 7 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `guarded_memory_field_writer` at `ram:0x846d00` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `guarded_memory_field_consumer` at `ram:0x846c00` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function guarded_memory_field_consumer

Entry: `ram:0x846c00`; graph revision: 2; operations: 9; values: 13.

### Independent source-model oracle

```c
struct Sample { float field_0x10; };
void guarded_memory_field_writer(Sample *p, float value);
float guarded_memory_field_consumer(Sample *p, int enabled) {
    if (enabled == 1) {
        guarded_memory_field_writer(p, 2.0f);
        return p->field_0x10 * 2.0f;
    }
    return 0.0f;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x846c00 | 0 | COPY | unique:0x846d08:8 | register:0x8:8 |
| ram:0x846c00 | 1 | INT_EQUAL | unique:0x846d00:1 | register:0x10:8, const:0x1:8 |
| ram:0x846c00 | 2 | CBRANCH | - | const:0x846c10:8, unique:0x846d00:1 |
| ram:0x846c01 | 0 | RETURN | - | const:0x0:8 |
| ram:0x846c10 | 0 | CALL | - | const:0x846d00:8 |
| ram:0x846c11 | 0 | INT_ADD | unique:0x846d10:8 | unique:0x846d08:8, const:0x10:8 |
| ram:0x846c12 | 0 | LOAD | unique:0x846d18:4 | const:0x1:8, unique:0x846d10:8 |
| ram:0x846c13 | 0 | FLOAT_MULT | unique:0x846d20:4 | unique:0x846d18:4, const:0x40000000:4 |
| ram:0x846c14 | 0 | RETURN | - | unique:0x846d20:4 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_3
  B_F0_1 -->|e3 / guarded| B_F0_2
  B_F0_3 -->|e4 / unconditional| B_F0_4
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `register:16:8 == const:1:8` | no |
| 3 | 1 | 2 | `register:16:8 != const:1:8` | no |
| 4 | 3 | 4 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 7 | 4 bytes | read | 16 | yes |

## Function guarded_memory_field_writer

Entry: `ram:0x846d00`; graph revision: 1; operations: 3; values: 6.

### Independent source-model oracle

```c
struct Sample { float field_0x10; };
void guarded_memory_field_writer(Sample *p, float value) {
    p->field_0x10 = value;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x846d00 | 0 | INT_ADD | unique:0x846e00:8 | register:0x8:8, const:0x10:8 |
| ram:0x846d01 | 0 | STORE | - | const:0x1:8, unique:0x846e00:8, register:0x100:4 |
| ram:0x846d02 | 0 | RETURN | - | const:0x0:8 |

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
| 0 | O18 (F1/V1), O23 (F1/V6) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O18, O23 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 4 bytes | whole access |  | write | floating point (32 bits, may, C1: (true && register:16:8 == const:1:8)) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | read | floating point (32 bits, must) | `(true && register:16:8 == const:1:8)` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | write | floating point (32 bits, may, C1: (true && register:16:8 == const:1:8)) | `register:16:8 == const:1:8` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O5 / actual O6 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x10/4B / W / floating point | F0 |
| S1 | G1 | 1 | yes | +0x10/4B / RW / floating point | F1, F2 |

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
| G1 | +0x10 / 4 bytes | `O15 (guarded_memory_field_consumer / op7)` | complete alternatives | `O1 (guarded_memory_field_writer / op2)` = `O7 (guarded_memory_field_writer / V5)` / contexts C0 / source bits [0,32) &rarr; memory bits [0,32) / must / guard `((true && register:16:8 == const:1:8) && (target(guarded_memory_field_writer@ram:8678656) && register:16:8 == const:1:8))` | C1 / `(true && register:16:8 == const:1:8)` | yes |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O15 (guarded_memory_field_consumer / op7)` | `O1 (guarded_memory_field_writer / op2)` | `O13 (guarded_memory_field_consumer / op5)` | `(true && register:16:8 == const:1:8)` | C7 / `callsite(psm-function-sha256-v1-e589fb048b248e0e91d1a70f3c1ddd5494ad30ee77754fad822b1f54678d8e66,op=5) && (true)` | - | memory base `unique:0x846d08:8` +0x10 &rarr; `register:0x8:8` +0x10 (same exact address)<br>R13: `O23 (guarded_memory_field_consumer / V6)` &rarr; `O4 (guarded_memory_field_writer / V2)` / may | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O4 (guarded_memory_field_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (guarded_memory_field_writer / op2)` |
| `O4 (guarded_memory_field_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (guarded_memory_field_writer / op2)` |
| `O3 (guarded_memory_field_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (guarded_memory_field_writer / op2)` |
| `O3 (guarded_memory_field_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (guarded_memory_field_writer / op2)` |
| `O23 (guarded_memory_field_consumer / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:8 == const:1:8)` | `O15 (guarded_memory_field_consumer / op7)` |
| `O23 (guarded_memory_field_consumer / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:8 == const:1:8)` | `O15 (guarded_memory_field_consumer / op7)` |
| `O20 (guarded_memory_field_consumer / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:8 == const:1:8)` | `O15 (guarded_memory_field_consumer / op7)` |
| `O20 (guarded_memory_field_consumer / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:8 == const:1:8)` | `O15 (guarded_memory_field_consumer / op7)` |
| `O19 (guarded_memory_field_consumer / V2)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O10 (guarded_memory_field_consumer / op2)` |
| `O24 (guarded_memory_field_consumer / V7)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O10 (guarded_memory_field_consumer / op2)` |
| `O19 (guarded_memory_field_consumer / V2)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O11 (guarded_memory_field_consumer / op3)` |
| `O22 (guarded_memory_field_consumer / V5)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O16 (guarded_memory_field_consumer / op8)` |
| `O21 (guarded_memory_field_consumer / V4)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O16 (guarded_memory_field_consumer / op8)` |
| `O3 (guarded_memory_field_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (guarded_memory_field_writer / op2)` |
| `O20 (guarded_memory_field_consumer / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && register:16:8 == const:1:8)` | `O15 (guarded_memory_field_consumer / op7)` |
| `O28 (guarded_memory_field_consumer / V11)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O13 (guarded_memory_field_consumer / op5)` |
| `O23 (guarded_memory_field_consumer / V6)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-e589fb048b248e0e91d1a70f3c1ddd5494ad30ee77754fad822b1f54678d8e66,op=5) && (register:16:8 == const:1:8)` | `O13 (guarded_memory_field_consumer / op5)` |
| `O18 (guarded_memory_field_consumer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:8 == const:1:8)` | `O9 (guarded_memory_field_consumer / op1)` |
| `O4 (guarded_memory_field_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-e589fb048b248e0e91d1a70f3c1ddd5494ad30ee77754fad822b1f54678d8e66,op=5) && (register:16:8 == const:1:8)` | `O13 (guarded_memory_field_consumer / op5)` |
| `O18 (guarded_memory_field_consumer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:8 == const:1:8)` | `O15 (guarded_memory_field_consumer / op7)` |
| `O4 (guarded_memory_field_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (guarded_memory_field_writer / op2)` |
| `O18 (guarded_memory_field_consumer / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && register:16:8 == const:1:8)` | `O15 (guarded_memory_field_consumer / op7)` |
| `O3 (guarded_memory_field_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O1 (guarded_memory_field_writer / op2)` |
| `O23 (guarded_memory_field_consumer / V6)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-e589fb048b248e0e91d1a70f3c1ddd5494ad30ee77754fad822b1f54678d8e66,op=5) && (register:16:8 == const:1:8)` | `O13 (guarded_memory_field_consumer / op5)` |
| `O23 (guarded_memory_field_consumer / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && register:16:8 == const:1:8)` | `O9 (guarded_memory_field_consumer / op1)` |
| `O3 (guarded_memory_field_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-e589fb048b248e0e91d1a70f3c1ddd5494ad30ee77754fad822b1f54678d8e66,op=5) && (register:16:8 == const:1:8)` | `O0 (guarded_memory_field_writer / op1)` |
| `O4 (guarded_memory_field_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-e589fb048b248e0e91d1a70f3c1ddd5494ad30ee77754fad822b1f54678d8e66,op=5) && (register:16:8 == const:1:8)` | `O0 (guarded_memory_field_writer / op1)` |
| `O18 (guarded_memory_field_consumer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `(true && register:16:8 == const:1:8)` | `O14 (guarded_memory_field_consumer / op6)` |
| `O4 (guarded_memory_field_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-e589fb048b248e0e91d1a70f3c1ddd5494ad30ee77754fad822b1f54678d8e66,op=5) && (register:16:8 == const:1:8)` | `O0 (guarded_memory_field_writer / op1)` |
| `O18 (guarded_memory_field_consumer / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `(true && register:16:8 == const:1:8)` | `O14 (guarded_memory_field_consumer / op6)` |
| `O20 (guarded_memory_field_consumer / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `(true && register:16:8 == const:1:8)` | `O14 (guarded_memory_field_consumer / op6)` |
| `O23 (guarded_memory_field_consumer / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `(true && register:16:8 == const:1:8)` | `O9 (guarded_memory_field_consumer / op1)` |
| `O23 (guarded_memory_field_consumer / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `(true && register:16:8 == const:1:8)` | `O9 (guarded_memory_field_consumer / op1)` |
| `O7 (guarded_memory_field_writer / V5)` | floating point | 32 bits | whole value | upper requirement | none | may | C1 / `(true && register:16:8 == const:1:8)` | `O15 (guarded_memory_field_consumer / op7)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / guarded_memory_field_writer / G0 +0x10 / 4 bytes / operation guarded_memory_field_writer O2 / constant address / original guard C0 `true` | field #2 / guarded_memory_field_consumer / G1 +0x10 / 4 bytes (delta +0x0, may; constant address; context C6: register:16:8 == const:1:8) | guarded_memory_field_consumer O6 -> guarded_memory_field_writer O2 | C2 / guarded_memory_field_consumer / `callsite(psm-function-sha256-v1-e589fb048b248e0e91d1a70f3c1ddd5494ad30ee77754fad822b1f54678d8e66,op=5) && (register:16:8 == const:1:8)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F1 | - | B1 | e2 | `==` | O24 (64) | O25 (64) | O10 | may |
| C2 | 0 | yes | F1 | O24 | B1 | e2 | `==` | O24 (64) | O25 (64) | O10 | may |
| C4 | 0 | yes | F1 | - | B1 | e2 | `==` | O24 (64) | O25 (64) | O10 | may |
| C5 | 0 | yes | F1 | - | B1 | e2 | `==` | O24 (64) | O25 (64) | O10 | may |
| C7 | 0 | yes | F1 | O24 | B1 | e2 | `==` | O24 (64) | O25 (64) | O10 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C6 | C0 | guarded_memory_field_writer / F0 | `true` |
| C6 | C2 | guarded_memory_field_consumer / F1 | `callsite(psm-function-sha256-v1-e589fb048b248e0e91d1a70f3c1ddd5494ad30ee77754fad822b1f54678d8e66,op=5) && (register:16:8 == const:1:8)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O31 | F1 | `register:0x100:4` |
```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O7["F0 / V5"]
  O18["F1 / V1"]
  O19["F1 / V2"]
  O20["F1 / V3"]
  O21["F1 / V4"]
  O22["F1 / V5"]
  O23["F1 / V6"]
  O24["F1 / V7"]
  O25["F1 / V8"]
  O29["F1 / V12"]
  O30["F1 / V13"]
  O31["F1 / implicit input register:0x100:4"]
  O4 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O18 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O20
  O4 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O23 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O9| O18
  O24 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O10| O19
  O25 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O10| O19
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O20
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O20
  O25 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O15| O21
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O15| O21
  O21 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O16| O22
  O30 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O16| O22
  O23 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O13| O4
  O23 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O13| O4
  O31 -.->|call argument / call argument transfer / 0..32 to 0..32 / c2 / boundary O13| O7
  O31 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c2 / boundary O13| O7
  O23 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O9| O18
  O23 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O13| O4
  O4 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O18 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O20
  O4 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O4 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O0| O3
  O18 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O14| O20
  O4 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O4 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O0| O3
  O18 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O14| O20
  O7 -.->|exact bits / memory load / 0..32 to 0..32 / c1 / boundary O15| O21
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O18 | unspecified | O20 | unspecified | 1 | `(true && register:16:8 == const:1:8)` | must | 15 |
| computed dependency | address calculation | O4 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| exact bits | exact identity | O23 | [0,64) | O18 | [0,64) | - | `true` | must | 9 |
| computed dependency | computed | O24 | unspecified | O19 | unspecified | - | `true` | may | 10 |
| computed dependency | computed | O25 | unspecified | O19 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O18 | unspecified | O20 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O29 | unspecified | O20 | unspecified | - | `true` | may | 14 |
| computed dependency | memory load | O25 | unspecified | O21 | unspecified | - | `true` | may | 15 |
| computed dependency | memory load | O20 | unspecified | O21 | unspecified | - | `true` | may | 15 |
| computed dependency | computed | O21 | unspecified | O22 | unspecified | - | `true` | may | 16 |
| computed dependency | computed | O30 | unspecified | O22 | unspecified | - | `true` | may | 16 |
| call argument | call argument transfer | O23 | [0,64) | O4 | [0,64) | 2 | `register:16:8 == const:1:8` | may | 13 |
| exact bits | call argument transfer | O23 | [0,64) | O4 | [0,64) | 2 | `register:16:8 == const:1:8` | may | 13 |
| call argument | call argument transfer | O31 | [0,32) | O7 | [0,32) | 2 | `register:16:8 == const:1:8` | may | 13 |
| exact bits | call argument transfer | O31 | [0,32) | O7 | [0,32) | 2 | `register:16:8 == const:1:8` | may | 13 |
| same object | exact identity | O23 | [0,64) | O18 | [0,64) | - | `true` | must | 9 |
| same object | call argument transfer | O23 | [0,64) | O4 | [0,64) | 2 | `register:16:8 == const:1:8` | may | 13 |
| subobject / delta +16 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +16 bytes | address calculation | O18 | unspecified | O20 | unspecified | 1 | `(true && register:16:8 == const:1:8)` | must | 15 |
| address expression / delta +16 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +16 bytes | address calculation | O4 | unspecified | O3 | unspecified | 2 | `callsite(psm-function-sha256-v1-e589fb048b248e0e91d1a70f3c1ddd5494ad30ee77754fad822b1f54678d8e66,op=5) && (register:16:8 == const:1:8)` | may | 0 |
| address expression / delta +16 bytes | address calculation | O18 | unspecified | O20 | unspecified | 5 | `(true && register:16:8 == const:1:8)` | must | 14 |
| subobject / delta +16 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +16 bytes | address calculation | O4 | unspecified | O3 | unspecified | 2 | `callsite(psm-function-sha256-v1-e589fb048b248e0e91d1a70f3c1ddd5494ad30ee77754fad822b1f54678d8e66,op=5) && (register:16:8 == const:1:8)` | may | 0 |
| subobject / delta +16 bytes | address calculation | O18 | unspecified | O20 | unspecified | 5 | `(true && register:16:8 == const:1:8)` | must | 14 |
| exact bits | memory load | O7 | [0,32) | O21 | [0,32) | 1 | `((true && register:16:8 == const:1:8) && (target(guarded_memory_field_writer@ram:8678656) && register:16:8 == const:1:8))` | may | 15 |

## Independent machine oracle

### MUST

- The caller CALL and LOAD share one complete typed branch context, and the reaching memory fact has one complete STORE source and one exact full-width invocation route.
- The f32 upper requirement reaches the stored value through a provenance-backed `memory_load` mapping.

### MAY

- The relation retains the exact caller path guard and stays MAY under the ABI argument contract.

### MUST NOT

- The type-use evidence is widened to an unconditional context.
- A MAY ABI binding or incomplete memory path is promoted to MUST.

## Unresolved frontiers

- **call_boundary_value_unmaterialized** at `guarded_memory_field_writer/O2`: Backward transparent value flow could not reach a complete source for the stored value.
