# S1_8PacketOverlayLayouts

This parser reads a 16-bit opcode at +0x02, then reads the same payload start at +0x04 as four bytes under opcode 5 or eight bytes under opcode 6. The aggregate observed shape is only an evidence envelope over those branch-qualified views; it does not say both payload widths coexist in one runtime layout. The observations can describe packet variants, a tagged union, or a network-buffer parser equally well; machine evidence alone does not select a C++ class hierarchy or prove that the bytes were allocated as an object.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `s1-8-packet-overlay-layouts-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 1 / 15 / 19 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 42 / 3 / 44 / 0 |
| Source instructions / exact encodings / observed bytes | 5 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `s1_8_packet_overlay` | 0 / 5 | 0 B | partial | `unavailable` | 0 |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function s1_8_packet_overlay

Entry: `ram:0x825000`; graph revision: 1; operations: 15; values: 19.

### Independent source-model oracle

```c
uint64_t parse_packet(const unsigned char *bytes) {
    uint16_t opcode = read_u16(bytes + 0x02);
    if (opcode == 5) return read_u32(bytes + 0x04);
    if (opcode == 6) return read_u64(bytes + 0x04);
    return 0;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x825000 | 0 | INT_ADD | unique:0x825100:8 | register:0x8:8, const:0x2:8 |
| ram:0x825000 | 1 | LOAD | unique:0x825108:2 | const:0x1:8, unique:0x825100:8 |
| ram:0x825000 | 2 | INT_EQUAL | unique:0x82510a:1 | unique:0x825108:2, const:0x5:2 |
| ram:0x825000 | 3 | CBRANCH | - | const:0x825010:8, unique:0x82510a:1 |
| ram:0x825001 | 0 | INT_EQUAL | unique:0x82510b:1 | unique:0x825108:2, const:0x6:2 |
| ram:0x825001 | 1 | CBRANCH | - | const:0x825020:8, unique:0x82510b:1 |
| ram:0x825002 | 0 | RETURN | - | const:0x0:8 |
| ram:0x825010 | 0 | INT_ADD | unique:0x825110:8 | register:0x8:8, const:0x4:8 |
| ram:0x825010 | 1 | LOAD | unique:0x825118:4 | const:0x1:8, unique:0x825110:8 |
| ram:0x825010 | 2 | COPY | register:0x0:4 | unique:0x825118:4 |
| ram:0x825010 | 3 | RETURN | - | const:0x0:8 |
| ram:0x825020 | 0 | INT_ADD | unique:0x825120:8 | register:0x8:8, const:0x4:8 |
| ram:0x825020 | 1 | LOAD | unique:0x825128:8 | const:0x1:8, unique:0x825120:8 |
| ram:0x825020 | 2 | COPY | register:0x0:8 | unique:0x825128:8 |
| ram:0x825020 | 3 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  B_F0_5["block 5"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_4
  B_F0_1 -->|e3 / guarded| B_F0_2
  B_F0_2 -->|e4 / guarded| B_F0_5
  B_F0_2 -->|e5 / guarded| B_F0_3
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 4 | `value:v2[unique:8540424:2] == const:5:2` | no |
| 3 | 1 | 2 | `value:v2[unique:8540424:2] != const:5:2` | no |
| 4 | 2 | 5 | `value:v2[unique:8540424:2] == const:6:2` | no |
| 5 | 2 | 3 | `value:v2[unique:8540424:2] != const:6:2` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 2 bytes | read | 2 | no |
| 2 | 9 | 4 bytes | read | 4 | no |
| 3 | 13 | 8 bytes | read | 4 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O20 (F0/V6), O21 (F0/V7) |
| 1 | O23 (F0/V9), O24 (F0/V10) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O20, O21 | `copy.same-width.bits.v1` |
| 1 | O23, O24 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 2 | 2 bytes | whole access |  | read | integer (16 bits, must) | `true` | must | machine observation |
| G0 | 4 | 4 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v2[unique:slot1:2] == const:5:2)` | must | machine observation |
| G0 | 4 | 8 bytes | whole access |  | read | unknown (no typed use) | `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 3 | yes | +0x2/2B / R / integer<br>+0x4/4B / R<br>+0x4/8B / R | F0, F1, F2 |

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
| `O25 (s1_8_packet_overlay / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (s1_8_packet_overlay / op2)` |
| `O25 (s1_8_packet_overlay / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (s1_8_packet_overlay / op2)` |
| `O15 (s1_8_packet_overlay / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (s1_8_packet_overlay / op2)` |
| `O15 (s1_8_packet_overlay / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (s1_8_packet_overlay / op2)` |
| `O25 (s1_8_packet_overlay / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:2] == const:5:2)` | `O8 (s1_8_packet_overlay / op9)` |
| `O25 (s1_8_packet_overlay / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:2] == const:5:2)` | `O8 (s1_8_packet_overlay / op9)` |
| `O19 (s1_8_packet_overlay / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:2] == const:5:2)` | `O8 (s1_8_packet_overlay / op9)` |
| `O19 (s1_8_packet_overlay / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:2] == const:5:2)` | `O8 (s1_8_packet_overlay / op9)` |
| `O25 (s1_8_packet_overlay / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | `O12 (s1_8_packet_overlay / op13)` |
| `O25 (s1_8_packet_overlay / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | `O12 (s1_8_packet_overlay / op13)` |
| `O22 (s1_8_packet_overlay / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | `O12 (s1_8_packet_overlay / op13)` |
| `O22 (s1_8_packet_overlay / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | `O12 (s1_8_packet_overlay / op13)` |
| `O17 (s1_8_packet_overlay / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O2 (s1_8_packet_overlay / op3)` |
| `O16 (s1_8_packet_overlay / V2)` | integer | 16 bits | whole value | upper requirement | none | must | - | `O2 (s1_8_packet_overlay / op3)` |
| `O17 (s1_8_packet_overlay / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O3 (s1_8_packet_overlay / op4)` |
| `O18 (s1_8_packet_overlay / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O4 (s1_8_packet_overlay / op5)` |
| `O16 (s1_8_packet_overlay / V2)` | integer | 16 bits | whole value | upper requirement | none | must | - | `O4 (s1_8_packet_overlay / op5)` |
| `O18 (s1_8_packet_overlay / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O5 (s1_8_packet_overlay / op6)` |
| `O15 (s1_8_packet_overlay / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (s1_8_packet_overlay / op2)` |
| `O19 (s1_8_packet_overlay / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v2[unique:slot1:2] == const:5:2)` | `O8 (s1_8_packet_overlay / op9)` |
| `O22 (s1_8_packet_overlay / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | `O12 (s1_8_packet_overlay / op13)` |
| `O25 (s1_8_packet_overlay / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (s1_8_packet_overlay / op2)` |
| `O25 (s1_8_packet_overlay / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v2[unique:slot1:2] == const:5:2)` | `O8 (s1_8_packet_overlay / op9)` |
| `O25 (s1_8_packet_overlay / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | `O12 (s1_8_packet_overlay / op13)` |
| `O15 (s1_8_packet_overlay / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:2] == const:5:2)` | `O0 (s1_8_packet_overlay / op1)` |
| `O15 (s1_8_packet_overlay / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | `O0 (s1_8_packet_overlay / op1)` |
| `O19 (s1_8_packet_overlay / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `(true && value:v2[unique:slot1:2] == const:5:2)` | `O7 (s1_8_packet_overlay / op8)` |
| `O19 (s1_8_packet_overlay / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C6 / `(true && value:v2[unique:slot1:2] == const:5:2)` | `O7 (s1_8_packet_overlay / op8)` |
| `O19 (s1_8_packet_overlay / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `(((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)) && ((true && value:v2[unique:slot1:2] == const:5:2))` | `O7 (s1_8_packet_overlay / op8)` |
| `O22 (s1_8_packet_overlay / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C9 / `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | `O11 (s1_8_packet_overlay / op12)` |
| `O22 (s1_8_packet_overlay / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C10 / `((true && value:v2[unique:slot1:2] == const:5:2)) && (((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2))` | `O11 (s1_8_packet_overlay / op12)` |
| `O22 (s1_8_packet_overlay / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C11 / `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | `O11 (s1_8_packet_overlay / op12)` |
| `O25 (s1_8_packet_overlay / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `(true && value:v2[unique:slot1:2] == const:5:2)` | `O7 (s1_8_packet_overlay / op8)` |
| `O25 (s1_8_packet_overlay / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C6 / `(true && value:v2[unique:slot1:2] == const:5:2)` | `O7 (s1_8_packet_overlay / op8)` |
| `O25 (s1_8_packet_overlay / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `(((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)) && ((true && value:v2[unique:slot1:2] == const:5:2))` | `O7 (s1_8_packet_overlay / op8)` |
| `O25 (s1_8_packet_overlay / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C9 / `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | `O11 (s1_8_packet_overlay / op12)` |
| `O25 (s1_8_packet_overlay / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C10 / `((true && value:v2[unique:slot1:2] == const:5:2)) && (((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2))` | `O11 (s1_8_packet_overlay / op12)` |
| `O25 (s1_8_packet_overlay / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C11 / `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | `O11 (s1_8_packet_overlay / op12)` |
| `O25 (s1_8_packet_overlay / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `(true && value:v2[unique:slot1:2] == const:5:2)` | `O7 (s1_8_packet_overlay / op8)` |
| `O25 (s1_8_packet_overlay / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C6 / `(true && value:v2[unique:slot1:2] == const:5:2)` | `O7 (s1_8_packet_overlay / op8)` |
| `O25 (s1_8_packet_overlay / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C7 / `(((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)) && ((true && value:v2[unique:slot1:2] == const:5:2))` | `O7 (s1_8_packet_overlay / op8)` |
| `O25 (s1_8_packet_overlay / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C9 / `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | `O11 (s1_8_packet_overlay / op12)` |
| `O25 (s1_8_packet_overlay / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C10 / `((true && value:v2[unique:slot1:2] == const:5:2)) && (((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2))` | `O11 (s1_8_packet_overlay / op12)` |
| `O25 (s1_8_packet_overlay / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C11 / `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | `O11 (s1_8_packet_overlay / op12)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e2 | `==` | O16 (16) | O28 (16) | O2 | may |
| C2 | 0 | yes | F0 | - | B1 | e3 | `!=` | O16 (16) | O28 (16) | O2 | may |
| C2 | 0 | yes | F0 | - | B2 | e4 | `==` | O16 (16) | O30 (16) | O4 | may |
| C4 | 0 | yes | F0 | - | B1 | e2 | `==` | O16 (16) | O28 (16) | O2 | may |
| C5 | 0 | yes | F0 | - | B1 | e2 | `==` | O16 (16) | O28 (16) | O2 | may |
| C6 | 0 | yes | F0 | - | B1 | e2 | `==` | O16 (16) | O28 (16) | O2 | may |
| C7 | 0 | yes | F0 | - | B1 | e3 | `!=` | O16 (16) | O28 (16) | O2 | may |
| C7 | 0 | yes | F0 | - | B2 | e4 | `==` | O16 (16) | O30 (16) | O4 | may |
| C7 | 0 | yes | F0 | - | B1 | e2 | `==` | O16 (16) | O28 (16) | O2 | may |
| C8 | 0 | yes | F0 | - | B1 | e3 | `!=` | O16 (16) | O28 (16) | O2 | may |
| C8 | 0 | yes | F0 | - | B2 | e4 | `==` | O16 (16) | O30 (16) | O4 | may |
| C9 | 0 | yes | F0 | - | B1 | e3 | `!=` | O16 (16) | O28 (16) | O2 | may |
| C9 | 0 | yes | F0 | - | B2 | e4 | `==` | O16 (16) | O30 (16) | O4 | may |
| C10 | 0 | yes | F0 | - | B1 | e2 | `==` | O16 (16) | O28 (16) | O2 | may |
| C10 | 0 | yes | F0 | - | B1 | e3 | `!=` | O16 (16) | O28 (16) | O2 | may |
| C10 | 0 | yes | F0 | - | B2 | e4 | `==` | O16 (16) | O30 (16) | O4 | may |
| C11 | 0 | yes | F0 | - | B1 | e3 | `!=` | O16 (16) | O28 (16) | O2 | may |
| C11 | 0 | yes | F0 | - | B2 | e4 | `==` | O16 (16) | O30 (16) | O4 | may |
| C12 | 0 | yes | F0 | O25 | B1 | e2 | `==` | O16 (16) | O28 (16) | O2 | may |
| C13 | 0 | yes | F0 | O25 | B1 | e3 | `!=` | O16 (16) | O28 (16) | O2 | may |
| C13 | 0 | yes | F0 | O25 | B2 | e4 | `==` | O16 (16) | O30 (16) | O4 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O15["F0 / V1"]
  O16["F0 / V2"]
  O17["F0 / V3"]
  O18["F0 / V4"]
  O19["F0 / V5"]
  O20["F0 / V6"]
  O21["F0 / V7"]
  O22["F0 / V8"]
  O23["F0 / V9"]
  O24["F0 / V10"]
  O25["F0 / V11"]
  O26["F0 / V12"]
  O27["F0 / V13"]
  O28["F0 / V14"]
  O30["F0 / V16"]
  O33["F0 / V19"]
  O25 -->|address expression / delta +2 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O15
  O25 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O19
  O25 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c2 / boundary O12| O22
  O25 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O15
  O26 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O15
  O27 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O16
  O15 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O16
  O16 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O17
  O28 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O17
  O16 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O18
  O30 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O4| O18
  O25 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O19
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O19
  O27 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O20
  O19 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O20
  O20 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O9| O21
  O25 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O22
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O22
  O27 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O23
  O22 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O23
  O23 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O13| O24
  O25 -->|subobject / delta +2 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O15
  O25 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O19
  O25 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c2 / boundary O12| O22
  O25 -->|address expression / delta +2 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O15
  O25 -->|address expression / delta +2 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O15
  O25 -->|address expression / delta +2 bytes / address calculation / unspecified to unspecified / c2 / boundary O0| O15
  O25 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c5 / boundary O7| O19
  O25 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c6 / boundary O7| O19
  O25 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c7 / boundary O7| O19
  O25 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c9 / boundary O11| O22
  O25 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c10 / boundary O11| O22
  O25 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c11 / boundary O11| O22
  O25 -->|subobject / delta +2 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O15
  O25 -->|subobject / delta +2 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O15
  O25 -->|subobject / delta +2 bytes / address calculation / unspecified to unspecified / c2 / boundary O0| O15
  O25 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c5 / boundary O7| O19
  O25 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c6 / boundary O7| O19
  O25 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c7 / boundary O7| O19
  O25 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c9 / boundary O11| O22
  O25 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c10 / boundary O11| O22
  O25 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c11 / boundary O11| O22
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +2 bytes | address calculation | O25 | unspecified | O15 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +4 bytes | address calculation | O25 | unspecified | O19 | unspecified | 1 | `(true && value:v2[unique:slot1:2] == const:5:2)` | must | 8 |
| address expression / delta +4 bytes | address calculation | O25 | unspecified | O22 | unspecified | 2 | `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | must | 12 |
| computed dependency | address calculation | O25 | unspecified | O15 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O26 | unspecified | O15 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O27 | unspecified | O16 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O15 | unspecified | O16 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O16 | unspecified | O17 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O28 | unspecified | O17 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O16 | unspecified | O18 | unspecified | - | `true` | may | 4 |
| computed dependency | computed | O30 | unspecified | O18 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O25 | unspecified | O19 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O33 | unspecified | O19 | unspecified | - | `true` | may | 7 |
| computed dependency | memory load | O27 | unspecified | O20 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O19 | unspecified | O20 | unspecified | - | `true` | may | 8 |
| exact bits | exact identity | O20 | [0,32) | O21 | [0,32) | - | `true` | must | 9 |
| computed dependency | address calculation | O25 | unspecified | O22 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O33 | unspecified | O22 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O27 | unspecified | O23 | unspecified | - | `true` | may | 12 |
| computed dependency | memory load | O22 | unspecified | O23 | unspecified | - | `true` | may | 12 |
| exact bits | exact identity | O23 | [0,64) | O24 | [0,64) | - | `true` | must | 13 |
| subobject / delta +2 bytes | address calculation | O25 | unspecified | O15 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +4 bytes | address calculation | O25 | unspecified | O19 | unspecified | 1 | `(true && value:v2[unique:slot1:2] == const:5:2)` | must | 8 |
| subobject / delta +4 bytes | address calculation | O25 | unspecified | O22 | unspecified | 2 | `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | must | 12 |
| address expression / delta +2 bytes | address calculation | O25 | unspecified | O15 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +2 bytes | address calculation | O25 | unspecified | O15 | unspecified | 1 | `(true && value:v2[unique:slot1:2] == const:5:2)` | must | 0 |
| address expression / delta +2 bytes | address calculation | O25 | unspecified | O15 | unspecified | 2 | `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | must | 0 |
| address expression / delta +4 bytes | address calculation | O25 | unspecified | O19 | unspecified | 5 | `(true && value:v2[unique:slot1:2] == const:5:2)` | must | 7 |
| address expression / delta +4 bytes | address calculation | O25 | unspecified | O19 | unspecified | 6 | `(true && value:v2[unique:slot1:2] == const:5:2)` | must | 7 |
| address expression / delta +4 bytes | address calculation | O25 | unspecified | O19 | unspecified | 7 | `(((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)) && ((true && value:v2[unique:slot1:2] == const:5:2))` | must | 7 |
| address expression / delta +4 bytes | address calculation | O25 | unspecified | O22 | unspecified | 9 | `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | must | 11 |
| address expression / delta +4 bytes | address calculation | O25 | unspecified | O22 | unspecified | 10 | `((true && value:v2[unique:slot1:2] == const:5:2)) && (((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2))` | must | 11 |
| address expression / delta +4 bytes | address calculation | O25 | unspecified | O22 | unspecified | 11 | `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | must | 11 |
| subobject / delta +2 bytes | address calculation | O25 | unspecified | O15 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +2 bytes | address calculation | O25 | unspecified | O15 | unspecified | 1 | `(true && value:v2[unique:slot1:2] == const:5:2)` | must | 0 |
| subobject / delta +2 bytes | address calculation | O25 | unspecified | O15 | unspecified | 2 | `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | must | 0 |
| subobject / delta +4 bytes | address calculation | O25 | unspecified | O19 | unspecified | 5 | `(true && value:v2[unique:slot1:2] == const:5:2)` | must | 7 |
| subobject / delta +4 bytes | address calculation | O25 | unspecified | O19 | unspecified | 6 | `(true && value:v2[unique:slot1:2] == const:5:2)` | must | 7 |
| subobject / delta +4 bytes | address calculation | O25 | unspecified | O19 | unspecified | 7 | `(((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)) && ((true && value:v2[unique:slot1:2] == const:5:2))` | must | 7 |
| subobject / delta +4 bytes | address calculation | O25 | unspecified | O22 | unspecified | 9 | `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | must | 11 |
| subobject / delta +4 bytes | address calculation | O25 | unspecified | O22 | unspecified | 10 | `((true && value:v2[unique:slot1:2] == const:5:2)) && (((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2))` | must | 11 |
| subobject / delta +4 bytes | address calculation | O25 | unspecified | O22 | unspecified | 11 | `((true && value:v2[unique:slot1:2] != const:5:2) && value:v2[unique:slot1:2] == const:6:2)` | must | 11 |

## Independent machine oracle

### MUST

- The +0x02/2-byte opcode LOAD is the exact predicate subject for both guarded payload paths.
- The opcode 5 route reads +0x04/4 bytes; the opcode 6 route reads +0x04/8 bytes, and the latter also retains the preceding not-equal fallthrough predicate.
- The compact observed shape preserves both overlapping physical spans while source field rows keep their separate contexts.

### MAY

- A tagged union, discriminated packet family, or network byte-buffer parser remains a viable explanation.

### MUST NOT

- Do not infer C++ inheritance, polymorphism, a vptr, a source allocation boundary, or SameType between the four-byte and eight-byte contents.

## Unresolved frontiers

No unresolved frontiers were returned.
