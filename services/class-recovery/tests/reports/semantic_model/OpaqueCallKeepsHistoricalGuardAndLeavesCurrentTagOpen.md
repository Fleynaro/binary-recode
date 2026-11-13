# OpaqueCallKeepsHistoricalGuardAndLeavesCurrentTagOpen

An opaque call occurs after the exact tag write and before two payload accesses. The first access retains the branch history, while a new post-call tag LOAD can guard the second access; neither justifies treating the pre-call STORE as the complete current state.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `stress-opaque-call-memory-epoch-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 16 / 20 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 5 / 5 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 1 |
| Relations / fields / type uses / frontiers | 35 / 5 / 50 / 10 |
| Source instructions / exact encodings / observed bytes | 5 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `memory_epoch_guard` | 0 / 5 | 0 B | partial | `unavailable` | 0 |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function memory_epoch_guard

Entry: `ram:0xa20900`; graph revision: 1; operations: 16; values: 20.

### Independent source-model oracle

```c
struct MutableTag { unsigned int kind; unsigned int pad; unsigned long long a; unsigned long long b; };
void epoch_guard_with_opaque_mutator(MutableTag *p) {
    unsigned int observed = p->kind;
    if (observed == 1) {
        p->kind = 2;
        opaque_mutator(p);
        observe64(p->a);
        if (p->kind == 2) observe64(p->b);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20900 | 0 | INT_ADD | unique:0xa20a00:8 | register:0x8:8, const:0x0:8 |
| ram:0xa20900 | 1 | LOAD | unique:0xa20a08:4 | const:0x1:8, unique:0xa20a00:8 |
| ram:0xa20900 | 2 | INT_EQUAL | unique:0xa20a0c:1 | unique:0xa20a08:4, const:0x1:4 |
| ram:0xa20900 | 3 | CBRANCH | - | const:0xa20903:8, unique:0xa20a0c:1 |
| ram:0xa20901 | 0 | RETURN | - | const:0x0:8 |
| ram:0xa20903 | 0 | STORE | - | const:0x1:8, unique:0xa20a00:8, const:0x2:4 |
| ram:0xa20903 | 1 | CALL | - | const:0xa29900:8 |
| ram:0xa20903 | 2 | INT_ADD | unique:0xa20a10:8 | register:0x8:8, const:0x8:8 |
| ram:0xa20903 | 3 | LOAD | unique:0xa20a18:8 | const:0x1:8, unique:0xa20a10:8 |
| ram:0xa20903 | 4 | LOAD | unique:0xa20a20:4 | const:0x1:8, unique:0xa20a00:8 |
| ram:0xa20903 | 5 | INT_EQUAL | unique:0xa20a24:1 | unique:0xa20a20:4, const:0x2:4 |
| ram:0xa20903 | 6 | CBRANCH | - | const:0xa20906:8, unique:0xa20a24:1 |
| ram:0xa20904 | 0 | RETURN | - | const:0x0:8 |
| ram:0xa20906 | 0 | INT_ADD | unique:0xa20a28:8 | register:0x8:8, const:0x10:8 |
| ram:0xa20906 | 1 | LOAD | unique:0xa20a30:8 | const:0x1:8, unique:0xa20a28:8 |
| ram:0xa20906 | 2 | RETURN | - | const:0x0:8 |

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
| 2 | 1 | 3 | `value:v3[unique:10619400:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v3[unique:10619400:4] != const:1:4` | no |
| 4 | 3 | 5 | `value:v7[unique:10619424:4] == const:2:4` | no |
| 5 | 3 | 4 | `value:v7[unique:10619424:4] != const:2:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 0 | no |
| 2 | 6 | 4 bytes | write | 0 | no |
| 3 | 9 | 8 bytes | read | 8 | yes |
| 4 | 10 | 4 bytes | read | 0 | yes |
| 5 | 15 | 8 bytes | read | 16 | yes |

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
| G0 | 0 | 4 bytes | whole access |  | write | unknown (no typed use) | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | machine observation |
| G1 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | machine observation |
| G1 | 16 | 8 bytes | whole access |  | read | unknown (no typed use) | `((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4)` | must | machine observation |
| G2 | 0 | 4 bytes | whole access |  | read | integer (32 bits, must) | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x0/4B / RW / integer | F0, F1 |
| S1 | G1 | 2 | yes | +0x8/8B / R<br>+0x10/8B / R | F2, F4 |
| S2 | G2 | 1 | no | +0x0/4B / R / integer | F3 |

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
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (memory_epoch_guard / op2)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (memory_epoch_guard / op2)` |
| `O17 (memory_epoch_guard / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (memory_epoch_guard / op2)` |
| `O17 (memory_epoch_guard / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (memory_epoch_guard / op2)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O5 (memory_epoch_guard / op6)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O5 (memory_epoch_guard / op6)` |
| `O17 (memory_epoch_guard / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O5 (memory_epoch_guard / op6)` |
| `O17 (memory_epoch_guard / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O5 (memory_epoch_guard / op6)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O8 (memory_epoch_guard / op9)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O8 (memory_epoch_guard / op9)` |
| `O20 (memory_epoch_guard / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O8 (memory_epoch_guard / op9)` |
| `O20 (memory_epoch_guard / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O8 (memory_epoch_guard / op9)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O9 (memory_epoch_guard / op10)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O9 (memory_epoch_guard / op10)` |
| `O17 (memory_epoch_guard / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O9 (memory_epoch_guard / op10)` |
| `O17 (memory_epoch_guard / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O9 (memory_epoch_guard / op10)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4)` | `O14 (memory_epoch_guard / op15)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4)` | `O14 (memory_epoch_guard / op15)` |
| `O24 (memory_epoch_guard / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4)` | `O14 (memory_epoch_guard / op15)` |
| `O24 (memory_epoch_guard / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4)` | `O14 (memory_epoch_guard / op15)` |
| `O19 (memory_epoch_guard / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O2 (memory_epoch_guard / op3)` |
| `O18 (memory_epoch_guard / V3)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O2 (memory_epoch_guard / op3)` |
| `O19 (memory_epoch_guard / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O3 (memory_epoch_guard / op4)` |
| `O23 (memory_epoch_guard / V8)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O10 (memory_epoch_guard / op11)` |
| `O22 (memory_epoch_guard / V7)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O10 (memory_epoch_guard / op11)` |
| `O23 (memory_epoch_guard / V8)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O11 (memory_epoch_guard / op12)` |
| `O17 (memory_epoch_guard / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (memory_epoch_guard / op2)` |
| `O17 (memory_epoch_guard / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O5 (memory_epoch_guard / op6)` |
| `O20 (memory_epoch_guard / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O8 (memory_epoch_guard / op9)` |
| `O17 (memory_epoch_guard / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O9 (memory_epoch_guard / op10)` |
| `O24 (memory_epoch_guard / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4)` | `O14 (memory_epoch_guard / op15)` |
| `O32 (memory_epoch_guard / V17)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O6 (memory_epoch_guard / op7)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (memory_epoch_guard / op2)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O5 (memory_epoch_guard / op6)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (memory_epoch_guard / op2)` |
| `O26 (memory_epoch_guard / V11)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O5 (memory_epoch_guard / op6)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O8 (memory_epoch_guard / op9)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4)` | `O14 (memory_epoch_guard / op15)` |
| `O20 (memory_epoch_guard / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C5 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O7 (memory_epoch_guard / op8)` |
| `O20 (memory_epoch_guard / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C6 / `(((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4)) && ((true && value:v3[unique:slot1:4] == const:1:4))` | `O7 (memory_epoch_guard / op8)` |
| `O24 (memory_epoch_guard / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C8 / `((true && value:v3[unique:slot1:4] == const:1:4)) && (((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4))` | `O13 (memory_epoch_guard / op14)` |
| `O24 (memory_epoch_guard / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C9 / `((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4)` | `O13 (memory_epoch_guard / op14)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C5 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O7 (memory_epoch_guard / op8)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C6 / `(((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4)) && ((true && value:v3[unique:slot1:4] == const:1:4))` | `O7 (memory_epoch_guard / op8)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C8 / `((true && value:v3[unique:slot1:4] == const:1:4)) && (((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4))` | `O13 (memory_epoch_guard / op14)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C9 / `((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4)` | `O13 (memory_epoch_guard / op14)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C5 / `(true && value:v3[unique:slot1:4] == const:1:4)` | `O7 (memory_epoch_guard / op8)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C6 / `(((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4)) && ((true && value:v3[unique:slot1:4] == const:1:4))` | `O7 (memory_epoch_guard / op8)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C8 / `((true && value:v3[unique:slot1:4] == const:1:4)) && (((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4))` | `O13 (memory_epoch_guard / op14)` |
| `O16 (memory_epoch_guard / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C9 / `((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4)` | `O13 (memory_epoch_guard / op14)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e2 | `==` | O18 (32) | O29 (32) | O2 | may |
| C2 | 0 | yes | F0 | - | B1 | e2 | `==` | O18 (32) | O29 (32) | O2 | may |
| C2 | 0 | yes | F0 | - | B3 | e4 | `==` | O22 (32) | O31 (32) | O10 | may |
| C4 | 0 | yes | F0 | - | B1 | e2 | `==` | O18 (32) | O29 (32) | O2 | may |
| C5 | 0 | yes | F0 | - | B1 | e2 | `==` | O18 (32) | O29 (32) | O2 | may |
| C6 | 0 | yes | F0 | - | B1 | e2 | `==` | O18 (32) | O29 (32) | O2 | may |
| C6 | 0 | yes | F0 | - | B3 | e4 | `==` | O22 (32) | O31 (32) | O10 | may |
| C7 | 0 | yes | F0 | - | B1 | e2 | `==` | O18 (32) | O29 (32) | O2 | may |
| C7 | 0 | yes | F0 | - | B3 | e4 | `==` | O22 (32) | O31 (32) | O10 | may |
| C8 | 0 | yes | F0 | - | B1 | e2 | `==` | O18 (32) | O29 (32) | O2 | may |
| C8 | 0 | yes | F0 | - | B3 | e4 | `==` | O22 (32) | O31 (32) | O10 | may |
| C9 | 0 | yes | F0 | - | B1 | e2 | `==` | O18 (32) | O29 (32) | O2 | may |
| C9 | 0 | yes | F0 | - | B3 | e4 | `==` | O22 (32) | O31 (32) | O10 | may |
| C10 | 0 | yes | F0 | O26 | B1 | e2 | `==` | O18 (32) | O29 (32) | O2 | may |
| C11 | 0 | yes | F0 | O16 | B1 | e2 | `==` | O18 (32) | O29 (32) | O2 | may |
| C11 | 0 | yes | F0 | O16 | B3 | e4 | `==` | O22 (32) | O31 (32) | O10 | may |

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
  O31["F0 / V16"]
  O33["F0 / V18"]
  O35["F0 / V20"]
  O26 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O17
  O26 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O5| O17
  O16 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O20
  O26 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O17
  O16 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O14| O24
  O26 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O17
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O17
  O28 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O18
  O17 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O18
  O18 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O19
  O29 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O2| O19
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O20
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O20
  O28 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O21
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O21
  O28 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O22
  O17 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O22
  O22 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O10| O23
  O31 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O10| O23
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O24
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O13| O24
  O28 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O14| O25
  O24 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O14| O25
  O16 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O20
  O16 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O14| O24
  O26 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O17
  O26 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O0| O17
  O16 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O7| O20
  O16 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O7| O20
  O16 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c8 / boundary O13| O24
  O16 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c9 / boundary O13| O24
  O16 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c5 / boundary O7| O20
  O16 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c6 / boundary O7| O20
  O16 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c8 / boundary O13| O24
  O16 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c9 / boundary O13| O24
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +0 bytes | address calculation | O26 | unspecified | O17 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +0 bytes | address calculation | O26 | unspecified | O17 | unspecified | 1 | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | 5 |
| address expression / delta +8 bytes | address calculation | O16 | unspecified | O20 | unspecified | 1 | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | 8 |
| address expression / delta +0 bytes | address calculation | O26 | unspecified | O17 | unspecified | 1 | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | 9 |
| address expression / delta +16 bytes | address calculation | O16 | unspecified | O24 | unspecified | 2 | `((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4)` | must | 14 |
| computed dependency | address calculation | O26 | unspecified | O17 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O27 | unspecified | O17 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O28 | unspecified | O18 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O17 | unspecified | O18 | unspecified | - | `true` | may | 1 |
| computed dependency | computed | O18 | unspecified | O19 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O29 | unspecified | O19 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O16 | unspecified | O20 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O33 | unspecified | O20 | unspecified | - | `true` | may | 7 |
| computed dependency | memory load | O28 | unspecified | O21 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O20 | unspecified | O21 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O28 | unspecified | O22 | unspecified | - | `true` | may | 9 |
| computed dependency | memory load | O17 | unspecified | O22 | unspecified | - | `true` | may | 9 |
| computed dependency | computed | O22 | unspecified | O23 | unspecified | - | `true` | may | 10 |
| computed dependency | computed | O31 | unspecified | O23 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O16 | unspecified | O24 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O35 | unspecified | O24 | unspecified | - | `true` | may | 13 |
| computed dependency | memory load | O28 | unspecified | O25 | unspecified | - | `true` | may | 14 |
| computed dependency | memory load | O24 | unspecified | O25 | unspecified | - | `true` | may | 14 |
| subobject / delta +8 bytes | address calculation | O16 | unspecified | O20 | unspecified | 1 | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | 8 |
| subobject / delta +16 bytes | address calculation | O16 | unspecified | O24 | unspecified | 2 | `((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4)` | must | 14 |
| address expression / delta +0 bytes | address calculation | O26 | unspecified | O17 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +0 bytes | address calculation | O26 | unspecified | O17 | unspecified | 1 | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | 0 |
| address expression / delta +8 bytes | address calculation | O16 | unspecified | O20 | unspecified | 5 | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | 7 |
| address expression / delta +8 bytes | address calculation | O16 | unspecified | O20 | unspecified | 6 | `(((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4)) && ((true && value:v3[unique:slot1:4] == const:1:4))` | must | 7 |
| address expression / delta +16 bytes | address calculation | O16 | unspecified | O24 | unspecified | 8 | `((true && value:v3[unique:slot1:4] == const:1:4)) && (((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4))` | must | 13 |
| address expression / delta +16 bytes | address calculation | O16 | unspecified | O24 | unspecified | 9 | `((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4)` | must | 13 |
| subobject / delta +8 bytes | address calculation | O16 | unspecified | O20 | unspecified | 5 | `(true && value:v3[unique:slot1:4] == const:1:4)` | must | 7 |
| subobject / delta +8 bytes | address calculation | O16 | unspecified | O20 | unspecified | 6 | `(((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4)) && ((true && value:v3[unique:slot1:4] == const:1:4))` | must | 7 |
| subobject / delta +16 bytes | address calculation | O16 | unspecified | O24 | unspecified | 8 | `((true && value:v3[unique:slot1:4] == const:1:4)) && (((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4))` | must | 13 |
| subobject / delta +16 bytes | address calculation | O16 | unspecified | O24 | unspecified | 9 | `((true && value:v3[unique:slot1:4] == const:1:4) && value:v7[unique:slot5:4] == const:2:4)` | must | 13 |

## Independent machine oracle

### MUST

- Both payload accesses remain visible as machine observations.
- The stale-state frontier identifies the opaque call as a boundary to current-tag proof.

### MAY

- A post-call equality test retains its own discriminator observation and guard subject.

### MUST NOT

- The exact pre-call STORE is reported as the current tag value after an unresolved call.
- The branch's earlier kind == 1 predicate is rewritten to describe post-call memory.

## Unresolved frontiers

- **object_lifetime_may_have_changed** at `memory_epoch_guard/O10` / G2 / context C1: A call with unresolved or transitive unknown effects separates repeated accesses to the same root. The later address may refer to a new lifetime, so prior object identity and vptr state are not carried forward.
- **call_target_unresolved** at `memory_epoch_guard/O7`: The call has an unresolved target alternative; known targets remain indexed separately.
- **residual_unknown_call_target** at `memory_epoch_guard/V1`: Callee return binding includes an unresolved target, clobber, or execution path.
- **stale_local_discriminator_evidence** at `memory_epoch_guard/V11` / G0: Same-object discriminator and caller-context analysis returned an open frontier.
- **stale_local_discriminator_evidence** at `memory_epoch_guard/V1` / G1: Same-object discriminator and caller-context analysis returned an open frontier.
- **stale_local_discriminator_evidence** at `memory_epoch_guard/V11` / G2: Same-object discriminator and caller-context analysis returned an open frontier.
- **local_store_not_proven_reaching** at `memory_epoch_guard/O2` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `memory_epoch_guard/O9` / G1 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `memory_epoch_guard/O10` / G2 / context C1: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `memory_epoch_guard/O15` / G1 / context C11: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
