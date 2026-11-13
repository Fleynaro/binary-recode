# PackedBigEndianAndUnknownEndianProjection

The same two-byte packed reader is analyzed once with explicit big-endian metadata and once with unknown byte order. Reports retain physical access width and raw value flow while distinguishing justified field coordinates from withheld mappings.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `packed-endian-projection-v1` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 2 / 22 / 36 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 2 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 66 / 5 / 46 / 1 |
| Source instructions / exact encodings / observed bytes | 2 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `big_endian_packed_reader` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `unknown_endian_packed_reader` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `big_endian_packed_reader` at `ram:0x822000` | big-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `unknown_endian_packed_reader` at `ram:0x823000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function big_endian_packed_reader

Entry: `ram:0x822000`; graph revision: 1; operations: 11; values: 18.

### Independent source-model oracle

```c
struct BigEndianPacked16 { unsigned short bits; };
unsigned short read_big_endian(BigEndianPacked16 *p) {
    unsigned short raw = *(unsigned short *)((char *)p + 0x10);
    unsigned char low_value_byte = (unsigned char)raw;
    unsigned short packed = (raw >> 1) & 7;
    return (unsigned short)(low_value_byte + packed);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x822000 | 0 | INT_ADD | unique:0x822100:8 | register:0x8:8, const:0x10:8 |
| ram:0x822000 | 1 | LOAD | unique:0x822108:2 | const:0x1:8, unique:0x822100:8 |
| ram:0x822000 | 2 | SUBPIECE | unique:0x822110:1 | unique:0x822108:2, const:0x0:4 |
| ram:0x822000 | 3 | SUBPIECE | unique:0x822118:1 | unique:0x822108:2, const:0x1:4 |
| ram:0x822000 | 4 | INT_RIGHT | unique:0x822120:2 | unique:0x822108:2, const:0x1:2 |
| ram:0x822000 | 5 | INT_AND | unique:0x822128:2 | unique:0x822120:2, const:0x7:2 |
| ram:0x822000 | 6 | INT_ADD | unique:0x822130:1 | unique:0x822110:1, const:0x1:1 |
| ram:0x822000 | 7 | INT_ADD | unique:0x822138:1 | unique:0x822118:1, const:0x1:1 |
| ram:0x822000 | 8 | INT_ADD | unique:0x822140:2 | unique:0x822128:2, const:0x1:2 |
| ram:0x822000 | 9 | COPY | register:0x0:2 | unique:0x822140:2 |
| ram:0x822000 | 10 | RETURN | - | register:0x0:2 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  ENTRY_F0 -->|entry e1| B_F0_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 2 bytes | read | 16 | no |

## Function unknown_endian_packed_reader

Entry: `ram:0x823000`; graph revision: 2; operations: 11; values: 18.

### Independent source-model oracle

```c
struct UnknownEndianPacked16 { unsigned short bits; };
unsigned short read_unknown_endian(UnknownEndianPacked16 *p) {
    unsigned short raw = *(unsigned short *)((char *)p + 0x10);
    unsigned short packed = (raw >> 1) & 7;
    return packed;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x823000 | 0 | INT_ADD | unique:0x823100:8 | register:0x8:8, const:0x10:8 |
| ram:0x823000 | 1 | LOAD | unique:0x823108:2 | const:0x1:8, unique:0x823100:8 |
| ram:0x823000 | 2 | SUBPIECE | unique:0x823110:1 | unique:0x823108:2, const:0x0:4 |
| ram:0x823000 | 3 | SUBPIECE | unique:0x823118:1 | unique:0x823108:2, const:0x1:4 |
| ram:0x823000 | 4 | INT_RIGHT | unique:0x823120:2 | unique:0x823108:2, const:0x1:2 |
| ram:0x823000 | 5 | INT_AND | unique:0x823128:2 | unique:0x823120:2, const:0x7:2 |
| ram:0x823000 | 6 | INT_ADD | unique:0x823130:1 | unique:0x823110:1, const:0x1:1 |
| ram:0x823000 | 7 | INT_ADD | unique:0x823138:1 | unique:0x823118:1, const:0x1:1 |
| ram:0x823000 | 8 | INT_ADD | unique:0x823140:2 | unique:0x823128:2, const:0x1:2 |
| ram:0x823000 | 9 | COPY | register:0x0:2 | unique:0x823140:2 |
| ram:0x823000 | 10 | RETURN | - | register:0x0:2 |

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
| 1 | 2 | 2 bytes | read | 16 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O19 (F0/V9), O20 (F0/V10) |
| 1 | O48 (F1/V9), O49 (F1/V10) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O13, O17 | `integer.constant.quantity_update.v1` |
| 1 | O14, O18 | `integer.constant.quantity_update.v1` |
| 2 | O16, O19, O20 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |
| 3 | O42, O46 | `integer.constant.quantity_update.v1` |
| 4 | O43, O47 | `integer.constant.quantity_update.v1` |
| 5 | O45, O48, O49 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 2 bytes | whole access |  | read | integer (16 bits, must)<br/>integer (subject bits [0,8), 8 bits, must)<br/>integer (subject bits [1,16), 16 bits, must)<br/>integer (subject bits [1,4), 16 bits, must)<br/>integer (subject bits [8,16), 8 bits, must) | `true` | must | machine observation |
| G0 | 16 | 2 bytes | memory[0,8) |  | read | integer (8 logical bits, must) | `true` | must | machine observation |
| G0 | 16 | 2 bytes | value[0,8) -> memory[8,16) |  | read | integer (8 logical bits, must) | `true` | must | machine observation |
| G0 | 16 | 2 bytes | value[0,3) -> memory[9,12) |  | read | integer (3 logical bits, 16-bit carrier, must)<br/>integer (subject bits [0,3), 3 logical bits, 16-bit carrier, must) | `true` | must | machine observation |
| G1 | 16 | 2 bytes | whole access |  | read | integer (16 bits, must)<br/>integer (subject bits [0,8), 8 bits, must)<br/>integer (subject bits [1,16), 16 bits, must)<br/>integer (subject bits [1,4), 16 bits, must)<br/>integer (subject bits [8,16), 8 bits, must) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 4 | yes | +0x10/2B / R / integer<br>+0x10/2B memory[0,8) / R / integer<br>+0x10/2B map{V[0,8)->M[8,16)} / R / integer<br>+0x10/2B map{V[0,3)->M[9,12)} / R / integer | F0, F2, F3, F4 |
| S1 | G1 | 1 | no | +0x10/2B / R / integer | F1 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O21 (big_endian_packed_reader / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (big_endian_packed_reader / op2)` |
| `O21 (big_endian_packed_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (big_endian_packed_reader / op2)` |
| `O11 (big_endian_packed_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (big_endian_packed_reader / op2)` |
| `O11 (big_endian_packed_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (big_endian_packed_reader / op2)` |
| `O50 (unknown_endian_packed_reader / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O30 (unknown_endian_packed_reader / op2)` |
| `O50 (unknown_endian_packed_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O30 (unknown_endian_packed_reader / op2)` |
| `O40 (unknown_endian_packed_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O30 (unknown_endian_packed_reader / op2)` |
| `O40 (unknown_endian_packed_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O30 (unknown_endian_packed_reader / op2)` |
| `O15 (big_endian_packed_reader / V5)` | integer | 16 bits | whole value | lower alternative | none | must | - | `O4 (big_endian_packed_reader / op5)` |
| `O12 (big_endian_packed_reader / V2)` | integer | 16 bits | whole value | upper requirement | none | must | - | `O4 (big_endian_packed_reader / op5)` |
| `O16 (big_endian_packed_reader / V6)` | integer | 16 bits | whole value | lower alternative | none | must | - | `O5 (big_endian_packed_reader / op6)` |
| `O15 (big_endian_packed_reader / V5)` | integer | 16 bits | whole value | upper requirement | none | must | - | `O5 (big_endian_packed_reader / op6)` |
| `O17 (big_endian_packed_reader / V7)` | integer | 8 bits | whole value | lower alternative | none | must | - | `O6 (big_endian_packed_reader / op7)` |
| `O13 (big_endian_packed_reader / V3)` | integer | 8 bits | whole value | upper requirement | none | must | - | `O6 (big_endian_packed_reader / op7)` |
| `O18 (big_endian_packed_reader / V8)` | integer | 8 bits | whole value | lower alternative | none | must | - | `O7 (big_endian_packed_reader / op8)` |
| `O14 (big_endian_packed_reader / V4)` | integer | 8 bits | whole value | upper requirement | none | must | - | `O7 (big_endian_packed_reader / op8)` |
| `O19 (big_endian_packed_reader / V9)` | integer | 16 bits | whole value | lower alternative | none | must | - | `O8 (big_endian_packed_reader / op9)` |
| `O16 (big_endian_packed_reader / V6)` | integer | 16 bits | whole value | upper requirement | none | must | - | `O8 (big_endian_packed_reader / op9)` |
| `O44 (unknown_endian_packed_reader / V5)` | integer | 16 bits | whole value | lower alternative | none | must | - | `O33 (unknown_endian_packed_reader / op5)` |
| `O41 (unknown_endian_packed_reader / V2)` | integer | 16 bits | whole value | upper requirement | none | must | - | `O33 (unknown_endian_packed_reader / op5)` |
| `O45 (unknown_endian_packed_reader / V6)` | integer | 16 bits | whole value | lower alternative | none | must | - | `O34 (unknown_endian_packed_reader / op6)` |
| `O44 (unknown_endian_packed_reader / V5)` | integer | 16 bits | whole value | upper requirement | none | must | - | `O34 (unknown_endian_packed_reader / op6)` |
| `O46 (unknown_endian_packed_reader / V7)` | integer | 8 bits | whole value | lower alternative | none | must | - | `O35 (unknown_endian_packed_reader / op7)` |
| `O42 (unknown_endian_packed_reader / V3)` | integer | 8 bits | whole value | upper requirement | none | must | - | `O35 (unknown_endian_packed_reader / op7)` |
| `O47 (unknown_endian_packed_reader / V8)` | integer | 8 bits | whole value | lower alternative | none | must | - | `O36 (unknown_endian_packed_reader / op8)` |
| `O43 (unknown_endian_packed_reader / V4)` | integer | 8 bits | whole value | upper requirement | none | must | - | `O36 (unknown_endian_packed_reader / op8)` |
| `O48 (unknown_endian_packed_reader / V9)` | integer | 16 bits | whole value | lower alternative | none | must | - | `O37 (unknown_endian_packed_reader / op9)` |
| `O45 (unknown_endian_packed_reader / V6)` | integer | 16 bits | whole value | upper requirement | none | must | - | `O37 (unknown_endian_packed_reader / op9)` |
| `O11 (big_endian_packed_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (big_endian_packed_reader / op2)` |
| `O40 (unknown_endian_packed_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O30 (unknown_endian_packed_reader / op2)` |
| `O21 (big_endian_packed_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (big_endian_packed_reader / op2)` |
| `O50 (unknown_endian_packed_reader / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O30 (unknown_endian_packed_reader / op2)` |
| `O12 (big_endian_packed_reader / V2)` | integer | 8 bits | [0,8) | upper requirement | none | must | - | `O2 (big_endian_packed_reader / op3)` |
| `O12 (big_endian_packed_reader / V2)` | integer | 8 bits | [8,16) | upper requirement | none | must | - | `O3 (big_endian_packed_reader / op4)` |
| `O16 (big_endian_packed_reader / V6)` | integer | 16 bits | [0,3); logical view `O15 (big_endian_packed_reader / V5)` [0,3) | lower alternative | none | must | - | `O5 (big_endian_packed_reader / op6)` |
| `O12 (big_endian_packed_reader / V2)` | integer | 16 bits | [1,16); logical view `O15 (big_endian_packed_reader / V5)` [0,15) | upper requirement | none | must | - | `O4 (big_endian_packed_reader / op5)` |
| `O15 (big_endian_packed_reader / V5)` | integer | 16 bits | [0,3); logical view `O16 (big_endian_packed_reader / V6)` [0,3) | upper requirement | none | must | - | `O5 (big_endian_packed_reader / op6)` |
| `O20 (big_endian_packed_reader / V10)` | integer | 16 bits | whole value | lower alternative | none | must | - | `O9 (big_endian_packed_reader / op10)` |
| `O41 (unknown_endian_packed_reader / V2)` | integer | 8 bits | [0,8) | upper requirement | none | must | - | `O31 (unknown_endian_packed_reader / op3)` |
| `O41 (unknown_endian_packed_reader / V2)` | integer | 8 bits | [8,16) | upper requirement | none | must | - | `O32 (unknown_endian_packed_reader / op4)` |
| `O45 (unknown_endian_packed_reader / V6)` | integer | 16 bits | [0,3); logical view `O44 (unknown_endian_packed_reader / V5)` [0,3) | lower alternative | none | must | - | `O34 (unknown_endian_packed_reader / op6)` |
| `O41 (unknown_endian_packed_reader / V2)` | integer | 16 bits | [1,16); logical view `O44 (unknown_endian_packed_reader / V5)` [0,15) | upper requirement | none | must | - | `O33 (unknown_endian_packed_reader / op5)` |
| `O44 (unknown_endian_packed_reader / V5)` | integer | 16 bits | [0,3); logical view `O45 (unknown_endian_packed_reader / V6)` [0,3) | upper requirement | none | must | - | `O34 (unknown_endian_packed_reader / op6)` |
| `O49 (unknown_endian_packed_reader / V10)` | integer | 16 bits | whole value | lower alternative | none | must | - | `O38 (unknown_endian_packed_reader / op10)` |
| `O12 (big_endian_packed_reader / V2)` | integer | 16 bits | [1,4); logical view `O16 (big_endian_packed_reader / V6)` [0,3) | upper requirement | none | must | - | `O4 (big_endian_packed_reader / op5)` |
| `O41 (unknown_endian_packed_reader / V2)` | integer | 16 bits | [1,4); logical view `O45 (unknown_endian_packed_reader / V6)` [0,3) | upper requirement | none | must | - | `O33 (unknown_endian_packed_reader / op5)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| - | - | - | - | - | - | - | No typed edge atoms | - | - | - | unknown |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O11["F0 / V1"]
  O12["F0 / V2"]
  O13["F0 / V3"]
  O14["F0 / V4"]
  O15["F0 / V5"]
  O16["F0 / V6"]
  O17["F0 / V7"]
  O18["F0 / V8"]
  O19["F0 / V9"]
  O20["F0 / V10"]
  O21["F0 / V11"]
  O22["F0 / V12"]
  O23["F0 / V13"]
  O24["F0 / V14"]
  O25["F0 / V15"]
  O26["F0 / V16"]
  O27["F0 / V17"]
  O28["F0 / V18"]
  O40["F1 / V1"]
  O41["F1 / V2"]
  O42["F1 / V3"]
  O43["F1 / V4"]
  O44["F1 / V5"]
  O45["F1 / V6"]
  O46["F1 / V7"]
  O47["F1 / V8"]
  O48["F1 / V9"]
  O49["F1 / V10"]
  O50["F1 / V11"]
  O51["F1 / V12"]
  O52["F1 / V13"]
  O53["F1 / V14"]
  O54["F1 / V15"]
  O55["F1 / V16"]
  O56["F1 / V17"]
  O57["F1 / V18"]
  O21 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O11
  O50 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O30| O40
  O12 -->|exact bits / extraction / 0..8 to 0..8 / c- / boundary O2| O13
  O12 -->|exact bits / extraction / 8..16 to 0..8 / c- / boundary O3| O14
  O12 -->|exact bits / extraction / 1..16 to 0..15 / c- / boundary O4| O15
  O13 -.->|computed dependency / computed / 0..8 to 0..8 / c- / boundary O6| O17
  O14 -.->|computed dependency / computed / 0..8 to 0..8 / c- / boundary O7| O18
  O15 -->|exact bits / mask / 0..3 to 0..3 / c- / boundary O5| O16
  O16 -.->|computed dependency / computed / 0..3 to 0..16 / c- / boundary O8| O19
  O19 -->|exact bits / exact identity / 0..16 to 0..16 / c- / boundary O9| O20
  O41 -->|exact bits / extraction / 0..8 to 0..8 / c- / boundary O31| O42
  O41 -->|exact bits / extraction / 8..16 to 0..8 / c- / boundary O32| O43
  O41 -->|exact bits / extraction / 1..16 to 0..15 / c- / boundary O33| O44
  O42 -.->|computed dependency / computed / 0..8 to 0..8 / c- / boundary O35| O46
  O43 -.->|computed dependency / computed / 0..8 to 0..8 / c- / boundary O36| O47
  O44 -->|exact bits / mask / 0..3 to 0..3 / c- / boundary O34| O45
  O45 -.->|computed dependency / computed / 0..3 to 0..16 / c- / boundary O37| O48
  O48 -->|exact bits / exact identity / 0..16 to 0..16 / c- / boundary O38| O49
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O11
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O11
  O23 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O12
  O11 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O12
  O12 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O2| O13
  O24 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O2| O13
  O12 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O3| O14
  O25 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O3| O14
  O12 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O15
  O26 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O15
  O15 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O5| O16
  O27 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O5| O16
  O13 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O6| O17
  O13 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O6| O17
  O28 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O6| O17
  O14 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O7| O18
  O14 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O7| O18
  O28 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O7| O18
  O16 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O8| O19
  O16 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O8| O19
  O26 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O8| O19
  O50 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O40
  O51 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O29| O40
  O52 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O30| O41
  O40 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O30| O41
  O41 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O31| O42
  O53 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O31| O42
  O41 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O32| O43
  O54 -.->|computed dependency / extraction / unspecified to unspecified / c- / boundary O32| O43
  O41 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O33| O44
  O55 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O33| O44
  O44 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O34| O45
  O56 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O34| O45
  O42 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O35| O46
  O42 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O35| O46
  O57 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O35| O46
  O43 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O36| O47
  O43 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O36| O47
  O57 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O36| O47
  O45 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O37| O48
  O45 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O37| O48
  O55 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O37| O48
  O21 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O11
  O50 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O30| O40
  O21 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O11
  O50 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O29| O40
  O21 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O11
  O50 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O29| O40
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O21 | unspecified | O11 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O50 | unspecified | O40 | unspecified | 1 | `true` | must | 30 |
| exact bits | extraction | O12 | [0,8) | O13 | [0,8) | - | `true` | must | 2 |
| exact bits | extraction | O12 | [8,16) | O14 | [0,8) | - | `true` | must | 3 |
| exact bits | extraction | O12 | [1,16) | O15 | [0,15) | - | `true` | must | 4 |
| computed dependency | computed | O13 | [0,8) | O17 | [0,8) | - | `true` | must | 6 |
| computed dependency | computed | O14 | [0,8) | O18 | [0,8) | - | `true` | must | 7 |
| exact bits | mask | O15 | [0,3) | O16 | [0,3) | - | `true` | must | 5 |
| computed dependency | computed | O16 | [0,3) | O19 | [0,16) | - | `true` | must | 8 |
| exact bits | exact identity | O19 | [0,16) | O20 | [0,16) | - | `true` | must | 9 |
| exact bits | extraction | O41 | [0,8) | O42 | [0,8) | - | `true` | must | 31 |
| exact bits | extraction | O41 | [8,16) | O43 | [0,8) | - | `true` | must | 32 |
| exact bits | extraction | O41 | [1,16) | O44 | [0,15) | - | `true` | must | 33 |
| computed dependency | computed | O42 | [0,8) | O46 | [0,8) | - | `true` | must | 35 |
| computed dependency | computed | O43 | [0,8) | O47 | [0,8) | - | `true` | must | 36 |
| exact bits | mask | O44 | [0,3) | O45 | [0,3) | - | `true` | must | 34 |
| computed dependency | computed | O45 | [0,3) | O48 | [0,16) | - | `true` | must | 37 |
| exact bits | exact identity | O48 | [0,16) | O49 | [0,16) | - | `true` | must | 38 |
| computed dependency | address calculation | O21 | unspecified | O11 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O22 | unspecified | O11 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O23 | unspecified | O12 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O11 | unspecified | O12 | unspecified | - | `true` | may | 1 |
| computed dependency | extraction | O12 | unspecified | O13 | unspecified | - | `true` | may | 2 |
| computed dependency | extraction | O24 | unspecified | O13 | unspecified | - | `true` | may | 2 |
| computed dependency | extraction | O12 | unspecified | O14 | unspecified | - | `true` | may | 3 |
| computed dependency | extraction | O25 | unspecified | O14 | unspecified | - | `true` | may | 3 |
| computed dependency | computed | O12 | unspecified | O15 | unspecified | - | `true` | may | 4 |
| computed dependency | computed | O26 | unspecified | O15 | unspecified | - | `true` | may | 4 |
| computed dependency | mask | O15 | unspecified | O16 | unspecified | - | `true` | may | 5 |
| computed dependency | mask | O27 | unspecified | O16 | unspecified | - | `true` | may | 5 |
| computed dependency | computed | O13 | unspecified | O17 | unspecified | - | `true` | may | 6 |
| semantic quantity | computed | O13 | unspecified | O17 | unspecified | - | `true` | hypothesis | 6 |
| computed dependency | computed | O28 | unspecified | O17 | unspecified | - | `true` | may | 6 |
| computed dependency | computed | O14 | unspecified | O18 | unspecified | - | `true` | may | 7 |
| semantic quantity | computed | O14 | unspecified | O18 | unspecified | - | `true` | hypothesis | 7 |
| computed dependency | computed | O28 | unspecified | O18 | unspecified | - | `true` | may | 7 |
| computed dependency | computed | O16 | unspecified | O19 | unspecified | - | `true` | may | 8 |
| semantic quantity | computed | O16 | unspecified | O19 | unspecified | - | `true` | hypothesis | 8 |
| computed dependency | computed | O26 | unspecified | O19 | unspecified | - | `true` | may | 8 |
| computed dependency | address calculation | O50 | unspecified | O40 | unspecified | - | `true` | may | 29 |
| computed dependency | address calculation | O51 | unspecified | O40 | unspecified | - | `true` | may | 29 |
| computed dependency | memory load | O52 | unspecified | O41 | unspecified | - | `true` | may | 30 |
| computed dependency | memory load | O40 | unspecified | O41 | unspecified | - | `true` | may | 30 |
| computed dependency | extraction | O41 | unspecified | O42 | unspecified | - | `true` | may | 31 |
| computed dependency | extraction | O53 | unspecified | O42 | unspecified | - | `true` | may | 31 |
| computed dependency | extraction | O41 | unspecified | O43 | unspecified | - | `true` | may | 32 |
| computed dependency | extraction | O54 | unspecified | O43 | unspecified | - | `true` | may | 32 |
| computed dependency | computed | O41 | unspecified | O44 | unspecified | - | `true` | may | 33 |
| computed dependency | computed | O55 | unspecified | O44 | unspecified | - | `true` | may | 33 |
| computed dependency | mask | O44 | unspecified | O45 | unspecified | - | `true` | may | 34 |
| computed dependency | mask | O56 | unspecified | O45 | unspecified | - | `true` | may | 34 |
| computed dependency | computed | O42 | unspecified | O46 | unspecified | - | `true` | may | 35 |
| semantic quantity | computed | O42 | unspecified | O46 | unspecified | - | `true` | hypothesis | 35 |
| computed dependency | computed | O57 | unspecified | O46 | unspecified | - | `true` | may | 35 |
| computed dependency | computed | O43 | unspecified | O47 | unspecified | - | `true` | may | 36 |
| semantic quantity | computed | O43 | unspecified | O47 | unspecified | - | `true` | hypothesis | 36 |
| computed dependency | computed | O57 | unspecified | O47 | unspecified | - | `true` | may | 36 |
| computed dependency | computed | O45 | unspecified | O48 | unspecified | - | `true` | may | 37 |
| semantic quantity | computed | O45 | unspecified | O48 | unspecified | - | `true` | hypothesis | 37 |
| computed dependency | computed | O55 | unspecified | O48 | unspecified | - | `true` | may | 37 |
| subobject / delta +16 bytes | address calculation | O21 | unspecified | O11 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +16 bytes | address calculation | O50 | unspecified | O40 | unspecified | 1 | `true` | must | 30 |
| address expression / delta +16 bytes | address calculation | O21 | unspecified | O11 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +16 bytes | address calculation | O50 | unspecified | O40 | unspecified | 1 | `true` | must | 29 |
| subobject / delta +16 bytes | address calculation | O21 | unspecified | O11 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +16 bytes | address calculation | O50 | unspecified | O40 | unspecified | 1 | `true` | must | 29 |

## Independent machine oracle

### MUST

- Big-endian byte lanes reverse byte position while retaining bit position within a byte.
- The masked logical bits [0,3) map to physical container bits [9,12), sourced from word bits [1,4), for the big-endian two-byte word.
- Unknown byte order keeps the two-byte LOAD but emits no guessed partial field range.

### MAY

- Raw Global DFG value-flow remains independent of the semantic memory-layout projection.

### MUST NOT

- A missing endianness fact defaults to little-endian.
- Big-endian mapping reverses bit numbering inside each byte.

## Unresolved frontiers

- **unknown_memory_endianness** at `unknown_endian_packed_reader/V2` / G1 / context C1: The provider did not establish memory byte order, so a partial value-bit range cannot be assigned physical field coordinates.
