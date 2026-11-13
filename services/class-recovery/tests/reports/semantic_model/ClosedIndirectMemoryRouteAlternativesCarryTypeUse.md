# ClosedIndirectMemoryRouteAlternativesCarryTypeUse

An unresolved CALLIND expression has two exhaustively supplied writer targets. Both write the same receiver-relative +0x10 field, and the caller reads it as f32. Each STORE alternative should receive the reader's type-use evidence with its own route, support, and MAY certainty.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `closed-indirect-memory-type-flow-alternatives-v1` |
| Global DFG target epoch | 4 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 3 / 13 / 24 |
| Symbolic implicit-entry ports | 1 |
| Memory accesses / transparent queries | 3 / 3 |
| Current memory-state facts | 1 |
| Call input / return queries | 4 / 1 |
| Relations / fields / type uses / frontiers | 38 / 5 / 28 / 2 |
| Source instructions / exact encodings / observed bytes | 5 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `indirect_memory_type_writer` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `indirect_memory_type_writer_b` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `indirect_memory_type_reader` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `indirect_memory_type_writer` at `ram:0x832800` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `indirect_memory_type_writer_b` at `ram:0x833000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `indirect_memory_type_reader` at `ram:0x832000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | test.msvc_x64.rdi_preserved.v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x38:8; volatile: register:0x0:8, register:0x8:8, register:0x10:8, register:0x40:8, register:0x48:8; register writes: none |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F2/O2 | indirect_memory_type_writer, indirect_memory_type_writer_b | `ram:0x832800`, `ram:0x833000` | 0 | no | no |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F2/O2"])
  STATIC_TARGET_0_0(["ram:0x832800"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_TARGET_0_1(["ram:0x833000"])
  STATIC_TARGET_0_1 --> STATIC_CALL_0
```

## Function indirect_memory_type_reader

Entry: `ram:0x832000`; graph revision: 3; operations: 7; values: 12.

### Independent source-model oracle

```c
struct Sample { float field_0x10; };
float read_after_dispatch(Sample *p, float value) {
    dispatch_writer_a_or_b(p, value);
    return p->field_0x10 * 2.0f;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x832000 | 0 | COPY | register:0x8:8 | register:0x38:8 |
| ram:0x832001 | 0 | CALLIND | - | register:0x50:8 |
| ram:0x832002 | 0 | INT_ADD | unique:0x832108:8 | register:0x38:8, const:0x10:8 |
| ram:0x832002 | 1 | LOAD | unique:0x832110:4 | const:0x1:8, unique:0x832108:8 |
| ram:0x832002 | 2 | FLOAT_MULT | unique:0x832118:4 | unique:0x832110:4, const:0x40000000:4 |
| ram:0x832002 | 3 | COPY | register:0x0:4 | unique:0x832118:4 |
| ram:0x832002 | 4 | RETURN | - | const:0x0:8 |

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

Entry: `ram:0x832800`; graph revision: 1; operations: 3; values: 6.

### Independent source-model oracle

```c
struct Sample { float field_0x10; };
void indirect_memory_type_writer(Sample *p, float value) { p->field_0x10 = value; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x832800 | 0 | INT_ADD | unique:0x832900:8 | register:0x8:8, const:0x10:8 |
| ram:0x832800 | 1 | STORE | - | const:0x1:8, unique:0x832900:8, register:0x100:4 |
| ram:0x832800 | 2 | RETURN | - | const:0x0:8 |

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

## Function indirect_memory_type_writer_b

Entry: `ram:0x833000`; graph revision: 2; operations: 3; values: 6.

### Independent source-model oracle

```c
struct Sample { float field_0x10; };
void indirect_memory_type_writer_b(Sample *p, float value) { p->field_0x10 = value; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x833000 | 0 | INT_ADD | unique:0x833100:8 | register:0x8:8, const:0x10:8 |
| ram:0x833000 | 1 | STORE | - | const:0x1:8, unique:0x833100:8, register:0x100:4 |
| ram:0x833000 | 2 | RETURN | - | const:0x0:8 |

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
| 0 | O26 (F2/V2), O31 (F2/V7) |
| 1 | O29 (F2/V5), O30 (F2/V6) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O26, O31 | `copy.same-width.bits.v1` |
| 1 | O29, O30 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 4 bytes | whole access |  | write | floating point (32 bits, may, C3: callsite(psm-function-sha256-v1-de5200c42379b85d0bbe070824735b911fa22a72dd7bad4e31804784efbab520,op=2) && (true)) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | write | floating point (32 bits, may, C3: callsite(psm-function-sha256-v1-de5200c42379b85d0bbe070824735b911fa22a72dd7bad4e31804784efbab520,op=2) && (true)) | `true` | must | machine observation |
| G2 | 16 | 4 bytes | whole access |  | read | floating point (32 bits, must) | `true` | must | machine observation |
| G7 | 16 | 4 bytes | whole access |  | write | floating point (32 bits, may, C3: callsite(psm-function-sha256-v1-de5200c42379b85d0bbe070824735b911fa22a72dd7bad4e31804784efbab520,op=2) && (true)) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O2 / actual O2 / delta 0 |
| G7 | 16 | 4 bytes | whole access |  | write | floating point (32 bits, may, C3: callsite(psm-function-sha256-v1-de5200c42379b85d0bbe070824735b911fa22a72dd7bad4e31804784efbab520,op=2) && (true)) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O2 / actual O2 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G1, G7 | 1 | yes | +0x10/4B / W / floating point | F0, F1, F3, F4 |
| S1 | G2 | 1 | yes | +0x10/4B / R / floating point | F2 |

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
| G2 | +0x10 / 4 bytes | `O21 (indirect_memory_type_reader / op4)` | complete alternatives | `O1 (indirect_memory_type_writer / op2)` = `O7 (indirect_memory_type_writer / V5)` / contexts C0 / source bits [0,32) &rarr; memory bits [0,32) / must / guard `target(indirect_memory_type_writer@ram:8595456) && true`<br>`O10 (indirect_memory_type_writer_b / op2)` = `O16 (indirect_memory_type_writer_b / V5)` / contexts C1 / source bits [0,32) &rarr; memory bits [0,32) / must / guard `target(indirect_memory_type_writer_b@ram:8597504) && true` | C2 / `true` | yes |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O21 (indirect_memory_type_reader / op4)` | `O1 (indirect_memory_type_writer / op2)` | `O19 (indirect_memory_type_reader / op2)` | `true` | C9 / `callsite(psm-function-sha256-v1-de5200c42379b85d0bbe070824735b911fa22a72dd7bad4e31804784efbab520,op=2) && (true)` | - | memory base `register:0x38:8` +0x10 &rarr; `register:0x8:8` +0x10 (same exact address)<br>R15: `O26 (indirect_memory_type_reader / V2)` &rarr; `O4 (indirect_memory_type_writer / V2)` / may | yes | yes |
| `O21 (indirect_memory_type_reader / op4)` | `O10 (indirect_memory_type_writer_b / op2)` | `O19 (indirect_memory_type_reader / op2)` | `true` | C9 / `callsite(psm-function-sha256-v1-de5200c42379b85d0bbe070824735b911fa22a72dd7bad4e31804784efbab520,op=2) && (true)` | - | memory base `register:0x38:8` +0x10 &rarr; `register:0x8:8` +0x10 (same exact address)<br>R19: `O26 (indirect_memory_type_reader / V2)` &rarr; `O13 (indirect_memory_type_writer_b / V2)` / may | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O4 (indirect_memory_type_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (indirect_memory_type_writer / op2)` |
| `O4 (indirect_memory_type_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (indirect_memory_type_writer / op2)` |
| `O3 (indirect_memory_type_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (indirect_memory_type_writer / op2)` |
| `O3 (indirect_memory_type_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (indirect_memory_type_writer / op2)` |
| `O13 (indirect_memory_type_writer_b / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O10 (indirect_memory_type_writer_b / op2)` |
| `O13 (indirect_memory_type_writer_b / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O10 (indirect_memory_type_writer_b / op2)` |
| `O12 (indirect_memory_type_writer_b / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O10 (indirect_memory_type_writer_b / op2)` |
| `O12 (indirect_memory_type_writer_b / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O10 (indirect_memory_type_writer_b / op2)` |
| `O25 (indirect_memory_type_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O21 (indirect_memory_type_reader / op4)` |
| `O25 (indirect_memory_type_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O21 (indirect_memory_type_reader / op4)` |
| `O27 (indirect_memory_type_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O21 (indirect_memory_type_reader / op4)` |
| `O27 (indirect_memory_type_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O21 (indirect_memory_type_reader / op4)` |
| `O29 (indirect_memory_type_reader / V5)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O22 (indirect_memory_type_reader / op5)` |
| `O28 (indirect_memory_type_reader / V4)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O22 (indirect_memory_type_reader / op5)` |
| `O3 (indirect_memory_type_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (indirect_memory_type_writer / op2)` |
| `O12 (indirect_memory_type_writer_b / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O10 (indirect_memory_type_writer_b / op2)` |
| `O27 (indirect_memory_type_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O21 (indirect_memory_type_reader / op4)` |
| `O32 (indirect_memory_type_reader / V8)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O19 (indirect_memory_type_reader / op2)` |
| `O26 (indirect_memory_type_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-de5200c42379b85d0bbe070824735b911fa22a72dd7bad4e31804784efbab520,op=2) && (true)` | `O19 (indirect_memory_type_reader / op2)` |
| `O4 (indirect_memory_type_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (indirect_memory_type_writer / op2)` |
| `O13 (indirect_memory_type_writer_b / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O10 (indirect_memory_type_writer_b / op2)` |
| `O25 (indirect_memory_type_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O21 (indirect_memory_type_reader / op4)` |
| `O31 (indirect_memory_type_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-de5200c42379b85d0bbe070824735b911fa22a72dd7bad4e31804784efbab520,op=2) && (true)` | `O18 (indirect_memory_type_reader / op1)` |
| `O26 (indirect_memory_type_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-de5200c42379b85d0bbe070824735b911fa22a72dd7bad4e31804784efbab520,op=2) && (true)` | `O19 (indirect_memory_type_reader / op2)` |
| `O31 (indirect_memory_type_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-de5200c42379b85d0bbe070824735b911fa22a72dd7bad4e31804784efbab520,op=2) && (true)` | `O18 (indirect_memory_type_reader / op1)` |
| `O30 (indirect_memory_type_reader / V6)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O23 (indirect_memory_type_reader / op6)` |
| `O7 (indirect_memory_type_writer / V5)` | floating point | 32 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-de5200c42379b85d0bbe070824735b911fa22a72dd7bad4e31804784efbab520,op=2) && (true)` | `O21 (indirect_memory_type_reader / op4)` |
| `O16 (indirect_memory_type_writer_b / V5)` | floating point | 32 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-de5200c42379b85d0bbe070824735b911fa22a72dd7bad4e31804784efbab520,op=2) && (true)` | `O21 (indirect_memory_type_reader / op4)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / indirect_memory_type_writer / G0 +0x10 / 4 bytes / operation indirect_memory_type_writer O2 / constant address / original guard C0 `true` | field #3 / indirect_memory_type_reader / G7 +0x10 / 4 bytes (delta +0x0, may; constant address; context C7: true) | indirect_memory_type_reader O2 -> indirect_memory_type_writer O2 | C3 / indirect_memory_type_reader / `callsite(psm-function-sha256-v1-de5200c42379b85d0bbe070824735b911fa22a72dd7bad4e31804784efbab520,op=2) && (true)` |
| field #1 / local observation / indirect_memory_type_writer_b / G1 +0x10 / 4 bytes / operation indirect_memory_type_writer_b O2 / constant address / original guard C1 `true` | field #4 / indirect_memory_type_reader / G7 +0x10 / 4 bytes (delta +0x0, may; constant address; context C8: true) | indirect_memory_type_reader O2 -> indirect_memory_type_writer_b O2 | C3 / indirect_memory_type_reader / `callsite(psm-function-sha256-v1-de5200c42379b85d0bbe070824735b911fa22a72dd7bad4e31804784efbab520,op=2) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F2 | O4 | - | - | No typed atoms | - | - | - | - |
| C9 | 0 | yes | F2 | - | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C7 | C0 | indirect_memory_type_writer / F0 | `true` |
| C7 | C3 | indirect_memory_type_reader / F2 | `callsite(psm-function-sha256-v1-de5200c42379b85d0bbe070824735b911fa22a72dd7bad4e31804784efbab520,op=2) && (true)` |
| C8 | C1 | indirect_memory_type_writer_b / F1 | `true` |
| C8 | C3 | indirect_memory_type_reader / F2 | `callsite(psm-function-sha256-v1-de5200c42379b85d0bbe070824735b911fa22a72dd7bad4e31804784efbab520,op=2) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O37 | F2 | `register:0x100:4` |
```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O7["F0 / V5"]
  O12["F1 / V1"]
  O13["F1 / V2"]
  O14["F1 / V3"]
  O16["F1 / V5"]
  O25["F2 / V1"]
  O26["F2 / V2"]
  O27["F2 / V3"]
  O28["F2 / V4"]
  O29["F2 / V5"]
  O30["F2 / V6"]
  O31["F2 / V7"]
  O33["F2 / V9"]
  O34["F2 / V10"]
  O35["F2 / V11"]
  O37["F2 / implicit input register:0x100:4"]
  O4 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O13 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O12
  O25 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O21| O27
  O4 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O13 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O12
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O12
  O31 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O18| O26
  O25 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O20| O27
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O20| O27
  O34 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O21| O28
  O27 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O21| O28
  O28 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O22| O29
  O35 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O22| O29
  O29 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O23| O30
  O26 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O19| O4
  O26 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O19| O4
  O37 -.->|call argument / call argument transfer / 0..32 to 0..32 / c3 / boundary O19| O7
  O37 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c3 / boundary O19| O7
  O26 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O19| O13
  O26 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O19| O13
  O37 -.->|call argument / call argument transfer / 0..32 to 0..32 / c3 / boundary O19| O16
  O37 -.->|exact bits / call argument transfer / 0..32 to 0..32 / c3 / boundary O19| O16
  O31 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O18| O26
  O26 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O19| O4
  O26 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O19| O13
  O4 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O13 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O12
  O25 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O21| O27
  O4 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O13 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O12
  O25 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O20| O27
  O4 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O13 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O12
  O25 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O20| O27
  O7 -.->|compatible type / unspecified / unspecified to unspecified / c- / boundary none| O16
  O7 -.->|exact bits / memory load / 0..32 to 0..32 / c3 / boundary O21| O28
  O16 -.->|exact bits / memory load / 0..32 to 0..32 / c3 / boundary O21| O28
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O13 | unspecified | O12 | unspecified | 1 | `true` | must | 10 |
| address expression / delta +16 bytes | address calculation | O25 | unspecified | O27 | unspecified | 2 | `true` | must | 21 |
| computed dependency | address calculation | O4 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O13 | unspecified | O12 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O14 | unspecified | O12 | unspecified | - | `true` | may | 9 |
| exact bits | exact identity | O31 | [0,64) | O26 | [0,64) | - | `true` | must | 18 |
| computed dependency | address calculation | O25 | unspecified | O27 | unspecified | - | `true` | may | 20 |
| computed dependency | address calculation | O33 | unspecified | O27 | unspecified | - | `true` | may | 20 |
| computed dependency | memory load | O34 | unspecified | O28 | unspecified | - | `true` | may | 21 |
| computed dependency | memory load | O27 | unspecified | O28 | unspecified | - | `true` | may | 21 |
| computed dependency | computed | O28 | unspecified | O29 | unspecified | - | `true` | may | 22 |
| computed dependency | computed | O35 | unspecified | O29 | unspecified | - | `true` | may | 22 |
| exact bits | exact identity | O29 | [0,32) | O30 | [0,32) | - | `true` | must | 23 |
| call argument | call argument transfer | O26 | [0,64) | O4 | [0,64) | 3 | `true` | may | 19 |
| exact bits | call argument transfer | O26 | [0,64) | O4 | [0,64) | 3 | `true` | may | 19 |
| call argument | call argument transfer | O37 | [0,32) | O7 | [0,32) | 3 | `true` | may | 19 |
| exact bits | call argument transfer | O37 | [0,32) | O7 | [0,32) | 3 | `true` | may | 19 |
| call argument | call argument transfer | O26 | [0,64) | O13 | [0,64) | 3 | `true` | may | 19 |
| exact bits | call argument transfer | O26 | [0,64) | O13 | [0,64) | 3 | `true` | may | 19 |
| call argument | call argument transfer | O37 | [0,32) | O16 | [0,32) | 3 | `true` | may | 19 |
| exact bits | call argument transfer | O37 | [0,32) | O16 | [0,32) | 3 | `true` | may | 19 |
| same object | exact identity | O31 | [0,64) | O26 | [0,64) | - | `true` | must | 18 |
| same object | call argument transfer | O26 | [0,64) | O4 | [0,64) | 3 | `true` | may | 19 |
| same object | call argument transfer | O26 | [0,64) | O13 | [0,64) | 3 | `true` | may | 19 |
| subobject / delta +16 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +16 bytes | address calculation | O13 | unspecified | O12 | unspecified | 1 | `true` | must | 10 |
| subobject / delta +16 bytes | address calculation | O25 | unspecified | O27 | unspecified | 2 | `true` | must | 21 |
| address expression / delta +16 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +16 bytes | address calculation | O13 | unspecified | O12 | unspecified | 1 | `true` | must | 9 |
| address expression / delta +16 bytes | address calculation | O25 | unspecified | O27 | unspecified | 2 | `true` | must | 20 |
| subobject / delta +16 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +16 bytes | address calculation | O13 | unspecified | O12 | unspecified | 1 | `true` | must | 9 |
| subobject / delta +16 bytes | address calculation | O25 | unspecified | O27 | unspecified | 2 | `true` | must | 20 |
| compatible type | unspecified | O7 | unspecified | O16 | unspecified | - | `true` | may | - |
| exact bits | memory load | O7 | [0,32) | O28 | [0,32) | 3 | `target(indirect_memory_type_writer@ram:8595456) && true` | may | 21 |
| exact bits | memory load | O16 | [0,32) | O28 | [0,32) | 3 | `target(indirect_memory_type_writer_b@ram:8597504) && true` | may | 21 |

## Independent machine oracle

### MUST

- The CALLIND fact contains exactly two known candidates and no residual target.
- Each candidate contributes a separate target-qualified STORE-to-LOAD route.
- The caller's f32 upper requirement reaches both STORE values with MAY strength and independent provenance.

### MAY

- No candidate projection expected.

### MUST NOT

- The two writer values are merged into one unconditional source or promoted to MUST certainty.
- The shared f32 consumer is mistaken for proof that both candidate values have one nominal type.

## Unresolved frontiers

- **call_boundary_value_unmaterialized** at `indirect_memory_type_writer/O2`: Backward transparent value flow could not reach a complete source for the stored value.
- **call_boundary_value_unmaterialized** at `indirect_memory_type_writer_b/O2`: Backward transparent value flow could not reach a complete source for the stored value.
