# InterproceduralMemoryFragmentsComposeOneRead

The relay writes a dword, and the nested leaf overwrites its middle two bytes. The post-call dword LOAD is one path whose relay and leaf STORE fragments jointly supply all bytes; an integer add consumes the loaded value so type-use traversal must preserve the three fragment-to-dword bit views.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `interprocedural-memory-fragment-composition-v1` |
| Global DFG target epoch | 5 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 3 / 17 / 30 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 3 |
| Current memory-state facts | 1 |
| Call input / return queries | 2 / 1 |
| Relations / fields / type uses / frontiers | 51 / 6 / 47 / 1 |
| Source instructions / exact encodings / observed bytes | 7 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `fragmented_memory_writer` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `fragmented_memory_relay` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `fragmented_memory_reader` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `fragmented_memory_writer` at `ram:0x828000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `fragmented_memory_relay` at `ram:0x827800` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `fragmented_memory_reader` at `ram:0x827000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | test.msvc_x64.fragmented_memory.v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x20:8; volatile: register:0x0:8, register:0x8:8, register:0x10:8, register:0x40:8, register:0x48:8; register writes: none |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function fragmented_memory_reader

Entry: `ram:0x827000`; graph revision: 3; operations: 8; values: 14.

### Independent source-model oracle

```c
unsigned int read_after_partial_update(void) {
    Record local;
    Record *p = &local;
    relay_update(p);
    unsigned int value = *(unsigned int *)((unsigned char *)p + 4);
    return value + 1;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x827000 | 0 | INT_ADD | unique:0x827120:8 | register:0x20:8, const:0x100:8 |
| ram:0x827000 | 1 | COPY | register:0x8:8 | unique:0x827120:8 |
| ram:0x827001 | 0 | CALL | - | const:0x827800:8, register:0x8:8 |
| ram:0x827002 | 0 | INT_ADD | unique:0x827108:8 | register:0x20:8, const:0x104:8 |
| ram:0x827002 | 1 | LOAD | unique:0x827110:4 | const:0x1:8, unique:0x827108:8 |
| ram:0x827002 | 2 | INT_ADD | unique:0x827118:4 | unique:0x827110:4, const:0x1:4 |
| ram:0x827002 | 3 | COPY | register:0x0:4 | unique:0x827118:4 |
| ram:0x827002 | 4 | RETURN | - | const:0x0:8 |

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
| 1 | 5 | 4 bytes | read | 260 | yes |

## Function fragmented_memory_relay

Entry: `ram:0x827800`; graph revision: 2; operations: 6; values: 10.

### Independent source-model oracle

```c
void relay_update(Record *p) {
    *(unsigned int *)((unsigned char *)p + 4) = 0x55667788;
    write_middle_bytes((unsigned char *)p + 0x10);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x827800 | 0 | INT_ADD | unique:0x827908:8 | register:0x8:8, const:0x4:8 |
| ram:0x827800 | 1 | STORE | - | const:0x1:8, unique:0x827908:8, const:0x55667788:4 |
| ram:0x827800 | 2 | INT_ADD | unique:0x827900:8 | register:0x8:8, const:0x10:8 |
| ram:0x827800 | 3 | COPY | register:0x10:8 | unique:0x827900:8 |
| ram:0x827801 | 0 | CALL | - | const:0x828000:8, register:0x10:8 |
| ram:0x827802 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | write | 4 | no |

## Function fragmented_memory_writer

Entry: `ram:0x828000`; graph revision: 1; operations: 3; values: 6.

### Independent source-model oracle

```c
void write_middle_bytes(unsigned char *adjusted) {
    *(unsigned short *)(adjusted - 0x0b) = 0xaabb;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x828000 | 0 | INT_SUB | unique:0x828100:8 | register:0x10:8, const:0xb:8 |
| ram:0x828000 | 1 | STORE | - | const:0x1:8, unique:0x828100:8, const:0xaabb:2 |
| ram:0x828000 | 2 | RETURN | - | const:0x0:8 |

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
| 0 | O16 (F1/V2), O17 (F1/V3) |
| 1 | O34 (F2/V2), O35 (F2/V3) |
| 2 | O38 (F2/V6), O39 (F2/V7) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O16, O17 | `copy.same-width.bits.v1` |
| 1 | O34, O35 | `copy.same-width.bits.v1` |
| 2 | O37, O38, O39 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | -11 | 2 bytes | whole access |  | write | integer (subject bits [0,16), 32 bits, may, C4: callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true)) | `true` | must | machine observation |
| G1 | 4 | 4 bytes | whole access |  | write | integer (subject bits [0,8), 32 bits, may, C4: callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true))<br/>integer (subject bits [24,32), 32 bits, may, C4: callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true)) | `true` | must | machine observation |
| G1 | 5 | 2 bytes | whole access |  | write | integer (subject bits [0,16), 32 bits, may, C4: callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true)) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O5 / actual O3 / delta 16 |
| G2 | 260 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G10 | 260 | 4 bytes | whole access |  | write | integer (subject bits [0,8), 32 bits, may, C4: callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true))<br/>integer (subject bits [24,32), 32 bits, may, C4: callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true)) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O3 / actual O3 / delta 256 |
| G10 | 261 | 2 bytes | whole access |  | write | integer (subject bits [0,16), 32 bits, may, C4: callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true)) | `true` | may | prior row #3 / original machine field #0 / source guard context C0 `true` via call O3 / actual O3 / delta 256 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | -0xb/2B / W | F0 |
| S1 | G1 | 2 | yes | +0x4/4B / W<br>+0x5/2B / W | F1, F3 |
| S2 | G2 | 1 | no | +0x104/4B / R / integer | F2 |
| S3 | G10 | 2 | yes | +0x104/4B / W<br>+0x105/2B / W | F4, F5 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| G2 | +0x104 / 4 bytes | `O29 (fragmented_memory_reader / op5)` | must value `0x55aabb88` | `O10 (fragmented_memory_relay / op2)` = `O21 (fragmented_memory_relay / V7)` / contexts C1 / source bits [0,8) &rarr; memory bits [0,8), source bits [24,32) &rarr; memory bits [24,32)<br>`O1 (fragmented_memory_writer / op2)` = `O7 (fragmented_memory_writer / V5)` / contexts C0 / source bits [0,16) &rarr; memory bits [8,24) (`0x55aabb88`) / must / guard `target(fragmented_memory_relay@ram:8550400) && target(fragmented_memory_writer@ram:8552448)` | C2 / `true` | yes |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O29 (fragmented_memory_reader / op5)` | `O10 (fragmented_memory_relay / op2)<br>O1 (fragmented_memory_writer / op2)` | `O27 (fragmented_memory_reader / op3)` | `true` | C12 / `callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true)` | - | memory base `register:0x20:8` +0x104 &rarr; `register:0x8:8` +0x4 (same exact address)<br>R24: `O35 (fragmented_memory_reader / V3)` &rarr; `O18 (fragmented_memory_relay / V4)` / may | yes | yes |
| `O29 (fragmented_memory_reader / op5)` | `O10 (fragmented_memory_relay / op2)<br>O1 (fragmented_memory_writer / op2)` | `O13 (fragmented_memory_relay / op5)` | `true` | C13 / `callsite(psm-function-sha256-v1-c1372ba281f38ff630d76f3cb28fb6fbdd974e9a59f934bdc83f264b9a3db504,op=5) && (true)` | - | memory base `register:0x8:8` +0x4 &rarr; `register:0x10:8` -0xc (same exact address)<br>R21: `O17 (fragmented_memory_relay / V3)` &rarr; `O4 (fragmented_memory_writer / V2)` / may | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O4 (fragmented_memory_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (fragmented_memory_writer / op2)` |
| `O4 (fragmented_memory_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (fragmented_memory_writer / op2)` |
| `O3 (fragmented_memory_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (fragmented_memory_writer / op2)` |
| `O3 (fragmented_memory_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (fragmented_memory_writer / op2)` |
| `O18 (fragmented_memory_relay / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O10 (fragmented_memory_relay / op2)` |
| `O18 (fragmented_memory_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O10 (fragmented_memory_relay / op2)` |
| `O15 (fragmented_memory_relay / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O10 (fragmented_memory_relay / op2)` |
| `O15 (fragmented_memory_relay / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O10 (fragmented_memory_relay / op2)` |
| `O33 (fragmented_memory_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O29 (fragmented_memory_reader / op5)` |
| `O33 (fragmented_memory_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O29 (fragmented_memory_reader / op5)` |
| `O36 (fragmented_memory_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O29 (fragmented_memory_reader / op5)` |
| `O36 (fragmented_memory_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O29 (fragmented_memory_reader / op5)` |
| `O38 (fragmented_memory_reader / V6)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O30 (fragmented_memory_reader / op6)` |
| `O37 (fragmented_memory_reader / V5)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O30 (fragmented_memory_reader / op6)` |
| `O3 (fragmented_memory_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (fragmented_memory_writer / op2)` |
| `O15 (fragmented_memory_relay / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O10 (fragmented_memory_relay / op2)` |
| `O23 (fragmented_memory_relay / V9)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O13 (fragmented_memory_relay / op5)` |
| `O36 (fragmented_memory_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O29 (fragmented_memory_reader / op5)` |
| `O42 (fragmented_memory_reader / V10)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O27 (fragmented_memory_reader / op3)` |
| `O17 (fragmented_memory_relay / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-c1372ba281f38ff630d76f3cb28fb6fbdd974e9a59f934bdc83f264b9a3db504,op=5) && (true)` | `O13 (fragmented_memory_relay / op5)` |
| `O16 (fragmented_memory_relay / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-c1372ba281f38ff630d76f3cb28fb6fbdd974e9a59f934bdc83f264b9a3db504,op=5) && (true)` | `O13 (fragmented_memory_relay / op5)` |
| `O35 (fragmented_memory_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true)` | `O27 (fragmented_memory_reader / op3)` |
| `O4 (fragmented_memory_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (fragmented_memory_writer / op2)` |
| `O18 (fragmented_memory_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O10 (fragmented_memory_relay / op2)` |
| `O33 (fragmented_memory_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `true` | `O29 (fragmented_memory_reader / op5)` |
| `O16 (fragmented_memory_relay / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-c1372ba281f38ff630d76f3cb28fb6fbdd974e9a59f934bdc83f264b9a3db504,op=5) && (true)` | `O12 (fragmented_memory_relay / op4)` |
| `O17 (fragmented_memory_relay / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-c1372ba281f38ff630d76f3cb28fb6fbdd974e9a59f934bdc83f264b9a3db504,op=5) && (true)` | `O12 (fragmented_memory_relay / op4)` |
| `O34 (fragmented_memory_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true)` | `O26 (fragmented_memory_reader / op2)` |
| `O17 (fragmented_memory_relay / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-c1372ba281f38ff630d76f3cb28fb6fbdd974e9a59f934bdc83f264b9a3db504,op=5) && (true)` | `O13 (fragmented_memory_relay / op5)` |
| `O35 (fragmented_memory_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C4 / `callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true)` | `O27 (fragmented_memory_reader / op3)` |
| `O18 (fragmented_memory_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-c1372ba281f38ff630d76f3cb28fb6fbdd974e9a59f934bdc83f264b9a3db504,op=5) && (true)` | `O13 (fragmented_memory_relay / op5)` |
| `O4 (fragmented_memory_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-c1372ba281f38ff630d76f3cb28fb6fbdd974e9a59f934bdc83f264b9a3db504,op=5) && (true)` | `O13 (fragmented_memory_relay / op5)` |
| `O40 (fragmented_memory_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true)` | `O27 (fragmented_memory_reader / op3)` |
| `O16 (fragmented_memory_relay / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-c1372ba281f38ff630d76f3cb28fb6fbdd974e9a59f934bdc83f264b9a3db504,op=5) && (true)` | `O12 (fragmented_memory_relay / op4)` |
| `O34 (fragmented_memory_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C4 / `callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true)` | `O26 (fragmented_memory_reader / op2)` |
| `O3 (fragmented_memory_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O1 (fragmented_memory_writer / op2)` |
| `O18 (fragmented_memory_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C3 / `callsite(psm-function-sha256-v1-c1372ba281f38ff630d76f3cb28fb6fbdd974e9a59f934bdc83f264b9a3db504,op=5) && (true)` | `O13 (fragmented_memory_relay / op5)` |
| `O40 (fragmented_memory_reader / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C4 / `callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true)` | `O27 (fragmented_memory_reader / op3)` |
| `O39 (fragmented_memory_reader / V7)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O31 (fragmented_memory_reader / op7)` |
| `O15 (fragmented_memory_relay / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-c1372ba281f38ff630d76f3cb28fb6fbdd974e9a59f934bdc83f264b9a3db504,op=5) && (true)` | `O9 (fragmented_memory_relay / op1)` |
| `O16 (fragmented_memory_relay / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O11 (fragmented_memory_relay / op3)` |
| `O18 (fragmented_memory_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `true` | `O11 (fragmented_memory_relay / op3)` |
| `O18 (fragmented_memory_relay / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C1 / `true` | `O11 (fragmented_memory_relay / op3)` |
| `O17 (fragmented_memory_relay / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (fragmented_memory_relay / op4)` |
| `O21 (fragmented_memory_relay / V7)` | integer | 32 bits | [0,8); logical view `O37 (fragmented_memory_reader / V5)` [0,8) | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true)` | `O29 (fragmented_memory_reader / op5)` |
| `O21 (fragmented_memory_relay / V7)` | integer | 32 bits | [24,32); logical view `O37 (fragmented_memory_reader / V5)` [24,32) | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true)` | `O29 (fragmented_memory_reader / op5)` |
| `O7 (fragmented_memory_writer / V5)` | integer | 32 bits | [0,16); logical view `O37 (fragmented_memory_reader / V5)` [8,24) | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true)` | `O29 (fragmented_memory_reader / op5)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / fragmented_memory_writer / G0 -0xb / 2 bytes / operation fragmented_memory_writer O2 / constant address / original guard C0 `true` | field #3 / fragmented_memory_relay / G1 +0x5 / 2 bytes (delta +0x10, may; constant address; context C9: true) | fragmented_memory_relay O3 -> fragmented_memory_writer O2 | C3 / fragmented_memory_relay / `callsite(psm-function-sha256-v1-c1372ba281f38ff630d76f3cb28fb6fbdd974e9a59f934bdc83f264b9a3db504,op=5) && (true)` |
| field #1 / local observation / fragmented_memory_relay / G1 +0x4 / 4 bytes / operation fragmented_memory_relay O2 / constant address / original guard C1 `true` | field #4 / fragmented_memory_reader / G10 +0x104 / 4 bytes (delta +0x100, may; constant address; context C10: true) | fragmented_memory_reader O3 -> fragmented_memory_relay O4 | C4 / fragmented_memory_reader / `callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true)` |
| field #3 / immediate parent #0 / fragmented_memory_relay / G1 +0x5 / 2 bytes / operation fragmented_memory_writer O2 / constant address / original guard C0 `true` | field #5 / fragmented_memory_reader / G10 +0x105 / 2 bytes (delta +0x100, may; constant address; context C11: true) | fragmented_memory_reader O3 -> fragmented_memory_relay O4 | C4 / fragmented_memory_reader / `callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C3 | 0 | yes | F1 | O4 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F2 | O18 | - | - | No typed atoms | - | - | - | - |
| C12 | 0 | yes | F2 | - | - | - | No typed atoms | - | - | - | - |
| C13 | 0 | yes | F1 | - | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C9 | C0 | fragmented_memory_writer / F0 | `true` |
| C9 | C3 | fragmented_memory_relay / F1 | `callsite(psm-function-sha256-v1-c1372ba281f38ff630d76f3cb28fb6fbdd974e9a59f934bdc83f264b9a3db504,op=5) && (true)` |
| C10 | C1 | fragmented_memory_relay / F1 | `true` |
| C10 | C4 | fragmented_memory_reader / F2 | `callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true)` |
| C11 | C4 | fragmented_memory_reader / F2 | `callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true)` |
| C11 | C9 | function-neutral | `projected F1 AND(context#3, context#0)` |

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
  O21["F1 / V7"]
  O22["F1 / V8"]
  O33["F2 / V1"]
  O34["F2 / V2"]
  O35["F2 / V3"]
  O36["F2 / V4"]
  O37["F2 / V5"]
  O38["F2 / V6"]
  O39["F2 / V7"]
  O40["F2 / V8"]
  O41["F2 / V9"]
  O43["F2 / V11"]
  O44["F2 / V12"]
  O45["F2 / V13"]
  O4 -->|address expression / delta -11 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O18 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O15
  O33 -->|address expression / delta +260 bytes / address calculation / unspecified to unspecified / c2 / boundary O29| O36
  O4 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O15
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O15
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O16
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O16
  O16 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O12| O17
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O34
  O41 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O34
  O34 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O26| O35
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O28| O36
  O43 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O28| O36
  O44 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O29| O37
  O36 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O29| O37
  O37 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O30| O38
  O37 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O30| O38
  O45 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O30| O38
  O38 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O31| O39
  O17 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O13| O4
  O17 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O13| O4
  O18 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O13| O16
  O35 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O27| O18
  O35 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O27| O18
  O40 -.->|address expression / delta +256 bytes / address calculation / unspecified to unspecified / c4 / boundary O27| O34
  O16 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O12| O17
  O34 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O26| O35
  O17 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O13| O4
  O35 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O27| O18
  O3 -->|subobject / delta +11 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O4
  O18 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O15
  O33 -->|subobject / delta +260 bytes / address calculation / unspecified to unspecified / c2 / boundary O29| O36
  O18 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O13| O16
  O40 -.->|subobject / delta +256 bytes / address calculation / unspecified to unspecified / c4 / boundary O27| O34
  O18 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O15
  O18 -.->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c3 / boundary O9| O15
  O18 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O16
  O18 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O11| O16
  O40 -.->|address expression / delta +256 bytes / address calculation / unspecified to unspecified / c4 / boundary O25| O34
  O33 -->|address expression / delta +260 bytes / address calculation / unspecified to unspecified / c2 / boundary O28| O36
  O18 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O15
  O18 -.->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c3 / boundary O9| O15
  O18 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O16
  O18 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O11| O16
  O40 -.->|subobject / delta +256 bytes / address calculation / unspecified to unspecified / c4 / boundary O25| O34
  O33 -->|subobject / delta +260 bytes / address calculation / unspecified to unspecified / c2 / boundary O28| O36
  O21 -.->|exact bits / memory load / 0..8 to 0..8 / c4 / boundary O29| O37
  O21 -.->|exact bits / memory load / 24..32 to 24..32 / c4 / boundary O29| O37
  O7 -.->|exact bits / memory load / 0..16 to 8..24 / c4 / boundary O29| O37
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta -11 bytes | address calculation | O4 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +4 bytes | address calculation | O18 | unspecified | O15 | unspecified | 1 | `true` | must | 10 |
| address expression / delta +260 bytes | address calculation | O33 | unspecified | O36 | unspecified | 2 | `true` | must | 29 |
| computed dependency | address calculation | O4 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O18 | unspecified | O15 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O19 | unspecified | O15 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O18 | unspecified | O16 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O22 | unspecified | O16 | unspecified | - | `true` | may | 11 |
| exact bits | exact identity | O16 | [0,64) | O17 | [0,64) | - | `true` | must | 12 |
| computed dependency | address calculation | O40 | unspecified | O34 | unspecified | - | `true` | may | 25 |
| computed dependency | address calculation | O41 | unspecified | O34 | unspecified | - | `true` | may | 25 |
| exact bits | exact identity | O34 | [0,64) | O35 | [0,64) | - | `true` | must | 26 |
| computed dependency | address calculation | O33 | unspecified | O36 | unspecified | - | `true` | may | 28 |
| computed dependency | address calculation | O43 | unspecified | O36 | unspecified | - | `true` | may | 28 |
| computed dependency | memory load | O44 | unspecified | O37 | unspecified | - | `true` | may | 29 |
| computed dependency | memory load | O36 | unspecified | O37 | unspecified | - | `true` | may | 29 |
| computed dependency | computed | O37 | unspecified | O38 | unspecified | - | `true` | may | 30 |
| semantic quantity | computed | O37 | unspecified | O38 | unspecified | - | `true` | hypothesis | 30 |
| computed dependency | computed | O45 | unspecified | O38 | unspecified | - | `true` | may | 30 |
| exact bits | exact identity | O38 | [0,32) | O39 | [0,32) | - | `true` | must | 31 |
| call argument | call argument transfer | O17 | [0,64) | O4 | [0,64) | 3 | `true` | may | 13 |
| exact bits | call argument transfer | O17 | [0,64) | O4 | [0,64) | 3 | `true` | may | 13 |
| address expression / delta +16 bytes | address calculation | O18 | unspecified | O16 | unspecified | 3 | `true` | may | 13 |
| call argument | call argument transfer | O35 | [0,64) | O18 | [0,64) | 4 | `true` | may | 27 |
| exact bits | call argument transfer | O35 | [0,64) | O18 | [0,64) | 4 | `true` | may | 27 |
| address expression / delta +256 bytes | address calculation | O40 | unspecified | O34 | unspecified | 4 | `true` | may | 27 |
| same object | exact identity | O16 | [0,64) | O17 | [0,64) | - | `true` | must | 12 |
| same object | exact identity | O34 | [0,64) | O35 | [0,64) | - | `true` | must | 26 |
| same object | call argument transfer | O17 | [0,64) | O4 | [0,64) | 3 | `true` | may | 13 |
| same object | call argument transfer | O35 | [0,64) | O18 | [0,64) | 4 | `true` | may | 27 |
| subobject / delta +11 bytes | address calculation | O3 | unspecified | O4 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +4 bytes | address calculation | O18 | unspecified | O15 | unspecified | 1 | `true` | must | 10 |
| subobject / delta +260 bytes | address calculation | O33 | unspecified | O36 | unspecified | 2 | `true` | must | 29 |
| subobject / delta +16 bytes | address calculation | O18 | unspecified | O16 | unspecified | 3 | `true` | may | 13 |
| subobject / delta +256 bytes | address calculation | O40 | unspecified | O34 | unspecified | 4 | `true` | may | 27 |
| address expression / delta +4 bytes | address calculation | O18 | unspecified | O15 | unspecified | 1 | `true` | must | 9 |
| address expression / delta +4 bytes | address calculation | O18 | unspecified | O15 | unspecified | 3 | `callsite(psm-function-sha256-v1-c1372ba281f38ff630d76f3cb28fb6fbdd974e9a59f934bdc83f264b9a3db504,op=5) && (true)` | may | 9 |
| address expression / delta +16 bytes | address calculation | O18 | unspecified | O16 | unspecified | 1 | `true` | must | 11 |
| address expression / delta +16 bytes | address calculation | O18 | unspecified | O16 | unspecified | 3 | `callsite(psm-function-sha256-v1-c1372ba281f38ff630d76f3cb28fb6fbdd974e9a59f934bdc83f264b9a3db504,op=5) && (true)` | may | 11 |
| address expression / delta +256 bytes | address calculation | O40 | unspecified | O34 | unspecified | 4 | `callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true)` | may | 25 |
| address expression / delta +260 bytes | address calculation | O33 | unspecified | O36 | unspecified | 2 | `true` | must | 28 |
| subobject / delta +4 bytes | address calculation | O18 | unspecified | O15 | unspecified | 1 | `true` | must | 9 |
| subobject / delta +4 bytes | address calculation | O18 | unspecified | O15 | unspecified | 3 | `callsite(psm-function-sha256-v1-c1372ba281f38ff630d76f3cb28fb6fbdd974e9a59f934bdc83f264b9a3db504,op=5) && (true)` | may | 9 |
| subobject / delta +16 bytes | address calculation | O18 | unspecified | O16 | unspecified | 1 | `true` | must | 11 |
| subobject / delta +16 bytes | address calculation | O18 | unspecified | O16 | unspecified | 3 | `callsite(psm-function-sha256-v1-c1372ba281f38ff630d76f3cb28fb6fbdd974e9a59f934bdc83f264b9a3db504,op=5) && (true)` | may | 11 |
| subobject / delta +256 bytes | address calculation | O40 | unspecified | O34 | unspecified | 4 | `callsite(psm-function-sha256-v1-dfde8852cab2dca325c99aa5d696fda1a8cc7180cf54bac1f010ae4b5d155ced,op=3) && (true)` | may | 25 |
| subobject / delta +260 bytes | address calculation | O33 | unspecified | O36 | unspecified | 2 | `true` | must | 28 |
| exact bits | memory load | O21 | [0,8) | O37 | [0,8) | 4 | `target(fragmented_memory_relay@ram:8550400) && target(fragmented_memory_writer@ram:8552448)` | may | 29 |
| exact bits | memory load | O21 | [24,32) | O37 | [24,32) | 4 | `target(fragmented_memory_relay@ram:8550400) && target(fragmented_memory_writer@ram:8552448)` | may | 29 |
| exact bits | memory load | O7 | [0,16) | O37 | [8,24) | 4 | `target(fragmented_memory_relay@ram:8550400) && target(fragmented_memory_writer@ram:8552448)` | may | 29 |

## Independent machine oracle

### MUST

- The raw resolver returns one complete memory alternative with byte components from two STORE operations.
- Class Recovery retains one source fragment for each contributing callee: relay bytes 0 and 3, and leaf bytes 1-2.
- The 32-bit constant is reconstructed from exact little-endian bit mappings, and both call hops remain bound.
- An integer use of the loaded dword propagates backward to three exact source ranges, each labeled with its logical [0,32) LOAD view and original destination-bit interval.

### MAY

- The relay STORE contributes source bits [0,8) to memory [0,8) and [24,32) to [24,32).
- The leaf STORE contributes source bits [0,16) to memory [8,24).

### MUST NOT

- The three fragments are represented as three mutually exclusive memory alternatives.
- The computed memory value is called an exact COPY instead of retaining its bit-range composition.
- The relay or writer call route is omitted from the composed memory result.
- A partial source fragment is described as if its STORE operand itself were a full 32-bit scalar.

## Unresolved frontiers

- **opaque_address_root** at `fragmented_memory_reader/O5` / G2 / context C2: The field is anchored at a computed pointer view; its relationship to an earlier object remains unresolved.
