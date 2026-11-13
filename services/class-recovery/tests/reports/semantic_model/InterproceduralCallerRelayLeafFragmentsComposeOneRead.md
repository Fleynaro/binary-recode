# InterproceduralCallerRelayLeafFragmentsComposeOneRead

The caller seeds a dword, the relay replaces byte zero, and the nested leaf replaces bytes one and two. The final byte still comes from the caller seed, so the complete value is `0x11aabb88`.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `caller-relay-leaf-memory-fragments-v1` |
| Global DFG target epoch | 5 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 3 / 18 / 30 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 4 / 3 |
| Current memory-state facts | 1 |
| Call input / return queries | 2 / 1 |
| Relations / fields / type uses / frontiers | 51 / 6 / 42 / 1 |
| Source instructions / exact encodings / observed bytes | 7 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `fragmented_memory_reader` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `fragmented_memory_relay` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `fragmented_memory_writer` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `fragmented_memory_reader` at `ram:0x829000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | test.msvc_x64.fragmented_memory.v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x20:8; volatile: register:0x0:8, register:0x8:8, register:0x10:8, register:0x40:8, register:0x48:8; register writes: none |
| `fragmented_memory_relay` at `ram:0x829800` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `fragmented_memory_writer` at `ram:0x82a000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function fragmented_memory_reader

Entry: `ram:0x829000`; graph revision: 3; operations: 9; values: 14.

### Independent source-model oracle

