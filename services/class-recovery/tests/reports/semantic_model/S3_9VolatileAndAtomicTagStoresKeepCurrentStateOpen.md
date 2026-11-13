# S3_9VolatileAndAtomicTagStoresKeepCurrentStateOpen

The volatile and atomic fixtures each store the constant tag value 2 after a historical kind == 1 guard. Since externally mutable volatile memory and concurrent atomic memory are not modeled as stable sequential state, a later tag read remains unresolved. The raw graph labels the exact access annotation explicitly.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `stress-volatile-atomic-tag-stores-v1` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 2 / 30 / 36 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 10 / 6 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 80 / 10 / 112 / 6 |
| Source instructions / exact encodings / observed bytes | 10 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `atomic_tag_store` | 0 / 5 | 0 B | partial | `unavailable` | 0 |
| `volatile_tag_store` | 0 / 5 | 0 B | partial | `unavailable` | 0 |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function volatile_tag_store

Entry: `ram:0xa20f00`; graph revision: 1; operations: 15; values: 18.

### Independent source-model oracle

```c
struct MutableTag { unsigned int kind; unsigned int pad; unsigned long long payload; };
void volatile_tag_store(MutableTag *p) {
    unsigned int observed = p->kind;
    if (observed == 1) {
        volatile_store(&p->kind, 2);
        observe64(p->payload);
        if (p->kind == 2) observe64(p->payload);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20f00 | 0 | INT_ADD | unique:0xa21000:8 | register:0x8:8, const:0x0:8 |
| ram:0xa20f00 | 1 | LOAD | unique:0xa21008:4 | const:0x1:8, unique:0xa21000:8 |
| ram:0xa20f00 | 2 | INT_EQUAL | unique:0xa2100c:1 | unique:0xa21008:4, const:0x1:4 |
| ram:0xa20f00 | 3 | CBRANCH | - | const:0xa20f03:8, unique:0xa2100c:1 |
| ram:0xa20f01 | 0 | RETURN | - | const:0x0:8 |
| ram:0xa20f03 | 0 | STORE | - | const:0x1:8, unique:0xa21000:8, const:0x2:4 |
| ram:0xa20f03 | 1 | INT_ADD | unique:0xa21010:8 | register:0x8:8, const:0x8:8 |
| ram:0xa20f03 | 2 | LOAD | unique:0xa21018:8 | const:0x1:8, unique:0xa21010:8 |
| ram:0xa20f03 | 3 | LOAD | unique:0xa21020:4 | const:0x1:8, unique:0xa21000:8 |
| ram:0xa20f03 | 4 | INT_EQUAL | unique:0xa21024:1 | unique:0xa21020:4, const:0x2:4 |
| ram:0xa20f03 | 5 | CBRANCH | - | const:0xa20f06:8, unique:0xa21024:1 |
| ram:0xa20f04 | 0 | RETURN | - | const:0x0:8 |
| ram:0xa20f06 | 0 | INT_ADD | unique:0xa21028:8 | register:0x8:8, const:0x10:8 |
| ram:0xa20f06 | 1 | LOAD | unique:0xa21030:8 | const:0x1:8, unique:0xa21028:8 |
| ram:0xa20f06 | 2 | RETURN | - | const:0x0:8 |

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
| 2 | 1 | 3 | `value:v2[unique:10620936:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:10620936:4] != const:1:4` | no |
| 4 | 3 | 5 | `value:v6[unique:10620960:4] == const:2:4` | no |
| 5 | 3 | 4 | `value:v6[unique:10620960:4] != const:2:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 0 | no |
| 2 | 6 | 4 bytes | write | 0 | no |
| 3 | 8 | 8 bytes | read | 8 | no |
| 4 | 9 | 4 bytes | read | 0 | no |
| 5 | 14 | 8 bytes | read | 16 | no |

## Function atomic_tag_store

Entry: `ram:0xa21000`; graph revision: 2; operations: 15; values: 18.

### Independent source-model oracle

