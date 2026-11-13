# InterproceduralVolatileAndAtomicMemoryBarriers

Each caller seeds Record::payload, calls a direct writer whose STORE is annotated volatile or atomic, and reads the same field after return. The current-memory route must retain the matching incomplete reason and must not promote the callee's written constant to a stable exact value.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `interprocedural-volatile-atomic-memory-v1` |
| Global DFG target epoch | 6 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 4 / 22 / 36 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 6 / 6 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 2 |
| Relations / fields / type uses / frontiers | 60 / 8 / 60 / 2 |
| Source instructions / exact encodings / observed bytes | 8 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `volatile_memory_reader` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `atomic_memory_reader` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `volatile_memory_writer` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `atomic_memory_writer` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `volatile_memory_reader` at `ram:0x82d000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | test.msvc_x64.rdi_preserved.v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x38:8; volatile: register:0x0:8, register:0x8:8, register:0x10:8, register:0x40:8, register:0x48:8; register writes: none |
| `atomic_memory_reader` at `ram:0x82e000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | test.msvc_x64.rdi_preserved.v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x38:8; volatile: register:0x0:8, register:0x8:8, register:0x10:8, register:0x40:8, register:0x48:8; register writes: none |
| `volatile_memory_writer` at `ram:0x82d800` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `atomic_memory_writer` at `ram:0x82e800` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function volatile_memory_reader

Entry: `ram:0x82d000`; graph revision: 2; operations: 8; values: 12.

### Independent source-model oracle

