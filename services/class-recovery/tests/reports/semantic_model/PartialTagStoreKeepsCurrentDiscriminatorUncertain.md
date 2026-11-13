# PartialTagStoreKeepsCurrentDiscriminatorUncertain

An unknown one-byte write overlaps byte +1 of a four-byte discriminator after a historical kind == 1 branch. The analyzer must retain both payload accesses, keep the old branch predicate, and leave the current tag state open.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `stress-partial-tag-store-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 16 / 20 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 5 / 3 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 50 / 5 / 66 / 4 |
| Source instructions / exact encodings / observed bytes | 5 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `memory_epoch_guard` | 0 / 5 | 0 B | partial | `unavailable` | 0 |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function memory_epoch_guard

Entry: `ram:0xa20800`; graph revision: 1; operations: 16; values: 20.

### Independent source-model oracle

```c
struct MutableTag { unsigned int kind; unsigned int pad; unsigned long long a; unsigned long long b; };
void partial_epoch(MutableTag *p) {
    unsigned int observed = p->kind;
    if (observed == 1) {
        write8((unsigned char *)&p->kind + 1, unknown_byte);
        observe64(p->a);
        if (p->kind == 2) observe64(p->b);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20800 | 0 | INT_ADD | unique:0xa20900:8 | register:0x8:8, const:0x0:8 |
| ram:0xa20800 | 1 | LOAD | unique:0xa20908:4 | const:0x1:8, unique:0xa20900:8 |
| ram:0xa20800 | 2 | INT_EQUAL | unique:0xa2090c:1 | unique:0xa20908:4, const:0x1:4 |
| ram:0xa20800 | 3 | CBRANCH | - | const:0xa20803:8, unique:0xa2090c:1 |
| ram:0xa20801 | 0 | RETURN | - | const:0x0:8 |
| ram:0xa20803 | 0 | INT_ADD | unique:0xa20938:8 | unique:0xa20900:8, const:0x1:8 |
| ram:0xa20803 | 1 | STORE | - | const:0x1:8, unique:0xa20938:8, register:0x50:1 |
| ram:0xa20803 | 2 | INT_ADD | unique:0xa20910:8 | register:0x8:8, const:0x8:8 |
| ram:0xa20803 | 3 | LOAD | unique:0xa20918:8 | const:0x1:8, unique:0xa20910:8 |
| ram:0xa20803 | 4 | LOAD | unique:0xa20920:4 | const:0x1:8, unique:0xa20900:8 |
| ram:0xa20803 | 5 | INT_EQUAL | unique:0xa20924:1 | unique:0xa20920:4, const:0x2:4 |
| ram:0xa20803 | 6 | CBRANCH | - | const:0xa20806:8, unique:0xa20924:1 |
| ram:0xa20804 | 0 | RETURN | - | const:0x0:8 |
| ram:0xa20806 | 0 | INT_ADD | unique:0xa20928:8 | register:0x8:8, const:0x10:8 |
| ram:0xa20806 | 1 | LOAD | unique:0xa20930:8 | const:0x1:8, unique:0xa20928:8 |
| ram:0xa20806 | 2 | RETURN | - | const:0x0:8 |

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
| 2 | 1 | 3 | `value:v2[unique:10619144:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:10619144:4] != const:1:4` | no |
| 4 | 3 | 5 | `value:v7[unique:10619168:4] == const:2:4` | no |
| 5 | 3 | 4 | `value:v7[unique:10619168:4] != const:2:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 0 | no |
| 2 | 7 | 1 bytes | write | 1 | no |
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
| G0 | 1 | 1 bytes | whole access |  | write | unknown (no typed use) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G0 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G0 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 4 | yes | +0x0/4B / R / integer<br>+0x1/1B / W<br>+0x8/8B / R<br>+0x10/8B / R | F0, F1, F2, F3, F4 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |
| G4 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (memory_epoch_guard / op2)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (memory_epoch_guard / op2)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (memory_epoch_guard / op2)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (memory_epoch_guard / op2)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (memory_epoch_guard / op7)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (memory_epoch_guard / op7)` |
| `O19 (memory_epoch_guard / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (memory_epoch_guard / op7)` |
| `O19 (memory_epoch_guard / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (memory_epoch_guard / op7)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O8 (memory_epoch_guard / op9)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O8 (memory_epoch_guard / op9)` |
| `O20 (memory_epoch_guard / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O8 (memory_epoch_guard / op9)` |
| `O20 (memory_epoch_guard / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O8 (memory_epoch_guard / op9)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O9 (memory_epoch_guard / op10)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O9 (memory_epoch_guard / op10)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O9 (memory_epoch_guard / op10)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O9 (memory_epoch_guard / op10)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O14 (memory_epoch_guard / op15)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O14 (memory_epoch_guard / op15)` |
| `O24 (memory_epoch_guard / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O14 (memory_epoch_guard / op15)` |
| `O24 (memory_epoch_guard / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O14 (memory_epoch_guard / op15)` |
| `O18 (memory_epoch_guard / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O2 (memory_epoch_guard / op3)` |
| `O17 (memory_epoch_guard / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O2 (memory_epoch_guard / op3)` |
| `O18 (memory_epoch_guard / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O3 (memory_epoch_guard / op4)` |
| `O23 (memory_epoch_guard / V8)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O10 (memory_epoch_guard / op11)` |
| `O22 (memory_epoch_guard / V7)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O10 (memory_epoch_guard / op11)` |
| `O23 (memory_epoch_guard / V8)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O11 (memory_epoch_guard / op12)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (memory_epoch_guard / op2)` |
| `O19 (memory_epoch_guard / V4)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (memory_epoch_guard / op7)` |
| `O20 (memory_epoch_guard / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O8 (memory_epoch_guard / op9)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O9 (memory_epoch_guard / op10)` |
| `O24 (memory_epoch_guard / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O14 (memory_epoch_guard / op15)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (memory_epoch_guard / op2)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (memory_epoch_guard / op7)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (memory_epoch_guard / op7)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O14 (memory_epoch_guard / op15)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (memory_epoch_guard / op2)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (memory_epoch_guard / op7)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O0 (memory_epoch_guard / op1)` |
| `O20 (memory_epoch_guard / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C9 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O7 (memory_epoch_guard / op8)` |
| `O20 (memory_epoch_guard / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C10 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O7 (memory_epoch_guard / op8)` |
| `O20 (memory_epoch_guard / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C11 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O7 (memory_epoch_guard / op8)` |
| `O24 (memory_epoch_guard / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O13 (memory_epoch_guard / op14)` |
| `O24 (memory_epoch_guard / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C14 / `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4))` | `O13 (memory_epoch_guard / op14)` |
| `O24 (memory_epoch_guard / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C15 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O13 (memory_epoch_guard / op14)` |
| `O19 (memory_epoch_guard / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (memory_epoch_guard / op6)` |
| `O19 (memory_epoch_guard / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C6 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (memory_epoch_guard / op6)` |
| `O19 (memory_epoch_guard / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C7 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O5 (memory_epoch_guard / op6)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (memory_epoch_guard / op6)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C6 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (memory_epoch_guard / op6)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C7 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O5 (memory_epoch_guard / op6)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C9 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O7 (memory_epoch_guard / op8)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C10 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O7 (memory_epoch_guard / op8)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C11 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O7 (memory_epoch_guard / op8)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O13 (memory_epoch_guard / op14)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C14 / `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4))` | `O13 (memory_epoch_guard / op14)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C15 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O13 (memory_epoch_guard / op14)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C5 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (memory_epoch_guard / op6)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C6 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (memory_epoch_guard / op6)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C7 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O5 (memory_epoch_guard / op6)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C9 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O7 (memory_epoch_guard / op8)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C10 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O7 (memory_epoch_guard / op8)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C11 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O7 (memory_epoch_guard / op8)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C13 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O13 (memory_epoch_guard / op14)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C14 / `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4))` | `O13 (memory_epoch_guard / op14)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C15 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O13 (memory_epoch_guard / op14)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | `O0 (memory_epoch_guard / op1)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C2 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C2 | 0 | yes | F0 | - | B3 | e4 | `==` | O22 (32) | O33 (32) | O10 | may |
| C4 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C5 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C6 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C7 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C7 | 0 | yes | F0 | - | B3 | e4 | `==` | O22 (32) | O33 (32) | O10 | may |
| C8 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C9 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C10 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C11 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C11 | 0 | yes | F0 | - | B3 | e4 | `==` | O22 (32) | O33 (32) | O10 | may |
| C12 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C12 | 0 | yes | F0 | - | B3 | e4 | `==` | O22 (32) | O33 (32) | O10 | may |
| C13 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C13 | 0 | yes | F0 | - | B3 | e4 | `==` | O22 (32) | O33 (32) | O10 | may |
| C14 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C14 | 0 | yes | F0 | - | B3 | e4 | `==` | O22 (32) | O33 (32) | O10 | may |
| C15 | 0 | yes | F0 | - | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C15 | 0 | yes | F0 | - | B3 | e4 | `==` | O22 (32) | O33 (32) | O10 | may |
| C16 | 0 | yes | F0 | O26 | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C17 | 0 | yes | F0 | O26 | B1 | e2 | `==` | O17 (32) | O29 (32) | O2 | may |
| C17 | 0 | yes | F0 | O26 | B3 | e4 | `==` | O22 (32) | O33 (32) | O10 | may |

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
  O26 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O16
  O26 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O16
  O16 -->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O19
  O26 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O20
  O26 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O16
  O26 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O14| O24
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
  O16 -->|subobject / delta +1 bytes / address calculation / unspecified to unspecified / c1 / boundary O6| O19
  O26 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O20
  O26 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O14| O24
  O26 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O16
  O26 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O16
  O26 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O0| O16
  O16 -->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c5 / boundary O5| O19
  O16 -->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c6 / boundary O5| O19
  O16 -->|address expression / delta +1 bytes / address calculation / unspecified to unspecified / c7 / boundary O5| O19
  O26 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c9 / boundary O7| O20
  O26 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c10 / boundary O7| O20
  O26 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c11 / boundary O7| O20
  O26 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c13 / boundary O13| O24
  O26 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c14 / boundary O13| O24
  O26 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c15 / boundary O13| O24
  O16 -->|subobject / delta +1 bytes / address calculation / unspecified to unspecified / c5 / boundary O5| O19
  O16 -->|subobject / delta +1 bytes / address calculation / unspecified to unspecified / c6 / boundary O5| O19
  O16 -->|subobject / delta +1 bytes / address calculation / unspecified to unspecified / c7 / boundary O5| O19
  O26 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c9 / boundary O7| O20
  O26 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c10 / boundary O7| O20
  O26 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c11 / boundary O7| O20
  O26 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c13 / boundary O13| O24
  O26 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c14 / boundary O13| O24
  O26 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c15 / boundary O13| O24
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +0 bytes | address calculation | O26 | unspecified | O16 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +0 bytes | address calculation | O26 | unspecified | O16 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 6 |
| address expression / delta +1 bytes | address calculation | O16 | unspecified | O19 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 6 |
| address expression / delta +8 bytes | address calculation | O26 | unspecified | O20 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 8 |
| address expression / delta +0 bytes | address calculation | O26 | unspecified | O16 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 9 |
| address expression / delta +16 bytes | address calculation | O26 | unspecified | O24 | unspecified | 2 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 14 |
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
| subobject / delta +1 bytes | address calculation | O16 | unspecified | O19 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 6 |
| subobject / delta +8 bytes | address calculation | O26 | unspecified | O20 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 8 |
| subobject / delta +16 bytes | address calculation | O26 | unspecified | O24 | unspecified | 2 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 14 |
| address expression / delta +0 bytes | address calculation | O26 | unspecified | O16 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +0 bytes | address calculation | O26 | unspecified | O16 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 0 |
| address expression / delta +0 bytes | address calculation | O26 | unspecified | O16 | unspecified | 2 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 0 |
| address expression / delta +1 bytes | address calculation | O16 | unspecified | O19 | unspecified | 5 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 5 |
| address expression / delta +1 bytes | address calculation | O16 | unspecified | O19 | unspecified | 6 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 5 |
| address expression / delta +1 bytes | address calculation | O16 | unspecified | O19 | unspecified | 7 | `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | must | 5 |
| address expression / delta +8 bytes | address calculation | O26 | unspecified | O20 | unspecified | 9 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 7 |
| address expression / delta +8 bytes | address calculation | O26 | unspecified | O20 | unspecified | 10 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 7 |
| address expression / delta +8 bytes | address calculation | O26 | unspecified | O20 | unspecified | 11 | `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | must | 7 |
| address expression / delta +16 bytes | address calculation | O26 | unspecified | O24 | unspecified | 13 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 13 |
| address expression / delta +16 bytes | address calculation | O26 | unspecified | O24 | unspecified | 14 | `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4))` | must | 13 |
| address expression / delta +16 bytes | address calculation | O26 | unspecified | O24 | unspecified | 15 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 13 |
| subobject / delta +1 bytes | address calculation | O16 | unspecified | O19 | unspecified | 5 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 5 |
| subobject / delta +1 bytes | address calculation | O16 | unspecified | O19 | unspecified | 6 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 5 |
| subobject / delta +1 bytes | address calculation | O16 | unspecified | O19 | unspecified | 7 | `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | must | 5 |
| subobject / delta +8 bytes | address calculation | O26 | unspecified | O20 | unspecified | 9 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 7 |
| subobject / delta +8 bytes | address calculation | O26 | unspecified | O20 | unspecified | 10 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 7 |
| subobject / delta +8 bytes | address calculation | O26 | unspecified | O20 | unspecified | 11 | `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | must | 7 |
| subobject / delta +16 bytes | address calculation | O26 | unspecified | O24 | unspecified | 13 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 13 |
| subobject / delta +16 bytes | address calculation | O26 | unspecified | O24 | unspecified | 14 | `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4))` | must | 13 |
| subobject / delta +16 bytes | address calculation | O26 | unspecified | O24 | unspecified | 15 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v7[unique:slot6:4] == const:2:4)` | must | 13 |

## Independent machine oracle

### MUST

- The +0x08 and +0x10 payload reads remain present as machine field observations.
- The one-byte write is recorded at tag offset +0x01 with width 1 byte and leaves the full current tag unresolved.

### MAY

- The partial STORE does not erase the historical branch fact or the payload memory observations.

### MUST NOT

- The unknown byte at tag offset +0x01 is reported as a complete four-byte kind value.
- The unresolved overwritten byte is silently replaced with zero.
- The partial write causes unrelated payload fields to disappear.

## Unresolved frontiers

- **no_caller_for_implicit_entry** at `memory_epoch_guard/O7`: Backward transparent value flow could not reach a complete source for the stored value.
- **partial_memory_byte_coverage** at `memory_epoch_guard/V11` / G0: Same-object discriminator and caller-context analysis returned an open frontier.
- **local_store_not_proven_reaching** at `memory_epoch_guard/O2` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **partial_memory_byte_coverage** at `memory_epoch_guard/O10` / G0 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