```c
struct MutableTag { unsigned int kind; unsigned int pad; unsigned long long payload; };
void atomic_tag_store(MutableTag *p) {
    unsigned int observed = p->kind;
    if (observed == 1) {
        atomic_store(&p->kind, 2);
        observe64(p->payload);
        if (p->kind == 2) observe64(p->payload);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21000 | 0 | INT_ADD | unique:0xa21100:8 | register:0x8:8, const:0x0:8 |
| ram:0xa21000 | 1 | LOAD | unique:0xa21108:4 | const:0x1:8, unique:0xa21100:8 |
| ram:0xa21000 | 2 | INT_EQUAL | unique:0xa2110c:1 | unique:0xa21108:4, const:0x1:4 |
| ram:0xa21000 | 3 | CBRANCH | - | const:0xa21003:8, unique:0xa2110c:1 |
| ram:0xa21001 | 0 | RETURN | - | const:0x0:8 |
| ram:0xa21003 | 0 | STORE | - | const:0x1:8, unique:0xa21100:8, const:0x2:4 |
| ram:0xa21003 | 1 | INT_ADD | unique:0xa21110:8 | register:0x8:8, const:0x8:8 |
| ram:0xa21003 | 2 | LOAD | unique:0xa21118:8 | const:0x1:8, unique:0xa21110:8 |
| ram:0xa21003 | 3 | LOAD | unique:0xa21120:4 | const:0x1:8, unique:0xa21100:8 |
| ram:0xa21003 | 4 | INT_EQUAL | unique:0xa21124:1 | unique:0xa21120:4, const:0x2:4 |
| ram:0xa21003 | 5 | CBRANCH | - | const:0xa21006:8, unique:0xa21124:1 |
| ram:0xa21004 | 0 | RETURN | - | const:0x0:8 |
| ram:0xa21006 | 0 | INT_ADD | unique:0xa21128:8 | register:0x8:8, const:0x10:8 |
| ram:0xa21006 | 1 | LOAD | unique:0xa21130:8 | const:0x1:8, unique:0xa21128:8 |
| ram:0xa21006 | 2 | RETURN | - | const:0x0:8 |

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
| 2 | 1 | 3 | `value:v2[unique:10621192:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:10621192:4] != const:1:4` | no |
| 4 | 3 | 5 | `value:v6[unique:10621216:4] == const:2:4` | no |
| 5 | 3 | 4 | `value:v6[unique:10621216:4] != const:2:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 0 | no |
| 2 | 6 | 4 bytes | write | 0 | no |
| 3 | 8 | 8 bytes | read | 8 | no |
| 4 | 9 | 4 bytes | read | 0 | no |
| 5 | 14 | 8 bytes | read | 16 | no |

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
| G0 | 0 | 4 bytes | whole access |  | write | unknown (no typed use) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G0 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G0 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | must | machine observation |
| G1 | 0 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G1 | 0 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G1 | 0 | 4 bytes | whole access |  | write | unknown (no typed use) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G1 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | machine observation |
| G1 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G1 | 3 | yes | +0x0/4B / RW / integer<br>+0x8/8B / R<br>+0x10/8B / R | F0, F1, F2, F3, F4, F5, F6, F7, F8, F9 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (atomic_tag_store / op2)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (atomic_tag_store / op2)` |
| `O15 (atomic_tag_store / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (atomic_tag_store / op2)` |
| `O15 (atomic_tag_store / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (atomic_tag_store / op2)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (atomic_tag_store / op6)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (atomic_tag_store / op6)` |
| `O15 (atomic_tag_store / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (atomic_tag_store / op6)` |
| `O15 (atomic_tag_store / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (atomic_tag_store / op6)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O7 (atomic_tag_store / op8)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O7 (atomic_tag_store / op8)` |
| `O18 (atomic_tag_store / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O7 (atomic_tag_store / op8)` |
| `O18 (atomic_tag_store / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O7 (atomic_tag_store / op8)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O8 (atomic_tag_store / op9)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O8 (atomic_tag_store / op9)` |
| `O15 (atomic_tag_store / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O8 (atomic_tag_store / op9)` |
| `O15 (atomic_tag_store / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O8 (atomic_tag_store / op9)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O13 (atomic_tag_store / op14)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O13 (atomic_tag_store / op14)` |
| `O22 (atomic_tag_store / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O13 (atomic_tag_store / op14)` |
| `O22 (atomic_tag_store / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O13 (atomic_tag_store / op14)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O34 (volatile_tag_store / op2)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O34 (volatile_tag_store / op2)` |
| `O48 (volatile_tag_store / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C3 / `true` | `O34 (volatile_tag_store / op2)` |
| `O48 (volatile_tag_store / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C3 / `true` | `O34 (volatile_tag_store / op2)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O38 (volatile_tag_store / op6)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O38 (volatile_tag_store / op6)` |
| `O48 (volatile_tag_store / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O38 (volatile_tag_store / op6)` |
| `O48 (volatile_tag_store / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O38 (volatile_tag_store / op6)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O40 (volatile_tag_store / op8)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O40 (volatile_tag_store / op8)` |
| `O51 (volatile_tag_store / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O40 (volatile_tag_store / op8)` |
| `O51 (volatile_tag_store / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O40 (volatile_tag_store / op8)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O41 (volatile_tag_store / op9)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O41 (volatile_tag_store / op9)` |
| `O48 (volatile_tag_store / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O41 (volatile_tag_store / op9)` |
| `O48 (volatile_tag_store / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O41 (volatile_tag_store / op9)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O46 (volatile_tag_store / op14)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O46 (volatile_tag_store / op14)` |
| `O55 (volatile_tag_store / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O46 (volatile_tag_store / op14)` |
| `O55 (volatile_tag_store / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O46 (volatile_tag_store / op14)` |
| `O17 (atomic_tag_store / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O2 (atomic_tag_store / op3)` |
| `O16 (atomic_tag_store / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O2 (atomic_tag_store / op3)` |
| `O17 (atomic_tag_store / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O3 (atomic_tag_store / op4)` |
| `O21 (atomic_tag_store / V7)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O9 (atomic_tag_store / op10)` |
| `O20 (atomic_tag_store / V6)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O9 (atomic_tag_store / op10)` |
| `O21 (atomic_tag_store / V7)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O10 (atomic_tag_store / op11)` |
| `O50 (volatile_tag_store / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O35 (volatile_tag_store / op3)` |
| `O49 (volatile_tag_store / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O35 (volatile_tag_store / op3)` |
| `O50 (volatile_tag_store / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O36 (volatile_tag_store / op4)` |
| `O54 (volatile_tag_store / V7)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O42 (volatile_tag_store / op10)` |
| `O53 (volatile_tag_store / V6)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O42 (volatile_tag_store / op10)` |
| `O54 (volatile_tag_store / V7)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O43 (volatile_tag_store / op11)` |
| `O15 (atomic_tag_store / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (atomic_tag_store / op2)` |
| `O15 (atomic_tag_store / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (atomic_tag_store / op6)` |
| `O18 (atomic_tag_store / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O7 (atomic_tag_store / op8)` |
| `O15 (atomic_tag_store / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O8 (atomic_tag_store / op9)` |
| `O22 (atomic_tag_store / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O13 (atomic_tag_store / op14)` |
| `O48 (volatile_tag_store / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O34 (volatile_tag_store / op2)` |
| `O48 (volatile_tag_store / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O38 (volatile_tag_store / op6)` |
| `O51 (volatile_tag_store / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O40 (volatile_tag_store / op8)` |
| `O48 (volatile_tag_store / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O41 (volatile_tag_store / op9)` |
| `O55 (volatile_tag_store / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O46 (volatile_tag_store / op14)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (atomic_tag_store / op2)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (atomic_tag_store / op6)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (atomic_tag_store / op2)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O5 (atomic_tag_store / op6)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O13 (atomic_tag_store / op14)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C3 / `true` | `O34 (volatile_tag_store / op2)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O38 (volatile_tag_store / op6)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C3 / `true` | `O34 (volatile_tag_store / op2)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C4 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O38 (volatile_tag_store / op6)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O46 (volatile_tag_store / op14)` |
| `O15 (atomic_tag_store / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O0 (atomic_tag_store / op1)` |
| `O18 (atomic_tag_store / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C8 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (atomic_tag_store / op7)` |
| `O18 (atomic_tag_store / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C9 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (atomic_tag_store / op7)` |
| `O18 (atomic_tag_store / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C10 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O6 (atomic_tag_store / op7)` |
| `O22 (atomic_tag_store / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C12 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O12 (atomic_tag_store / op13)` |
| `O22 (atomic_tag_store / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C13 / `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4))` | `O12 (atomic_tag_store / op13)` |
| `O22 (atomic_tag_store / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C14 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O12 (atomic_tag_store / op13)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C8 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (atomic_tag_store / op7)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C9 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (atomic_tag_store / op7)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C10 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O6 (atomic_tag_store / op7)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C12 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O12 (atomic_tag_store / op13)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C13 / `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4))` | `O12 (atomic_tag_store / op13)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C14 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O12 (atomic_tag_store / op13)` |
| `O48 (volatile_tag_store / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O33 (volatile_tag_store / op1)` |
| `O51 (volatile_tag_store / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C17 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O39 (volatile_tag_store / op7)` |
| `O51 (volatile_tag_store / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C18 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O39 (volatile_tag_store / op7)` |
| `O51 (volatile_tag_store / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C19 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O39 (volatile_tag_store / op7)` |
| `O55 (volatile_tag_store / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C21 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O45 (volatile_tag_store / op13)` |
| `O55 (volatile_tag_store / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C22 / `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4))` | `O45 (volatile_tag_store / op13)` |
| `O55 (volatile_tag_store / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C23 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O45 (volatile_tag_store / op13)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C17 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O39 (volatile_tag_store / op7)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C18 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O39 (volatile_tag_store / op7)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C19 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O39 (volatile_tag_store / op7)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C21 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O45 (volatile_tag_store / op13)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C22 / `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4))` | `O45 (volatile_tag_store / op13)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C23 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O45 (volatile_tag_store / op13)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C2 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O0 (atomic_tag_store / op1)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C8 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (atomic_tag_store / op7)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C9 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O6 (atomic_tag_store / op7)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C10 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O6 (atomic_tag_store / op7)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C12 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O12 (atomic_tag_store / op13)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C13 / `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4))` | `O12 (atomic_tag_store / op13)` |
| `O24 (atomic_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C14 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O12 (atomic_tag_store / op13)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C5 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O33 (volatile_tag_store / op1)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C17 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O39 (volatile_tag_store / op7)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C18 / `(true && value:v2[unique:slot1:4] == const:1:4)` | `O39 (volatile_tag_store / op7)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C19 / `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | `O39 (volatile_tag_store / op7)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C21 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O45 (volatile_tag_store / op13)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C22 / `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4))` | `O45 (volatile_tag_store / op13)` |
| `O57 (volatile_tag_store / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C23 / `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | `O45 (volatile_tag_store / op13)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O27 (32) | O2 | may |
| C2 | 0 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O27 (32) | O2 | may |
| C2 | 0 | yes | F0 | - | B3 | e4 | `==` | O20 (32) | O29 (32) | O9 | may |
| C4 | 0 | yes | F1 | - | B1 | e2 | `==` | O49 (32) | O60 (32) | O35 | may |
| C5 | 0 | yes | F1 | - | B1 | e2 | `==` | O49 (32) | O60 (32) | O35 | may |
| C5 | 0 | yes | F1 | - | B3 | e4 | `==` | O53 (32) | O62 (32) | O42 | may |
| C7 | 0 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O27 (32) | O2 | may |
| C8 | 0 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O27 (32) | O2 | may |
| C9 | 0 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O27 (32) | O2 | may |
| C10 | 0 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O27 (32) | O2 | may |
| C10 | 0 | yes | F0 | - | B3 | e4 | `==` | O20 (32) | O29 (32) | O9 | may |
| C11 | 0 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O27 (32) | O2 | may |
| C11 | 0 | yes | F0 | - | B3 | e4 | `==` | O20 (32) | O29 (32) | O9 | may |
| C12 | 0 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O27 (32) | O2 | may |
| C12 | 0 | yes | F0 | - | B3 | e4 | `==` | O20 (32) | O29 (32) | O9 | may |
| C13 | 0 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O27 (32) | O2 | may |
| C13 | 0 | yes | F0 | - | B3 | e4 | `==` | O20 (32) | O29 (32) | O9 | may |
| C14 | 0 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O27 (32) | O2 | may |
| C14 | 0 | yes | F0 | - | B3 | e4 | `==` | O20 (32) | O29 (32) | O9 | may |
| C16 | 0 | yes | F1 | - | B1 | e2 | `==` | O49 (32) | O60 (32) | O35 | may |
| C17 | 0 | yes | F1 | - | B1 | e2 | `==` | O49 (32) | O60 (32) | O35 | may |
| C18 | 0 | yes | F1 | - | B1 | e2 | `==` | O49 (32) | O60 (32) | O35 | may |
| C19 | 0 | yes | F1 | - | B1 | e2 | `==` | O49 (32) | O60 (32) | O35 | may |
| C19 | 0 | yes | F1 | - | B3 | e4 | `==` | O53 (32) | O62 (32) | O42 | may |
| C20 | 0 | yes | F1 | - | B1 | e2 | `==` | O49 (32) | O60 (32) | O35 | may |
| C20 | 0 | yes | F1 | - | B3 | e4 | `==` | O53 (32) | O62 (32) | O42 | may |
| C21 | 0 | yes | F1 | - | B1 | e2 | `==` | O49 (32) | O60 (32) | O35 | may |
| C21 | 0 | yes | F1 | - | B3 | e4 | `==` | O53 (32) | O62 (32) | O42 | may |
| C22 | 0 | yes | F1 | - | B1 | e2 | `==` | O49 (32) | O60 (32) | O35 | may |
| C22 | 0 | yes | F1 | - | B3 | e4 | `==` | O53 (32) | O62 (32) | O42 | may |
| C23 | 0 | yes | F1 | - | B1 | e2 | `==` | O49 (32) | O60 (32) | O35 | may |
| C23 | 0 | yes | F1 | - | B3 | e4 | `==` | O53 (32) | O62 (32) | O42 | may |
| C24 | 0 | yes | F0 | O24 | B1 | e2 | `==` | O16 (32) | O27 (32) | O2 | may |
| C25 | 0 | yes | F0 | O24 | B1 | e2 | `==` | O16 (32) | O27 (32) | O2 | may |
| C25 | 0 | yes | F0 | O24 | B3 | e4 | `==` | O20 (32) | O29 (32) | O9 | may |
| C26 | 0 | yes | F1 | O57 | B1 | e2 | `==` | O49 (32) | O60 (32) | O35 | may |
| C27 | 0 | yes | F1 | O57 | B1 | e2 | `==` | O49 (32) | O60 (32) | O35 | may |
| C27 | 0 | yes | F1 | O57 | B3 | e4 | `==` | O53 (32) | O62 (32) | O42 | may |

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
  O29["F0 / V15"]
  O30["F0 / V16"]
  O32["F0 / V18"]
  O48["F1 / V1"]
  O49["F1 / V2"]
  O50["F1 / V3"]
  O51["F1 / V4"]
  O52["F1 / V5"]
  O53["F1 / V6"]
  O54["F1 / V7"]
  O55["F1 / V8"]
  O56["F1 / V9"]
  O57["F1 / V10"]
  O58["F1 / V11"]
  O59["F1 / V12"]
  O60["F1 / V13"]
  O62["F1 / V15"]
  O63["F1 / V16"]
  O65["F1 / V18"]
  O24 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O15
  O24 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O5| O15
  O24 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O7| O18
  O24 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O15
  O24 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O13| O22
  O57 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c3 / boundary O34| O48
  O57 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c4 / boundary O38| O48
  O57 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O40| O51
  O57 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c4 / boundary O41| O48
  O57 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O46| O55
  O24 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O15
  O25 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O15
  O26 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O16
  O15 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O16
  O16 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O17
  O27 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O17
  O24 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O18
  O30 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O18
  O26 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O7| O19
  O18 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O7| O19
  O26 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O20
  O15 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O20
  O20 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O21
  O29 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O21
  O24 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O22
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O22
  O26 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O13| O23
  O22 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O13| O23
  O57 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O33| O48
  O58 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O33| O48
  O59 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O34| O49
  O48 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O34| O49
  O49 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O35| O50
  O60 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O35| O50
  O57 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O39| O51
  O63 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O39| O51
  O59 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O40| O52
  O51 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O40| O52
  O59 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O41| O53
  O48 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O41| O53
  O53 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O42| O54
  O62 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O42| O54
  O57 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O45| O55
  O65 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O45| O55
  O59 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O46| O56
  O55 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O46| O56
  O24 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O7| O18
  O24 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O13| O22
  O57 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O40| O51
  O57 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c5 / boundary O46| O55
  O24 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O15
  O24 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O15
  O24 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c2 / boundary O0| O15
  O24 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O6| O18
  O24 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c9 / boundary O6| O18
  O24 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c10 / boundary O6| O18
  O24 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c12 / boundary O12| O22
  O24 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c13 / boundary O12| O22
  O24 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c14 / boundary O12| O22
  O57 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c3 / boundary O33| O48
  O57 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c4 / boundary O33| O48
  O57 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c5 / boundary O33| O48
  O57 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c17 / boundary O39| O51
  O57 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c18 / boundary O39| O51
  O57 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c19 / boundary O39| O51
  O57 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c21 / boundary O45| O55
  O57 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c22 / boundary O45| O55
  O57 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c23 / boundary O45| O55
  O24 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c8 / boundary O6| O18
  O24 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c9 / boundary O6| O18
  O24 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c10 / boundary O6| O18
  O24 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c12 / boundary O12| O22
  O24 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c13 / boundary O12| O22
  O24 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c14 / boundary O12| O22
  O57 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c17 / boundary O39| O51
  O57 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c18 / boundary O39| O51
  O57 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c19 / boundary O39| O51
  O57 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c21 / boundary O45| O55
  O57 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c22 / boundary O45| O55
  O57 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c23 / boundary O45| O55
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +0 bytes | address calculation | O24 | unspecified | O15 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +0 bytes | address calculation | O24 | unspecified | O15 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 5 |
| address expression / delta +8 bytes | address calculation | O24 | unspecified | O18 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 7 |
| address expression / delta +0 bytes | address calculation | O24 | unspecified | O15 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 8 |
| address expression / delta +16 bytes | address calculation | O24 | unspecified | O22 | unspecified | 2 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | must | 13 |
| address expression / delta +0 bytes | address calculation | O57 | unspecified | O48 | unspecified | 3 | `true` | must | 34 |
| address expression / delta +0 bytes | address calculation | O57 | unspecified | O48 | unspecified | 4 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 38 |
| address expression / delta +8 bytes | address calculation | O57 | unspecified | O51 | unspecified | 4 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 40 |
| address expression / delta +0 bytes | address calculation | O57 | unspecified | O48 | unspecified | 4 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 41 |
| address expression / delta +16 bytes | address calculation | O57 | unspecified | O55 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | must | 46 |
| computed dependency | address calculation | O24 | unspecified | O15 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O25 | unspecified | O15 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O26 | unspecified | O16 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O15 | unspecified | O16 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O16 | unspecified | O17 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O27 | unspecified | O17 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O24 | unspecified | O18 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O30 | unspecified | O18 | unspecified | - | `true` | may | 6 |
| computed dependency | memory load | O26 | unspecified | O19 | unspecified | - | `true` | may | 7 |
| computed dependency | memory load | O18 | unspecified | O19 | unspecified | - | `true` | may | 7 |
| computed dependency | memory load | O26 | unspecified | O20 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O15 | unspecified | O20 | unspecified | - | `true` | may | 8 |
| computed dependency | computed | O20 | unspecified | O21 | unspecified | - | `true` | may | 9 |
| computed dependency | computed | O29 | unspecified | O21 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O24 | unspecified | O22 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O32 | unspecified | O22 | unspecified | - | `true` | may | 12 |
| computed dependency | memory load | O26 | unspecified | O23 | unspecified | - | `true` | may | 13 |
| computed dependency | memory load | O22 | unspecified | O23 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O57 | unspecified | O48 | unspecified | - | `true` | may | 33 |
| computed dependency | address calculation | O58 | unspecified | O48 | unspecified | - | `true` | may | 33 |
| computed dependency | memory load | O59 | unspecified | O49 | unspecified | - | `true` | may | 34 |
| computed dependency | memory load | O48 | unspecified | O49 | unspecified | - | `true` | may | 34 |
| computed dependency | computed | O49 | unspecified | O50 | unspecified | - | `true` | may | 35 |
| computed dependency | computed | O60 | unspecified | O50 | unspecified | - | `true` | may | 35 |
| computed dependency | address calculation | O57 | unspecified | O51 | unspecified | - | `true` | may | 39 |
| computed dependency | address calculation | O63 | unspecified | O51 | unspecified | - | `true` | may | 39 |
| computed dependency | memory load | O59 | unspecified | O52 | unspecified | - | `true` | may | 40 |
| computed dependency | memory load | O51 | unspecified | O52 | unspecified | - | `true` | may | 40 |
| computed dependency | memory load | O59 | unspecified | O53 | unspecified | - | `true` | may | 41 |
| computed dependency | memory load | O48 | unspecified | O53 | unspecified | - | `true` | may | 41 |
| computed dependency | computed | O53 | unspecified | O54 | unspecified | - | `true` | may | 42 |
| computed dependency | computed | O62 | unspecified | O54 | unspecified | - | `true` | may | 42 |
| computed dependency | address calculation | O57 | unspecified | O55 | unspecified | - | `true` | may | 45 |
| computed dependency | address calculation | O65 | unspecified | O55 | unspecified | - | `true` | may | 45 |
| computed dependency | memory load | O59 | unspecified | O56 | unspecified | - | `true` | may | 46 |
| computed dependency | memory load | O55 | unspecified | O56 | unspecified | - | `true` | may | 46 |
| subobject / delta +8 bytes | address calculation | O24 | unspecified | O18 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 7 |
| subobject / delta +16 bytes | address calculation | O24 | unspecified | O22 | unspecified | 2 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | must | 13 |
| subobject / delta +8 bytes | address calculation | O57 | unspecified | O51 | unspecified | 4 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 40 |
| subobject / delta +16 bytes | address calculation | O57 | unspecified | O55 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | must | 46 |
| address expression / delta +0 bytes | address calculation | O24 | unspecified | O15 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +0 bytes | address calculation | O24 | unspecified | O15 | unspecified | 1 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 0 |
| address expression / delta +0 bytes | address calculation | O24 | unspecified | O15 | unspecified | 2 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | must | 0 |
| address expression / delta +8 bytes | address calculation | O24 | unspecified | O18 | unspecified | 8 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 6 |
| address expression / delta +8 bytes | address calculation | O24 | unspecified | O18 | unspecified | 9 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 6 |
| address expression / delta +8 bytes | address calculation | O24 | unspecified | O18 | unspecified | 10 | `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | must | 6 |
| address expression / delta +16 bytes | address calculation | O24 | unspecified | O22 | unspecified | 12 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | must | 12 |
| address expression / delta +16 bytes | address calculation | O24 | unspecified | O22 | unspecified | 13 | `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4))` | must | 12 |
| address expression / delta +16 bytes | address calculation | O24 | unspecified | O22 | unspecified | 14 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | must | 12 |
| address expression / delta +0 bytes | address calculation | O57 | unspecified | O48 | unspecified | 3 | `true` | must | 33 |
| address expression / delta +0 bytes | address calculation | O57 | unspecified | O48 | unspecified | 4 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 33 |
| address expression / delta +0 bytes | address calculation | O57 | unspecified | O48 | unspecified | 5 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | must | 33 |
| address expression / delta +8 bytes | address calculation | O57 | unspecified | O51 | unspecified | 17 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 39 |
| address expression / delta +8 bytes | address calculation | O57 | unspecified | O51 | unspecified | 18 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 39 |
| address expression / delta +8 bytes | address calculation | O57 | unspecified | O51 | unspecified | 19 | `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | must | 39 |
| address expression / delta +16 bytes | address calculation | O57 | unspecified | O55 | unspecified | 21 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | must | 45 |
| address expression / delta +16 bytes | address calculation | O57 | unspecified | O55 | unspecified | 22 | `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4))` | must | 45 |
| address expression / delta +16 bytes | address calculation | O57 | unspecified | O55 | unspecified | 23 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | must | 45 |
| subobject / delta +8 bytes | address calculation | O24 | unspecified | O18 | unspecified | 8 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 6 |
| subobject / delta +8 bytes | address calculation | O24 | unspecified | O18 | unspecified | 9 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 6 |
| subobject / delta +8 bytes | address calculation | O24 | unspecified | O18 | unspecified | 10 | `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | must | 6 |
| subobject / delta +16 bytes | address calculation | O24 | unspecified | O22 | unspecified | 12 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | must | 12 |
| subobject / delta +16 bytes | address calculation | O24 | unspecified | O22 | unspecified | 13 | `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4))` | must | 12 |
| subobject / delta +16 bytes | address calculation | O24 | unspecified | O22 | unspecified | 14 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | must | 12 |
| subobject / delta +8 bytes | address calculation | O57 | unspecified | O51 | unspecified | 17 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 39 |
| subobject / delta +8 bytes | address calculation | O57 | unspecified | O51 | unspecified | 18 | `(true && value:v2[unique:slot1:4] == const:1:4)` | must | 39 |
| subobject / delta +8 bytes | address calculation | O57 | unspecified | O51 | unspecified | 19 | `(((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)) && ((true && value:v2[unique:slot1:4] == const:1:4))` | must | 39 |
| subobject / delta +16 bytes | address calculation | O57 | unspecified | O55 | unspecified | 21 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | must | 45 |
| subobject / delta +16 bytes | address calculation | O57 | unspecified | O55 | unspecified | 22 | `((true && value:v2[unique:slot1:4] == const:1:4)) && (((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4))` | must | 45 |
| subobject / delta +16 bytes | address calculation | O57 | unspecified | O55 | unspecified | 23 | `((true && value:v2[unique:slot1:4] == const:1:4) && value:v6[unique:slot5:4] == const:2:4)` | must | 45 |

## Independent machine oracle

### MUST

- The volatile and atomic access attributes remain distinct in the machine graph.
- Neither known constant STORE becomes a unique must-current tag across its external-state boundary.

### MAY

- The earlier branch and payload read remain represented independently of the current-state frontier.

### MUST NOT

- Volatile or atomic memory is silently treated as an ordinary, stable local value.
- The access annotation is dropped while constructing the Global DFG or portable snapshot.

## Unresolved frontiers

- **atomic_memory_access** at `atomic_tag_store/V10` / G0: Same-object discriminator and caller-context analysis returned an open frontier.
- **volatile_memory_access** at `volatile_tag_store/V10` / G1: Same-object discriminator and caller-context analysis returned an open frontier.
- **local_store_not_proven_reaching** at `atomic_tag_store/O2` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **atomic_memory_access** at `atomic_tag_store/O9` / G0 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `volatile_tag_store/O2` / G1 / context C3: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **volatile_memory_access** at `volatile_tag_store/O9` / G1 / context C4: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
