# PackedUnalignedOverlapRetainsByteSpans

A little-endian packed wire view retains each unaligned byte span even when a wide read overlaps them. A masked flags use selects bits [2,5), and a second function reads one eight-byte floating view or two four-byte integer lanes under complete mutually exclusive branch contexts.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `S1.12_packed_wire_and_overlap_views_v1` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 2 / 37 / 46 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 8 / 1 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 94 / 9 / 109 / 0 |
| Source instructions / exact encodings / observed bytes | 4 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `fx_packed_read` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `fx_union_views` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `fx_packed_read` at `ram:0x830000` | little-endian | unknown | unknown |
| `fx_union_views` at `ram:0x831000` | little-endian | unknown | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function fx_packed_read

Entry: `ram:0x830000`; graph revision: 1; operations: 22; values: 28.

### Independent source-model oracle

```c
struct fx_PackedWire {
    unsigned char opcode;       // +0
    unsigned short size_le;     // +1, unaligned
    unsigned char flags;        // +3
    unsigned int payload_bits;  // +4
};
unsigned long long fx_packed_read(fx_PackedWire *p) {
    unsigned char kind = read8((char *)p + 0);
    unsigned short len = read16_unaligned((char *)p + 1);
    unsigned char state = (read8((char *)p + 3) >> 2) & 7;
    unsigned int payload = read32((char *)p + 4);
    unsigned long long raw = read64((char *)p + 0);
    return raw + kind + len + state + payload;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x830000 | 0 | INT_ADD | unique:0x830100:8 | register:0x8:8, const:0x0:8 |
| ram:0x830000 | 1 | LOAD | unique:0x830108:1 | const:0x1:8, unique:0x830100:8 |
| ram:0x830000 | 2 | INT_ADD | unique:0x830110:8 | register:0x8:8, const:0x1:8 |
| ram:0x830000 | 3 | LOAD | unique:0x830118:2 | const:0x1:8, unique:0x830110:8 |
| ram:0x830000 | 4 | INT_ADD | unique:0x830120:8 | register:0x8:8, const:0x3:8 |
| ram:0x830000 | 5 | LOAD | unique:0x830128:1 | const:0x1:8, unique:0x830120:8 |
| ram:0x830000 | 6 | INT_RIGHT | unique:0x830130:1 | unique:0x830128:1, const:0x2:1 |
| ram:0x830000 | 7 | INT_AND | unique:0x830138:1 | unique:0x830130:1, const:0x7:1 |
| ram:0x830000 | 8 | INT_ADD | unique:0x830140:8 | register:0x8:8, const:0x4:8 |
| ram:0x830000 | 9 | LOAD | unique:0x830148:4 | const:0x1:8, unique:0x830140:8 |
| ram:0x830000 | 10 | INT_ADD | unique:0x830150:8 | register:0x8:8, const:0x0:8 |
| ram:0x830000 | 11 | LOAD | unique:0x830158:8 | const:0x1:8, unique:0x830150:8 |
| ram:0x830000 | 12 | INT_ZEXT | unique:0x830160:4 | unique:0x830108:1 |
| ram:0x830000 | 13 | INT_ZEXT | unique:0x830168:4 | unique:0x830118:2 |
| ram:0x830000 | 14 | INT_ZEXT | unique:0x830170:4 | unique:0x830138:1 |
| ram:0x830000 | 15 | INT_ADD | unique:0x830178:4 | unique:0x830160:4, unique:0x830168:4 |
| ram:0x830000 | 16 | INT_ADD | unique:0x830180:4 | unique:0x830178:4, unique:0x830170:4 |
| ram:0x830000 | 17 | INT_ADD | unique:0x830188:4 | unique:0x830180:4, unique:0x830148:4 |
| ram:0x830000 | 18 | INT_ZEXT | unique:0x830190:8 | unique:0x830188:4 |
| ram:0x830000 | 19 | INT_ADD | unique:0x830198:8 | unique:0x830158:8, unique:0x830190:8 |
| ram:0x830000 | 20 | COPY | register:0x0:8 | unique:0x830198:8 |
| ram:0x830000 | 21 | RETURN | - | register:0x0:8 |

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
| 1 | 2 | 1 bytes | read | 0 | no |
| 2 | 4 | 2 bytes | read | 1 | no |
| 3 | 6 | 1 bytes | read | 3 | no |
| 4 | 10 | 4 bytes | read | 4 | no |
| 5 | 12 | 8 bytes | read | 0 | no |

## Function fx_union_views

Entry: `ram:0x831000`; graph revision: 2; operations: 15; values: 18.

### Independent source-model oracle

```c
struct fx_OverlappedValue { unsigned long long raw; };
unsigned long long fx_union_views(const void *p, bool as_float) {
    if (as_float) {
        double value = read_f64(p);
        return bit_cast<unsigned long long>(value + 0.0);
    } else {
        unsigned int low = read32(p);
        unsigned int high = read32((const char *)p + 4);
        return low + high;
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x831000 | 0 | INT_NOTEQUAL | unique:0x831100:1 | register:0x10:8, const:0x0:8 |
| ram:0x831000 | 1 | CBRANCH | - | const:0x831010:8, unique:0x831100:1 |
| ram:0x831001 | 0 | INT_ADD | unique:0x831108:8 | register:0x8:8, const:0x0:8 |
| ram:0x831001 | 1 | LOAD | unique:0x831110:4 | const:0x1:8, unique:0x831108:8 |
| ram:0x831001 | 2 | INT_ADD | unique:0x831118:8 | register:0x8:8, const:0x4:8 |
| ram:0x831001 | 3 | LOAD | unique:0x831120:4 | const:0x1:8, unique:0x831118:8 |
| ram:0x831001 | 4 | INT_ADD | unique:0x831128:4 | unique:0x831110:4, unique:0x831120:4 |
| ram:0x831001 | 5 | INT_ZEXT | unique:0x831130:8 | unique:0x831128:4 |
| ram:0x831001 | 6 | COPY | register:0x0:8 | unique:0x831130:8 |
| ram:0x831001 | 7 | RETURN | - | register:0x0:8 |
| ram:0x831010 | 0 | INT_ADD | unique:0x831138:8 | register:0x8:8, const:0x0:8 |
| ram:0x831010 | 1 | LOAD | unique:0x831140:8 | const:0x1:8, unique:0x831138:8 |
| ram:0x831010 | 2 | FLOAT_ADD | unique:0x831148:8 | unique:0x831140:8, const:0x0:8 |
| ram:0x831010 | 3 | COPY | register:0x100:8 | unique:0x831148:8 |
| ram:0x831010 | 4 | RETURN | - | register:0x100:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F1([function entry])
  B_F1_1["block 1"]
  B_F1_2["block 2"]
  B_F1_3["block 3"]
  ENTRY_F1 -->|entry e1| B_F1_1
  B_F1_1 -->|e2 / guarded| B_F1_3
  B_F1_1 -->|e3 / guarded| B_F1_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `register:16:8 != const:0:8` | no |
| 3 | 1 | 2 | `register:16:8 == const:0:8` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 4 | 4 bytes | read | 0 | no |
| 2 | 6 | 4 bytes | read | 4 | no |
| 3 | 12 | 8 bytes | read | 0 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O41 (F0/V20), O42 (F0/V21) |
| 1 | O71 (F1/V7), O72 (F1/V8) |
| 2 | O75 (F1/V11), O76 (F1/V12) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O41, O42 | `copy.same-width.bits.v1` |
| 1 | O71, O72 | `copy.same-width.bits.v1` |
| 2 | O74, O75, O76 | `copy.same-width.bits.v1`, `float.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 0 | 1 bytes | whole access |  | read | integer (8 bits, must) | `true` | must | machine observation |
| G0 | 0 | 8 bytes | whole access |  | read | integer (64 bits, must) | `true` | must | machine observation |
| G0 | 1 | 2 bytes | whole access |  | read | integer (16 bits, must) | `true` | must | machine observation |
| G0 | 3 | 1 bytes | whole access |  | read | integer (8 bits, must)<br/>integer (subject bits [2,5), 32 bits, must)<br/>integer (subject bits [2,5), 8 bits, must)<br/>integer (subject bits [2,8), 8 bits, must) | `true` | must | machine observation |
| G0 | 3 | 1 bytes | value[0,3) -> memory[2,5) |  | read | integer (3 logical bits, 32-bit carrier, must)<br/>integer (subject bits [0,3), 3 logical bits, 8-bit carrier, must) | `true` | must | machine observation |
| G0 | 4 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G1 | 0 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(true && register:16:8 == const:0:8)` | must | machine observation |
| G1 | 0 | 8 bytes | whole access |  | read | floating point (64 bits, must) | `(true && register:16:8 != const:0:8)` | must | machine observation |
| G1 | 4 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(true && register:16:8 == const:0:8)` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 6 | yes | +0x0/1B / R / integer<br>+0x0/8B / R / integer<br>+0x1/2B / R / integer<br>+0x3/1B / R / integer<br>+0x3/1B map{V[0,3)->M[2,5)} / R / integer<br>+0x4/4B / R / integer | F0, F1, F2, F3, F4, F8 |
| S1 | G1 | 3 | yes | +0x0/4B / R / integer<br>+0x0/8B / R / floating point<br>+0x4/4B / R / integer | F5, F6, F7 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O43 (fx_packed_read / V22)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (fx_packed_read / op2)` |
| `O43 (fx_packed_read / V22)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (fx_packed_read / op2)` |
| `O22 (fx_packed_read / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (fx_packed_read / op2)` |
| `O22 (fx_packed_read / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (fx_packed_read / op2)` |
| `O43 (fx_packed_read / V22)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (fx_packed_read / op4)` |
| `O43 (fx_packed_read / V22)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (fx_packed_read / op4)` |
| `O24 (fx_packed_read / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O3 (fx_packed_read / op4)` |
| `O24 (fx_packed_read / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O3 (fx_packed_read / op4)` |
| `O43 (fx_packed_read / V22)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O5 (fx_packed_read / op6)` |
| `O43 (fx_packed_read / V22)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O5 (fx_packed_read / op6)` |
| `O26 (fx_packed_read / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O5 (fx_packed_read / op6)` |
| `O26 (fx_packed_read / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O5 (fx_packed_read / op6)` |
| `O43 (fx_packed_read / V22)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O9 (fx_packed_read / op10)` |
| `O43 (fx_packed_read / V22)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O9 (fx_packed_read / op10)` |
| `O30 (fx_packed_read / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O9 (fx_packed_read / op10)` |
| `O30 (fx_packed_read / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O9 (fx_packed_read / op10)` |
| `O43 (fx_packed_read / V22)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O11 (fx_packed_read / op12)` |
| `O43 (fx_packed_read / V22)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O11 (fx_packed_read / op12)` |
| `O32 (fx_packed_read / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O11 (fx_packed_read / op12)` |
| `O32 (fx_packed_read / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O11 (fx_packed_read / op12)` |
| `O80 (fx_union_views / V16)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:8 == const:0:8)` | `O53 (fx_union_views / op4)` |
| `O80 (fx_union_views / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:8 == const:0:8)` | `O53 (fx_union_views / op4)` |
| `O66 (fx_union_views / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:8 == const:0:8)` | `O53 (fx_union_views / op4)` |
| `O66 (fx_union_views / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:8 == const:0:8)` | `O53 (fx_union_views / op4)` |
| `O80 (fx_union_views / V16)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:8 == const:0:8)` | `O55 (fx_union_views / op6)` |
| `O80 (fx_union_views / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:8 == const:0:8)` | `O55 (fx_union_views / op6)` |
| `O68 (fx_union_views / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && register:16:8 == const:0:8)` | `O55 (fx_union_views / op6)` |
| `O68 (fx_union_views / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && register:16:8 == const:0:8)` | `O55 (fx_union_views / op6)` |
| `O80 (fx_union_views / V16)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(true && register:16:8 != const:0:8)` | `O61 (fx_union_views / op12)` |
| `O80 (fx_union_views / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `(true && register:16:8 != const:0:8)` | `O61 (fx_union_views / op12)` |
| `O73 (fx_union_views / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(true && register:16:8 != const:0:8)` | `O61 (fx_union_views / op12)` |
| `O73 (fx_union_views / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `(true && register:16:8 != const:0:8)` | `O61 (fx_union_views / op12)` |
| `O28 (fx_packed_read / V7)` | integer | 8 bits | whole value | lower alternative | none | must | - | `O6 (fx_packed_read / op7)` |
| `O27 (fx_packed_read / V6)` | integer | 8 bits | whole value | upper requirement | none | must | - | `O6 (fx_packed_read / op7)` |
| `O29 (fx_packed_read / V8)` | integer | 8 bits | whole value | lower alternative | none | must | - | `O7 (fx_packed_read / op8)` |
| `O28 (fx_packed_read / V7)` | integer | 8 bits | whole value | upper requirement | none | must | - | `O7 (fx_packed_read / op8)` |
| `O34 (fx_packed_read / V13)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O12 (fx_packed_read / op13)` |
| `O23 (fx_packed_read / V2)` | integer | 8 bits | whole value | upper requirement | none | must | - | `O12 (fx_packed_read / op13)` |
| `O35 (fx_packed_read / V14)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O13 (fx_packed_read / op14)` |
| `O25 (fx_packed_read / V4)` | integer | 16 bits | whole value | upper requirement | none | must | - | `O13 (fx_packed_read / op14)` |
| `O36 (fx_packed_read / V15)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O14 (fx_packed_read / op15)` |
| `O29 (fx_packed_read / V8)` | integer | 8 bits | whole value | upper requirement | none | must | - | `O14 (fx_packed_read / op15)` |
| `O37 (fx_packed_read / V16)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O15 (fx_packed_read / op16)` |
| `O34 (fx_packed_read / V13)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O15 (fx_packed_read / op16)` |
| `O35 (fx_packed_read / V14)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O15 (fx_packed_read / op16)` |
| `O38 (fx_packed_read / V17)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O16 (fx_packed_read / op17)` |
| `O37 (fx_packed_read / V16)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O16 (fx_packed_read / op17)` |
| `O36 (fx_packed_read / V15)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O16 (fx_packed_read / op17)` |
| `O39 (fx_packed_read / V18)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O17 (fx_packed_read / op18)` |
| `O38 (fx_packed_read / V17)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O17 (fx_packed_read / op18)` |
| `O31 (fx_packed_read / V10)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O17 (fx_packed_read / op18)` |
| `O40 (fx_packed_read / V19)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O18 (fx_packed_read / op19)` |
| `O39 (fx_packed_read / V18)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O18 (fx_packed_read / op19)` |
| `O41 (fx_packed_read / V20)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O19 (fx_packed_read / op20)` |
| `O33 (fx_packed_read / V12)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O19 (fx_packed_read / op20)` |
| `O40 (fx_packed_read / V19)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O19 (fx_packed_read / op20)` |
| `O65 (fx_union_views / V1)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O50 (fx_union_views / op1)` |
| `O77 (fx_union_views / V13)` | integer | 64 bits | whole value | upper requirement | none | must | - | `O50 (fx_union_views / op1)` |
| `O65 (fx_union_views / V1)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O51 (fx_union_views / op2)` |
| `O70 (fx_union_views / V6)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O56 (fx_union_views / op7)` |
| `O67 (fx_union_views / V3)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O56 (fx_union_views / op7)` |
| `O69 (fx_union_views / V5)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O56 (fx_union_views / op7)` |
| `O71 (fx_union_views / V7)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O57 (fx_union_views / op8)` |
| `O70 (fx_union_views / V6)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O57 (fx_union_views / op8)` |
| `O75 (fx_union_views / V11)` | floating point | 64 bits | whole value | lower alternative | none | must | - | `O62 (fx_union_views / op13)` |
| `O74 (fx_union_views / V10)` | floating point | 64 bits | whole value | upper requirement | none | must | - | `O62 (fx_union_views / op13)` |
| `O22 (fx_packed_read / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (fx_packed_read / op2)` |
| `O24 (fx_packed_read / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O3 (fx_packed_read / op4)` |
| `O26 (fx_packed_read / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O5 (fx_packed_read / op6)` |
| `O30 (fx_packed_read / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O9 (fx_packed_read / op10)` |
| `O32 (fx_packed_read / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O11 (fx_packed_read / op12)` |
| `O66 (fx_union_views / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && register:16:8 == const:0:8)` | `O53 (fx_union_views / op4)` |
| `O68 (fx_union_views / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && register:16:8 == const:0:8)` | `O55 (fx_union_views / op6)` |
| `O73 (fx_union_views / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `(true && register:16:8 != const:0:8)` | `O61 (fx_union_views / op12)` |
| `O43 (fx_packed_read / V22)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (fx_packed_read / op2)` |
| `O80 (fx_union_views / V16)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && register:16:8 == const:0:8)` | `O53 (fx_union_views / op4)` |
| `O80 (fx_union_views / V16)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `(true && register:16:8 != const:0:8)` | `O61 (fx_union_views / op12)` |
| `O29 (fx_packed_read / V8)` | integer | 8 bits | [0,3); logical view `O28 (fx_packed_read / V7)` [0,3) | lower alternative | none | must | - | `O7 (fx_packed_read / op8)` |
| `O27 (fx_packed_read / V6)` | integer | 8 bits | [2,8); logical view `O28 (fx_packed_read / V7)` [0,6) | upper requirement | none | must | - | `O6 (fx_packed_read / op7)` |
| `O36 (fx_packed_read / V15)` | integer | 8 bits | [0,3); logical view `O29 (fx_packed_read / V8)` [0,3) | lower alternative | none | must | - | `O14 (fx_packed_read / op15)` |
| `O28 (fx_packed_read / V7)` | integer | 8 bits | [0,3); logical view `O29 (fx_packed_read / V8)` [0,3) | upper requirement | none | must | - | `O7 (fx_packed_read / op8)` |
| `O29 (fx_packed_read / V8)` | integer | 32 bits | [0,3); logical view `O36 (fx_packed_read / V15)` [0,3) | upper requirement | none | must | - | `O14 (fx_packed_read / op15)` |
| `O40 (fx_packed_read / V19)` | integer | 32 bits | [0,32) | lower alternative | none | must | - | `O18 (fx_packed_read / op19)` |
| `O39 (fx_packed_read / V18)` | integer | 64 bits | [0,32); logical view `O40 (fx_packed_read / V19)` [0,32) | upper requirement | none | must | - | `O18 (fx_packed_read / op19)` |
| `O42 (fx_packed_read / V21)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O20 (fx_packed_read / op21)` |
| `O72 (fx_union_views / V8)` | integer | 64 bits | whole value | lower alternative | none | must | - | `O58 (fx_union_views / op9)` |
| `O76 (fx_union_views / V12)` | floating point | 64 bits | whole value | lower alternative | none | must | - | `O63 (fx_union_views / op14)` |
| `O36 (fx_packed_read / V15)` | integer | 8 bits | [0,3); logical view `O28 (fx_packed_read / V7)` [0,3) | lower alternative | none | must | - | `O14 (fx_packed_read / op15)` |
| `O27 (fx_packed_read / V6)` | integer | 8 bits | [2,5); logical view `O29 (fx_packed_read / V8)` [0,3) | upper requirement | none | must | - | `O6 (fx_packed_read / op7)` |
| `O28 (fx_packed_read / V7)` | integer | 32 bits | [0,3); logical view `O36 (fx_packed_read / V15)` [0,3) | upper requirement | none | must | - | `O7 (fx_packed_read / op8)` |
| `O27 (fx_packed_read / V6)` | integer | 32 bits | [2,5); logical view `O36 (fx_packed_read / V15)` [0,3) | upper requirement | none | must | - | `O6 (fx_packed_read / op7)` |
| `O66 (fx_union_views / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C9 / `(true && register:16:8 == const:0:8)` | `O52 (fx_union_views / op3)` |
| `O66 (fx_union_views / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C10 / `((true && register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | `O52 (fx_union_views / op3)` |
| `O68 (fx_union_views / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C12 / `(true && register:16:8 == const:0:8)` | `O54 (fx_union_views / op5)` |
| `O68 (fx_union_views / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `((true && register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | `O54 (fx_union_views / op5)` |
| `O73 (fx_union_views / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C15 / `((true && register:16:8 == const:0:8)) && ((true && register:16:8 != const:0:8))` | `O60 (fx_union_views / op11)` |
| `O73 (fx_union_views / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C16 / `(true && register:16:8 != const:0:8)` | `O60 (fx_union_views / op11)` |
| `O80 (fx_union_views / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C9 / `(true && register:16:8 == const:0:8)` | `O52 (fx_union_views / op3)` |
| `O80 (fx_union_views / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C10 / `((true && register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | `O52 (fx_union_views / op3)` |
| `O80 (fx_union_views / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C12 / `(true && register:16:8 == const:0:8)` | `O54 (fx_union_views / op5)` |
| `O80 (fx_union_views / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `((true && register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | `O54 (fx_union_views / op5)` |
| `O80 (fx_union_views / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C15 / `((true && register:16:8 == const:0:8)) && ((true && register:16:8 != const:0:8))` | `O60 (fx_union_views / op11)` |
| `O80 (fx_union_views / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C16 / `(true && register:16:8 != const:0:8)` | `O60 (fx_union_views / op11)` |
| `O80 (fx_union_views / V16)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C9 / `(true && register:16:8 == const:0:8)` | `O52 (fx_union_views / op3)` |
| `O80 (fx_union_views / V16)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C10 / `((true && register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | `O52 (fx_union_views / op3)` |
| `O80 (fx_union_views / V16)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C12 / `(true && register:16:8 == const:0:8)` | `O54 (fx_union_views / op5)` |
| `O80 (fx_union_views / V16)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C13 / `((true && register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | `O54 (fx_union_views / op5)` |
| `O80 (fx_union_views / V16)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C15 / `((true && register:16:8 == const:0:8)) && ((true && register:16:8 != const:0:8))` | `O60 (fx_union_views / op11)` |
| `O80 (fx_union_views / V16)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C16 / `(true && register:16:8 != const:0:8)` | `O60 (fx_union_views / op11)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F1 | - | B1 | e3 | `==` | O77 (64) | O78 (64) | O50 | may |
| C2 | 0 | yes | F1 | - | B1 | e2 | `!=` | O77 (64) | O78 (64) | O50 | may |
| C8 | 0 | yes | F1 | - | B1 | e3 | `==` | O77 (64) | O78 (64) | O50 | may |
| C9 | 0 | yes | F1 | - | B1 | e3 | `==` | O77 (64) | O78 (64) | O50 | may |
| C10 | 0 | yes | F1 | - | B1 | e2 | `!=` | O77 (64) | O78 (64) | O50 | may |
| C10 | 0 | yes | F1 | - | B1 | e3 | `==` | O77 (64) | O78 (64) | O50 | may |
| C11 | 0 | yes | F1 | - | B1 | e3 | `==` | O77 (64) | O78 (64) | O50 | may |
| C12 | 0 | yes | F1 | - | B1 | e3 | `==` | O77 (64) | O78 (64) | O50 | may |
| C13 | 0 | yes | F1 | - | B1 | e2 | `!=` | O77 (64) | O78 (64) | O50 | may |
| C13 | 0 | yes | F1 | - | B1 | e3 | `==` | O77 (64) | O78 (64) | O50 | may |
| C14 | 0 | yes | F1 | - | B1 | e2 | `!=` | O77 (64) | O78 (64) | O50 | may |
| C15 | 0 | yes | F1 | - | B1 | e3 | `==` | O77 (64) | O78 (64) | O50 | may |
| C15 | 0 | yes | F1 | - | B1 | e2 | `!=` | O77 (64) | O78 (64) | O50 | may |
| C16 | 0 | yes | F1 | - | B1 | e2 | `!=` | O77 (64) | O78 (64) | O50 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O22["F0 / V1"]
  O23["F0 / V2"]
  O24["F0 / V3"]
  O25["F0 / V4"]
  O26["F0 / V5"]
  O27["F0 / V6"]
  O28["F0 / V7"]
  O29["F0 / V8"]
  O30["F0 / V9"]
  O31["F0 / V10"]
  O32["F0 / V11"]
  O33["F0 / V12"]
  O34["F0 / V13"]
  O35["F0 / V14"]
  O36["F0 / V15"]
  O37["F0 / V16"]
  O38["F0 / V17"]
  O39["F0 / V18"]
  O40["F0 / V19"]
  O41["F0 / V20"]
  O42["F0 / V21"]
  O43["F0 / V22"]
  O44["F0 / V23"]
  O45["F0 / V24"]
  O46["F0 / V25"]
  O47["F0 / V26"]
  O48["F0 / V27"]
  O49["F0 / V28"]
  O65["F1 / V1"]
  O66["F1 / V2"]
  O67["F1 / V3"]
  O68["F1 / V4"]
  O69["F1 / V5"]
  O70["F1 / V6"]
  O71["F1 / V7"]
  O72["F1 / V8"]
  O73["F1 / V9"]
  O74["F1 / V10"]
  O75["F1 / V11"]
  O76["F1 / V12"]
  O77["F1 / V13"]
  O78["F1 / V14"]
  O80["F1 / V16"]
  O81["F1 / V17"]
  O82["F1 / V18"]
  O43 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O22
  O43 -->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O24
  O43 -->|address expression / delta +3 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O26
  O43 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O9| O30
  O43 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O11| O32
  O80 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O53| O66
  O80 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O55| O68
  O80 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O61| O73
  O27 -->|exact bits / extraction / 2..8 to 0..6 / c- / boundary O6| O28
  O28 -->|exact bits / mask / 0..3 to 0..3 / c- / boundary O7| O29
  O29 -->|exact bits / exact identity / 0..3 to 0..3 / c- / boundary O14| O36
  O36 -.->|computed dependency / computed / 0..3 to 0..32 / c- / boundary O16| O38
  O38 -.->|computed dependency / computed / 0..32 to 0..32 / c- / boundary O17| O39
  O39 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O18| O40
  O40 -.->|computed dependency / computed / 0..32 to 0..64 / c- / boundary O19| O41
  O41 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O20| O42
  O43 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O22
  O44 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O22
  O45 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O23
  O22 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O23
  O43 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O24
  O45 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O24
  O45 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O3| O25
  O24 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O3| O25
  O43 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O26
  O46 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O26
  O45 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O5| O27
  O26 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O5| O27
  O27 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O6| O28
  O47 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O6| O28
  O28 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O7| O29
  O48 -.->|computed dependency / mask / unspecified to unspecified / c- / boundary O7| O29
  O43 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O30
  O49 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O30
  O45 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O31
  O30 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O31
  O43 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O32
  O44 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O32
  O45 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O11| O33
  O32 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O11| O33
  O23 -.->|computed dependency / zero extension / unspecified to unspecified / c- / boundary O12| O34
  O25 -.->|computed dependency / zero extension / unspecified to unspecified / c- / boundary O13| O35
  O29 -.->|computed dependency / zero extension / unspecified to unspecified / c- / boundary O14| O36
  O34 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O15| O37
  O35 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O15| O37
  O37 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O16| O38
  O36 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O16| O38
  O38 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O17| O39
  O31 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O17| O39
  O39 -.->|computed dependency / zero extension / unspecified to unspecified / c- / boundary O18| O40
  O33 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O19| O41
  O40 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O19| O41
  O77 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O50| O65
  O78 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O50| O65
  O80 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O52| O66
  O78 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O52| O66
  O81 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O53| O67
  O66 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O53| O67
  O80 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O54| O68
  O82 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O54| O68
  O81 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O55| O69
  O68 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O55| O69
  O67 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O56| O70
  O69 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O56| O70
  O70 -.->|computed dependency / zero extension / unspecified to unspecified / c- / boundary O57| O71
  O71 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O58| O72
  O80 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O60| O73
  O78 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O60| O73
  O81 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O61| O74
  O73 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O61| O74
  O74 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O62| O75
  O74 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O62| O75
  O78 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O62| O75
  O75 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O63| O76
  O43 -->|subobject / delta +1 bytes / address calculation / unspecified to unspecified / c0 / boundary O3| O24
  O43 -->|subobject / delta +3 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O26
  O43 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O9| O30
  O80 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O55| O68
  O43 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O22
  O43 -->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O24
  O43 -->|address expression / delta +3 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O26
  O43 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O8| O30
  O43 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O32
  O80 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c9 / boundary O52| O66
  O80 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c10 / boundary O52| O66
  O80 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c12 / boundary O54| O68
  O80 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c13 / boundary O54| O68
  O80 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c15 / boundary O60| O73
  O80 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c16 / boundary O60| O73
  O43 -->|subobject / delta +1 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O24
  O43 -->|subobject / delta +3 bytes / address calculation / unspecified to unspecified / c0 / boundary O4| O26
  O43 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c0 / boundary O8| O30
  O80 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c12 / boundary O54| O68
  O80 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c13 / boundary O54| O68
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +0 bytes | address calculation | O43 | unspecified | O22 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +1 bytes | address calculation | O43 | unspecified | O24 | unspecified | 0 | `true` | must | 3 |
| address expression / delta +3 bytes | address calculation | O43 | unspecified | O26 | unspecified | 0 | `true` | must | 5 |
| address expression / delta +4 bytes | address calculation | O43 | unspecified | O30 | unspecified | 0 | `true` | must | 9 |
| address expression / delta +0 bytes | address calculation | O43 | unspecified | O32 | unspecified | 0 | `true` | must | 11 |
| address expression / delta +0 bytes | address calculation | O80 | unspecified | O66 | unspecified | 1 | `(true && register:16:8 == const:0:8)` | must | 53 |
| address expression / delta +4 bytes | address calculation | O80 | unspecified | O68 | unspecified | 1 | `(true && register:16:8 == const:0:8)` | must | 55 |
| address expression / delta +0 bytes | address calculation | O80 | unspecified | O73 | unspecified | 2 | `(true && register:16:8 != const:0:8)` | must | 61 |
| exact bits | extraction | O27 | [2,8) | O28 | [0,6) | - | `true` | must | 6 |
| exact bits | mask | O28 | [0,3) | O29 | [0,3) | - | `true` | must | 7 |
| exact bits | exact identity | O29 | [0,3) | O36 | [0,3) | - | `true` | must | 14 |
| computed dependency | computed | O36 | [0,3) | O38 | [0,32) | - | `true` | must | 16 |
| computed dependency | computed | O38 | [0,32) | O39 | [0,32) | - | `true` | must | 17 |
| exact bits | exact identity | O39 | [0,32) | O40 | [0,32) | - | `true` | must | 18 |
| computed dependency | computed | O40 | [0,32) | O41 | [0,64) | - | `true` | must | 19 |
| exact bits | exact identity | O41 | [0,64) | O42 | [0,64) | - | `true` | must | 20 |
| computed dependency | address calculation | O43 | unspecified | O22 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O44 | unspecified | O22 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O45 | unspecified | O23 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O22 | unspecified | O23 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O43 | unspecified | O24 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O45 | unspecified | O24 | unspecified | - | `true` | may | 2 |
| computed dependency | memory load | O45 | unspecified | O25 | unspecified | - | `true` | may | 3 |
| computed dependency | memory load | O24 | unspecified | O25 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O43 | unspecified | O26 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O46 | unspecified | O26 | unspecified | - | `true` | may | 4 |
| computed dependency | memory load | O45 | unspecified | O27 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O26 | unspecified | O27 | unspecified | - | `true` | may | 5 |
| computed dependency | computed | O27 | unspecified | O28 | unspecified | - | `true` | may | 6 |
| computed dependency | computed | O47 | unspecified | O28 | unspecified | - | `true` | may | 6 |
| computed dependency | mask | O28 | unspecified | O29 | unspecified | - | `true` | may | 7 |
| computed dependency | mask | O48 | unspecified | O29 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O43 | unspecified | O30 | unspecified | - | `true` | may | 8 |
| computed dependency | address calculation | O49 | unspecified | O30 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O45 | unspecified | O31 | unspecified | - | `true` | may | 9 |
| computed dependency | memory load | O30 | unspecified | O31 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O43 | unspecified | O32 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O44 | unspecified | O32 | unspecified | - | `true` | may | 10 |
| computed dependency | memory load | O45 | unspecified | O33 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O32 | unspecified | O33 | unspecified | - | `true` | may | 11 |
| computed dependency | zero extension | O23 | unspecified | O34 | unspecified | - | `true` | may | 12 |
| computed dependency | zero extension | O25 | unspecified | O35 | unspecified | - | `true` | may | 13 |
| computed dependency | zero extension | O29 | unspecified | O36 | unspecified | - | `true` | may | 14 |
| computed dependency | computed | O34 | unspecified | O37 | unspecified | - | `true` | may | 15 |
| computed dependency | computed | O35 | unspecified | O37 | unspecified | - | `true` | may | 15 |
| computed dependency | computed | O37 | unspecified | O38 | unspecified | - | `true` | may | 16 |
| computed dependency | computed | O36 | unspecified | O38 | unspecified | - | `true` | may | 16 |
| computed dependency | computed | O38 | unspecified | O39 | unspecified | - | `true` | may | 17 |
| computed dependency | computed | O31 | unspecified | O39 | unspecified | - | `true` | may | 17 |
| computed dependency | zero extension | O39 | unspecified | O40 | unspecified | - | `true` | may | 18 |
| computed dependency | computed | O33 | unspecified | O41 | unspecified | - | `true` | may | 19 |
| computed dependency | computed | O40 | unspecified | O41 | unspecified | - | `true` | may | 19 |
| computed dependency | computed | O77 | unspecified | O65 | unspecified | - | `true` | may | 50 |
| computed dependency | computed | O78 | unspecified | O65 | unspecified | - | `true` | may | 50 |
| computed dependency | address calculation | O80 | unspecified | O66 | unspecified | - | `true` | may | 52 |
| computed dependency | address calculation | O78 | unspecified | O66 | unspecified | - | `true` | may | 52 |
| computed dependency | memory load | O81 | unspecified | O67 | unspecified | - | `true` | may | 53 |
| computed dependency | memory load | O66 | unspecified | O67 | unspecified | - | `true` | may | 53 |
| computed dependency | address calculation | O80 | unspecified | O68 | unspecified | - | `true` | may | 54 |
| computed dependency | address calculation | O82 | unspecified | O68 | unspecified | - | `true` | may | 54 |
| computed dependency | memory load | O81 | unspecified | O69 | unspecified | - | `true` | may | 55 |
| computed dependency | memory load | O68 | unspecified | O69 | unspecified | - | `true` | may | 55 |
| computed dependency | computed | O67 | unspecified | O70 | unspecified | - | `true` | may | 56 |
| computed dependency | computed | O69 | unspecified | O70 | unspecified | - | `true` | may | 56 |
| computed dependency | zero extension | O70 | unspecified | O71 | unspecified | - | `true` | may | 57 |
| exact bits | exact identity | O71 | [0,64) | O72 | [0,64) | - | `true` | must | 58 |
| computed dependency | address calculation | O80 | unspecified | O73 | unspecified | - | `true` | may | 60 |
| computed dependency | address calculation | O78 | unspecified | O73 | unspecified | - | `true` | may | 60 |
| computed dependency | memory load | O81 | unspecified | O74 | unspecified | - | `true` | may | 61 |
| computed dependency | memory load | O73 | unspecified | O74 | unspecified | - | `true` | may | 61 |
| computed dependency | computed | O74 | unspecified | O75 | unspecified | - | `true` | may | 62 |
| semantic quantity | computed | O74 | unspecified | O75 | unspecified | - | `true` | hypothesis | 62 |
| computed dependency | computed | O78 | unspecified | O75 | unspecified | - | `true` | may | 62 |
| exact bits | exact identity | O75 | [0,64) | O76 | [0,64) | - | `true` | must | 63 |
| subobject / delta +1 bytes | address calculation | O43 | unspecified | O24 | unspecified | 0 | `true` | must | 3 |
| subobject / delta +3 bytes | address calculation | O43 | unspecified | O26 | unspecified | 0 | `true` | must | 5 |
| subobject / delta +4 bytes | address calculation | O43 | unspecified | O30 | unspecified | 0 | `true` | must | 9 |
| subobject / delta +4 bytes | address calculation | O80 | unspecified | O68 | unspecified | 1 | `(true && register:16:8 == const:0:8)` | must | 55 |
| address expression / delta +0 bytes | address calculation | O43 | unspecified | O22 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +1 bytes | address calculation | O43 | unspecified | O24 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +3 bytes | address calculation | O43 | unspecified | O26 | unspecified | 0 | `true` | must | 4 |
| address expression / delta +4 bytes | address calculation | O43 | unspecified | O30 | unspecified | 0 | `true` | must | 8 |
| address expression / delta +0 bytes | address calculation | O43 | unspecified | O32 | unspecified | 0 | `true` | must | 10 |
| address expression / delta +0 bytes | address calculation | O80 | unspecified | O66 | unspecified | 9 | `(true && register:16:8 == const:0:8)` | must | 52 |
| address expression / delta +0 bytes | address calculation | O80 | unspecified | O66 | unspecified | 10 | `((true && register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | must | 52 |
| address expression / delta +4 bytes | address calculation | O80 | unspecified | O68 | unspecified | 12 | `(true && register:16:8 == const:0:8)` | must | 54 |
| address expression / delta +4 bytes | address calculation | O80 | unspecified | O68 | unspecified | 13 | `((true && register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | must | 54 |
| address expression / delta +0 bytes | address calculation | O80 | unspecified | O73 | unspecified | 15 | `((true && register:16:8 == const:0:8)) && ((true && register:16:8 != const:0:8))` | must | 60 |
| address expression / delta +0 bytes | address calculation | O80 | unspecified | O73 | unspecified | 16 | `(true && register:16:8 != const:0:8)` | must | 60 |
| subobject / delta +1 bytes | address calculation | O43 | unspecified | O24 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +3 bytes | address calculation | O43 | unspecified | O26 | unspecified | 0 | `true` | must | 4 |
| subobject / delta +4 bytes | address calculation | O43 | unspecified | O30 | unspecified | 0 | `true` | must | 8 |
| subobject / delta +4 bytes | address calculation | O80 | unspecified | O68 | unspecified | 12 | `(true && register:16:8 == const:0:8)` | must | 54 |
| subobject / delta +4 bytes | address calculation | O80 | unspecified | O68 | unspecified | 13 | `((true && register:16:8 != const:0:8)) && ((true && register:16:8 == const:0:8))` | must | 54 |

## Independent machine oracle

### MUST

- The packed reader retains physical LOAD spans +0/1B, +1/2B, +3/1B, +4/4B, and overlapping +0/8B.
- The flags projection maps memory bits [2,5) to one three-bit logical value.
- The alternate-view reader keeps +0/8B floating and +0/4B plus +4/4B integer reads in different complete guard contexts.

### MAY

- The byte order is explicitly little-endian, but the model records byte spans separately from logical bit selections.

### MUST NOT

- The wide read replaces the smaller observed spans.
- The wide read is necessarily one standalone source field or a proven tagged union.
- The masked state is byte-aligned despite occupying only bits [2,5).

## Unresolved frontiers

No unresolved frontiers were returned.