```c
unsigned int read_after_volatile_write(Record *p) {
    p->payload = 0x5e4d3c2b;
    write_volatile(p);
    return p->payload;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x82d000 | 0 | COPY | register:0x8:8 | register:0x38:8 |
| ram:0x82d000 | 1 | INT_ADD | unique:0x82d120:8 | register:0x38:8, const:0x10:8 |
| ram:0x82d000 | 2 | STORE | - | const:0x1:8, unique:0x82d120:8, const:0x5e4d3c2b:4 |
| ram:0x82d001 | 0 | CALL | - | const:0x82d800:8 |
| ram:0x82d002 | 0 | INT_ADD | unique:0x82d100:8 | register:0x38:8, const:0x10:8 |
| ram:0x82d002 | 1 | LOAD | unique:0x82d108:4 | const:0x1:8, unique:0x82d100:8 |
| ram:0x82d002 | 2 | COPY | register:0x0:4 | unique:0x82d108:4 |
| ram:0x82d002 | 3 | RETURN | - | const:0x0:8 |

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
| 1 | 3 | 4 bytes | write | 16 | no |
| 2 | 6 | 4 bytes | read | 16 | yes |

## Function volatile_memory_writer

Entry: `ram:0x82d800`; graph revision: 1; operations: 3; values: 6.

### Independent source-model oracle

```c
void write_volatile(Record *p) {
    p->payload = 0xa1b2c3d4; // volatile STORE
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x82d800 | 0 | INT_ADD | unique:0x82d900:8 | register:0x8:8, const:0x10:8 |
| ram:0x82d800 | 1 | STORE | - | const:0x1:8, unique:0x82d900:8, const:0xa1b2c3d4:4 |
| ram:0x82d800 | 2 | RETURN | - | const:0x0:8 |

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

## Function atomic_memory_reader

Entry: `ram:0x82e000`; graph revision: 4; operations: 8; values: 12.

### Independent source-model oracle

```c
unsigned int read_after_atomic_write(Record *p) {
    p->payload = 0x2b3c4d5e;
    write_atomic(p);
    return p->payload;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x82e000 | 0 | COPY | register:0x8:8 | register:0x38:8 |
| ram:0x82e000 | 1 | INT_ADD | unique:0x82e120:8 | register:0x38:8, const:0x10:8 |
| ram:0x82e000 | 2 | STORE | - | const:0x1:8, unique:0x82e120:8, const:0x2b3c4d5e:4 |
| ram:0x82e001 | 0 | CALL | - | const:0x82e800:8 |
| ram:0x82e002 | 0 | INT_ADD | unique:0x82e100:8 | register:0x38:8, const:0x10:8 |
| ram:0x82e002 | 1 | LOAD | unique:0x82e108:4 | const:0x1:8, unique:0x82e100:8 |
| ram:0x82e002 | 2 | COPY | register:0x0:4 | unique:0x82e108:4 |
| ram:0x82e002 | 3 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  B_F2_2["block 2"]
  ENTRY_F2 -->|entry e1| B_F2_1
  B_F2_1 -->|e2 / unconditional| B_F2_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 4 bytes | write | 16 | no |
| 2 | 6 | 4 bytes | read | 16 | yes |

## Function atomic_memory_writer

Entry: `ram:0x82e800`; graph revision: 3; operations: 3; values: 6.

### Independent source-model oracle

```c
void write_atomic(Record *p) {
    p->payload = 0xd4c3b2a1; // atomic STORE
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x82e800 | 0 | INT_ADD | unique:0x82e900:8 | register:0x8:8, const:0x10:8 |
| ram:0x82e800 | 1 | STORE | - | const:0x1:8, unique:0x82e900:8, const:0xd4c3b2a1:4 |
| ram:0x82e800 | 2 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F3([function entry])
  B_F3_1["block 1"]
  ENTRY_F3 -->|entry e1| B_F3_1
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
| 0 | O9 (F0/V2), O14 (F0/V7) |
| 1 | O12 (F0/V5), O13 (F0/V6) |
| 2 | O29 (F1/V2), O34 (F1/V7) |
| 3 | O32 (F1/V5), O33 (F1/V6) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O9, O14 | `copy.same-width.bits.v1` |
| 1 | O12, O13 | `copy.same-width.bits.v1` |
| 2 | O29, O34 | `copy.same-width.bits.v1` |
| 3 | O32, O33 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G0 | 16 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #4 / original machine field #4 / source guard context C2 `true` via call O4 / actual O2 / delta 0 |
| G1 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 16 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G2 | 16 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #5 / original machine field #5 / source guard context C3 `true` via call O4 / actual O2 / delta 0 |
| G3 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G4 | 16 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G5 | 16 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G2, G4, G5 | 1 | yes | +0x10/4B / W | F0, F2, F4, F5, F6, F7 |
| S1 | G1, G3 | 1 | yes | +0x10/4B / R | F1, F3 |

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
| G12 | unknown origin | - | - | unknown |
| G13 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O14 (volatile_memory_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (volatile_memory_reader / op3)` |
| `O14 (volatile_memory_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (volatile_memory_reader / op3)` |
| `O10 (volatile_memory_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (volatile_memory_reader / op3)` |
| `O10 (volatile_memory_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (volatile_memory_reader / op3)` |
| `O8 (volatile_memory_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O5 (volatile_memory_reader / op6)` |
| `O8 (volatile_memory_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O5 (volatile_memory_reader / op6)` |
| `O11 (volatile_memory_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O5 (volatile_memory_reader / op6)` |
| `O11 (volatile_memory_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O5 (volatile_memory_reader / op6)` |
| `O34 (atomic_memory_reader / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O22 (atomic_memory_reader / op3)` |
| `O34 (atomic_memory_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O22 (atomic_memory_reader / op3)` |
| `O30 (atomic_memory_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O22 (atomic_memory_reader / op3)` |
| `O30 (atomic_memory_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O22 (atomic_memory_reader / op3)` |
| `O28 (atomic_memory_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O25 (atomic_memory_reader / op6)` |
| `O28 (atomic_memory_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O25 (atomic_memory_reader / op6)` |
| `O31 (atomic_memory_reader / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O25 (atomic_memory_reader / op6)` |
| `O31 (atomic_memory_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O25 (atomic_memory_reader / op6)` |
| `O44 (volatile_memory_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O41 (volatile_memory_writer / op2)` |
| `O44 (volatile_memory_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O41 (volatile_memory_writer / op2)` |
| `O43 (volatile_memory_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `true` | `O41 (volatile_memory_writer / op2)` |
| `O43 (volatile_memory_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `true` | `O41 (volatile_memory_writer / op2)` |
| `O53 (atomic_memory_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O50 (atomic_memory_writer / op2)` |
| `O53 (atomic_memory_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O50 (atomic_memory_writer / op2)` |
| `O52 (atomic_memory_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O50 (atomic_memory_writer / op2)` |
| `O52 (atomic_memory_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O50 (atomic_memory_writer / op2)` |
| `O10 (volatile_memory_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O2 (volatile_memory_reader / op3)` |
| `O11 (volatile_memory_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O5 (volatile_memory_reader / op6)` |
| `O18 (volatile_memory_reader / V11)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O3 (volatile_memory_reader / op4)` |
| `O30 (atomic_memory_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O22 (atomic_memory_reader / op3)` |
| `O31 (atomic_memory_reader / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O25 (atomic_memory_reader / op6)` |
| `O38 (atomic_memory_reader / V11)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O23 (atomic_memory_reader / op4)` |
| `O43 (volatile_memory_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O41 (volatile_memory_writer / op2)` |
| `O52 (atomic_memory_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C3 / `true` | `O50 (atomic_memory_writer / op2)` |
| `O9 (volatile_memory_reader / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O0 (volatile_memory_reader / op1)` |
| `O29 (atomic_memory_reader / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O20 (atomic_memory_reader / op1)` |
| `O9 (volatile_memory_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-1a1982f17cec187d20908ac9c21ceac9abaed9b4bf68b59119224a2d0b5ad2f2,op=4) && (true)` | `O3 (volatile_memory_reader / op4)` |
| `O29 (atomic_memory_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-1e60f37df536bb621e538753ec756358cc3d373deb36fae11d3c715068ddd134,op=4) && (true)` | `O23 (atomic_memory_reader / op4)` |
| `O14 (volatile_memory_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O2 (volatile_memory_reader / op3)` |
| `O8 (volatile_memory_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O5 (volatile_memory_reader / op6)` |
| `O34 (atomic_memory_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O22 (atomic_memory_reader / op3)` |
| `O28 (atomic_memory_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O25 (atomic_memory_reader / op6)` |
| `O44 (volatile_memory_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `true` | `O41 (volatile_memory_writer / op2)` |
| `O53 (atomic_memory_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C3 / `true` | `O50 (atomic_memory_writer / op2)` |
| `O44 (volatile_memory_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-1a1982f17cec187d20908ac9c21ceac9abaed9b4bf68b59119224a2d0b5ad2f2,op=4) && (true)` | `O3 (volatile_memory_reader / op4)` |
| `O53 (atomic_memory_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-1e60f37df536bb621e538753ec756358cc3d373deb36fae11d3c715068ddd134,op=4) && (true)` | `O23 (atomic_memory_reader / op4)` |
| `O14 (volatile_memory_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-1a1982f17cec187d20908ac9c21ceac9abaed9b4bf68b59119224a2d0b5ad2f2,op=4) && (true)` | `O0 (volatile_memory_reader / op1)` |
| `O34 (atomic_memory_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-1e60f37df536bb621e538753ec756358cc3d373deb36fae11d3c715068ddd134,op=4) && (true)` | `O20 (atomic_memory_reader / op1)` |
| `O9 (volatile_memory_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C4 / `callsite(psm-function-sha256-v1-1a1982f17cec187d20908ac9c21ceac9abaed9b4bf68b59119224a2d0b5ad2f2,op=4) && (true)` | `O3 (volatile_memory_reader / op4)` |
| `O29 (atomic_memory_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C5 / `callsite(psm-function-sha256-v1-1e60f37df536bb621e538753ec756358cc3d373deb36fae11d3c715068ddd134,op=4) && (true)` | `O23 (atomic_memory_reader / op4)` |
| `O43 (volatile_memory_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `true` | `O41 (volatile_memory_writer / op2)` |
| `O52 (atomic_memory_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `true` | `O50 (atomic_memory_writer / op2)` |
| `O14 (volatile_memory_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C4 / `callsite(psm-function-sha256-v1-1a1982f17cec187d20908ac9c21ceac9abaed9b4bf68b59119224a2d0b5ad2f2,op=4) && (true)` | `O0 (volatile_memory_reader / op1)` |
| `O34 (atomic_memory_reader / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C5 / `callsite(psm-function-sha256-v1-1e60f37df536bb621e538753ec756358cc3d373deb36fae11d3c715068ddd134,op=4) && (true)` | `O20 (atomic_memory_reader / op1)` |
| `O10 (volatile_memory_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-1a1982f17cec187d20908ac9c21ceac9abaed9b4bf68b59119224a2d0b5ad2f2,op=4) && (true)` | `O1 (volatile_memory_reader / op2)` |
| `O30 (atomic_memory_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-1e60f37df536bb621e538753ec756358cc3d373deb36fae11d3c715068ddd134,op=4) && (true)` | `O21 (atomic_memory_reader / op2)` |
| `O43 (volatile_memory_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C4 / `callsite(psm-function-sha256-v1-1a1982f17cec187d20908ac9c21ceac9abaed9b4bf68b59119224a2d0b5ad2f2,op=4) && (true)` | `O40 (volatile_memory_writer / op1)` |
| `O44 (volatile_memory_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C4 / `callsite(psm-function-sha256-v1-1a1982f17cec187d20908ac9c21ceac9abaed9b4bf68b59119224a2d0b5ad2f2,op=4) && (true)` | `O40 (volatile_memory_writer / op1)` |
| `O52 (atomic_memory_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C5 / `callsite(psm-function-sha256-v1-1e60f37df536bb621e538753ec756358cc3d373deb36fae11d3c715068ddd134,op=4) && (true)` | `O49 (atomic_memory_writer / op1)` |
| `O53 (atomic_memory_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C5 / `callsite(psm-function-sha256-v1-1e60f37df536bb621e538753ec756358cc3d373deb36fae11d3c715068ddd134,op=4) && (true)` | `O49 (atomic_memory_writer / op1)` |
| `O44 (volatile_memory_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C4 / `callsite(psm-function-sha256-v1-1a1982f17cec187d20908ac9c21ceac9abaed9b4bf68b59119224a2d0b5ad2f2,op=4) && (true)` | `O40 (volatile_memory_writer / op1)` |
| `O53 (atomic_memory_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C5 / `callsite(psm-function-sha256-v1-1e60f37df536bb621e538753ec756358cc3d373deb36fae11d3c715068ddd134,op=4) && (true)` | `O49 (atomic_memory_writer / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #4 / local observation / volatile_memory_writer / G4 +0x10 / 4 bytes / operation volatile_memory_writer O2 / constant address / original guard C2 `true` | field #6 / volatile_memory_reader / G0 +0x10 / 4 bytes (delta +0x0, may; constant address; context C12: true) | volatile_memory_reader O2 -> volatile_memory_writer O2 | C4 / volatile_memory_reader / `callsite(psm-function-sha256-v1-1a1982f17cec187d20908ac9c21ceac9abaed9b4bf68b59119224a2d0b5ad2f2,op=4) && (true)` |
| field #5 / local observation / atomic_memory_writer / G5 +0x10 / 4 bytes / operation atomic_memory_writer O2 / constant address / original guard C3 `true` | field #7 / atomic_memory_reader / G2 +0x10 / 4 bytes (delta +0x0, may; constant address; context C13: true) | atomic_memory_reader O2 -> atomic_memory_writer O2 | C5 / atomic_memory_reader / `callsite(psm-function-sha256-v1-1e60f37df536bb621e538753ec756358cc3d373deb36fae11d3c715068ddd134,op=4) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C4 | 0 | yes | F0 | O44 | - | - | No typed atoms | - | - | - | - |
| C5 | 0 | yes | F1 | O53 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C12 | C2 | volatile_memory_writer / F2 | `true` |
| C12 | C4 | volatile_memory_reader / F0 | `callsite(psm-function-sha256-v1-1a1982f17cec187d20908ac9c21ceac9abaed9b4bf68b59119224a2d0b5ad2f2,op=4) && (true)` |
| C13 | C3 | atomic_memory_writer / F3 | `true` |
| C13 | C5 | atomic_memory_reader / F1 | `callsite(psm-function-sha256-v1-1e60f37df536bb621e538753ec756358cc3d373deb36fae11d3c715068ddd134,op=4) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O8["F0 / V1"]
  O9["F0 / V2"]
  O10["F0 / V3"]
  O11["F0 / V4"]
  O12["F0 / V5"]
  O13["F0 / V6"]
  O14["F0 / V7"]
  O15["F0 / V8"]
  O16["F0 / V9"]
  O28["F1 / V1"]
  O29["F1 / V2"]
  O30["F1 / V3"]
  O31["F1 / V4"]
  O32["F1 / V5"]
  O33["F1 / V6"]
  O34["F1 / V7"]
  O35["F1 / V8"]
  O36["F1 / V9"]
  O43["F2 / V1"]
  O44["F2 / V2"]
  O45["F2 / V3"]
  O52["F3 / V1"]
  O53["F3 / V2"]
  O54["F3 / V3"]
  O14 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O10
  O8 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O11
  O34 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O22| O30
  O28 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O25| O31
  O44 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O41| O43
  O53 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O50| O52
  O14 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O9
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O10
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O10
  O8 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O11
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O11
  O16 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O5| O12
  O11 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O5| O12
  O12 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O6| O13
  O34 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O20| O29
  O34 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O30
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O21| O30
  O28 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O24| O31
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O24| O31
  O36 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O25| O32
  O31 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O25| O32
  O32 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O26| O33
  O44 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O40| O43
  O45 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O40| O43
  O53 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O49| O52
  O54 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O49| O52
  O9 -.->|call argument / call argument transfer / 0..64 to 0..64 / c4 / boundary O3| O44
  O9 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c4 / boundary O3| O44
  O29 -.->|call argument / call argument transfer / 0..64 to 0..64 / c5 / boundary O23| O53
  O29 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c5 / boundary O23| O53
  O14 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O0| O9
  O34 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O20| O29
  O9 -.->|same object / call argument transfer / 0..64 to 0..64 / c4 / boundary O3| O44
  O29 -.->|same object / call argument transfer / 0..64 to 0..64 / c5 / boundary O23| O53
  O14 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O10
  O8 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O11
  O34 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O22| O30
  O28 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O25| O31
  O44 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O41| O43
  O53 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O50| O52
  O14 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O10
  O14 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O1| O10
  O8 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O11
  O34 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O21| O30
  O34 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O21| O30
  O28 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O24| O31
  O44 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O40| O43
  O44 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O40| O43
  O53 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O49| O52
  O53 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O49| O52
  O14 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O10
  O14 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O1| O10
  O8 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O11
  O34 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O21| O30
  O34 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O21| O30
  O28 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O24| O31
  O44 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O40| O43
  O44 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O40| O43
  O53 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O49| O52
  O53 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O49| O52
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O14 | unspecified | O10 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +16 bytes | address calculation | O8 | unspecified | O11 | unspecified | 0 | `true` | must | 5 |
| address expression / delta +16 bytes | address calculation | O34 | unspecified | O30 | unspecified | 1 | `true` | must | 22 |
| address expression / delta +16 bytes | address calculation | O28 | unspecified | O31 | unspecified | 1 | `true` | must | 25 |
| address expression / delta +16 bytes | address calculation | O44 | unspecified | O43 | unspecified | 2 | `true` | must | 41 |
| address expression / delta +16 bytes | address calculation | O53 | unspecified | O52 | unspecified | 3 | `true` | must | 50 |
| exact bits | exact identity | O14 | [0,64) | O9 | [0,64) | - | `true` | must | 0 |
| computed dependency | address calculation | O14 | unspecified | O10 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O15 | unspecified | O10 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O8 | unspecified | O11 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O15 | unspecified | O11 | unspecified | - | `true` | may | 4 |
| computed dependency | memory load | O16 | unspecified | O12 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O11 | unspecified | O12 | unspecified | - | `true` | may | 5 |
| exact bits | exact identity | O12 | [0,32) | O13 | [0,32) | - | `true` | must | 6 |
| exact bits | exact identity | O34 | [0,64) | O29 | [0,64) | - | `true` | must | 20 |
| computed dependency | address calculation | O34 | unspecified | O30 | unspecified | - | `true` | may | 21 |
| computed dependency | address calculation | O35 | unspecified | O30 | unspecified | - | `true` | may | 21 |
| computed dependency | address calculation | O28 | unspecified | O31 | unspecified | - | `true` | may | 24 |
| computed dependency | address calculation | O35 | unspecified | O31 | unspecified | - | `true` | may | 24 |
| computed dependency | memory load | O36 | unspecified | O32 | unspecified | - | `true` | may | 25 |
| computed dependency | memory load | O31 | unspecified | O32 | unspecified | - | `true` | may | 25 |
| exact bits | exact identity | O32 | [0,32) | O33 | [0,32) | - | `true` | must | 26 |
| computed dependency | address calculation | O44 | unspecified | O43 | unspecified | - | `true` | may | 40 |
| computed dependency | address calculation | O45 | unspecified | O43 | unspecified | - | `true` | may | 40 |
| computed dependency | address calculation | O53 | unspecified | O52 | unspecified | - | `true` | may | 49 |
| computed dependency | address calculation | O54 | unspecified | O52 | unspecified | - | `true` | may | 49 |
| call argument | call argument transfer | O9 | [0,64) | O44 | [0,64) | 4 | `true` | may | 3 |
| exact bits | call argument transfer | O9 | [0,64) | O44 | [0,64) | 4 | `true` | may | 3 |
| call argument | call argument transfer | O29 | [0,64) | O53 | [0,64) | 5 | `true` | may | 23 |
| exact bits | call argument transfer | O29 | [0,64) | O53 | [0,64) | 5 | `true` | may | 23 |
| same object | exact identity | O14 | [0,64) | O9 | [0,64) | - | `true` | must | 0 |
| same object | exact identity | O34 | [0,64) | O29 | [0,64) | - | `true` | must | 20 |
| same object | call argument transfer | O9 | [0,64) | O44 | [0,64) | 4 | `true` | may | 3 |
| same object | call argument transfer | O29 | [0,64) | O53 | [0,64) | 5 | `true` | may | 23 |
| subobject / delta +16 bytes | address calculation | O14 | unspecified | O10 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +16 bytes | address calculation | O8 | unspecified | O11 | unspecified | 0 | `true` | must | 5 |
| subobject / delta +16 bytes | address calculation | O34 | unspecified | O30 | unspecified | 1 | `true` | must | 22 |
| subobject / delta +16 bytes | address calculation | O28 | unspecified | O31 | unspecified | 1 | `true` | must | 25 |
| subobject / delta +16 bytes | address calculation | O44 | unspecified | O43 | unspecified | 2 | `true` | must | 41 |
| subobject / delta +16 bytes | address calculation | O53 | unspecified | O52 | unspecified | 3 | `true` | must | 50 |
| address expression / delta +16 bytes | address calculation | O14 | unspecified | O10 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O14 | unspecified | O10 | unspecified | 4 | `callsite(psm-function-sha256-v1-1a1982f17cec187d20908ac9c21ceac9abaed9b4bf68b59119224a2d0b5ad2f2,op=4) && (true)` | may | 1 |
| address expression / delta +16 bytes | address calculation | O8 | unspecified | O11 | unspecified | 0 | `true` | must | 4 |
| address expression / delta +16 bytes | address calculation | O34 | unspecified | O30 | unspecified | 1 | `true` | must | 21 |
| address expression / delta +16 bytes | address calculation | O34 | unspecified | O30 | unspecified | 5 | `callsite(psm-function-sha256-v1-1e60f37df536bb621e538753ec756358cc3d373deb36fae11d3c715068ddd134,op=4) && (true)` | may | 21 |
| address expression / delta +16 bytes | address calculation | O28 | unspecified | O31 | unspecified | 1 | `true` | must | 24 |
| address expression / delta +16 bytes | address calculation | O44 | unspecified | O43 | unspecified | 2 | `true` | must | 40 |
| address expression / delta +16 bytes | address calculation | O44 | unspecified | O43 | unspecified | 4 | `callsite(psm-function-sha256-v1-1a1982f17cec187d20908ac9c21ceac9abaed9b4bf68b59119224a2d0b5ad2f2,op=4) && (true)` | may | 40 |
| address expression / delta +16 bytes | address calculation | O53 | unspecified | O52 | unspecified | 3 | `true` | must | 49 |
| address expression / delta +16 bytes | address calculation | O53 | unspecified | O52 | unspecified | 5 | `callsite(psm-function-sha256-v1-1e60f37df536bb621e538753ec756358cc3d373deb36fae11d3c715068ddd134,op=4) && (true)` | may | 49 |
| subobject / delta +16 bytes | address calculation | O14 | unspecified | O10 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +16 bytes | address calculation | O14 | unspecified | O10 | unspecified | 4 | `callsite(psm-function-sha256-v1-1a1982f17cec187d20908ac9c21ceac9abaed9b4bf68b59119224a2d0b5ad2f2,op=4) && (true)` | may | 1 |
| subobject / delta +16 bytes | address calculation | O8 | unspecified | O11 | unspecified | 0 | `true` | must | 4 |
| subobject / delta +16 bytes | address calculation | O34 | unspecified | O30 | unspecified | 1 | `true` | must | 21 |
| subobject / delta +16 bytes | address calculation | O34 | unspecified | O30 | unspecified | 5 | `callsite(psm-function-sha256-v1-1e60f37df536bb621e538753ec756358cc3d373deb36fae11d3c715068ddd134,op=4) && (true)` | may | 21 |
| subobject / delta +16 bytes | address calculation | O28 | unspecified | O31 | unspecified | 1 | `true` | must | 24 |
| subobject / delta +16 bytes | address calculation | O44 | unspecified | O43 | unspecified | 2 | `true` | must | 40 |
| subobject / delta +16 bytes | address calculation | O44 | unspecified | O43 | unspecified | 4 | `callsite(psm-function-sha256-v1-1a1982f17cec187d20908ac9c21ceac9abaed9b4bf68b59119224a2d0b5ad2f2,op=4) && (true)` | may | 40 |
| subobject / delta +16 bytes | address calculation | O53 | unspecified | O52 | unspecified | 3 | `true` | must | 49 |
| subobject / delta +16 bytes | address calculation | O53 | unspecified | O52 | unspecified | 5 | `callsite(psm-function-sha256-v1-1e60f37df536bb621e538753ec756358cc3d373deb36fae11d3c715068ddd134,op=4) && (true)` | may | 49 |

## Independent machine oracle

### MUST

- Both direct writer targets and receiver-relative +0x10 dword accesses are machine-backed.
- The volatile and atomic STORE annotations remain distinct in their callee graphs and paired reports.

### MAY

- The caller LOAD retains an explicit semantic frontier with its specific volatility or concurrency reason.

### MUST NOT

- Either annotated callee STORE is reported as a must-current exact value after returning to the caller.
- Volatile and atomic uncertainty collapse into one generic or missing reason.

## Unresolved frontiers

- **volatile_memory_access** at `volatile_memory_reader/O6` / G1 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **atomic_memory_access** at `atomic_memory_reader/O6` / G3 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