```c
unsigned int read_after_nested_partial_updates(void) {
    Record local;
    Record *p = &local;
    *(unsigned int *)((unsigned char *)p + 4) = 0x11223344;
    relay_update(p);
    return *(unsigned int *)((unsigned char *)p + 4);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x829000 | 0 | INT_ADD | unique:0x829120:8 | register:0x20:8, const:0x100:8 |
| ram:0x829000 | 1 | INT_ADD | unique:0x829100:8 | register:0x20:8, const:0x104:8 |
| ram:0x829000 | 2 | STORE | - | const:0x1:8, unique:0x829100:8, const:0x11223344:4 |
| ram:0x829000 | 3 | COPY | register:0x8:8 | unique:0x829120:8 |
| ram:0x829001 | 0 | CALL | - | const:0x829800:8, register:0x8:8 |
| ram:0x829002 | 0 | INT_ADD | unique:0x829108:8 | register:0x20:8, const:0x104:8 |
| ram:0x829002 | 1 | LOAD | unique:0x829110:4 | const:0x1:8, unique:0x829108:8 |
| ram:0x829002 | 2 | COPY | register:0x0:4 | unique:0x829110:4 |
| ram:0x829002 | 3 | RETURN | - | const:0x0:8 |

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
| 1 | 3 | 4 bytes | write | 260 | no |
| 2 | 7 | 4 bytes | read | 260 | yes |

## Function fragmented_memory_relay

Entry: `ram:0x829800`; graph revision: 2; operations: 6; values: 10.

### Independent source-model oracle

```c
void relay_update(Record *p) {
    *(unsigned char *)((unsigned char *)p + 4) = 0x88;
    write_middle_bytes((unsigned char *)p + 0x10);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x829800 | 0 | INT_ADD | unique:0x829908:8 | register:0x8:8, const:0x4:8 |
| ram:0x829800 | 1 | STORE | - | const:0x1:8, unique:0x829908:8, const:0x88:1 |
| ram:0x829800 | 2 | INT_ADD | unique:0x829900:8 | register:0x8:8, const:0x10:8 |
| ram:0x829800 | 3 | COPY | register:0x10:8 | unique:0x829900:8 |
| ram:0x829801 | 0 | CALL | - | const:0x82a000:8, register:0x10:8 |
| ram:0x829802 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 1 bytes | write | 4 | no |

## Function fragmented_memory_writer

Entry: `ram:0x82a000`; graph revision: 1; operations: 3; values: 6.

### Independent source-model oracle

```c
void write_middle_bytes(unsigned char *adjusted) {
    *(unsigned short *)(adjusted - 0x0b) = 0xaabb;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x82a000 | 0 | INT_SUB | unique:0x82a100:8 | register:0x10:8, const:0xb:8 |
| ram:0x82a000 | 1 | STORE | - | const:0x1:8, unique:0x82a100:8, const:0xaabb:2 |
| ram:0x82a000 | 2 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 2 bytes | write | -11 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O10 (F0/V2), O12 (F0/V4) |
| 1 | O14 (F0/V6), O15 (F0/V7) |
| 2 | O30 (F1/V2), O31 (F1/V3) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O10, O12 | `copy.same-width.bits.v1` |
| 1 | O14, O15 | `copy.same-width.bits.v1` |
| 2 | O30, O31 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 260 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 4 | 1 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G1 | 5 | 2 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #2 / original machine field #2 / source guard context C2 `true` via call O5 / actual O3 / delta 16 |
| G2 | -11 | 2 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G7 | 260 | 1 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O5 / actual O4 / delta 256 |
| G7 | 261 | 2 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #4 / original machine field #2 / source guard context C2 `true` via call O5 / actual O4 / delta 256 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | no | +0x104/4B / R | F0 |
| S1 | G1 | 2 | yes | +0x4/1B / W<br>+0x5/2B / W | F1, F4 |
| S2 | G2 | 1 | yes | -0xb/2B / W | F2 |
| S3 | G7 | 2 | yes | +0x104/1B / W<br>+0x105/2B / W | F3, F5 |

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
| G8 | unknown origin | - | - | unknown |
| G9 | unknown origin | - | - | unknown |
| G10 | unknown origin | - | - | unknown |
| G11 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| G0 | +0x104 / 4 bytes | `O6 (fragmented_memory_reader / op7)` | must value `0x11aabb88` | `O24 (fragmented_memory_relay / op2)` = `O35 (fragmented_memory_relay / V7)` / contexts C1 / source bits [0,8) &rarr; memory bits [0,8)<br>`O40 (fragmented_memory_writer / op2)` = `O46 (fragmented_memory_writer / V5)` / contexts C2 / source bits [0,16) &rarr; memory bits [8,24)<br>`O2 (fragmented_memory_reader / op3)` = `O20 (fragmented_memory_reader / V12)` / source bits [24,32) &rarr; memory bits [24,32) (`0x11aabb88`) / must / guard `(target(fragmented_memory_relay@ram:8558592) && target(fragmented_memory_writer@ram:8560640))` | C0 / `true` | yes |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O6 (fragmented_memory_reader / op7)` | `O24 (fragmented_memory_relay / op2)<br>O40 (fragmented_memory_writer / op2)<br>O2 (fragmented_memory_reader / op3)` | `O4 (fragmented_memory_reader / op5)` | `true` | C13 / `callsite(psm-function-sha256-v1-56ae0ccd0cb2642dd671582b45f0573c5a5ef2fe9fbc23fab0105c6409dd35b6,op=5) && (true)` | - | memory base `register:0x20:8` +0x104 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R20: `O12 (fragmented_memory_reader / V4)` &rarr; `O32 (fragmented_memory_relay / V4)` / may | yes | yes |
| `O6 (fragmented_memory_reader / op7)` | `O24 (fragmented_memory_relay / op2)<br>O40 (fragmented_memory_writer / op2)<br>O2 (fragmented_memory_reader / op3)` | `O27 (fragmented_memory_relay / op5)` | `true` | C14 / `callsite(psm-function-sha256-v1-be3ebf6f2c47b85d5f3d0e3008257c2e9de0eb3c6fa3d5307635bebfddb0bf68,op=5) && (true)` | - | memory base `register:0x8:8` +0x4 &rarr; `register:0x10:8` -0xc (same exact address)<br>R23: `O31 (fragmented_memory_relay / V3)` &rarr; `O43 (fragmented_memory_writer / V2)` / may | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O9 (fragmented_memory_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (fragmented_memory_reader / op7)` |
| `O9 (fragmented_memory_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (fragmented_memory_reader / op7)` |
| `O13 (fragmented_memory_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (fragmented_memory_reader / op7)` |
| `O13 (fragmented_memory_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (fragmented_memory_reader / op7)` |
| `O32 (fragmented_memory_relay / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O24 (fragmented_memory_relay / op2)` |
| `O32 (fragmented_memory_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O24 (fragmented_memory_relay / op2)` |
| `O29 (fragmented_memory_relay / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O24 (fragmented_memory_relay / op2)` |
| `O29 (fragmented_memory_relay / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O24 (fragmented_memory_relay / op2)` |
| `O43 (fragmented_memory_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O40 (fragmented_memory_writer / op2)` |
| `O43 (fragmented_memory_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O40 (fragmented_memory_writer / op2)` |
| `O42 (fragmented_memory_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O40 (fragmented_memory_writer / op2)` |
| `O42 (fragmented_memory_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O40 (fragmented_memory_writer / op2)` |
| `O11 (fragmented_memory_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | - | `O2 (fragmented_memory_reader / op3)` |
| `O13 (fragmented_memory_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O6 (fragmented_memory_reader / op7)` |
| `O21 (fragmented_memory_reader / V13)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O4 (fragmented_memory_reader / op5)` |
| `O29 (fragmented_memory_relay / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O24 (fragmented_memory_relay / op2)` |
| `O37 (fragmented_memory_relay / V9)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O27 (fragmented_memory_relay / op5)` |
| `O42 (fragmented_memory_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O40 (fragmented_memory_writer / op2)` |
| `O30 (fragmented_memory_relay / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-be3ebf6f2c47b85d5f3d0e3008257c2e9de0eb3c6fa3d5307635bebfddb0bf68,op=5) && (true)` | `O27 (fragmented_memory_relay / op5)` |
| `O12 (fragmented_memory_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-56ae0ccd0cb2642dd671582b45f0573c5a5ef2fe9fbc23fab0105c6409dd35b6,op=5) && (true)` | `O4 (fragmented_memory_reader / op5)` |
| `O31 (fragmented_memory_relay / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-be3ebf6f2c47b85d5f3d0e3008257c2e9de0eb3c6fa3d5307635bebfddb0bf68,op=5) && (true)` | `O27 (fragmented_memory_relay / op5)` |
| `O9 (fragmented_memory_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O6 (fragmented_memory_reader / op7)` |
| `O32 (fragmented_memory_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O24 (fragmented_memory_relay / op2)` |
| `O43 (fragmented_memory_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O40 (fragmented_memory_writer / op2)` |
| `O31 (fragmented_memory_relay / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-be3ebf6f2c47b85d5f3d0e3008257c2e9de0eb3c6fa3d5307635bebfddb0bf68,op=5) && (true)` | `O26 (fragmented_memory_relay / op4)` |
| `O10 (fragmented_memory_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-56ae0ccd0cb2642dd671582b45f0573c5a5ef2fe9fbc23fab0105c6409dd35b6,op=5) && (true)` | `O3 (fragmented_memory_reader / op4)` |
| `O30 (fragmented_memory_relay / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-be3ebf6f2c47b85d5f3d0e3008257c2e9de0eb3c6fa3d5307635bebfddb0bf68,op=5) && (true)` | `O26 (fragmented_memory_relay / op4)` |
| `O12 (fragmented_memory_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-56ae0ccd0cb2642dd671582b45f0573c5a5ef2fe9fbc23fab0105c6409dd35b6,op=5) && (true)` | `O4 (fragmented_memory_reader / op5)` |
| `O31 (fragmented_memory_relay / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C4 / `callsite(psm-function-sha256-v1-be3ebf6f2c47b85d5f3d0e3008257c2e9de0eb3c6fa3d5307635bebfddb0bf68,op=5) && (true)` | `O27 (fragmented_memory_relay / op5)` |
| `O43 (fragmented_memory_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-be3ebf6f2c47b85d5f3d0e3008257c2e9de0eb3c6fa3d5307635bebfddb0bf68,op=5) && (true)` | `O27 (fragmented_memory_relay / op5)` |
| `O16 (fragmented_memory_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-56ae0ccd0cb2642dd671582b45f0573c5a5ef2fe9fbc23fab0105c6409dd35b6,op=5) && (true)` | `O4 (fragmented_memory_reader / op5)` |
| `O32 (fragmented_memory_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-be3ebf6f2c47b85d5f3d0e3008257c2e9de0eb3c6fa3d5307635bebfddb0bf68,op=5) && (true)` | `O27 (fragmented_memory_relay / op5)` |
| `O10 (fragmented_memory_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-56ae0ccd0cb2642dd671582b45f0573c5a5ef2fe9fbc23fab0105c6409dd35b6,op=5) && (true)` | `O3 (fragmented_memory_reader / op4)` |
| `O30 (fragmented_memory_relay / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C4 / `callsite(psm-function-sha256-v1-be3ebf6f2c47b85d5f3d0e3008257c2e9de0eb3c6fa3d5307635bebfddb0bf68,op=5) && (true)` | `O26 (fragmented_memory_relay / op4)` |
| `O42 (fragmented_memory_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `true` | `O40 (fragmented_memory_writer / op2)` |
| `O16 (fragmented_memory_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-56ae0ccd0cb2642dd671582b45f0573c5a5ef2fe9fbc23fab0105c6409dd35b6,op=5) && (true)` | `O4 (fragmented_memory_reader / op5)` |
| `O32 (fragmented_memory_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C4 / `callsite(psm-function-sha256-v1-be3ebf6f2c47b85d5f3d0e3008257c2e9de0eb3c6fa3d5307635bebfddb0bf68,op=5) && (true)` | `O27 (fragmented_memory_relay / op5)` |
| `O29 (fragmented_memory_relay / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-be3ebf6f2c47b85d5f3d0e3008257c2e9de0eb3c6fa3d5307635bebfddb0bf68,op=5) && (true)` | `O23 (fragmented_memory_relay / op1)` |
| `O30 (fragmented_memory_relay / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O25 (fragmented_memory_relay / op3)` |
| `O32 (fragmented_memory_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `true` | `O25 (fragmented_memory_relay / op3)` |
| `O32 (fragmented_memory_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C1 / `true` | `O25 (fragmented_memory_relay / op3)` |
| `O31 (fragmented_memory_relay / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O26 (fragmented_memory_relay / op4)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #1 / local observation / fragmented_memory_relay / G1 +0x4 / 1 bytes / operation fragmented_memory_relay O2 / constant address / original guard C1 `true` | field #3 / fragmented_memory_reader / G7 +0x104 / 1 bytes (delta +0x100, may; constant address; context C10: true) | fragmented_memory_reader O4 -> fragmented_memory_relay O4 | C3 / fragmented_memory_reader / `callsite(psm-function-sha256-v1-56ae0ccd0cb2642dd671582b45f0573c5a5ef2fe9fbc23fab0105c6409dd35b6,op=5) && (true)` |
| field #2 / local observation / fragmented_memory_writer / G2 -0xb / 2 bytes / operation fragmented_memory_writer O2 / constant address / original guard C2 `true` | field #4 / fragmented_memory_relay / G1 +0x5 / 2 bytes (delta +0x10, may; constant address; context C11: true) | fragmented_memory_relay O3 -> fragmented_memory_writer O2 | C4 / fragmented_memory_relay / `callsite(psm-function-sha256-v1-be3ebf6f2c47b85d5f3d0e3008257c2e9de0eb3c6fa3d5307635bebfddb0bf68,op=5) && (true)` |
| field #4 / immediate parent #2 / fragmented_memory_relay / G1 +0x5 / 2 bytes / operation fragmented_memory_writer O2 / constant address / original guard C2 `true` | field #5 / fragmented_memory_reader / G7 +0x105 / 2 bytes (delta +0x100, may; constant address; context C12: true) | fragmented_memory_reader O4 -> fragmented_memory_relay O4 | C3 / fragmented_memory_reader / `callsite(psm-function-sha256-v1-56ae0ccd0cb2642dd671582b45f0573c5a5ef2fe9fbc23fab0105c6409dd35b6,op=5) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F0 | O32 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F1 | O43 | - | - | No typed atoms | - | - | - | - |
| C13 | 0 | yes | F0 | - | - | - | No typed atoms | - | - | - | - |
| C14 | 0 | yes | F1 | - | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C10 | C1 | fragmented_memory_relay / F1 | `true` |
| C10 | C3 | fragmented_memory_reader / F0 | `callsite(psm-function-sha256-v1-56ae0ccd0cb2642dd671582b45f0573c5a5ef2fe9fbc23fab0105c6409dd35b6,op=5) && (true)` |
| C11 | C2 | fragmented_memory_writer / F2 | `true` |
| C11 | C4 | fragmented_memory_relay / F1 | `callsite(psm-function-sha256-v1-be3ebf6f2c47b85d5f3d0e3008257c2e9de0eb3c6fa3d5307635bebfddb0bf68,op=5) && (true)` |
| C12 | C3 | fragmented_memory_reader / F0 | `callsite(psm-function-sha256-v1-56ae0ccd0cb2642dd671582b45f0573c5a5ef2fe9fbc23fab0105c6409dd35b6,op=5) && (true)` |
| C12 | C11 | function-neutral | `projected F1 AND(context#4, context#2)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O9["F0 / V1"]
  O10["F0 / V2"]
  O11["F0 / V3"]
  O12["F0 / V4"]
  O13["F0 / V5"]
  O14["F0 / V6"]
  O15["F0 / V7"]
  O16["F0 / V8"]
  O17["F0 / V9"]
  O18["F0 / V10"]
  O19["F0 / V11"]
  O29["F1 / V1"]
  O30["F1 / V2"]
  O31["F1 / V3"]
  O32["F1 / V4"]
  O33["F1 / V5"]
  O35["F1 / V7"]
  O36["F1 / V8"]
  O42["F2 / V1"]
  O43["F2 / V2"]
  O44["F2 / V3"]
  O46["F2 / V5"]
  O9 -->|address expression / delta +260 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O13
  O32 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O24| O29
  O43 -->|address expression / delta -11 bytes / address calculation / unspecified to unspecified / c2 / boundary O40| O42
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O10
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O10
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O11
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O11
  O10 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O3| O12
  O9 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O13
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O13
  O19 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O14
  O13 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O14
  O14 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O7| O15
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O29
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O23| O29
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O30
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O30
  O30 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O26| O31
  O43 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O39| O42
  O44 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O39| O42
  O12 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O32
  O12 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O32
  O16 -.->|address expression / delta +256 bytes / address calculation / unspecified to unspecified / c3 / boundary O4| O10
  O31 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O27| O43
  O31 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O27| O43
  O32 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O27| O30
  O10 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O3| O12
  O30 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O26| O31
  O12 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O32
  O31 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O27| O43
  O9 -->|subobject / delta +260 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O13
  O32 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O24| O29
  O42 -->|subobject / delta +11 bytes / address calculation / unspecified to unspecified / c2 / boundary O40| O43
  O16 -.->|subobject / delta +256 bytes / address calculation / unspecified to unspecified / c3 / boundary O4| O10
  O32 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O27| O30
  O16 -.->|address expression / delta +256 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O10
  O16 -.->|address expression / delta +260 bytes / address calculation / unspecified to unspecified / c3 / boundary O1| O11
  O9 -->|address expression / delta +260 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O13
  O32 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O23| O29
  O32 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c4 / boundary O23| O29
  O32 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O25| O30
  O32 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O25| O30
  O16 -.->|subobject / delta +256 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O10
  O16 -.->|subobject / delta +260 bytes / address calculation / unspecified to unspecified / c3 / boundary O1| O11
  O9 -->|subobject / delta +260 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O13
  O32 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O23| O29
  O32 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c4 / boundary O23| O29
  O32 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O25| O30
  O32 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O25| O30
  O35 -.->|exact bits / memory load / 0..8 to 0..8 / c3 / boundary O6| O14
  O46 -.->|exact bits / memory load / 0..16 to 8..24 / c3 / boundary O6| O14
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +260 bytes | address calculation | O9 | unspecified | O13 | unspecified | 0 | `true` | must | 6 |
| address expression / delta +4 bytes | address calculation | O32 | unspecified | O29 | unspecified | 1 | `true` | must | 24 |
| address expression / delta -11 bytes | address calculation | O43 | unspecified | O42 | unspecified | 2 | `true` | must | 40 |
| computed dependency | address calculation | O16 | unspecified | O10 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O17 | unspecified | O10 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O16 | unspecified | O11 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O18 | unspecified | O11 | unspecified | - | `true` | may | 1 |
| exact bits | exact identity | O10 | [0,64) | O12 | [0,64) | - | `true` | must | 3 |
| computed dependency | address calculation | O9 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O18 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O19 | unspecified | O14 | unspecified | - | `true` | may | 6 |
| computed dependency | memory load | O13 | unspecified | O14 | unspecified | - | `true` | may | 6 |
| exact bits | exact identity | O14 | [0,32) | O15 | [0,32) | - | `true` | must | 7 |
| computed dependency | address calculation | O32 | unspecified | O29 | unspecified | - | `true` | may | 23 |
| computed dependency | address calculation | O33 | unspecified | O29 | unspecified | - | `true` | may | 23 |
| computed dependency | address calculation | O32 | unspecified | O30 | unspecified | - | `true` | may | 25 |
| computed dependency | address calculation | O36 | unspecified | O30 | unspecified | - | `true` | may | 25 |
| exact bits | exact identity | O30 | [0,64) | O31 | [0,64) | - | `true` | must | 26 |
| computed dependency | address calculation | O43 | unspecified | O42 | unspecified | - | `true` | may | 39 |
| computed dependency | address calculation | O44 | unspecified | O42 | unspecified | - | `true` | may | 39 |
| call argument | call argument transfer | O12 | [0,64) | O32 | [0,64) | 3 | `true` | may | 4 |
| exact bits | call argument transfer | O12 | [0,64) | O32 | [0,64) | 3 | `true` | may | 4 |
| address expression / delta +256 bytes | address calculation | O16 | unspecified | O10 | unspecified | 3 | `true` | may | 4 |
| call argument | call argument transfer | O31 | [0,64) | O43 | [0,64) | 4 | `true` | may | 27 |
| exact bits | call argument transfer | O31 | [0,64) | O43 | [0,64) | 4 | `true` | may | 27 |
| address expression / delta +16 bytes | address calculation | O32 | unspecified | O30 | unspecified | 4 | `true` | may | 27 |
| same object | exact identity | O10 | [0,64) | O12 | [0,64) | - | `true` | must | 3 |
| same object | exact identity | O30 | [0,64) | O31 | [0,64) | - | `true` | must | 26 |
| same object | call argument transfer | O12 | [0,64) | O32 | [0,64) | 3 | `true` | may | 4 |
| same object | call argument transfer | O31 | [0,64) | O43 | [0,64) | 4 | `true` | may | 27 |
| subobject / delta +260 bytes | address calculation | O9 | unspecified | O13 | unspecified | 0 | `true` | must | 6 |
| subobject / delta +4 bytes | address calculation | O32 | unspecified | O29 | unspecified | 1 | `true` | must | 24 |
| subobject / delta +11 bytes | address calculation | O42 | unspecified | O43 | unspecified | 2 | `true` | must | 40 |
| subobject / delta +256 bytes | address calculation | O16 | unspecified | O10 | unspecified | 3 | `true` | may | 4 |
| subobject / delta +16 bytes | address calculation | O32 | unspecified | O30 | unspecified | 4 | `true` | may | 27 |
| address expression / delta +256 bytes | address calculation | O16 | unspecified | O10 | unspecified | 3 | `callsite(psm-function-sha256-v1-56ae0ccd0cb2642dd671582b45f0573c5a5ef2fe9fbc23fab0105c6409dd35b6,op=5) && (true)` | may | 0 |
| address expression / delta +260 bytes | address calculation | O16 | unspecified | O11 | unspecified | 3 | `callsite(psm-function-sha256-v1-56ae0ccd0cb2642dd671582b45f0573c5a5ef2fe9fbc23fab0105c6409dd35b6,op=5) && (true)` | may | 1 |
| address expression / delta +260 bytes | address calculation | O9 | unspecified | O13 | unspecified | 0 | `true` | must | 5 |
| address expression / delta +4 bytes | address calculation | O32 | unspecified | O29 | unspecified | 1 | `true` | must | 23 |
| address expression / delta +4 bytes | address calculation | O32 | unspecified | O29 | unspecified | 4 | `callsite(psm-function-sha256-v1-be3ebf6f2c47b85d5f3d0e3008257c2e9de0eb3c6fa3d5307635bebfddb0bf68,op=5) && (true)` | may | 23 |
| address expression / delta +16 bytes | address calculation | O32 | unspecified | O30 | unspecified | 1 | `true` | must | 25 |
| address expression / delta +16 bytes | address calculation | O32 | unspecified | O30 | unspecified | 4 | `callsite(psm-function-sha256-v1-be3ebf6f2c47b85d5f3d0e3008257c2e9de0eb3c6fa3d5307635bebfddb0bf68,op=5) && (true)` | may | 25 |
| subobject / delta +256 bytes | address calculation | O16 | unspecified | O10 | unspecified | 3 | `callsite(psm-function-sha256-v1-56ae0ccd0cb2642dd671582b45f0573c5a5ef2fe9fbc23fab0105c6409dd35b6,op=5) && (true)` | may | 0 |
| subobject / delta +260 bytes | address calculation | O16 | unspecified | O11 | unspecified | 3 | `callsite(psm-function-sha256-v1-56ae0ccd0cb2642dd671582b45f0573c5a5ef2fe9fbc23fab0105c6409dd35b6,op=5) && (true)` | may | 1 |
| subobject / delta +260 bytes | address calculation | O9 | unspecified | O13 | unspecified | 0 | `true` | must | 5 |
| subobject / delta +4 bytes | address calculation | O32 | unspecified | O29 | unspecified | 1 | `true` | must | 23 |
| subobject / delta +4 bytes | address calculation | O32 | unspecified | O29 | unspecified | 4 | `callsite(psm-function-sha256-v1-be3ebf6f2c47b85d5f3d0e3008257c2e9de0eb3c6fa3d5307635bebfddb0bf68,op=5) && (true)` | may | 23 |
| subobject / delta +16 bytes | address calculation | O32 | unspecified | O30 | unspecified | 1 | `true` | must | 25 |
| subobject / delta +16 bytes | address calculation | O32 | unspecified | O30 | unspecified | 4 | `callsite(psm-function-sha256-v1-be3ebf6f2c47b85d5f3d0e3008257c2e9de0eb3c6fa3d5307635bebfddb0bf68,op=5) && (true)` | may | 25 |
| exact bits | memory load | O35 | [0,8) | O14 | [0,8) | 3 | `(target(fragmented_memory_relay@ram:8558592) && target(fragmented_memory_writer@ram:8560640))` | may | 6 |
| exact bits | memory load | O46 | [0,16) | O14 | [8,24) | 3 | `(target(fragmented_memory_relay@ram:8558592) && target(fragmented_memory_writer@ram:8560640))` | may | 6 |

## Independent machine oracle

### MUST

- The raw memory resolver closes the caller-entry remainder and returns one complete MUST path.
- Class Recovery retains three source rows: caller byte 3, relay byte 0, and leaf bytes 1-2.
- The reconstructed little-endian value is `0x11aabb88`; the exact two-hop route remains bound.

### MAY

- Caller STORE source bits [24,32) map to memory bits [24,32).
- Relay STORE source bits [0,8) map to memory bits [0,8).
- Leaf STORE source bits [0,16) map to memory bits [8,24).

### MUST NOT

- The caller-entry remainder is an independent Unknown after all four bytes are covered.
- The three STORE fragments are reported as mutually exclusive path alternatives.
- Any source is rewritten as an exact whole-value COPY.

## Unresolved frontiers

- **opaque_address_root** at `fragmented_memory_reader/O7` / G0 / context C0: The field is anchored at a computed pointer view; its relationship to an earlier object remains unresolved.
