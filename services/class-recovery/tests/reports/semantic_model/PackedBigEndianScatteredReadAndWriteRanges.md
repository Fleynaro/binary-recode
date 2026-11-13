# PackedBigEndianScatteredReadAndWriteRanges

A big-endian 16-bit read-modify-write selects an eight-bit logical field across two physical byte ranges. The report shows the read extraction, arithmetic update, INSERT reconstruction, STORE projection, and both raw DFG traversal directions. Traversal summaries retain explicit completeness reasons where a local memory read lacks a whole-program predecessor or a computed operation has unresolved side dependencies.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `packed-big-endian-scatter-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 8 / 15 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 6 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 36 / 8 / 29 / 4 |
| Source instructions / exact encodings / observed bytes | 1 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `big_endian_scattered_field_update` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `big_endian_scattered_field_update` at `ram:0x824000` | big-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function big_endian_scattered_field_update

Entry: `ram:0x824000`; graph revision: 1; operations: 8; values: 15.

### Independent source-model oracle

```c
struct BigEndianPackedRecord {
    unsigned char low_value_nibble : 4;  // physical bits 12..15 of the 16-bit word
    unsigned char high_value_nibble : 4; // physical bits 0..3 of the 16-bit word
};
void update_packed_field(BigEndianPackedRecord *p) {
    unsigned short word = read16_be((char *)p + 0x20);
    unsigned char field = (word >> 4) & 0xff;
    field = field + 1;
    word = insert_bits(word, field, 4, 8);
    write16_be((char *)p + 0x20, word);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x824000 | 0 | INT_ADD | unique:0x824100:8 | register:0x8:8, const:0x20:8 |
| ram:0x824000 | 1 | LOAD | unique:0x824108:2 | const:0x1:8, unique:0x824100:8 |
| ram:0x824000 | 2 | INT_RIGHT | unique:0x824110:2 | unique:0x824108:2, const:0x4:2 |
| ram:0x824000 | 3 | INT_AND | unique:0x824118:2 | unique:0x824110:2, const:0xff:2 |
| ram:0x824000 | 4 | INT_ADD | unique:0x824120:2 | unique:0x824118:2, const:0x1:2 |
| ram:0x824000 | 5 | INSERT | unique:0x824128:2 | unique:0x824108:2, unique:0x824120:2, const:0x4:4, const:0x8:4 |
| ram:0x824000 | 6 | STORE | - | const:0x1:8, unique:0x824100:8, unique:0x824128:2 |
| ram:0x824000 | 7 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 2 bytes | read | 32 | no |
| 2 | 7 | 2 bytes | write | 32 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O11, O12 | `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 32 | 2 bytes | whole access |  | read | integer (16 bits, must)<br/>integer (subject bits [0,4), 16 bits, may)<br/>integer (subject bits [12,16), 16 bits, may)<br/>integer (subject bits [4,12), 16 bits, must)<br/>integer (subject bits [4,16), 16 bits, must) | `true` | must | machine observation |
| G0 | 32 | 2 bytes | value[0,4) -> memory[12,16); value[4,8) -> memory[0,4) |  | read | integer (8 logical bits, 16-bit carrier, must)<br/>integer (subject bits [0,8), 8 logical bits, 16-bit carrier, must) | `true` | must | machine observation |
| G0 | 32 | 2 bytes | value[12,16) -> memory[4,8) |  | read | integer (4 logical bits, 16-bit carrier, may)<br/>integer (subject bits [4,12), 4 logical bits, 16-bit carrier, must) | `true` | must | machine observation |
| G0 | 32 | 2 bytes | value[0,4) -> memory[8,12) |  | read | integer (4 logical bits, 16-bit carrier, may)<br/>integer (subject bits [4,12), 4 logical bits, 16-bit carrier, must) | `true` | must | machine observation |
| G0 | 32 | 2 bytes | whole access |  | write | integer (16 bits, may)<br/>integer (subject bits [4,12), 16 bits, must) | `true` | must | machine observation |
| G0 | 32 | 2 bytes | value[0,4) -> memory[12,16); value[4,8) -> memory[0,4) |  | write | integer (8 logical bits, 16-bit carrier, may)<br/>integer (8 logical bits, 16-bit carrier, must)<br/>integer (subject bits [0,8), 8 logical bits, 16-bit carrier, may) | `true` | must | machine observation |
| G0 | 32 | 2 bytes | value[12,16) -> memory[4,8) |  | write | integer (4 logical bits, 16-bit carrier, must)<br/>integer (subject bits [0,4), 4 logical bits, 16-bit carrier, may)<br/>integer (subject bits [12,16), 4 logical bits, 16-bit carrier, may)<br/>integer (subject bits [4,12), 4 logical bits, 16-bit carrier, must)<br/>integer (subject bits [4,16), 4 logical bits, 16-bit carrier, must) | `true` | must | machine observation |
| G0 | 32 | 2 bytes | value[0,4) -> memory[8,12) |  | write | integer (4 logical bits, 16-bit carrier, must)<br/>integer (subject bits [0,4), 4 logical bits, 16-bit carrier, may)<br/>integer (subject bits [12,16), 4 logical bits, 16-bit carrier, may)<br/>integer (subject bits [4,12), 4 logical bits, 16-bit carrier, must)<br/>integer (subject bits [4,16), 4 logical bits, 16-bit carrier, must) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 4 | yes | +0x20/2B / RW / integer<br>+0x20/2B scatter{V[0,4)->M[12,16);V[4,8)->M[0,4)} / RW / integer<br>+0x20/2B map{V[12,16)->M[4,8)} / RW / integer<br>+0x20/2B map{V[0,4)->M[8,12)} / RW / integer | F0, F1, F2, F3, F4, F5, F6, F7 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O14 (big_endian_scattered_field_update / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (big_endian_scattered_field_update / op2)` |
| `O14 (big_endian_scattered_field_update / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (big_endian_scattered_field_update / op2)` |
| `O8 (big_endian_scattered_field_update / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (big_endian_scattered_field_update / op2)` |
| `O8 (big_endian_scattered_field_update / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (big_endian_scattered_field_update / op2)` |
| `O14 (big_endian_scattered_field_update / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (big_endian_scattered_field_update / op7)` |
| `O14 (big_endian_scattered_field_update / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (big_endian_scattered_field_update / op7)` |
| `O8 (big_endian_scattered_field_update / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (big_endian_scattered_field_update / op7)` |
| `O8 (big_endian_scattered_field_update / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (big_endian_scattered_field_update / op7)` |
| `O10 (big_endian_scattered_field_update / V3)` | integer | 16 bits | whole value | lower alternative | none | must | - | `O2 (big_endian_scattered_field_update / op3)` |
| `O9 (big_endian_scattered_field_update / V2)` | integer | 16 bits | whole value | upper requirement | none | must | - | `O2 (big_endian_scattered_field_update / op3)` |
| `O11 (big_endian_scattered_field_update / V4)` | integer | 16 bits | whole value | lower alternative | none | must | - | `O3 (big_endian_scattered_field_update / op4)` |
| `O10 (big_endian_scattered_field_update / V3)` | integer | 16 bits | whole value | upper requirement | none | must | - | `O3 (big_endian_scattered_field_update / op4)` |
| `O12 (big_endian_scattered_field_update / V5)` | integer | 16 bits | whole value | lower alternative | none | must | - | `O4 (big_endian_scattered_field_update / op5)` |
| `O11 (big_endian_scattered_field_update / V4)` | integer | 16 bits | whole value | upper requirement | none | must | - | `O4 (big_endian_scattered_field_update / op5)` |
| `O8 (big_endian_scattered_field_update / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (big_endian_scattered_field_update / op2)` |
| `O8 (big_endian_scattered_field_update / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O6 (big_endian_scattered_field_update / op7)` |
| `O14 (big_endian_scattered_field_update / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (big_endian_scattered_field_update / op2)` |
| `O14 (big_endian_scattered_field_update / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (big_endian_scattered_field_update / op2)` |
| `O11 (big_endian_scattered_field_update / V4)` | integer | 16 bits | [0,8); logical view `O10 (big_endian_scattered_field_update / V3)` [0,8) | lower alternative | none | must | - | `O3 (big_endian_scattered_field_update / op4)` |
| `O9 (big_endian_scattered_field_update / V2)` | integer | 16 bits | [4,16); logical view `O10 (big_endian_scattered_field_update / V3)` [0,12) | upper requirement | none | must | - | `O2 (big_endian_scattered_field_update / op3)` |
| `O9 (big_endian_scattered_field_update / V2)` | integer | 16 bits | [4,12); logical view `O10 (big_endian_scattered_field_update / V3)` [0,8) | upper requirement | none | must | - | `O2 (big_endian_scattered_field_update / op3)` |
| `O10 (big_endian_scattered_field_update / V3)` | integer | 16 bits | [0,8); logical view `O11 (big_endian_scattered_field_update / V4)` [0,8) | upper requirement | none | must | - | `O3 (big_endian_scattered_field_update / op4)` |
| `O13 (big_endian_scattered_field_update / V6)` | integer | 16 bits | [4,12); logical view `O12 (big_endian_scattered_field_update / V5)` [0,8) | lower alternative | none | must | - | `O5 (big_endian_scattered_field_update / op6)` |
| `O9 (big_endian_scattered_field_update / V2)` | integer | 16 bits | [4,12); logical view `O11 (big_endian_scattered_field_update / V4)` [0,8) | upper requirement | none | must | - | `O2 (big_endian_scattered_field_update / op3)` |
| `O13 (big_endian_scattered_field_update / V6)` | integer | 16 bits | whole value | upper requirement | none | may | - | `O1 (big_endian_scattered_field_update / op2)` |
| `O12 (big_endian_scattered_field_update / V5)` | integer | 16 bits | whole value | upper requirement | none | may | - | `O1 (big_endian_scattered_field_update / op2)` |
| `O9 (big_endian_scattered_field_update / V2)` | integer | 16 bits | [0,4); logical view `O13 (big_endian_scattered_field_update / V6)` [0,4) | upper requirement | none | may | - | `O5 (big_endian_scattered_field_update / op6)` |
| `O9 (big_endian_scattered_field_update / V2)` | integer | 16 bits | [12,16); logical view `O13 (big_endian_scattered_field_update / V6)` [12,16) | upper requirement | none | may | - | `O5 (big_endian_scattered_field_update / op6)` |
| `O12 (big_endian_scattered_field_update / V5)` | integer | 16 bits | [0,8); logical view `O13 (big_endian_scattered_field_update / V6)` [4,12) | upper requirement | none | may | - | `O5 (big_endian_scattered_field_update / op6)` |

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
  O6["F0 / op7"]
  O8["F0 / V1"]
  O9["F0 / V2"]
  O10["F0 / V3"]
  O11["F0 / V4"]
  O12["F0 / V5"]
  O13["F0 / V6"]
  O14["F0 / V7"]
  O15["F0 / V8"]
  O16["F0 / V9"]
  O17["F0 / V10"]
  O18["F0 / V11"]
  O19["F0 / V12"]
  O20["F0 / V13"]
  O21["F0 / V14"]
  O14 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O8
  O14 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O8
  O9 -->|exact bits / extraction / 4..16 to 0..12 / c- / boundary O2| O10
  O9 -->|exact bits / composition / 0..4 to 0..4 / c- / boundary O5| O13
  O9 -->|exact bits / composition / 12..16 to 12..16 / c- / boundary O5| O13
  O10 -->|exact bits / mask / 0..8 to 0..8 / c- / boundary O3| O11
  O11 -.->|computed dependency / computed / 0..8 to 0..16 / c- / boundary O4| O12
  O12 -->|exact bits / composition / 0..8 to 4..12 / c- / boundary O5| O13
  O13 -->|exact bits / exact identity / 0..4 to 0..4 / c- / boundary O6| O6
  O13 -->|exact bits / exact identity / 12..16 to 12..16 / c- / boundary O6| O6
  O13 -->|exact bits / exact identity / 4..12 to 4..12 / c- / boundary O6| O6
  O9 -->|exact bits / extraction / 4..12 to 0..8 / c- / boundary O2| O10
  O11 -.->|computed dependency / computed / 0..8 to 0..8 / c- / boundary O4| O12
  O19 -.->|computed dependency / computed / 0..8 to 0..8 / c- / boundary O4| O12
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O8
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O8
  O16 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O9
  O8 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O9
  O9 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O10
  O17 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O10
  O10 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O3| O11
  O18 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O3| O11
  O11 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O12
  O11 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O4| O12
  O19 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O12
  O9 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O5| O13
  O12 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O5| O13
  O20 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O5| O13
  O21 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O5| O13
  O14 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O8
  O14 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O8
  O14 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O8
  O14 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O8
  O13 -.->|type assignability / unspecified / unspecified to unspecified / c- / boundary none| O9
  O12 -.->|type assignability / unspecified / unspecified to unspecified / c- / boundary none| O11
  O9 -.->|type assignability / unspecified / unspecified to unspecified / c- / boundary none| O13
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O14 | unspecified | O8 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +32 bytes | address calculation | O14 | unspecified | O8 | unspecified | 0 | `true` | must | 6 |
| exact bits | extraction | O9 | [4,16) | O10 | [0,12) | - | `true` | must | 2 |
| exact bits | composition | O9 | [0,4) | O13 | [0,4) | - | `true` | must | 5 |
| exact bits | composition | O9 | [12,16) | O13 | [12,16) | - | `true` | must | 5 |
| exact bits | mask | O10 | [0,8) | O11 | [0,8) | - | `true` | must | 3 |
| computed dependency | computed | O11 | [0,8) | O12 | [0,16) | - | `true` | must | 4 |
| exact bits | composition | O12 | [0,8) | O13 | [4,12) | - | `true` | must | 5 |
| exact bits | exact identity | O13 | [0,4) | O6 | [0,4) | - | `true` | must | 6 |
| exact bits | exact identity | O13 | [12,16) | O6 | [12,16) | - | `true` | must | 6 |
| exact bits | exact identity | O13 | [4,12) | O6 | [4,12) | - | `true` | must | 6 |
| exact bits | extraction | O9 | [4,12) | O10 | [0,8) | - | `true` | must | 2 |
| computed dependency | computed | O11 | [0,8) | O12 | [0,8) | - | `true` | must | 4 |
| computed dependency | computed | O19 | [0,8) | O12 | [0,8) | - | `true` | must | 4 |
| computed dependency | address calculation | O14 | unspecified | O8 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O15 | unspecified | O8 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O16 | unspecified | O9 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O8 | unspecified | O9 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O9 | unspecified | O10 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O17 | unspecified | O10 | unspecified | - | `true` | may | 2 |
| computed dependency | mask | O10 | unspecified | O11 | unspecified | - | `true` | may | 3 |
| computed dependency | mask | O18 | unspecified | O11 | unspecified | - | `true` | may | 3 |
| computed dependency | computed | O11 | unspecified | O12 | unspecified | - | `true` | may | 4 |
| semantic quantity | computed | O11 | unspecified | O12 | unspecified | - | `true` | hypothesis | 4 |
| computed dependency | computed | O19 | unspecified | O12 | unspecified | - | `true` | may | 4 |
| computed dependency | composition | O9 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| computed dependency | composition | O12 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| computed dependency | composition | O20 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| computed dependency | composition | O21 | unspecified | O13 | unspecified | - | `true` | may | 5 |
| subobject / delta +32 bytes | address calculation | O14 | unspecified | O8 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +32 bytes | address calculation | O14 | unspecified | O8 | unspecified | 0 | `true` | must | 6 |
| address expression / delta +32 bytes | address calculation | O14 | unspecified | O8 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +32 bytes | address calculation | O14 | unspecified | O8 | unspecified | 0 | `true` | must | 0 |
| type assignability | unspecified | O13 | unspecified | O9 | unspecified | - | `true` | may | - |
| type assignability | unspecified | O12 | unspecified | O11 | unspecified | - | `true` | may | - |
| type assignability | unspecified | O9 | unspecified | O13 | unspecified | - | `true` | may | - |

## Independent machine oracle

### MUST

- The LOAD read maps value bits [0,4) to memory [12,16) and value bits [4,8) to memory [0,4).
- The STORE update maps the same logical field back to the same two discontiguous physical bit ranges.
- Backward value flow reaches LOAD through INT_RIGHT and INT_AND; forward flow reaches INT_ADD, INSERT, and STORE.

### MAY

- The increment output depends on the selected field but is not an exact copy of its input.

### MUST NOT

- The two memory pieces are flattened into one false physical interval.
- The computed INT_ADD transition is reported as exact bit equality.

## Unresolved frontiers

- **unmodeled_dependency_relation** at `big_endian_scattered_field_update/V2` / context C0: Transparent value flow stopped before every packed-field route was resolved.
- **local_store_not_proven_reaching** at `big_endian_scattered_field_update/O2` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `big_endian_scattered_field_update/O2` / G0 / context C0 / bits [4,8): No proven set of local or interprocedural STORE fragments could be mapped exactly to the packed LOAD container.
- **local_store_not_proven_reaching** at `big_endian_scattered_field_update/O2` / G0 / context C0 / bits [8,12): No proven set of local or interprocedural STORE fragments could be mapped exactly to the packed LOAD container.
