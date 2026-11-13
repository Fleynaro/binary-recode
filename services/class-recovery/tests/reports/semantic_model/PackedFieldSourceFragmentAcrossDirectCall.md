# PackedFieldSourceFragmentAcrossDirectCall

The callee writes a qword at object+0x10. The caller reads the upper dword at object+0x14, then extracts bits [3,8). The memory fact must map source bits [32,64) to the dword container [0,32), while the selected field remains only [3,8) of that container.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `packed-interprocedural-fragment-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 2 / 12 / 22 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 4 |
| Current memory-state facts | 2 |
| Call input / return queries | 1 / 1 |
| Relations / fields / type uses / frontiers | 31 / 4 / 31 / 0 |
| Source instructions / exact encodings / observed bytes | 4 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `packed_interprocedural_memory_reader` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `packed_interprocedural_memory_writer` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `packed_interprocedural_memory_reader` at `ram:0x826000` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | test.msvc_x64.rdi_preserved.v1; established: yes; return address: 8 B; stack pointer: register:0x20:8; preserved: register:0x38:8; volatile: register:0x0:8, register:0x8:8, register:0x10:8, register:0x40:8, register:0x48:8; register writes: none |
| `packed_interprocedural_memory_writer` at `ram:0x826800` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function packed_interprocedural_memory_reader

Entry: `ram:0x826000`; graph revision: 2; operations: 9; values: 16.

### Independent source-model oracle

```c
unsigned int read_flag(Record *p) {
    write_wide_word(p);
    unsigned int upper = *(unsigned int *)((unsigned char *)p + 0x14);
    return (upper >> 3) & 0x1f;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x826000 | 0 | COPY | register:0x8:8 | register:0x38:8 |
| ram:0x826001 | 0 | CALL | - | const:0x826800:8 |
| ram:0x826002 | 0 | INT_ADD | unique:0x826100:8 | register:0x38:8, const:0x14:8 |
| ram:0x826002 | 1 | LOAD | unique:0x826108:4 | const:0x1:8, unique:0x826100:8 |
| ram:0x826002 | 2 | INT_RIGHT | unique:0x826110:4 | unique:0x826108:4, const:0x3:4 |
| ram:0x826002 | 3 | INT_AND | unique:0x826118:4 | unique:0x826110:4, const:0x1f:4 |
| ram:0x826002 | 4 | INT_ADD | unique:0x826120:4 | unique:0x826118:4, const:0x1:4 |
| ram:0x826002 | 5 | COPY | register:0x0:4 | unique:0x826120:4 |
| ram:0x826002 | 6 | RETURN | - | const:0x0:8 |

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
| 1 | 4 | 4 bytes | read | 20 | yes |

## Function packed_interprocedural_memory_writer

Entry: `ram:0x826800`; graph revision: 1; operations: 3; values: 6.

### Independent source-model oracle

```c
void write_wide_word(Record *p) {
    *(unsigned long long *)((unsigned char *)p + 0x10) = 0x1122334455667788;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x826800 | 0 | INT_ADD | unique:0x826900:8 | register:0x8:8, const:0x10:8 |
| ram:0x826800 | 1 | STORE | - | const:0x1:8, unique:0x826900:8, const:0x1122334455667788:8 |
| ram:0x826800 | 2 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 8 bytes | write | 16 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O10 (F0/V2), O17 (F0/V9) |
| 1 | O15 (F0/V7), O16 (F0/V8) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O10, O17 | `copy.same-width.bits.v1` |
| 1 | O14, O15, O16 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 20 | 4 bytes | whole access |  | read | integer (32 bits, must)<br/>integer (subject bits [3,32), 32 bits, must)<br/>integer (subject bits [3,8), 32 bits, must) | `true` | must | machine observation |
| G0 | 20 | 4 bytes | value[0,5) -> memory[3,8) |  | read | integer (5 logical bits, 32-bit carrier, must)<br/>integer (subject bits [0,5), 5 logical bits, 32-bit carrier, must) | `true` | must | machine observation |
| G1 | 16 | 8 bytes | whole access |  | write | integer (subject bits [32,64), 32 bits, may, C2: callsite(psm-function-sha256-v1-64aa31811ac5d257591e275b05a01ae8cb7aa8987092cf6352dd945f3122b9d9,op=2) && (true))<br/>integer (subject bits [35,40), 32 bits, may, C2: callsite(psm-function-sha256-v1-64aa31811ac5d257591e275b05a01ae8cb7aa8987092cf6352dd945f3122b9d9,op=2) && (true))<br/>integer (subject bits [35,64), 32 bits, may, C2: callsite(psm-function-sha256-v1-64aa31811ac5d257591e275b05a01ae8cb7aa8987092cf6352dd945f3122b9d9,op=2) && (true)) | `true` | must | machine observation |
| G4 | 16 | 8 bytes | whole access |  | write | integer (subject bits [32,64), 32 bits, may, C2: callsite(psm-function-sha256-v1-64aa31811ac5d257591e275b05a01ae8cb7aa8987092cf6352dd945f3122b9d9,op=2) && (true))<br/>integer (subject bits [35,40), 32 bits, may, C2: callsite(psm-function-sha256-v1-64aa31811ac5d257591e275b05a01ae8cb7aa8987092cf6352dd945f3122b9d9,op=2) && (true))<br/>integer (subject bits [35,64), 32 bits, may, C2: callsite(psm-function-sha256-v1-64aa31811ac5d257591e275b05a01ae8cb7aa8987092cf6352dd945f3122b9d9,op=2) && (true)) | `true` | may | prior row #1 / original machine field #1 / source guard context C1 `true` via call O2 / actual O2 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 2 | yes | +0x14/4B / R / integer<br>+0x14/4B map{V[0,5)->M[3,8)} / R / integer | F0, F2 |
| S1 | G1, G4 | 1 | yes | +0x10/8B / W | F1, F3 |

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
| G0 | +0x14 / 4 bytes | `O3 (packed_interprocedural_memory_reader / op4)` | must value `0x11223344` | `O26 (packed_interprocedural_memory_writer / op2)` = `O32 (packed_interprocedural_memory_writer / V5)` / contexts C1 / source bits [32,64) &rarr; memory bits [0,32) (`0x11223344`) / must / guard `target(packed_interprocedural_memory_writer@ram:8546304) && true` | C0 / `true` | yes |
| G0 | +0x14 / 4 bytes | `O3 (packed_interprocedural_memory_reader / op4)` | must value `0x11223344` | `O26 (packed_interprocedural_memory_writer / op2)` = `O32 (packed_interprocedural_memory_writer / V5)` / contexts C1 (`0x11223344`) / must / guard `target(packed_interprocedural_memory_writer@ram:8546304) && true` | C0 / `true` | yes |

## Packed current-memory bit routes

Each source row intersects selected field bits with that STORE's exact value-to-memory bit maps. The STORE operand may itself be a computed read-modify-write result; this table identifies only which bits that operand supplies to memory and does not relabel its producer as a copy. A complete alternative can contain several source rows that jointly cover one memory container.

| Object byte offset | Selected field mapping | Access | Reaching STORE | Stored value | STORE value bits to container bits | Guard | Complete |
|---:|---|---|---|---|---|---|---|
| +0x14 / 4 bytes | container [3,8)<br>value [0,5) &rarr; memory [3,8) | `O3 (packed_interprocedural_memory_reader / op4)` | `O26 (packed_interprocedural_memory_writer / op2)` | `O32 (packed_interprocedural_memory_writer / V5)` | value [32,64) &rarr; container [0,32) | `target(packed_interprocedural_memory_writer@ram:8546304) && true` | yes |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O3 (packed_interprocedural_memory_reader / op4)` | `O26 (packed_interprocedural_memory_writer / op2)` | `O1 (packed_interprocedural_memory_reader / op2)` | `true` | C6 / `callsite(psm-function-sha256-v1-64aa31811ac5d257591e275b05a01ae8cb7aa8987092cf6352dd945f3122b9d9,op=2) && (true)` | - | memory base `register:0x38:8` +0x14 &rarr; `register:0x8:8` +0x14 (same exact address)<br>R20: `O10 (packed_interprocedural_memory_reader / V2)` &rarr; `O29 (packed_interprocedural_memory_writer / V2)` / may | yes | yes |
| `O3 (packed_interprocedural_memory_reader / op4)` | `O26 (packed_interprocedural_memory_writer / op2)` | `O1 (packed_interprocedural_memory_reader / op2)` | `true` | C6 / `callsite(psm-function-sha256-v1-64aa31811ac5d257591e275b05a01ae8cb7aa8987092cf6352dd945f3122b9d9,op=2) && (true)` | - | memory base `register:0x38:8` +0x14 &rarr; `register:0x8:8` +0x14 (same exact address)<br>R20: `O10 (packed_interprocedural_memory_reader / V2)` &rarr; `O29 (packed_interprocedural_memory_writer / V2)` / may | yes | yes |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O9 (packed_interprocedural_memory_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (packed_interprocedural_memory_reader / op4)` |
| `O9 (packed_interprocedural_memory_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (packed_interprocedural_memory_reader / op4)` |
| `O11 (packed_interprocedural_memory_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (packed_interprocedural_memory_reader / op4)` |
| `O11 (packed_interprocedural_memory_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (packed_interprocedural_memory_reader / op4)` |
| `O29 (packed_interprocedural_memory_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O26 (packed_interprocedural_memory_writer / op2)` |
| `O29 (packed_interprocedural_memory_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O26 (packed_interprocedural_memory_writer / op2)` |
| `O28 (packed_interprocedural_memory_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O26 (packed_interprocedural_memory_writer / op2)` |
| `O28 (packed_interprocedural_memory_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O26 (packed_interprocedural_memory_writer / op2)` |
| `O13 (packed_interprocedural_memory_reader / V5)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O4 (packed_interprocedural_memory_reader / op5)` |
| `O12 (packed_interprocedural_memory_reader / V4)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O4 (packed_interprocedural_memory_reader / op5)` |
| `O14 (packed_interprocedural_memory_reader / V6)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O5 (packed_interprocedural_memory_reader / op6)` |
| `O13 (packed_interprocedural_memory_reader / V5)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O5 (packed_interprocedural_memory_reader / op6)` |
| `O15 (packed_interprocedural_memory_reader / V7)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O6 (packed_interprocedural_memory_reader / op7)` |
| `O14 (packed_interprocedural_memory_reader / V6)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O6 (packed_interprocedural_memory_reader / op7)` |
| `O11 (packed_interprocedural_memory_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (packed_interprocedural_memory_reader / op4)` |
| `O18 (packed_interprocedural_memory_reader / V10)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O1 (packed_interprocedural_memory_reader / op2)` |
| `O28 (packed_interprocedural_memory_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O26 (packed_interprocedural_memory_writer / op2)` |
| `O10 (packed_interprocedural_memory_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-64aa31811ac5d257591e275b05a01ae8cb7aa8987092cf6352dd945f3122b9d9,op=2) && (true)` | `O1 (packed_interprocedural_memory_reader / op2)` |
| `O9 (packed_interprocedural_memory_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (packed_interprocedural_memory_reader / op4)` |
| `O29 (packed_interprocedural_memory_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O26 (packed_interprocedural_memory_writer / op2)` |
| `O17 (packed_interprocedural_memory_reader / V9)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-64aa31811ac5d257591e275b05a01ae8cb7aa8987092cf6352dd945f3122b9d9,op=2) && (true)` | `O0 (packed_interprocedural_memory_reader / op1)` |
| `O10 (packed_interprocedural_memory_reader / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-64aa31811ac5d257591e275b05a01ae8cb7aa8987092cf6352dd945f3122b9d9,op=2) && (true)` | `O1 (packed_interprocedural_memory_reader / op2)` |
| `O17 (packed_interprocedural_memory_reader / V9)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-64aa31811ac5d257591e275b05a01ae8cb7aa8987092cf6352dd945f3122b9d9,op=2) && (true)` | `O0 (packed_interprocedural_memory_reader / op1)` |
| `O14 (packed_interprocedural_memory_reader / V6)` | integer | 32 bits | [0,5); logical view `O13 (packed_interprocedural_memory_reader / V5)` [0,5) | lower alternative | none | must | - | `O5 (packed_interprocedural_memory_reader / op6)` |
| `O12 (packed_interprocedural_memory_reader / V4)` | integer | 32 bits | [3,32); logical view `O13 (packed_interprocedural_memory_reader / V5)` [0,29) | upper requirement | none | must | - | `O4 (packed_interprocedural_memory_reader / op5)` |
| `O13 (packed_interprocedural_memory_reader / V5)` | integer | 32 bits | [0,5); logical view `O14 (packed_interprocedural_memory_reader / V6)` [0,5) | upper requirement | none | must | - | `O5 (packed_interprocedural_memory_reader / op6)` |
| `O16 (packed_interprocedural_memory_reader / V8)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O7 (packed_interprocedural_memory_reader / op8)` |
| `O12 (packed_interprocedural_memory_reader / V4)` | integer | 32 bits | [3,8); logical view `O14 (packed_interprocedural_memory_reader / V6)` [0,5) | upper requirement | none | must | - | `O4 (packed_interprocedural_memory_reader / op5)` |
| `O32 (packed_interprocedural_memory_writer / V5)` | integer | 32 bits | [35,40); logical view `O14 (packed_interprocedural_memory_reader / V6)` [0,5) | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-64aa31811ac5d257591e275b05a01ae8cb7aa8987092cf6352dd945f3122b9d9,op=2) && (true)` | `O3 (packed_interprocedural_memory_reader / op4)` |
| `O32 (packed_interprocedural_memory_writer / V5)` | integer | 32 bits | [35,64); logical view `O13 (packed_interprocedural_memory_reader / V5)` [0,29) | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-64aa31811ac5d257591e275b05a01ae8cb7aa8987092cf6352dd945f3122b9d9,op=2) && (true)` | `O3 (packed_interprocedural_memory_reader / op4)` |
| `O32 (packed_interprocedural_memory_writer / V5)` | integer | 32 bits | [32,64) | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-64aa31811ac5d257591e275b05a01ae8cb7aa8987092cf6352dd945f3122b9d9,op=2) && (true)` | `O3 (packed_interprocedural_memory_reader / op4)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #1 / local observation / packed_interprocedural_memory_writer / G1 +0x10 / 8 bytes / operation packed_interprocedural_memory_writer O2 / constant address / original guard C1 `true` | field #3 / packed_interprocedural_memory_reader / G4 +0x10 / 8 bytes (delta +0x0, may; constant address; context C5: true) | packed_interprocedural_memory_reader O2 -> packed_interprocedural_memory_writer O2 | C2 / packed_interprocedural_memory_reader / `callsite(psm-function-sha256-v1-64aa31811ac5d257591e275b05a01ae8cb7aa8987092cf6352dd945f3122b9d9,op=2) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F0 | O29 | - | - | No typed atoms | - | - | - | - |
| C6 | 0 | yes | F0 | - | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C5 | C1 | packed_interprocedural_memory_writer / F1 | `true` |
| C5 | C2 | packed_interprocedural_memory_reader / F0 | `callsite(psm-function-sha256-v1-64aa31811ac5d257591e275b05a01ae8cb7aa8987092cf6352dd945f3122b9d9,op=2) && (true)` |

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
  O19["F0 / V11"]
  O20["F0 / V12"]
  O21["F0 / V13"]
  O22["F0 / V14"]
  O23["F0 / V15"]
  O28["F1 / V1"]
  O29["F1 / V2"]
  O30["F1 / V3"]
  O32["F1 / V5"]
  O9 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O11
  O29 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O26| O28
  O12 -->|exact bits / extraction / 3..32 to 0..29 / c- / boundary O4| O13
  O13 -->|exact bits / mask / 0..5 to 0..5 / c- / boundary O5| O14
  O14 -.->|computed dependency / computed / 0..5 to 0..32 / c- / boundary O6| O15
  O15 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O7| O16
  O17 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O10
  O9 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O11
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O11
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O3| O12
  O11 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O3| O12
  O12 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O13
  O21 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O13
  O13 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O5| O14
  O22 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O5| O14
  O14 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O6| O15
  O14 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O6| O15
  O23 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O6| O15
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O28
  O30 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O25| O28
  O10 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O1| O29
  O10 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O1| O29
  O17 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O0| O10
  O10 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O1| O29
  O9 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O11
  O29 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O26| O28
  O9 -->|address expression / delta +20 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O11
  O29 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O25| O28
  O9 -->|subobject / delta +20 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O11
  O29 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O25| O28
  O32 -.->|exact bits / memory load / 32..64 to 0..32 / c2 / boundary O3| O12
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +20 bytes | address calculation | O9 | unspecified | O11 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +16 bytes | address calculation | O29 | unspecified | O28 | unspecified | 1 | `true` | must | 26 |
| exact bits | extraction | O12 | [3,32) | O13 | [0,29) | - | `true` | must | 4 |
| exact bits | mask | O13 | [0,5) | O14 | [0,5) | - | `true` | must | 5 |
| computed dependency | computed | O14 | [0,5) | O15 | [0,32) | - | `true` | must | 6 |
| exact bits | exact identity | O15 | [0,32) | O16 | [0,32) | - | `true` | must | 7 |
| exact bits | exact identity | O17 | [0,64) | O10 | [0,64) | - | `true` | must | 0 |
| computed dependency | address calculation | O9 | unspecified | O11 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O19 | unspecified | O11 | unspecified | - | `true` | may | 2 |
| computed dependency | memory load | O20 | unspecified | O12 | unspecified | - | `true` | may | 3 |
| computed dependency | memory load | O11 | unspecified | O12 | unspecified | - | `true` | may | 3 |
| computed dependency | computed | O12 | unspecified | O13 | unspecified | - | `true` | may | 4 |
| computed dependency | computed | O21 | unspecified | O13 | unspecified | - | `true` | may | 4 |
| computed dependency | mask | O13 | unspecified | O14 | unspecified | - | `true` | may | 5 |
| computed dependency | mask | O22 | unspecified | O14 | unspecified | - | `true` | may | 5 |
| computed dependency | computed | O14 | unspecified | O15 | unspecified | - | `true` | may | 6 |
| semantic quantity | computed | O14 | unspecified | O15 | unspecified | - | `true` | hypothesis | 6 |
| computed dependency | computed | O23 | unspecified | O15 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O29 | unspecified | O28 | unspecified | - | `true` | may | 25 |
| computed dependency | address calculation | O30 | unspecified | O28 | unspecified | - | `true` | may | 25 |
| call argument | call argument transfer | O10 | [0,64) | O29 | [0,64) | 2 | `true` | may | 1 |
| exact bits | call argument transfer | O10 | [0,64) | O29 | [0,64) | 2 | `true` | may | 1 |
| same object | exact identity | O17 | [0,64) | O10 | [0,64) | - | `true` | must | 0 |
| same object | call argument transfer | O10 | [0,64) | O29 | [0,64) | 2 | `true` | may | 1 |
| subobject / delta +20 bytes | address calculation | O9 | unspecified | O11 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +16 bytes | address calculation | O29 | unspecified | O28 | unspecified | 1 | `true` | must | 26 |
| address expression / delta +20 bytes | address calculation | O9 | unspecified | O11 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +16 bytes | address calculation | O29 | unspecified | O28 | unspecified | 1 | `true` | must | 25 |
| subobject / delta +20 bytes | address calculation | O9 | unspecified | O11 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +16 bytes | address calculation | O29 | unspecified | O28 | unspecified | 1 | `true` | must | 25 |
| exact bits | memory load | O32 | [32,64) | O12 | [0,32) | 2 | `target(packed_interprocedural_memory_writer@ram:8546304) && true` | may | 3 |

## Independent machine oracle

### MUST

- The dword LOAD resolves to the upper four bytes of the callee's exact qword STORE.
- The source-value bits [32,64) map to memory-container bits [0,32), while the packed field selects only [3,8).
- The direct invocation route and its exact +0x14 address binding remain complete.

### MAY

- The reader's integer use reaches source bits [32,64) as a MAY constraint because the ABI binding is MAY.

### MUST NOT

- A partial fragment is mislabeled as a full-width COPY or same-offset source mapping.
- The reader loses the exact callee STORE or the selected packed bit interval.

## Unresolved frontiers

No unresolved frontiers were returned.
