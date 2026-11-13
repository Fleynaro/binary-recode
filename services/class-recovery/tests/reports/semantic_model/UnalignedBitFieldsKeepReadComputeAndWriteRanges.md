# UnalignedBitFieldsKeepReadComputeAndWriteRanges

One unaligned 16-bit memory container holds adjacent 3-, 7-, and 6-bit uses. The middle field is shifted, masked, incremented, inserted back at bit offset three, and stored without widening its logical field span.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `unaligned-bit-fields-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 14 / 27 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 6 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 65 / 8 / 53 / 5 |
| Source instructions / exact encodings / observed bytes | 1 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `unaligned_bit_fields` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `unaligned_bit_fields` at `ram:0x9b0000` | little-endian | unknown | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function unaligned_bit_fields

Entry: `ram:0x9b0000`; graph revision: 1; operations: 14; values: 27.

### Independent source-model oracle

```c
struct PackedFlags { unsigned short low:3; unsigned short mode:7; unsigned short tail:6; };
void update(PackedFlags *p) {
    p->low += 1;
    p->mode += 1;
    write_16_bits((addr)p + 3, compose(p->low, p->mode, p->tail));
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9b0000 | 0 | INT_ADD | unique:0x9b0100:8 | register:0x8:8, const:0x3:8 |
| ram:0x9b0000 | 1 | LOAD | unique:0x9b0108:2 | const:0x1:8, unique:0x9b0100:8 |
| ram:0x9b0000 | 2 | INT_AND | unique:0x9b0110:2 | unique:0x9b0108:2, const:0x7:2 |
| ram:0x9b0000 | 3 | INT_ADD | unique:0x9b0112:2 | unique:0x9b0110:2, const:0x1:2 |
| ram:0x9b0000 | 4 | INT_RIGHT | unique:0x9b0114:2 | unique:0x9b0108:2, const:0x3:2 |
| ram:0x9b0000 | 5 | INT_AND | unique:0x9b0116:2 | unique:0x9b0114:2, const:0x7f:2 |
| ram:0x9b0000 | 6 | INT_ADD | unique:0x9b0118:2 | unique:0x9b0116:2, const:0x1:2 |
| ram:0x9b0000 | 7 | INT_RIGHT | unique:0x9b011a:2 | unique:0x9b0108:2, const:0xa:2 |
| ram:0x9b0000 | 8 | INT_AND | unique:0x9b011c:2 | unique:0x9b011a:2, const:0x3f:2 |
| ram:0x9b0000 | 9 | INSERT | unique:0x9b0120:2 | unique:0x9b0108:2, unique:0x9b0112:2, const:0x0:4, const:0x3:4 |
| ram:0x9b0000 | 10 | INSERT | unique:0x9b0122:2 | unique:0x9b0120:2, unique:0x9b0118:2, const:0x3:4, const:0x7:4 |
| ram:0x9b0000 | 11 | INSERT | unique:0x9b0124:2 | unique:0x9b0122:2, unique:0x9b011c:2, const:0xa:4, const:0x6:4 |
| ram:0x9b0000 | 12 | STORE | - | const:0x1:8, unique:0x9b0100:8, unique:0x9b0124:2 |
| ram:0x9b0000 | 13 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 2 bytes | read | 3 | no |
| 2 | 13 | 2 bytes | write | 3 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O16, O17 | `integer.constant.quantity_update.v1` |
| 1 | O19, O20 | `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 3 | 2 bytes | whole access |  | read | integer (16 bits, must)<br/>integer (subject bits [0,3), 16 bits, must)<br/>integer (subject bits [10,16), 16 bits, may)<br/>integer (subject bits [10,16), 16 bits, must)<br/>integer (subject bits [3,10), 16 bits, must)<br/>integer (subject bits [3,16), 16 bits, must) | `true` | must | machine observation |
| G0 | 3 | 2 bytes | memory[0,3) |  | read | integer (3 logical bits, 16-bit carrier, must) | `true` | must | machine observation |
| G0 | 3 | 2 bytes | value[0,7) -> memory[3,10) |  | read | integer (7 logical bits, 16-bit carrier, must)<br/>integer (subject bits [0,7), 7 logical bits, 16-bit carrier, must) | `true` | must | machine observation |
| G0 | 3 | 2 bytes | value[0,6) -> memory[10,16) |  | read | integer (6 logical bits, 16-bit carrier, must)<br/>integer (subject bits [0,6), 6 logical bits, 16-bit carrier, may)<br/>integer (subject bits [0,6), 6 logical bits, 16-bit carrier, must) | `true` | must | machine observation |
| G0 | 3 | 2 bytes | whole access |  | write | integer (16 bits, may)<br/>integer (subject bits [0,3), 16 bits, must)<br/>integer (subject bits [10,16), 16 bits, must)<br/>integer (subject bits [3,10), 16 bits, must) | `true` | must | machine observation |
| G0 | 3 | 2 bytes | memory[0,3) |  | write | integer (3 logical bits, 16-bit carrier, may)<br/>integer (3 logical bits, 16-bit carrier, must)<br/>integer (subject bits [0,3), 3 logical bits, 16-bit carrier, may) | `true` | must | machine observation |
| G0 | 3 | 2 bytes | value[0,7) -> memory[3,10) |  | write | integer (7 logical bits, 16-bit carrier, may)<br/>integer (7 logical bits, 16-bit carrier, must)<br/>integer (subject bits [0,7), 7 logical bits, 16-bit carrier, may) | `true` | must | machine observation |
| G0 | 3 | 2 bytes | value[0,6) -> memory[10,16) |  | write | integer (6 logical bits, 16-bit carrier, must)<br/>integer (subject bits [0,6), 6 logical bits, 16-bit carrier, may)<br/>integer (subject bits [0,6), 6 logical bits, 16-bit carrier, must) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 4 | yes | +0x3/2B / RW / integer<br>+0x3/2B memory[0,3) / RW / integer<br>+0x3/2B map{V[0,7)->M[3,10)} / RW / integer<br>+0x3/2B map{V[0,6)->M[10,16)} / RW / integer | F0, F1, F2, F3, F4, F5, F6, F7 |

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
| `O26 (unaligned_bit_fields / V13)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (unaligned_bit_fields / op2)` |
| `O26 (unaligned_bit_fields / V13)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (unaligned_bit_fields / op2)` |
| `O14 (unaligned_bit_fields / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (unaligned_bit_fields / op2)` |
| `O14 (unaligned_bit_fields / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (unaligned_bit_fields / op2)` |
| `O26 (unaligned_bit_fields / V13)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O12 (unaligned_bit_fields / op13)` |
| `O26 (unaligned_bit_fields / V13)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O12 (unaligned_bit_fields / op13)` |
| `O14 (unaligned_bit_fields / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O12 (unaligned_bit_fields / op13)` |
| `O14 (unaligned_bit_fields / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O12 (unaligned_bit_fields / op13)` |
| `O16 (unaligned_bit_fields / V3)` | integer | 16 bits | whole value | lower alternative | none | must | - | `O2 (unaligned_bit_fields / op3)` |
| `O15 (unaligned_bit_fields / V2)` | integer | 16 bits | whole value | upper requirement | none | must | - | `O2 (unaligned_bit_fields / op3)` |
| `O17 (unaligned_bit_fields / V4)` | integer | 16 bits | whole value | lower alternative | none | must | - | `O3 (unaligned_bit_fields / op4)` |
| `O16 (unaligned_bit_fields / V3)` | integer | 16 bits | whole value | upper requirement | none | must | - | `O3 (unaligned_bit_fields / op4)` |
| `O18 (unaligned_bit_fields / V5)` | integer | 16 bits | whole value | lower alternative | none | must | - | `O4 (unaligned_bit_fields / op5)` |
| `O15 (unaligned_bit_fields / V2)` | integer | 16 bits | whole value | upper requirement | none | must | - | `O4 (unaligned_bit_fields / op5)` |
| `O19 (unaligned_bit_fields / V6)` | integer | 16 bits | whole value | lower alternative | none | must | - | `O5 (unaligned_bit_fields / op6)` |
| `O18 (unaligned_bit_fields / V5)` | integer | 16 bits | whole value | upper requirement | none | must | - | `O5 (unaligned_bit_fields / op6)` |
| `O20 (unaligned_bit_fields / V7)` | integer | 16 bits | whole value | lower alternative | none | must | - | `O6 (unaligned_bit_fields / op7)` |
| `O19 (unaligned_bit_fields / V6)` | integer | 16 bits | whole value | upper requirement | none | must | - | `O6 (unaligned_bit_fields / op7)` |
| `O21 (unaligned_bit_fields / V8)` | integer | 16 bits | whole value | lower alternative | none | must | - | `O7 (unaligned_bit_fields / op8)` |
| `O15 (unaligned_bit_fields / V2)` | integer | 16 bits | whole value | upper requirement | none | must | - | `O7 (unaligned_bit_fields / op8)` |
| `O22 (unaligned_bit_fields / V9)` | integer | 16 bits | whole value | lower alternative | none | must | - | `O8 (unaligned_bit_fields / op9)` |
| `O21 (unaligned_bit_fields / V8)` | integer | 16 bits | whole value | upper requirement | none | must | - | `O8 (unaligned_bit_fields / op9)` |
| `O14 (unaligned_bit_fields / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (unaligned_bit_fields / op2)` |
| `O14 (unaligned_bit_fields / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O12 (unaligned_bit_fields / op13)` |
| `O26 (unaligned_bit_fields / V13)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (unaligned_bit_fields / op2)` |
| `O26 (unaligned_bit_fields / V13)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (unaligned_bit_fields / op2)` |
| `O15 (unaligned_bit_fields / V2)` | integer | 16 bits | [0,3); logical view `O16 (unaligned_bit_fields / V3)` [0,3) | upper requirement | none | must | - | `O2 (unaligned_bit_fields / op3)` |
| `O23 (unaligned_bit_fields / V10)` | integer | 16 bits | [0,3); logical view `O17 (unaligned_bit_fields / V4)` [0,3) | lower alternative | none | must | - | `O9 (unaligned_bit_fields / op10)` |
| `O19 (unaligned_bit_fields / V6)` | integer | 16 bits | [0,7); logical view `O18 (unaligned_bit_fields / V5)` [0,7) | lower alternative | none | must | - | `O5 (unaligned_bit_fields / op6)` |
| `O15 (unaligned_bit_fields / V2)` | integer | 16 bits | [3,16); logical view `O18 (unaligned_bit_fields / V5)` [0,13) | upper requirement | none | must | - | `O4 (unaligned_bit_fields / op5)` |
| `O15 (unaligned_bit_fields / V2)` | integer | 16 bits | [3,10); logical view `O18 (unaligned_bit_fields / V5)` [0,7) | upper requirement | none | must | - | `O4 (unaligned_bit_fields / op5)` |
| `O18 (unaligned_bit_fields / V5)` | integer | 16 bits | [0,7); logical view `O19 (unaligned_bit_fields / V6)` [0,7) | upper requirement | none | must | - | `O5 (unaligned_bit_fields / op6)` |
| `O24 (unaligned_bit_fields / V11)` | integer | 16 bits | [3,10); logical view `O20 (unaligned_bit_fields / V7)` [0,7) | lower alternative | none | must | - | `O10 (unaligned_bit_fields / op11)` |
| `O22 (unaligned_bit_fields / V9)` | integer | 16 bits | [0,6); logical view `O21 (unaligned_bit_fields / V8)` [0,6) | lower alternative | none | must | - | `O8 (unaligned_bit_fields / op9)` |
| `O15 (unaligned_bit_fields / V2)` | integer | 16 bits | [10,16); logical view `O21 (unaligned_bit_fields / V8)` [0,6) | upper requirement | none | must | - | `O7 (unaligned_bit_fields / op8)` |
| `O25 (unaligned_bit_fields / V12)` | integer | 16 bits | [10,16); logical view `O22 (unaligned_bit_fields / V9)` [0,6) | lower alternative | none | must | - | `O11 (unaligned_bit_fields / op12)` |
| `O24 (unaligned_bit_fields / V11)` | integer | 16 bits | [0,3); logical view `O17 (unaligned_bit_fields / V4)` [0,3) | lower alternative | none | must | - | `O10 (unaligned_bit_fields / op11)` |
| `O15 (unaligned_bit_fields / V2)` | integer | 16 bits | [3,10); logical view `O19 (unaligned_bit_fields / V6)` [0,7) | upper requirement | none | must | - | `O4 (unaligned_bit_fields / op5)` |
| `O25 (unaligned_bit_fields / V12)` | integer | 16 bits | [3,10); logical view `O20 (unaligned_bit_fields / V7)` [0,7) | lower alternative | none | must | - | `O11 (unaligned_bit_fields / op12)` |
| `O25 (unaligned_bit_fields / V12)` | integer | 16 bits | [10,16); logical view `O21 (unaligned_bit_fields / V8)` [0,6) | lower alternative | none | must | - | `O11 (unaligned_bit_fields / op12)` |
| `O25 (unaligned_bit_fields / V12)` | integer | 16 bits | [0,3); logical view `O17 (unaligned_bit_fields / V4)` [0,3) | lower alternative | none | must | - | `O11 (unaligned_bit_fields / op12)` |
| `O25 (unaligned_bit_fields / V12)` | integer | 16 bits | whole value | upper requirement | none | may | - | `O1 (unaligned_bit_fields / op2)` |
| `O17 (unaligned_bit_fields / V4)` | integer | 16 bits | whole value | upper requirement | none | may | - | `O1 (unaligned_bit_fields / op2)` |
| `O20 (unaligned_bit_fields / V7)` | integer | 16 bits | whole value | upper requirement | none | may | - | `O1 (unaligned_bit_fields / op2)` |
| `O22 (unaligned_bit_fields / V9)` | integer | 16 bits | [0,6); logical view `O25 (unaligned_bit_fields / V12)` [10,16) | upper requirement | none | may | - | `O11 (unaligned_bit_fields / op12)` |
| `O24 (unaligned_bit_fields / V11)` | integer | 16 bits | [0,3); logical view `O25 (unaligned_bit_fields / V12)` [0,3) | upper requirement | none | may | - | `O11 (unaligned_bit_fields / op12)` |
| `O24 (unaligned_bit_fields / V11)` | integer | 16 bits | [3,10); logical view `O25 (unaligned_bit_fields / V12)` [3,10) | upper requirement | none | may | - | `O11 (unaligned_bit_fields / op12)` |
| `O24 (unaligned_bit_fields / V11)` | integer | 16 bits | [0,10); logical view `O25 (unaligned_bit_fields / V12)` [0,10) | upper requirement | none | may | - | `O11 (unaligned_bit_fields / op12)` |
| `O21 (unaligned_bit_fields / V8)` | integer | 16 bits | [0,6); logical view `O25 (unaligned_bit_fields / V12)` [10,16) | upper requirement | none | may | - | `O8 (unaligned_bit_fields / op9)` |
| `O23 (unaligned_bit_fields / V10)` | integer | 16 bits | [0,3); logical view `O25 (unaligned_bit_fields / V12)` [0,3) | upper requirement | none | may | - | `O10 (unaligned_bit_fields / op11)` |
| `O20 (unaligned_bit_fields / V7)` | integer | 16 bits | [0,7); logical view `O25 (unaligned_bit_fields / V12)` [3,10) | upper requirement | none | may | - | `O10 (unaligned_bit_fields / op11)` |
| `O15 (unaligned_bit_fields / V2)` | integer | 16 bits | [10,16); logical view `O25 (unaligned_bit_fields / V12)` [10,16) | upper requirement | none | may | - | `O7 (unaligned_bit_fields / op8)` |
| `O17 (unaligned_bit_fields / V4)` | integer | 16 bits | [0,3); logical view `O25 (unaligned_bit_fields / V12)` [0,3) | upper requirement | none | may | - | `O9 (unaligned_bit_fields / op10)` |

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
  O12["F0 / op13"]
  O14["F0 / V1"]
  O15["F0 / V2"]
  O16["F0 / V3"]
  O17["F0 / V4"]
  O18["F0 / V5"]
  O19["F0 / V6"]
  O20["F0 / V7"]
  O21["F0 / V8"]
  O22["F0 / V9"]
  O23["F0 / V10"]
  O24["F0 / V11"]
  O25["F0 / V12"]
  O26["F0 / V13"]
  O27["F0 / V14"]
  O28["F0 / V15"]
  O29["F0 / V16"]
  O30["F0 / V17"]
  O31["F0 / V18"]
  O32["F0 / V19"]
  O33["F0 / V20"]
  O34["F0 / V21"]
  O35["F0 / V22"]
  O36["F0 / V23"]
  O37["F0 / V24"]
  O38["F0 / V25"]
  O39["F0 / V26"]
  O26 -->|address expression / delta +3 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O14
  O26 -->|address expression / delta +3 bytes / address calculation / unspecified to unspecified / c0 / boundary O12| O14
  O15 -->|exact bits / mask / 0..3 to 0..3 / c- / boundary O2| O16
  O15 -->|exact bits / extraction / 3..16 to 0..13 / c- / boundary O4| O18
  O15 -->|exact bits / extraction / 10..16 to 0..6 / c- / boundary O7| O21
  O15 -->|exact bits / composition / 3..16 to 3..16 / c- / boundary O9| O23
  O16 -.->|computed dependency / computed / 0..3 to 0..16 / c- / boundary O3| O17
  O17 -->|exact bits / composition / 0..3 to 0..3 / c- / boundary O9| O23
  O18 -->|exact bits / mask / 0..7 to 0..7 / c- / boundary O5| O19
  O19 -.->|computed dependency / computed / 0..7 to 0..16 / c- / boundary O6| O20
  O20 -->|exact bits / composition / 0..7 to 3..10 / c- / boundary O10| O24
  O21 -->|exact bits / mask / 0..6 to 0..6 / c- / boundary O8| O22
  O22 -->|exact bits / composition / 0..6 to 10..16 / c- / boundary O11| O25
  O23 -->|exact bits / composition / 0..3 to 0..3 / c- / boundary O10| O24
  O23 -->|exact bits / composition / 10..16 to 10..16 / c- / boundary O10| O24
  O24 -->|exact bits / composition / 0..3 to 0..3 / c- / boundary O11| O25
  O24 -->|exact bits / composition / 3..10 to 3..10 / c- / boundary O11| O25
  O25 -->|exact bits / exact identity / 0..3 to 0..3 / c- / boundary O12| O12
  O25 -->|exact bits / exact identity / 10..16 to 10..16 / c- / boundary O12| O12
  O25 -->|exact bits / exact identity / 3..10 to 3..10 / c- / boundary O12| O12
  O15 -->|exact bits / extraction / 3..10 to 0..7 / c- / boundary O4| O18
  O16 -.->|computed dependency / computed / 0..3 to 0..3 / c- / boundary O3| O17
  O19 -.->|computed dependency / computed / 0..7 to 0..7 / c- / boundary O6| O20
  O24 -->|exact bits / composition / 0..10 to 0..10 / c- / boundary O11| O25
  O30 -.->|computed dependency / computed / 0..3 to 0..3 / c- / boundary O3| O17
  O30 -.->|computed dependency / computed / 0..7 to 0..7 / c- / boundary O6| O20
  O26 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O14
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O14
  O28 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O15
  O14 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O15
  O15 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O2| O16
  O29 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O2| O16
  O16 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O17
  O16 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O3| O17
  O30 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O17
  O15 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O18
  O31 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O18
  O18 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O5| O19
  O32 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O5| O19
  O19 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O6| O20
  O19 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O6| O20
  O30 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O6| O20
  O15 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O7| O21
  O33 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O7| O21
  O21 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O8| O22
  O34 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O8| O22
  O15 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O9| O23
  O17 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O9| O23
  O35 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O9| O23
  O36 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O9| O23
  O23 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O10| O24
  O20 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O10| O24
  O36 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O10| O24
  O37 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O10| O24
  O24 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O11| O25
  O22 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O11| O25
  O38 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O11| O25
  O39 -.->|computed dependency / composition / unspecified to unspecified / c- / boundary O11| O25
  O26 -->|subobject / delta +3 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O14
  O26 -->|subobject / delta +3 bytes / address calculation / unspecified to unspecified / c0 / boundary O12| O14
  O26 -->|address expression / delta +3 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O14
  O26 -->|subobject / delta +3 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O14
  O25 -.->|type assignability / unspecified / unspecified to unspecified / c- / boundary none| O15
  O17 -.->|type assignability / unspecified / unspecified to unspecified / c- / boundary none| O16
  O20 -.->|type assignability / unspecified / unspecified to unspecified / c- / boundary none| O19
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +3 bytes | address calculation | O26 | unspecified | O14 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +3 bytes | address calculation | O26 | unspecified | O14 | unspecified | 0 | `true` | must | 12 |
| exact bits | mask | O15 | [0,3) | O16 | [0,3) | - | `true` | must | 2 |
| exact bits | extraction | O15 | [3,16) | O18 | [0,13) | - | `true` | must | 4 |
| exact bits | extraction | O15 | [10,16) | O21 | [0,6) | - | `true` | must | 7 |
| exact bits | composition | O15 | [3,16) | O23 | [3,16) | - | `true` | must | 9 |
| computed dependency | computed | O16 | [0,3) | O17 | [0,16) | - | `true` | must | 3 |
| exact bits | composition | O17 | [0,3) | O23 | [0,3) | - | `true` | must | 9 |
| exact bits | mask | O18 | [0,7) | O19 | [0,7) | - | `true` | must | 5 |
| computed dependency | computed | O19 | [0,7) | O20 | [0,16) | - | `true` | must | 6 |
| exact bits | composition | O20 | [0,7) | O24 | [3,10) | - | `true` | must | 10 |
| exact bits | mask | O21 | [0,6) | O22 | [0,6) | - | `true` | must | 8 |
| exact bits | composition | O22 | [0,6) | O25 | [10,16) | - | `true` | must | 11 |
| exact bits | composition | O23 | [0,3) | O24 | [0,3) | - | `true` | must | 10 |
| exact bits | composition | O23 | [10,16) | O24 | [10,16) | - | `true` | must | 10 |
| exact bits | composition | O24 | [0,3) | O25 | [0,3) | - | `true` | must | 11 |
| exact bits | composition | O24 | [3,10) | O25 | [3,10) | - | `true` | must | 11 |
| exact bits | exact identity | O25 | [0,3) | O12 | [0,3) | - | `true` | must | 12 |
| exact bits | exact identity | O25 | [10,16) | O12 | [10,16) | - | `true` | must | 12 |
| exact bits | exact identity | O25 | [3,10) | O12 | [3,10) | - | `true` | must | 12 |
| exact bits | extraction | O15 | [3,10) | O18 | [0,7) | - | `true` | must | 4 |
| computed dependency | computed | O16 | [0,3) | O17 | [0,3) | - | `true` | must | 3 |
| computed dependency | computed | O19 | [0,7) | O20 | [0,7) | - | `true` | must | 6 |
| exact bits | composition | O24 | [0,10) | O25 | [0,10) | - | `true` | must | 11 |
| computed dependency | computed | O30 | [0,3) | O17 | [0,3) | - | `true` | must | 3 |
| computed dependency | computed | O30 | [0,7) | O20 | [0,7) | - | `true` | must | 6 |
| computed dependency | address calculation | O26 | unspecified | O14 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O27 | unspecified | O14 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O28 | unspecified | O15 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O14 | unspecified | O15 | unspecified | - | `true` | may | 1 |
| computed dependency | mask | O15 | unspecified | O16 | unspecified | - | `true` | may | 2 |
| computed dependency | mask | O29 | unspecified | O16 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O16 | unspecified | O17 | unspecified | - | `true` | may | 3 |
| semantic quantity | computed | O16 | unspecified | O17 | unspecified | - | `true` | hypothesis | 3 |
| computed dependency | computed | O30 | unspecified | O17 | unspecified | - | `true` | may | 3 |
| computed dependency | computed | O15 | unspecified | O18 | unspecified | - | `true` | may | 4 |
| computed dependency | computed | O31 | unspecified | O18 | unspecified | - | `true` | may | 4 |
| computed dependency | mask | O18 | unspecified | O19 | unspecified | - | `true` | may | 5 |
| computed dependency | mask | O32 | unspecified | O19 | unspecified | - | `true` | may | 5 |
| computed dependency | computed | O19 | unspecified | O20 | unspecified | - | `true` | may | 6 |
| semantic quantity | computed | O19 | unspecified | O20 | unspecified | - | `true` | hypothesis | 6 |
| computed dependency | computed | O30 | unspecified | O20 | unspecified | - | `true` | may | 6 |
| computed dependency | computed | O15 | unspecified | O21 | unspecified | - | `true` | may | 7 |
| computed dependency | computed | O33 | unspecified | O21 | unspecified | - | `true` | may | 7 |
| computed dependency | mask | O21 | unspecified | O22 | unspecified | - | `true` | may | 8 |
| computed dependency | mask | O34 | unspecified | O22 | unspecified | - | `true` | may | 8 |
| computed dependency | composition | O15 | unspecified | O23 | unspecified | - | `true` | may | 9 |
| computed dependency | composition | O17 | unspecified | O23 | unspecified | - | `true` | may | 9 |
| computed dependency | composition | O35 | unspecified | O23 | unspecified | - | `true` | may | 9 |
| computed dependency | composition | O36 | unspecified | O23 | unspecified | - | `true` | may | 9 |
| computed dependency | composition | O23 | unspecified | O24 | unspecified | - | `true` | may | 10 |
| computed dependency | composition | O20 | unspecified | O24 | unspecified | - | `true` | may | 10 |
| computed dependency | composition | O36 | unspecified | O24 | unspecified | - | `true` | may | 10 |
| computed dependency | composition | O37 | unspecified | O24 | unspecified | - | `true` | may | 10 |
| computed dependency | composition | O24 | unspecified | O25 | unspecified | - | `true` | may | 11 |
| computed dependency | composition | O22 | unspecified | O25 | unspecified | - | `true` | may | 11 |
| computed dependency | composition | O38 | unspecified | O25 | unspecified | - | `true` | may | 11 |
| computed dependency | composition | O39 | unspecified | O25 | unspecified | - | `true` | may | 11 |
| subobject / delta +3 bytes | address calculation | O26 | unspecified | O14 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +3 bytes | address calculation | O26 | unspecified | O14 | unspecified | 0 | `true` | must | 12 |
| address expression / delta +3 bytes | address calculation | O26 | unspecified | O14 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +3 bytes | address calculation | O26 | unspecified | O14 | unspecified | 0 | `true` | must | 0 |
| type assignability | unspecified | O25 | unspecified | O15 | unspecified | - | `true` | may | - |
| type assignability | unspecified | O17 | unspecified | O16 | unspecified | - | `true` | may | - |
| type assignability | unspecified | O20 | unspecified | O19 | unspecified | - | `true` | may | - |

## Independent machine oracle

### MUST

- Reads and writes retain logical ranges [0,3), [3,10), and [10,16) over the same two-byte access.
- The seven-bit +1 is computed influence, while INSERT preserves its exact destination placement.
- Read and write field rows point to the exact extracted and updated lane values, not a wide container.

### MAY

- These spans are packed-field candidates supported by Low P-code, not proof of a source-language declaration.

### MUST NOT

- The middle field is aligned to a byte boundary.
- The arithmetic update is an exact copy of the input field.

## Unresolved frontiers

- **unmodeled_dependency_relation** at `unaligned_bit_fields/V2` / context C0: Transparent value flow stopped before every packed-field route was resolved.
- **local_store_not_proven_reaching** at `unaligned_bit_fields/O2` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `unaligned_bit_fields/O2` / G0 / context C0 / bits [10,16): No proven set of local or interprocedural STORE fragments could be mapped exactly to the packed LOAD container.
- **local_store_not_proven_reaching** at `unaligned_bit_fields/O2` / G0 / context C0 / bits [3,10): No proven set of local or interprocedural STORE fragments could be mapped exactly to the packed LOAD container.
- **local_store_not_proven_reaching** at `unaligned_bit_fields/O2` / G0 / context C0 / bits [0,3): No proven set of local or interprocedural STORE fragments could be mapped exactly to the packed LOAD container.
