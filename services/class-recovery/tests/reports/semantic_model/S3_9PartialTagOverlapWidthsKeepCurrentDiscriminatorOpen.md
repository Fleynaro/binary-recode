# S3_9PartialTagOverlapWidthsKeepCurrentDiscriminatorOpen

Three independent fixtures write one, two, or four bytes beginning at tag byte +1. Each write overlaps the four-byte discriminator without covering it exactly, so the previous kind == 1 branch remains historical context while the current tag state stays unresolved. The payload reads remain ordinary machine evidence.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `stress-partial-tag-overlap-widths-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 3 / 48 / 60 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 15 / 9 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 150 / 15 / 198 / 12 |
| Source instructions / exact encodings / observed bytes | 15 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `partial_tag_overlap_2_bytes` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `partial_tag_overlap_1_byte` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `partial_tag_overlap_4_bytes` | 0 / 5 | 0 B | partial | `unavailable` | 0 |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function partial_tag_overlap_1_byte

Entry: `ram:0xa20c00`; graph revision: 1; operations: 16; values: 20.

### Independent source-model oracle

```c
struct MutableTag { unsigned int kind; unsigned int pad; unsigned long long a; unsigned long long b; };
void partial_tag_overlap_1_byte(MutableTag *p) {
    unsigned int observed = p->kind;
    if (observed == 1) {
        write_unknown(1 bytes, (unsigned char *)&p->kind + 1);
        observe64(p->a);
        if (p->kind == 2) observe64(p->b);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20c00 | 0 | INT_ADD | unique:0xa20d00:8 | register:0x8:8, const:0x0:8 |
| ram:0xa20c00 | 1 | LOAD | unique:0xa20d08:4 | const:0x1:8, unique:0xa20d00:8 |
| ram:0xa20c00 | 2 | INT_EQUAL | unique:0xa20d0c:1 | unique:0xa20d08:4, const:0x1:4 |
| ram:0xa20c00 | 3 | CBRANCH | - | const:0xa20c03:8, unique:0xa20d0c:1 |
| ram:0xa20c01 | 0 | RETURN | - | const:0x0:8 |
| ram:0xa20c03 | 0 | INT_ADD | unique:0xa20d38:8 | unique:0xa20d00:8, const:0x1:8 |
| ram:0xa20c03 | 1 | STORE | - | const:0x1:8, unique:0xa20d38:8, register:0x50:1 |
| ram:0xa20c03 | 2 | INT_ADD | unique:0xa20d10:8 | register:0x8:8, const:0x8:8 |
| ram:0xa20c03 | 3 | LOAD | unique:0xa20d18:8 | const:0x1:8, unique:0xa20d10:8 |
| ram:0xa20c03 | 4 | LOAD | unique:0xa20d20:4 | const:0x1:8, unique:0xa20d00:8 |
| ram:0xa20c03 | 5 | INT_EQUAL | unique:0xa20d24:1 | unique:0xa20d20:4, const:0x2:4 |
| ram:0xa20c03 | 6 | CBRANCH | - | const:0xa20c06:8, unique:0xa20d24:1 |
| ram:0xa20c04 | 0 | RETURN | - | const:0x0:8 |
| ram:0xa20c06 | 0 | INT_ADD | unique:0xa20d28:8 | register:0x8:8, const:0x10:8 |
| ram:0xa20c06 | 1 | LOAD | unique:0xa20d30:8 | const:0x1:8, unique:0xa20d28:8 |
| ram:0xa20c06 | 2 | RETURN | - | const:0x0:8 |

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
  B_F0_1 -->|e2 / guarded| B_F0_3
  B_F0_1 -->|e3 / guarded| B_F0_2
  B_F0_3 -->|e4 / guarded| B_F0_5
  B_F0_3 -->|e5 / guarded| B_F0_4
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:10620168:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:10620168:4] != const:1:4` | no |
| 4 | 3 | 5 | `value:v7[unique:10620192:4] == const:2:4` | no |
| 5 | 3 | 4 | `value:v7[unique:10620192:4] != const:2:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 0 | no |
| 2 | 7 | 1 bytes | write | 1 | no |
| 3 | 9 | 8 bytes | read | 8 | no |
| 4 | 10 | 4 bytes | read | 0 | no |
| 5 | 15 | 8 bytes | read | 16 | no |

## Function partial_tag_overlap_2_bytes

Entry: `ram:0xa20d00`; graph revision: 2; operations: 16; values: 20.

### Independent source-model oracle

```c
struct MutableTag { unsigned int kind; unsigned int pad; unsigned long long a; unsigned long long b; };
void partial_tag_overlap_2_bytes(MutableTag *p) {
    unsigned int observed = p->kind;
    if (observed == 1) {
        write_unknown(2 bytes, (unsigned char *)&p->kind + 1);
        observe64(p->a);
        if (p->kind == 2) observe64(p->b);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20d00 | 0 | INT_ADD | unique:0xa20e00:8 | register:0x8:8, const:0x0:8 |
| ram:0xa20d00 | 1 | LOAD | unique:0xa20e08:4 | const:0x1:8, unique:0xa20e00:8 |
| ram:0xa20d00 | 2 | INT_EQUAL | unique:0xa20e0c:1 | unique:0xa20e08:4, const:0x1:4 |
| ram:0xa20d00 | 3 | CBRANCH | - | const:0xa20d03:8, unique:0xa20e0c:1 |
| ram:0xa20d01 | 0 | RETURN | - | const:0x0:8 |
| ram:0xa20d03 | 0 | INT_ADD | unique:0xa20e38:8 | unique:0xa20e00:8, const:0x1:8 |
| ram:0xa20d03 | 1 | STORE | - | const:0x1:8, unique:0xa20e38:8, register:0x50:2 |
| ram:0xa20d03 | 2 | INT_ADD | unique:0xa20e10:8 | register:0x8:8, const:0x8:8 |
| ram:0xa20d03 | 3 | LOAD | unique:0xa20e18:8 | const:0x1:8, unique:0xa20e10:8 |
| ram:0xa20d03 | 4 | LOAD | unique:0xa20e20:4 | const:0x1:8, unique:0xa20e00:8 |
| ram:0xa20d03 | 5 | INT_EQUAL | unique:0xa20e24:1 | unique:0xa20e20:4, const:0x2:4 |
| ram:0xa20d03 | 6 | CBRANCH | - | const:0xa20d06:8, unique:0xa20e24:1 |
| ram:0xa20d04 | 0 | RETURN | - | const:0x0:8 |
| ram:0xa20d06 | 0 | INT_ADD | unique:0xa20e28:8 | register:0x8:8, const:0x10:8 |
| ram:0xa20d06 | 1 | LOAD | unique:0xa20e30:8 | const:0x1:8, unique:0xa20e28:8 |
| ram:0xa20d06 | 2 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F1([function entry])
  B_F1_1["block 1"]
  B_F1_2["block 2"]
  B_F1_3["block 3"]
  B_F1_4["block 4"]
  B_F1_5["block 5"]
  ENTRY_F1 -->|entry e1| B_F1_1
  B_F1_1 -->|e2 / guarded| B_F1_3
  B_F1_1 -->|e3 / guarded| B_F1_2
  B_F1_3 -->|e4 / guarded| B_F1_5
  B_F1_3 -->|e5 / guarded| B_F1_4
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:10620424:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:10620424:4] != const:1:4` | no |
| 4 | 3 | 5 | `value:v7[unique:10620448:4] == const:2:4` | no |
| 5 | 3 | 4 | `value:v7[unique:10620448:4] != const:2:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 0 | no |
| 2 | 7 | 2 bytes | write | 1 | no |
| 3 | 9 | 8 bytes | read | 8 | no |
| 4 | 10 | 4 bytes | read | 0 | no |
| 5 | 15 | 8 bytes | read | 16 | no |

## Function partial_tag_overlap_4_bytes

Entry: `ram:0xa20e00`; graph revision: 3; operations: 16; values: 20.

### Independent source-model oracle

```c
struct MutableTag { unsigned int kind; unsigned int pad; unsigned long long a; unsigned long long b; };
void partial_tag_overlap_4_bytes(MutableTag *p) {
    unsigned int observed = p->kind;
    if (observed == 1) {
        write_unknown(4 bytes, (unsigned char *)&p->kind + 1);
        observe64(p->a);
        if (p->kind == 2) observe64(p->b);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20e00 | 0 | INT_ADD | unique:0xa20f00:8 | register:0x8:8, const:0x0:8 |
| ram:0xa20e00 | 1 | LOAD | unique:0xa20f08:4 | const:0x1:8, unique:0xa20f00:8 |
| ram:0xa20e00 | 2 | INT_EQUAL | unique:0xa20f0c:1 | unique:0xa20f08:4, const:0x1:4 |
| ram:0xa20e00 | 3 | CBRANCH | - | const:0xa20e03:8, unique:0xa20f0c:1 |
| ram:0xa20e01 | 0 | RETURN | - | const:0x0:8 |
| ram:0xa20e03 | 0 | INT_ADD | unique:0xa20f38:8 | unique:0xa20f00:8, const:0x1:8 |
| ram:0xa20e03 | 1 | STORE | - | const:0x1:8, unique:0xa20f38:8, register:0x50:4 |
| ram:0xa20e03 | 2 | INT_ADD | unique:0xa20f10:8 | register:0x8:8, const:0x8:8 |
| ram:0xa20e03 | 3 | LOAD | unique:0xa20f18:8 | const:0x1:8, unique:0xa20f10:8 |
| ram:0xa20e03 | 4 | LOAD | unique:0xa20f20:4 | const:0x1:8, unique:0xa20f00:8 |
| ram:0xa20e03 | 5 | INT_EQUAL | unique:0xa20f24:1 | unique:0xa20f20:4, const:0x2:4 |
| ram:0xa20e03 | 6 | CBRANCH | - | const:0xa20e06:8, unique:0xa20f24:1 |
| ram:0xa20e04 | 0 | RETURN | - | const:0x0:8 |
| ram:0xa20e06 | 0 | INT_ADD | unique:0xa20f28:8 | register:0x8:8, const:0x10:8 |
| ram:0xa20e06 | 1 | LOAD | unique:0xa20f30:8 | const:0x1:8, unique:0xa20f28:8 |
| ram:0xa20e06 | 2 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  B_F2_2["block 2"]
  B_F2_3["block 3"]
  B_F2_4["block 4"]
  B_F2_5["block 5"]
  ENTRY_F2 -->|entry e1| B_F2_1
  B_F2_1 -->|e2 / guarded| B_F2_3
  B_F2_1 -->|e3 / guarded| B_F2_2
  B_F2_3 -->|e4 / guarded| B_F2_5
  B_F2_3 -->|e5 / guarded| B_F2_4
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:10620680:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:10620680:4] != const:1:4` | no |
| 4 | 3 | 5 | `value:v7[unique:10620704:4] == const:2:4` | no |
| 5 | 3 | 4 | `value:v7[unique:10620704:4] != const:2:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 0 | no |
| 2 | 7 | 4 bytes | write | 1 | no |
| 3 | 9 | 8 bytes | read | 8 | no |
| 4 | 10 | 4 bytes | read | 0 | no |
| 5 | 15 | 8 bytes | read | 16 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 0 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G0 | 0 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G0 | 1 | 2 bytes | whole access |  | write | unknown (no typed use) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G0 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G0 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | machine observation |
| G1 | 0 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G1 | 0 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G1 | 1 | 1 bytes | whole access |  | write | unknown (no typed use) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G1 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G1 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | machine observation |
| G2 | 0 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G2 | 0 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G2 | 1 | 4 bytes | whole access |  | write | unknown (no typed use) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G2 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G2 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 4 | yes | +0x0/4B / R / integer<br>+0x1/2B / W<br>+0x8/8B / R<br>+0x10/8B / R | F0, F1, F2, F3, F4 |
| S1 | G1 | 4 | yes | +0x0/4B / R / integer<br>+0x1/1B / W<br>+0x8/8B / R<br>+0x10/8B / R | F5, F6, F7, F8, F9 |
| S2 | G2 | 4 | yes | +0x0/4B / R / integer<br>+0x1/4B / W<br>+0x8/8B / R<br>+0x10/8B / R | F10, F11, F12, F13, F14 |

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
| G14 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (partial_tag_overlap_2_bytes / op2)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (partial_tag_overlap_2_bytes / op2)` |
| `O16 (partial_tag_overlap_2_bytes / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (partial_tag_overlap_2_bytes / op2)` |
| `O16 (partial_tag_overlap_2_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (partial_tag_overlap_2_bytes / op2)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (partial_tag_overlap_2_bytes / op7)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (partial_tag_overlap_2_bytes / op7)` |
| `O19 (partial_tag_overlap_2_bytes / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (partial_tag_overlap_2_bytes / op7)` |
| `O19 (partial_tag_overlap_2_bytes / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (partial_tag_overlap_2_bytes / op7)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O8 (partial_tag_overlap_2_bytes / op9)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O8 (partial_tag_overlap_2_bytes / op9)` |
| `O20 (partial_tag_overlap_2_bytes / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O8 (partial_tag_overlap_2_bytes / op9)` |
| `O20 (partial_tag_overlap_2_bytes / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O8 (partial_tag_overlap_2_bytes / op9)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O9 (partial_tag_overlap_2_bytes / op10)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O9 (partial_tag_overlap_2_bytes / op10)` |
| `O16 (partial_tag_overlap_2_bytes / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O9 (partial_tag_overlap_2_bytes / op10)` |
| `O16 (partial_tag_overlap_2_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O9 (partial_tag_overlap_2_bytes / op10)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O14 (partial_tag_overlap_2_bytes / op15)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O14 (partial_tag_overlap_2_bytes / op15)` |
| `O24 (partial_tag_overlap_2_bytes / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O14 (partial_tag_overlap_2_bytes / op15)` |
| `O24 (partial_tag_overlap_2_bytes / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O14 (partial_tag_overlap_2_bytes / op15)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O37 (partial_tag_overlap_1_byte / op2)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O37 (partial_tag_overlap_1_byte / op2)` |
| `O52 (partial_tag_overlap_1_byte / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O37 (partial_tag_overlap_1_byte / op2)` |
| `O52 (partial_tag_overlap_1_byte / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O37 (partial_tag_overlap_1_byte / op2)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O42 (partial_tag_overlap_1_byte / op7)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O42 (partial_tag_overlap_1_byte / op7)` |
| `O55 (partial_tag_overlap_1_byte / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O42 (partial_tag_overlap_1_byte / op7)` |
| `O55 (partial_tag_overlap_1_byte / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O42 (partial_tag_overlap_1_byte / op7)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O44 (partial_tag_overlap_1_byte / op9)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O44 (partial_tag_overlap_1_byte / op9)` |
| `O56 (partial_tag_overlap_1_byte / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O44 (partial_tag_overlap_1_byte / op9)` |
| `O56 (partial_tag_overlap_1_byte / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O44 (partial_tag_overlap_1_byte / op9)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O45 (partial_tag_overlap_1_byte / op10)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O45 (partial_tag_overlap_1_byte / op10)` |
| `O52 (partial_tag_overlap_1_byte / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O45 (partial_tag_overlap_1_byte / op10)` |
| `O52 (partial_tag_overlap_1_byte / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O45 (partial_tag_overlap_1_byte / op10)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O50 (partial_tag_overlap_1_byte / op15)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O50 (partial_tag_overlap_1_byte / op15)` |
| `O60 (partial_tag_overlap_1_byte / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O50 (partial_tag_overlap_1_byte / op15)` |
| `O60 (partial_tag_overlap_1_byte / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O50 (partial_tag_overlap_1_byte / op15)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C6 / `true` | `O73 (partial_tag_overlap_4_bytes / op2)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C6 / `true` | `O73 (partial_tag_overlap_4_bytes / op2)` |
| `O88 (partial_tag_overlap_4_bytes / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C6 / `true` | `O73 (partial_tag_overlap_4_bytes / op2)` |
| `O88 (partial_tag_overlap_4_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C6 / `true` | `O73 (partial_tag_overlap_4_bytes / op2)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O78 (partial_tag_overlap_4_bytes / op7)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O78 (partial_tag_overlap_4_bytes / op7)` |
| `O91 (partial_tag_overlap_4_bytes / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O78 (partial_tag_overlap_4_bytes / op7)` |
| `O91 (partial_tag_overlap_4_bytes / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O78 (partial_tag_overlap_4_bytes / op7)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O80 (partial_tag_overlap_4_bytes / op9)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O80 (partial_tag_overlap_4_bytes / op9)` |
| `O92 (partial_tag_overlap_4_bytes / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O80 (partial_tag_overlap_4_bytes / op9)` |
| `O92 (partial_tag_overlap_4_bytes / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O80 (partial_tag_overlap_4_bytes / op9)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O81 (partial_tag_overlap_4_bytes / op10)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O81 (partial_tag_overlap_4_bytes / op10)` |
| `O88 (partial_tag_overlap_4_bytes / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O81 (partial_tag_overlap_4_bytes / op10)` |
| `O88 (partial_tag_overlap_4_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O81 (partial_tag_overlap_4_bytes / op10)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C8 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O86 (partial_tag_overlap_4_bytes / op15)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C8 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O86 (partial_tag_overlap_4_bytes / op15)` |
| `O96 (partial_tag_overlap_4_bytes / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C8 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O86 (partial_tag_overlap_4_bytes / op15)` |
| `O96 (partial_tag_overlap_4_bytes / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C8 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O86 (partial_tag_overlap_4_bytes / op15)` |
| `O18 (partial_tag_overlap_2_bytes / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O2 (partial_tag_overlap_2_bytes / op3)` |
| `O17 (partial_tag_overlap_2_bytes / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O2 (partial_tag_overlap_2_bytes / op3)` |
| `O18 (partial_tag_overlap_2_bytes / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O3 (partial_tag_overlap_2_bytes / op4)` |
| `O23 (partial_tag_overlap_2_bytes / V8)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O10 (partial_tag_overlap_2_bytes / op11)` |
| `O22 (partial_tag_overlap_2_bytes / V7)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O10 (partial_tag_overlap_2_bytes / op11)` |
| `O23 (partial_tag_overlap_2_bytes / V8)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O11 (partial_tag_overlap_2_bytes / op12)` |
| `O54 (partial_tag_overlap_1_byte / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O38 (partial_tag_overlap_1_byte / op3)` |
| `O53 (partial_tag_overlap_1_byte / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O38 (partial_tag_overlap_1_byte / op3)` |
| `O54 (partial_tag_overlap_1_byte / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O39 (partial_tag_overlap_1_byte / op4)` |
| `O59 (partial_tag_overlap_1_byte / V8)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O46 (partial_tag_overlap_1_byte / op11)` |
| `O58 (partial_tag_overlap_1_byte / V7)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O46 (partial_tag_overlap_1_byte / op11)` |
| `O59 (partial_tag_overlap_1_byte / V8)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O47 (partial_tag_overlap_1_byte / op12)` |
| `O90 (partial_tag_overlap_4_bytes / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O74 (partial_tag_overlap_4_bytes / op3)` |
| `O89 (partial_tag_overlap_4_bytes / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O74 (partial_tag_overlap_4_bytes / op3)` |
| `O90 (partial_tag_overlap_4_bytes / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O75 (partial_tag_overlap_4_bytes / op4)` |
| `O95 (partial_tag_overlap_4_bytes / V8)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O82 (partial_tag_overlap_4_bytes / op11)` |
| `O94 (partial_tag_overlap_4_bytes / V7)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O82 (partial_tag_overlap_4_bytes / op11)` |
| `O95 (partial_tag_overlap_4_bytes / V8)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O83 (partial_tag_overlap_4_bytes / op12)` |
| `O16 (partial_tag_overlap_2_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (partial_tag_overlap_2_bytes / op2)` |
| `O19 (partial_tag_overlap_2_bytes / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (partial_tag_overlap_2_bytes / op7)` |
| `O20 (partial_tag_overlap_2_bytes / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O8 (partial_tag_overlap_2_bytes / op9)` |
| `O16 (partial_tag_overlap_2_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O9 (partial_tag_overlap_2_bytes / op10)` |
| `O24 (partial_tag_overlap_2_bytes / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O14 (partial_tag_overlap_2_bytes / op15)` |
| `O52 (partial_tag_overlap_1_byte / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O37 (partial_tag_overlap_1_byte / op2)` |
| `O55 (partial_tag_overlap_1_byte / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O42 (partial_tag_overlap_1_byte / op7)` |
| `O56 (partial_tag_overlap_1_byte / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O44 (partial_tag_overlap_1_byte / op9)` |
| `O52 (partial_tag_overlap_1_byte / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O45 (partial_tag_overlap_1_byte / op10)` |
| `O60 (partial_tag_overlap_1_byte / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O50 (partial_tag_overlap_1_byte / op15)` |
| `O88 (partial_tag_overlap_4_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C6 / `true` | `O73 (partial_tag_overlap_4_bytes / op2)` |
| `O91 (partial_tag_overlap_4_bytes / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C7 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O78 (partial_tag_overlap_4_bytes / op7)` |
| `O92 (partial_tag_overlap_4_bytes / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C7 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O80 (partial_tag_overlap_4_bytes / op9)` |
| `O88 (partial_tag_overlap_4_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C7 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O81 (partial_tag_overlap_4_bytes / op10)` |
| `O96 (partial_tag_overlap_4_bytes / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C8 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O86 (partial_tag_overlap_4_bytes / op15)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (partial_tag_overlap_2_bytes / op2)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (partial_tag_overlap_2_bytes / op7)` |
| `O16 (partial_tag_overlap_2_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (partial_tag_overlap_2_bytes / op7)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O14 (partial_tag_overlap_2_bytes / op15)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O37 (partial_tag_overlap_1_byte / op2)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O42 (partial_tag_overlap_1_byte / op7)` |
| `O52 (partial_tag_overlap_1_byte / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O42 (partial_tag_overlap_1_byte / op7)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O50 (partial_tag_overlap_1_byte / op15)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C6 / `true` | `O73 (partial_tag_overlap_4_bytes / op2)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C7 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O78 (partial_tag_overlap_4_bytes / op7)` |
| `O88 (partial_tag_overlap_4_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C7 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O78 (partial_tag_overlap_4_bytes / op7)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C8 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O86 (partial_tag_overlap_4_bytes / op15)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (partial_tag_overlap_2_bytes / op2)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (partial_tag_overlap_2_bytes / op7)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C3 / `true` | `O37 (partial_tag_overlap_1_byte / op2)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O42 (partial_tag_overlap_1_byte / op7)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C6 / `true` | `O73 (partial_tag_overlap_4_bytes / op2)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C7 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O78 (partial_tag_overlap_4_bytes / op7)` |
| `O16 (partial_tag_overlap_2_bytes / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O0 (partial_tag_overlap_2_bytes / op1)` |
| `O20 (partial_tag_overlap_2_bytes / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C15 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O7 (partial_tag_overlap_2_bytes / op8)` |
| `O20 (partial_tag_overlap_2_bytes / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C16 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O7 (partial_tag_overlap_2_bytes / op8)` |
| `O20 (partial_tag_overlap_2_bytes / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C17 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O7 (partial_tag_overlap_2_bytes / op8)` |
| `O24 (partial_tag_overlap_2_bytes / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C19 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O13 (partial_tag_overlap_2_bytes / op14)` |
| `O24 (partial_tag_overlap_2_bytes / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C20 / `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4))` | `O13 (partial_tag_overlap_2_bytes / op14)` |
| `O24 (partial_tag_overlap_2_bytes / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C21 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O13 (partial_tag_overlap_2_bytes / op14)` |
| `O19 (partial_tag_overlap_2_bytes / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C11 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (partial_tag_overlap_2_bytes / op6)` |
| `O19 (partial_tag_overlap_2_bytes / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C12 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (partial_tag_overlap_2_bytes / op6)` |
| `O19 (partial_tag_overlap_2_bytes / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O5 (partial_tag_overlap_2_bytes / op6)` |
| `O16 (partial_tag_overlap_2_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C11 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (partial_tag_overlap_2_bytes / op6)` |
| `O16 (partial_tag_overlap_2_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C12 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (partial_tag_overlap_2_bytes / op6)` |
| `O16 (partial_tag_overlap_2_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O5 (partial_tag_overlap_2_bytes / op6)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C15 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O7 (partial_tag_overlap_2_bytes / op8)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C16 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O7 (partial_tag_overlap_2_bytes / op8)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C17 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O7 (partial_tag_overlap_2_bytes / op8)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C19 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O13 (partial_tag_overlap_2_bytes / op14)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C20 / `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4))` | `O13 (partial_tag_overlap_2_bytes / op14)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C21 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O13 (partial_tag_overlap_2_bytes / op14)` |
| `O52 (partial_tag_overlap_1_byte / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O36 (partial_tag_overlap_1_byte / op1)` |
| `O56 (partial_tag_overlap_1_byte / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C28 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O43 (partial_tag_overlap_1_byte / op8)` |
| `O56 (partial_tag_overlap_1_byte / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C29 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O43 (partial_tag_overlap_1_byte / op8)` |
| `O56 (partial_tag_overlap_1_byte / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C30 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O43 (partial_tag_overlap_1_byte / op8)` |
| `O60 (partial_tag_overlap_1_byte / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C32 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O49 (partial_tag_overlap_1_byte / op14)` |
| `O60 (partial_tag_overlap_1_byte / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C33 / `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4))` | `O49 (partial_tag_overlap_1_byte / op14)` |
| `O60 (partial_tag_overlap_1_byte / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C34 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O49 (partial_tag_overlap_1_byte / op14)` |
| `O55 (partial_tag_overlap_1_byte / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C24 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O41 (partial_tag_overlap_1_byte / op6)` |
| `O55 (partial_tag_overlap_1_byte / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C25 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O41 (partial_tag_overlap_1_byte / op6)` |
| `O55 (partial_tag_overlap_1_byte / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C26 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O41 (partial_tag_overlap_1_byte / op6)` |
| `O52 (partial_tag_overlap_1_byte / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C24 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O41 (partial_tag_overlap_1_byte / op6)` |
| `O52 (partial_tag_overlap_1_byte / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C25 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O41 (partial_tag_overlap_1_byte / op6)` |
| `O52 (partial_tag_overlap_1_byte / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C26 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O41 (partial_tag_overlap_1_byte / op6)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C28 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O43 (partial_tag_overlap_1_byte / op8)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C29 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O43 (partial_tag_overlap_1_byte / op8)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C30 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O43 (partial_tag_overlap_1_byte / op8)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C32 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O49 (partial_tag_overlap_1_byte / op14)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C33 / `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4))` | `O49 (partial_tag_overlap_1_byte / op14)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C34 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O49 (partial_tag_overlap_1_byte / op14)` |
| `O88 (partial_tag_overlap_4_bytes / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C8 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O72 (partial_tag_overlap_4_bytes / op1)` |
| `O92 (partial_tag_overlap_4_bytes / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C41 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O79 (partial_tag_overlap_4_bytes / op8)` |
| `O92 (partial_tag_overlap_4_bytes / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C42 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O79 (partial_tag_overlap_4_bytes / op8)` |
| `O92 (partial_tag_overlap_4_bytes / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C43 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O79 (partial_tag_overlap_4_bytes / op8)` |
| `O96 (partial_tag_overlap_4_bytes / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C45 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O85 (partial_tag_overlap_4_bytes / op14)` |
| `O96 (partial_tag_overlap_4_bytes / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C46 / `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4))` | `O85 (partial_tag_overlap_4_bytes / op14)` |
| `O96 (partial_tag_overlap_4_bytes / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C47 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O85 (partial_tag_overlap_4_bytes / op14)` |
| `O91 (partial_tag_overlap_4_bytes / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C37 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O77 (partial_tag_overlap_4_bytes / op6)` |
| `O91 (partial_tag_overlap_4_bytes / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C38 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O77 (partial_tag_overlap_4_bytes / op6)` |
| `O91 (partial_tag_overlap_4_bytes / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C39 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O77 (partial_tag_overlap_4_bytes / op6)` |
| `O88 (partial_tag_overlap_4_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C37 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O77 (partial_tag_overlap_4_bytes / op6)` |
| `O88 (partial_tag_overlap_4_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C38 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O77 (partial_tag_overlap_4_bytes / op6)` |
| `O88 (partial_tag_overlap_4_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C39 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O77 (partial_tag_overlap_4_bytes / op6)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C41 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O79 (partial_tag_overlap_4_bytes / op8)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C42 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O79 (partial_tag_overlap_4_bytes / op8)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C43 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O79 (partial_tag_overlap_4_bytes / op8)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C45 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O85 (partial_tag_overlap_4_bytes / op14)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C46 / `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4))` | `O85 (partial_tag_overlap_4_bytes / op14)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C47 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O85 (partial_tag_overlap_4_bytes / op14)` |
| `O16 (partial_tag_overlap_2_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C11 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (partial_tag_overlap_2_bytes / op6)` |
| `O16 (partial_tag_overlap_2_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C12 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (partial_tag_overlap_2_bytes / op6)` |
| `O16 (partial_tag_overlap_2_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C13 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O5 (partial_tag_overlap_2_bytes / op6)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C15 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O7 (partial_tag_overlap_2_bytes / op8)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C16 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O7 (partial_tag_overlap_2_bytes / op8)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C17 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O7 (partial_tag_overlap_2_bytes / op8)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C19 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O13 (partial_tag_overlap_2_bytes / op14)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C20 / `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4))` | `O13 (partial_tag_overlap_2_bytes / op14)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C21 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O13 (partial_tag_overlap_2_bytes / op14)` |
| `O52 (partial_tag_overlap_1_byte / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C24 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O41 (partial_tag_overlap_1_byte / op6)` |
| `O52 (partial_tag_overlap_1_byte / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C25 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O41 (partial_tag_overlap_1_byte / op6)` |
| `O52 (partial_tag_overlap_1_byte / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C26 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O41 (partial_tag_overlap_1_byte / op6)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C28 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O43 (partial_tag_overlap_1_byte / op8)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C29 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O43 (partial_tag_overlap_1_byte / op8)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C30 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O43 (partial_tag_overlap_1_byte / op8)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C32 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O49 (partial_tag_overlap_1_byte / op14)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C33 / `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4))` | `O49 (partial_tag_overlap_1_byte / op14)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C34 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O49 (partial_tag_overlap_1_byte / op14)` |
| `O88 (partial_tag_overlap_4_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C37 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O77 (partial_tag_overlap_4_bytes / op6)` |
| `O88 (partial_tag_overlap_4_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C38 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O77 (partial_tag_overlap_4_bytes / op6)` |
| `O88 (partial_tag_overlap_4_bytes / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C39 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O77 (partial_tag_overlap_4_bytes / op6)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C41 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O79 (partial_tag_overlap_4_bytes / op8)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C42 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O79 (partial_tag_overlap_4_bytes / op8)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C43 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O79 (partial_tag_overlap_4_bytes / op8)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C45 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O85 (partial_tag_overlap_4_bytes / op14)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C46 / `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4))` | `O85 (partial_tag_overlap_4_bytes / op14)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C47 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O85 (partial_tag_overlap_4_bytes / op14)` |
| `O26 (partial_tag_overlap_2_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O0 (partial_tag_overlap_2_bytes / op1)` |
| `O62 (partial_tag_overlap_1_byte / V11)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O36 (partial_tag_overlap_1_byte / op1)` |
| `O98 (partial_tag_overlap_4_bytes / V11)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C8 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O72 (partial_tag_overlap_4_bytes / op1)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C2 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C2 | 0 | yes | F0 | - | B3 | e4 | `==` | O22 (32) | O33 (32) | O10 | may |
| C4 | 0 | yes | F1 | - | B1 | e2 | `==` | O53 (32) | O65 (32) | O38 | may |
| C5 | 0 | yes | F1 | - | B1 | e2 | `==` | O53 (32) | O65 (32) | O38 | may |
| C5 | 0 | yes | F1 | - | B3 | e4 | `==` | O58 (32) | O69 (32) | O46 | may |
| C7 | 0 | yes | F2 | - | B1 | e2 | `==` | O89 (32) | O101 (32) | O74 | may |
| C8 | 0 | yes | F2 | - | B1 | e2 | `==` | O89 (32) | O101 (32) | O74 | may |
| C8 | 0 | yes | F2 | - | B3 | e4 | `==` | O94 (32) | O105 (32) | O82 | may |
| C10 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C11 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C12 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C13 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C13 | 0 | yes | F0 | - | B3 | e4 | `==` | O22 (32) | O33 (32) | O10 | may |
| C14 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C15 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C16 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C17 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C17 | 0 | yes | F0 | - | B3 | e4 | `==` | O22 (32) | O33 (32) | O10 | may |
| C18 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C18 | 0 | yes | F0 | - | B3 | e4 | `==` | O22 (32) | O33 (32) | O10 | may |
| C19 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C19 | 0 | yes | F0 | - | B3 | e4 | `==` | O22 (32) | O33 (32) | O10 | may |
| C20 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C20 | 0 | yes | F0 | - | B3 | e4 | `==` | O22 (32) | O33 (32) | O10 | may |
| C21 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C21 | 0 | yes | F0 | - | B3 | e4 | `==` | O22 (32) | O33 (32) | O10 | may |
| C23 | 0 | yes | F1 | - | B1 | e2 | `==` | O53 (32) | O65 (32) | O38 | may |
| C24 | 0 | yes | F1 | - | B1 | e2 | `==` | O53 (32) | O65 (32) | O38 | may |
| C25 | 0 | yes | F1 | - | B1 | e2 | `==` | O53 (32) | O65 (32) | O38 | may |
| C26 | 0 | yes | F1 | - | B1 | e2 | `==` | O53 (32) | O65 (32) | O38 | may |
| C26 | 0 | yes | F1 | - | B3 | e4 | `==` | O58 (32) | O69 (32) | O46 | may |
| C27 | 0 | yes | F1 | - | B1 | e2 | `==` | O53 (32) | O65 (32) | O38 | may |
| C28 | 0 | yes | F1 | - | B1 | e2 | `==` | O53 (32) | O65 (32) | O38 | may |
| C29 | 0 | yes | F1 | - | B1 | e2 | `==` | O53 (32) | O65 (32) | O38 | may |
| C30 | 0 | yes | F1 | - | B1 | e2 | `==` | O53 (32) | O65 (32) | O38 | may |
| C30 | 0 | yes | F1 | - | B3 | e4 | `==` | O58 (32) | O69 (32) | O46 | may |
| C31 | 0 | yes | F1 | - | B1 | e2 | `==` | O53 (32) | O65 (32) | O38 | may |
| C31 | 0 | yes | F1 | - | B3 | e4 | `==` | O58 (32) | O69 (32) | O46 | may |
| C32 | 0 | yes | F1 | - | B1 | e2 | `==` | O53 (32) | O65 (32) | O38 | may |
| C32 | 0 | yes | F1 | - | B3 | e4 | `==` | O58 (32) | O69 (32) | O46 | may |
| C33 | 0 | yes | F1 | - | B1 | e2 | `==` | O53 (32) | O65 (32) | O38 | may |
| C33 | 0 | yes | F1 | - | B3 | e4 | `==` | O58 (32) | O69 (32) | O46 | may |
| C34 | 0 | yes | F1 | - | B1 | e2 | `==` | O53 (32) | O65 (32) | O38 | may |
| C34 | 0 | yes | F1 | - | B3 | e4 | `==` | O58 (32) | O69 (32) | O46 | may |
| C36 | 0 | yes | F2 | - | B1 | e2 | `==` | O89 (32) | O101 (32) | O74 | may |
| C37 | 0 | yes | F2 | - | B1 | e2 | `==` | O89 (32) | O101 (32) | O74 | may |
| C38 | 0 | yes | F2 | - | B1 | e2 | `==` | O89 (32) | O101 (32) | O74 | may |
| C39 | 0 | yes | F2 | - | B1 | e2 | `==` | O89 (32) | O101 (32) | O74 | may |
| C39 | 0 | yes | F2 | - | B3 | e4 | `==` | O94 (32) | O105 (32) | O82 | may |
| C40 | 0 | yes | F2 | - | B1 | e2 | `==` | O89 (32) | O101 (32) | O74 | may |
| C41 | 0 | yes | F2 | - | B1 | e2 | `==` | O89 (32) | O101 (32) | O74 | may |
| C42 | 0 | yes | F2 | - | B1 | e2 | `==` | O89 (32) | O101 (32) | O74 | may |
| C43 | 0 | yes | F2 | - | B1 | e2 | `==` | O89 (32) | O101 (32) | O74 | may |
| C43 | 0 | yes | F2 | - | B3 | e4 | `==` | O94 (32) | O105 (32) | O82 | may |
| C44 | 0 | yes | F2 | - | B1 | e2 | `==` | O89 (32) | O101 (32) | O74 | may |
| C44 | 0 | yes | F2 | - | B3 | e4 | `==` | O94 (32) | O105 (32) | O82 | may |
| C45 | 0 | yes | F2 | - | B1 | e2 | `==` | O89 (32) | O101 (32) | O74 | may |
| C45 | 0 | yes | F2 | - | B3 | e4 | `==` | O94 (32) | O105 (32) | O82 | may |
| C46 | 0 | yes | F2 | - | B1 | e2 | `==` | O89 (32) | O101 (32) | O74 | may |
| C46 | 0 | yes | F2 | - | B3 | e4 | `==` | O94 (32) | O105 (32) | O82 | may |
| C47 | 0 | yes | F2 | - | B1 | e2 | `==` | O89 (32) | O101 (32) | O74 | may |
| C47 | 0 | yes | F2 | - | B3 | e4 | `==` | O94 (32) | O105 (32) | O82 | may |
| C48 | 0 | yes | F0 | O26 | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C49 | 0 | yes | F0 | O26 | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C49 | 0 | yes | F0 | O26 | B3 | e4 | `==` | O22 (32) | O33 (32) | O10 | may |
| C50 | 0 | yes | F1 | O62 | B1 | e2 | `==` | O53 (32) | O65 (32) | O38 | may |
| C51 | 0 | yes | F1 | O62 | B1 | e2 | `==` | O53 (32) | O65 (32) | O38 | may |
| C51 | 0 | yes | F1 | O62 | B3 | e4 | `==` | O58 (32) | O69 (32) | O46 | may |
| C52 | 0 | yes | F2 | O98 | B1 | e2 | `==` | O89 (32) | O101 (32) | O74 | may |
| C53 | 0 | yes | F2 | O98 | B1 | e2 | `==` | O89 (32) | O101 (32) | O74 | may |
| C53 | 0 | yes | F2 | O98 | B3 | e4 | `==` | O94 (32) | O105 (32) | O82 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O16["F0 / V1"]
  O17["F0 / V2"]
  O18["F0 / V3"]
  O19["F0 / V4"]
  O20["F0 / V5"]
  O21["F0 / V6"]
  O22["F0 / V7"]
  O23["F0 / V8"]
  O24["F0 / V9"]
  O25["F0 / V10"]
  O26["F0 / V11"]
  O27["F0 / V12"]
  O28["F0 / V13"]
  O29["F0 / V14"]
  O32["F0 / V17"]
  O33["F0 / V18"]
  O35["F0 / V20"]
  O52["F1 / V1"]
  O53["F1 / V2"]
  O54["F1 / V3"]
  O55["F1 / V4"]
  O56["F1 / V5"]
  O57["F1 / V6"]
  O58["F1 / V7"]
  O59["F1 / V8"]
  O60["F1 / V9"]
  O61["F1 / V10"]
  O62["F1 / V11"]
  O63["F1 / V12"]
  O64["F1 / V13"]
  O65["F1 / V14"]
  O68["F1 / V17"]
  O69["F1 / V18"]
  O71["F1 / V20"]
  O88["F2 / V1"]
  O89["F2 / V2"]
  O90["F2 / V3"]
  O91["F2 / V4"]
  O92["F2 / V5"]
  O93["F2 / V6"]
  O94["F2 / V7"]
  O95["F2 / V8"]
  O96["F2 / V9"]
  O97["F2 / V10"]
  O98["F2 / V11"]
  O99["F2 / V12"]
  O100["F2 / V13"]
  O101["F2 / V14"]
  O104["F2 / V17"]
  O105["F2 / V18"]
  O107["F2 / V20"]
  O26 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O16
  O26 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O16
  O16 -->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O19
  O26 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O20
  O26 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O16
  O26 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O14| O24
  O62 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c3 / boundary O37| O52
  O62 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c4 / boundary O42| O52
  O52 -->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c4 / boundary O42| O55
  O62 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O44| O56
  O62 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c4 / boundary O45| O52
  O62 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O50| O60
  O98 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c6 / boundary O73| O88
  O98 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c7 / boundary O78| O88
  O88 -->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c7 / boundary O78| O91
  O98 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c7 / boundary O80| O92
  O98 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c7 / boundary O81| O88
  O98 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c8 / boundary O86| O96
  O26 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O16
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O16
  O28 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O17
  O16 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O17
  O17 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O18
  O29 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O18
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O19
  O28 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O19
  O26 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O20
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O20
  O28 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O21
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O21
  O28 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O22
  O16 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O22
  O22 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O10| O23
  O33 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O10| O23
  O26 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O24
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O24
  O28 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O14| O25
  O24 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O14| O25
  O62 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O36| O52
  O63 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O36| O52
  O64 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O37| O53
  O52 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O37| O53
  O53 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O38| O54
  O65 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O38| O54
  O52 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O41| O55
  O64 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O41| O55
  O62 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O43| O56
  O68 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O43| O56
  O64 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O44| O57
  O56 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O44| O57
  O64 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O45| O58
  O52 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O45| O58
  O58 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O46| O59
  O69 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O46| O59
  O62 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O49| O60
  O71 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O49| O60
  O64 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O50| O61
  O60 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O50| O61
  O98 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O72| O88
  O99 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O72| O88
  O100 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O73| O89
  O88 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O73| O89
  O89 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O74| O90
  O101 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O74| O90
  O88 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O77| O91
  O100 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O77| O91
  O98 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O79| O92
  O104 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O79| O92
  O100 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O80| O93
  O92 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O80| O93
  O100 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O81| O94
  O88 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O81| O94
  O94 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O82| O95
  O105 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O82| O95
  O98 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O85| O96
  O107 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O85| O96
  O100 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O86| O97
  O96 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O86| O97
  O16 -->|subobject / delta +1 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O19
  O26 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O20
  O26 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O14| O24
  O52 -->|subobject / delta +1 bytes / address calculation / unspecified to unspecified / c4 / boundary O42| O55
  O62 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O44| O56
  O62 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O50| O60
  O88 -->|subobject / delta +1 bytes / address calculation / unspecified to unspecified / c7 / boundary O78| O91
  O98 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c7 / boundary O80| O92
  O98 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c8 / boundary O86| O96
  O26 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O16
  O26 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O16
  O26 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O0| O16
  O16 -->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c11 / boundary O5| O19
  O16 -->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c12 / boundary O5| O19
  O16 -->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c13 / boundary O5| O19
  O26 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c15 / boundary O7| O20
  O26 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c16 / boundary O7| O20
  O26 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c17 / boundary O7| O20
  O26 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c19 / boundary O13| O24
  O26 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c20 / boundary O13| O24
  O26 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c21 / boundary O13| O24
  O62 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c3 / boundary O36| O52
  O62 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c4 / boundary O36| O52
  O62 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c5 / boundary O36| O52
  O52 -->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c24 / boundary O41| O55
  O52 -->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c25 / boundary O41| O55
  O52 -->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c26 / boundary O41| O55
  O62 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c28 / boundary O43| O56
  O62 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c29 / boundary O43| O56
  O62 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c30 / boundary O43| O56
  O62 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c32 / boundary O49| O60
  O62 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c33 / boundary O49| O60
  O62 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c34 / boundary O49| O60
  O98 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c6 / boundary O72| O88
  O98 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c7 / boundary O72| O88
  O98 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c8 / boundary O72| O88
  O88 -->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c37 / boundary O77| O91
  O88 -->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c38 / boundary O77| O91
  O88 -->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c39 / boundary O77| O91
  O98 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c41 / boundary O79| O92
  O98 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c42 / boundary O79| O92
  O98 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c43 / boundary O79| O92
  O98 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c45 / boundary O85| O96
  O98 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c46 / boundary O85| O96
  O98 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c47 / boundary O85| O96
  O16 -->|subobject / delta +1 bytes / address calculation / unspecified to unspecified / c11 / boundary O5| O19
  O16 -->|subobject / delta +1 bytes / address calculation / unspecified to unspecified / c12 / boundary O5| O19
  O16 -->|subobject / delta +1 bytes / address calculation / unspecified to unspecified / c13 / boundary O5| O19
  O26 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c15 / boundary O7| O20
  O26 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c16 / boundary O7| O20
  O26 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c17 / boundary O7| O20
  O26 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c19 / boundary O13| O24
  O26 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c20 / boundary O13| O24
  O26 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c21 / boundary O13| O24
  O52 -->|subobject / delta +1 bytes / address calculation / unspecified to unspecified / c24 / boundary O41| O55
  O52 -->|subobject / delta +1 bytes / address calculation / unspecified to unspecified / c25 / boundary O41| O55
  O52 -->|subobject / delta +1 bytes / address calculation / unspecified to unspecified / c26 / boundary O41| O55
  O62 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c28 / boundary O43| O56
  O62 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c29 / boundary O43| O56
  O62 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c30 / boundary O43| O56
  O62 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c32 / boundary O49| O60
  O62 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c33 / boundary O49| O60
  O62 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c34 / boundary O49| O60
  O88 -->|subobject / delta +1 bytes / address calculation / unspecified to unspecified / c37 / boundary O77| O91
  O88 -->|subobject / delta +1 bytes / address calculation / unspecified to unspecified / c38 / boundary O77| O91
  O88 -->|subobject / delta +1 bytes / address calculation / unspecified to unspecified / c39 / boundary O77| O91
  O98 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c41 / boundary O79| O92
  O98 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c42 / boundary O79| O92
  O98 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c43 / boundary O79| O92
  O98 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c45 / boundary O85| O96
  O98 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c46 / boundary O85| O96
  O98 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c47 / boundary O85| O96
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +0 bytes | address calculation | O26 | unspecified | O16 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +0 bytes | address calculation | O26 | unspecified | O16 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 6 |
| address expression / delta +1 bytes | address calculation | O16 | unspecified | O19 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 6 |
| address expression / delta +8 bytes | address calculation | O26 | unspecified | O20 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 8 |
| address expression / delta +0 bytes | address calculation | O26 | unspecified | O16 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 9 |
| address expression / delta +16 bytes | address calculation | O26 | unspecified | O24 | unspecified | 2 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 14 |
| address expression / delta +0 bytes | address calculation | O62 | unspecified | O52 | unspecified | 3 | `true` | must | 37 |
| address expression / delta +0 bytes | address calculation | O62 | unspecified | O52 | unspecified | 4 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 42 |
| address expression / delta +1 bytes | address calculation | O52 | unspecified | O55 | unspecified | 4 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 42 |
| address expression / delta +8 bytes | address calculation | O62 | unspecified | O56 | unspecified | 4 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 44 |
| address expression / delta +0 bytes | address calculation | O62 | unspecified | O52 | unspecified | 4 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 45 |
| address expression / delta +16 bytes | address calculation | O62 | unspecified | O60 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 50 |
| address expression / delta +0 bytes | address calculation | O98 | unspecified | O88 | unspecified | 6 | `true` | must | 73 |
| address expression / delta +0 bytes | address calculation | O98 | unspecified | O88 | unspecified | 7 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 78 |
| address expression / delta +1 bytes | address calculation | O88 | unspecified | O91 | unspecified | 7 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 78 |
| address expression / delta +8 bytes | address calculation | O98 | unspecified | O92 | unspecified | 7 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 80 |
| address expression / delta +0 bytes | address calculation | O98 | unspecified | O88 | unspecified | 7 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 81 |
| address expression / delta +16 bytes | address calculation | O98 | unspecified | O96 | unspecified | 8 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 86 |
| computed dependency | address calculation | O26 | unspecified | O16 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O27 | unspecified | O16 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O28 | unspecified | O17 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O16 | unspecified | O17 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O17 | unspecified | O18 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O29 | unspecified | O18 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O16 | unspecified | O19 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O28 | unspecified | O19 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O26 | unspecified | O20 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O32 | unspecified | O20 | unspecified | - | `true` | may | 7 |
| computed dependency | memory load | O28 | unspecified | O21 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O20 | unspecified | O21 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O28 | unspecified | O22 | unspecified | - | `true` | may | 9 |
| computed dependency | memory load | O16 | unspecified | O22 | unspecified | - | `true` | may | 9 |
| computed dependency | computed | O22 | unspecified | O23 | unspecified | - | `true` | may | 10 |
| computed dependency | computed | O33 | unspecified | O23 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O26 | unspecified | O24 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O35 | unspecified | O24 | unspecified | - | `true` | may | 13 |
| computed dependency | memory load | O28 | unspecified | O25 | unspecified | - | `true` | may | 14 |
| computed dependency | memory load | O24 | unspecified | O25 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O62 | unspecified | O52 | unspecified | - | `true` | may | 36 |
| computed dependency | address calculation | O63 | unspecified | O52 | unspecified | - | `true` | may | 36 |
| computed dependency | memory load | O64 | unspecified | O53 | unspecified | - | `true` | may | 37 |
| computed dependency | memory load | O52 | unspecified | O53 | unspecified | - | `true` | may | 37 |
| computed dependency | computed | O53 | unspecified | O54 | unspecified | - | `true` | may | 38 |
| computed dependency | computed | O65 | unspecified | O54 | unspecified | - | `true` | may | 38 |
| computed dependency | address calculation | O52 | unspecified | O55 | unspecified | - | `true` | may | 41 |
| computed dependency | address calculation | O64 | unspecified | O55 | unspecified | - | `true` | may | 41 |
| computed dependency | address calculation | O62 | unspecified | O56 | unspecified | - | `true` | may | 43 |
| computed dependency | address calculation | O68 | unspecified | O56 | unspecified | - | `true` | may | 43 |
| computed dependency | memory load | O64 | unspecified | O57 | unspecified | - | `true` | may | 44 |
| computed dependency | memory load | O56 | unspecified | O57 | unspecified | - | `true` | may | 44 |
| computed dependency | memory load | O64 | unspecified | O58 | unspecified | - | `true` | may | 45 |
| computed dependency | memory load | O52 | unspecified | O58 | unspecified | - | `true` | may | 45 |
| computed dependency | computed | O58 | unspecified | O59 | unspecified | - | `true` | may | 46 |
| computed dependency | computed | O69 | unspecified | O59 | unspecified | - | `true` | may | 46 |
| computed dependency | address calculation | O62 | unspecified | O60 | unspecified | - | `true` | may | 49 |
| computed dependency | address calculation | O71 | unspecified | O60 | unspecified | - | `true` | may | 49 |
| computed dependency | memory load | O64 | unspecified | O61 | unspecified | - | `true` | may | 50 |
| computed dependency | memory load | O60 | unspecified | O61 | unspecified | - | `true` | may | 50 |
| computed dependency | address calculation | O98 | unspecified | O88 | unspecified | - | `true` | may | 72 |
| computed dependency | address calculation | O99 | unspecified | O88 | unspecified | - | `true` | may | 72 |
| computed dependency | memory load | O100 | unspecified | O89 | unspecified | - | `true` | may | 73 |
| computed dependency | memory load | O88 | unspecified | O89 | unspecified | - | `true` | may | 73 |
| computed dependency | computed | O89 | unspecified | O90 | unspecified | - | `true` | may | 74 |
| computed dependency | computed | O101 | unspecified | O90 | unspecified | - | `true` | may | 74 |
| computed dependency | address calculation | O88 | unspecified | O91 | unspecified | - | `true` | may | 77 |
| computed dependency | address calculation | O100 | unspecified | O91 | unspecified | - | `true` | may | 77 |
| computed dependency | address calculation | O98 | unspecified | O92 | unspecified | - | `true` | may | 79 |
| computed dependency | address calculation | O104 | unspecified | O92 | unspecified | - | `true` | may | 79 |
| computed dependency | memory load | O100 | unspecified | O93 | unspecified | - | `true` | may | 80 |
| computed dependency | memory load | O92 | unspecified | O93 | unspecified | - | `true` | may | 80 |
| computed dependency | memory load | O100 | unspecified | O94 | unspecified | - | `true` | may | 81 |
| computed dependency | memory load | O88 | unspecified | O94 | unspecified | - | `true` | may | 81 |
| computed dependency | computed | O94 | unspecified | O95 | unspecified | - | `true` | may | 82 |
| computed dependency | computed | O105 | unspecified | O95 | unspecified | - | `true` | may | 82 |
| computed dependency | address calculation | O98 | unspecified | O96 | unspecified | - | `true` | may | 85 |
| computed dependency | address calculation | O107 | unspecified | O96 | unspecified | - | `true` | may | 85 |
| computed dependency | memory load | O100 | unspecified | O97 | unspecified | - | `true` | may | 86 |
| computed dependency | memory load | O96 | unspecified | O97 | unspecified | - | `true` | may | 86 |
| subobject / delta +1 bytes | address calculation | O16 | unspecified | O19 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 6 |
| subobject / delta +8 bytes | address calculation | O26 | unspecified | O20 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 8 |
| subobject / delta +16 bytes | address calculation | O26 | unspecified | O24 | unspecified | 2 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 14 |
| subobject / delta +1 bytes | address calculation | O52 | unspecified | O55 | unspecified | 4 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 42 |
| subobject / delta +8 bytes | address calculation | O62 | unspecified | O56 | unspecified | 4 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 44 |
| subobject / delta +16 bytes | address calculation | O62 | unspecified | O60 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 50 |
| subobject / delta +1 bytes | address calculation | O88 | unspecified | O91 | unspecified | 7 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 78 |
| subobject / delta +8 bytes | address calculation | O98 | unspecified | O92 | unspecified | 7 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 80 |
| subobject / delta +16 bytes | address calculation | O98 | unspecified | O96 | unspecified | 8 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 86 |
| address expression / delta +0 bytes | address calculation | O26 | unspecified | O16 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +0 bytes | address calculation | O26 | unspecified | O16 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 0 |
| address expression / delta +0 bytes | address calculation | O26 | unspecified | O16 | unspecified | 2 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 0 |
| address expression / delta +1 bytes | address calculation | O16 | unspecified | O19 | unspecified | 11 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 5 |
| address expression / delta +1 bytes | address calculation | O16 | unspecified | O19 | unspecified | 12 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 5 |
| address expression / delta +1 bytes | address calculation | O16 | unspecified | O19 | unspecified | 13 | `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | must | 5 |
| address expression / delta +8 bytes | address calculation | O26 | unspecified | O20 | unspecified | 15 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 7 |
| address expression / delta +8 bytes | address calculation | O26 | unspecified | O20 | unspecified | 16 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 7 |
| address expression / delta +8 bytes | address calculation | O26 | unspecified | O20 | unspecified | 17 | `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | must | 7 |
| address expression / delta +16 bytes | address calculation | O26 | unspecified | O24 | unspecified | 19 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 13 |
| address expression / delta +16 bytes | address calculation | O26 | unspecified | O24 | unspecified | 20 | `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4))` | must | 13 |
| address expression / delta +16 bytes | address calculation | O26 | unspecified | O24 | unspecified | 21 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 13 |
| address expression / delta +0 bytes | address calculation | O62 | unspecified | O52 | unspecified | 3 | `true` | must | 36 |
| address expression / delta +0 bytes | address calculation | O62 | unspecified | O52 | unspecified | 4 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 36 |
| address expression / delta +0 bytes | address calculation | O62 | unspecified | O52 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 36 |
| address expression / delta +1 bytes | address calculation | O52 | unspecified | O55 | unspecified | 24 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 41 |
| address expression / delta +1 bytes | address calculation | O52 | unspecified | O55 | unspecified | 25 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 41 |
| address expression / delta +1 bytes | address calculation | O52 | unspecified | O55 | unspecified | 26 | `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | must | 41 |
| address expression / delta +8 bytes | address calculation | O62 | unspecified | O56 | unspecified | 28 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 43 |
| address expression / delta +8 bytes | address calculation | O62 | unspecified | O56 | unspecified | 29 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 43 |
| address expression / delta +8 bytes | address calculation | O62 | unspecified | O56 | unspecified | 30 | `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | must | 43 |
| address expression / delta +16 bytes | address calculation | O62 | unspecified | O60 | unspecified | 32 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 49 |
| address expression / delta +16 bytes | address calculation | O62 | unspecified | O60 | unspecified | 33 | `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4))` | must | 49 |
| address expression / delta +16 bytes | address calculation | O62 | unspecified | O60 | unspecified | 34 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 49 |
| address expression / delta +0 bytes | address calculation | O98 | unspecified | O88 | unspecified | 6 | `true` | must | 72 |
| address expression / delta +0 bytes | address calculation | O98 | unspecified | O88 | unspecified | 7 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 72 |
| address expression / delta +0 bytes | address calculation | O98 | unspecified | O88 | unspecified | 8 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 72 |
| address expression / delta +1 bytes | address calculation | O88 | unspecified | O91 | unspecified | 37 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 77 |
| address expression / delta +1 bytes | address calculation | O88 | unspecified | O91 | unspecified | 38 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 77 |
| address expression / delta +1 bytes | address calculation | O88 | unspecified | O91 | unspecified | 39 | `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | must | 77 |
| address expression / delta +8 bytes | address calculation | O98 | unspecified | O92 | unspecified | 41 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 79 |
| address expression / delta +8 bytes | address calculation | O98 | unspecified | O92 | unspecified | 42 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 79 |
| address expression / delta +8 bytes | address calculation | O98 | unspecified | O92 | unspecified | 43 | `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | must | 79 |
| address expression / delta +16 bytes | address calculation | O98 | unspecified | O96 | unspecified | 45 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 85 |
| address expression / delta +16 bytes | address calculation | O98 | unspecified | O96 | unspecified | 46 | `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4))` | must | 85 |
| address expression / delta +16 bytes | address calculation | O98 | unspecified | O96 | unspecified | 47 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 85 |
| subobject / delta +1 bytes | address calculation | O16 | unspecified | O19 | unspecified | 11 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 5 |
| subobject / delta +1 bytes | address calculation | O16 | unspecified | O19 | unspecified | 12 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 5 |
| subobject / delta +1 bytes | address calculation | O16 | unspecified | O19 | unspecified | 13 | `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | must | 5 |
| subobject / delta +8 bytes | address calculation | O26 | unspecified | O20 | unspecified | 15 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 7 |
| subobject / delta +8 bytes | address calculation | O26 | unspecified | O20 | unspecified | 16 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 7 |
| subobject / delta +8 bytes | address calculation | O26 | unspecified | O20 | unspecified | 17 | `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | must | 7 |
| subobject / delta +16 bytes | address calculation | O26 | unspecified | O24 | unspecified | 19 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 13 |
| subobject / delta +16 bytes | address calculation | O26 | unspecified | O24 | unspecified | 20 | `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4))` | must | 13 |
| subobject / delta +16 bytes | address calculation | O26 | unspecified | O24 | unspecified | 21 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 13 |
| subobject / delta +1 bytes | address calculation | O52 | unspecified | O55 | unspecified | 24 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 41 |
| subobject / delta +1 bytes | address calculation | O52 | unspecified | O55 | unspecified | 25 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 41 |
| subobject / delta +1 bytes | address calculation | O52 | unspecified | O55 | unspecified | 26 | `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | must | 41 |
| subobject / delta +8 bytes | address calculation | O62 | unspecified | O56 | unspecified | 28 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 43 |
| subobject / delta +8 bytes | address calculation | O62 | unspecified | O56 | unspecified | 29 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 43 |
| subobject / delta +8 bytes | address calculation | O62 | unspecified | O56 | unspecified | 30 | `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | must | 43 |
| subobject / delta +16 bytes | address calculation | O62 | unspecified | O60 | unspecified | 32 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 49 |
| subobject / delta +16 bytes | address calculation | O62 | unspecified | O60 | unspecified | 33 | `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4))` | must | 49 |
| subobject / delta +16 bytes | address calculation | O62 | unspecified | O60 | unspecified | 34 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 49 |
| subobject / delta +1 bytes | address calculation | O88 | unspecified | O91 | unspecified | 37 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 77 |
| subobject / delta +1 bytes | address calculation | O88 | unspecified | O91 | unspecified | 38 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 77 |
| subobject / delta +1 bytes | address calculation | O88 | unspecified | O91 | unspecified | 39 | `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | must | 77 |
| subobject / delta +8 bytes | address calculation | O98 | unspecified | O92 | unspecified | 41 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 79 |
| subobject / delta +8 bytes | address calculation | O98 | unspecified | O92 | unspecified | 42 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 79 |
| subobject / delta +8 bytes | address calculation | O98 | unspecified | O92 | unspecified | 43 | `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | must | 79 |
| subobject / delta +16 bytes | address calculation | O98 | unspecified | O96 | unspecified | 45 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 85 |
| subobject / delta +16 bytes | address calculation | O98 | unspecified | O96 | unspecified | 46 | `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4))` | must | 85 |
| subobject / delta +16 bytes | address calculation | O98 | unspecified | O96 | unspecified | 47 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 85 |

## Independent machine oracle

### MUST

- The report shows one-, two-, and four-byte STORE widths at the same unaligned +1 discriminator offset.
- Each current tag query remains incomplete and has no exact must-reaching STORE.

### MAY

- The earlier `kind == 1` guard remains attached to its historical route.
- The independent +0x08 and +0x10 payload reads remain present in every fixture.

### MUST NOT

- An unaligned partial overlap is widened into a complete exact four-byte discriminator value.
- A partial overwrite removes unrelated payload memory observations.

## Unresolved frontiers

- **no_caller_for_implicit_entry** at `partial_tag_overlap_2_bytes/O7`: Backward transparent value flow could not reach a complete source for the stored value.
- **no_caller_for_implicit_entry** at `partial_tag_overlap_1_byte/O7`: Backward transparent value flow could not reach a complete source for the stored value.
- **no_caller_for_implicit_entry** at `partial_tag_overlap_4_bytes/O7`: Backward transparent value flow could not reach a complete source for the stored value.
- **partial_memory_byte_coverage** at `partial_tag_overlap_2_bytes/V11` / G0: Same-object discriminator and caller-context analysis returned an open frontier.
- **partial_memory_byte_coverage** at `partial_tag_overlap_1_byte/V11` / G1: Same-object discriminator and caller-context analysis returned an open frontier.
- **partial_memory_byte_coverage** at `partial_tag_overlap_4_bytes/V11` / G2: Same-object discriminator and caller-context analysis returned an open frontier.
- **local_store_not_proven_reaching** at `partial_tag_overlap_2_bytes/O2` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **partial_memory_byte_coverage** at `partial_tag_overlap_2_bytes/O10` / G0 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `partial_tag_overlap_1_byte/O2` / G1 / context C3: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **partial_memory_byte_coverage** at `partial_tag_overlap_1_byte/O10` / G1 / context C4: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `partial_tag_overlap_4_bytes/O2` / G2 / context C6: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **partial_memory_byte_coverage** at `partial_tag_overlap_4_bytes/O10` / G2 / context C7: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
