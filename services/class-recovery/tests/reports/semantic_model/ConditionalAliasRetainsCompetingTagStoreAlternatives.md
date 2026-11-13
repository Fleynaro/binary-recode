# ConditionalAliasRetainsCompetingTagStoreAlternatives

An exact `p.kind = 1` write and historical equality branch precede a conditional `q = p`, then `q.kind = 2` and a read through p. Current memory resolution must retain the older value only as a possible route and attach q's STORE to an unresolved may-alias route rather than treating either write as a must-current discriminator.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `stress-conditional-alias-tag-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 15 / 20 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 4 / 4 |
| Current memory-state facts | 1 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 27 / 4 / 35 / 3 |
| Source instructions / exact encodings / observed bytes | 6 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `conditional_alias_tag` | 0 / 6 | 0 B | partial | `unavailable` | 0 |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function conditional_alias_tag

Entry: `ram:0xa20b00`; graph revision: 1; operations: 15; values: 20.

### Independent source-model oracle

```c
struct AliasTag { unsigned int kind; unsigned int pad; unsigned long long payload; };
void conditional_alias_tag(AliasTag *p, AliasTag *q, bool alias) {
    p->kind = 1;
    if (p->kind == 1) {
        if (alias) q = p;
        q->kind = 2;
        observe64(p->payload);
    }
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20b00 | 0 | INT_ADD | unique:0xa20c00:8 | register:0x8:8, const:0x0:8 |
| ram:0xa20b00 | 1 | STORE | - | const:0x1:8, unique:0xa20c00:8, const:0x1:4 |
| ram:0xa20b00 | 2 | LOAD | unique:0xa20c08:4 | const:0x1:8, unique:0xa20c00:8 |
| ram:0xa20b00 | 3 | INT_EQUAL | unique:0xa20c0c:1 | unique:0xa20c08:4, const:0x1:4 |
| ram:0xa20b00 | 4 | CBRANCH | - | const:0xa20b03:8, unique:0xa20c0c:1 |
| ram:0xa20b01 | 0 | RETURN | - | const:0x0:8 |
| ram:0xa20b03 | 0 | CBRANCH | - | const:0xa20b06:8, register:0x48:1 |
| ram:0xa20b04 | 0 | BRANCH | - | const:0xa20b08:8 |
| ram:0xa20b06 | 0 | COPY | register:0x10:8 | register:0x8:8 |
| ram:0xa20b06 | 1 | BRANCH | - | const:0xa20b08:8 |
| ram:0xa20b08 | 0 | INT_ADD | unique:0xa20c20:8 | register:0x10:8, const:0x0:8 |
| ram:0xa20b08 | 1 | STORE | - | const:0x1:8, unique:0xa20c20:8, const:0x2:4 |
| ram:0xa20b08 | 2 | INT_ADD | unique:0xa20c10:8 | register:0x8:8, const:0x8:8 |
| ram:0xa20b08 | 3 | LOAD | unique:0xa20c18:8 | const:0x1:8, unique:0xa20c10:8 |
| ram:0xa20b08 | 4 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  B_F0_5["block 5"]
  B_F0_6["block 6"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_3
  B_F0_1 -->|e3 / guarded| B_F0_2
  B_F0_3 -->|e4 / guarded| B_F0_5
  B_F0_3 -->|e5 / guarded| B_F0_4
  B_F0_4 -->|e6 / unconditional| B_F0_6
  B_F0_5 -->|e7 / unconditional| B_F0_6
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v2[unique:10619912:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v2[unique:10619912:4] != const:1:4` | no |
| 4 | 3 | 5 | `register:72:1 != 0` | no |
| 5 | 3 | 4 | `register:72:1 == 0` | no |
| 6 | 4 | 6 | `true` | no |
| 7 | 5 | 6 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | write | 0 | no |
| 2 | 3 | 4 bytes | read | 0 | no |
| 3 | 12 | 4 bytes | write | 0 | no |
| 4 | 14 | 8 bytes | read | 8 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O18 (F0/V4), O22 (F0/V8) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O18, O22 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 0 | 4 bytes | whole access |  | read | integer (32 bits, must) | `true` | must | machine observation |
| G0 | 0 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G1 | 0 | 4 bytes | whole access |  | write | unknown (no typed use) | `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) &#124;&#124; ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | must | machine observation |
| G2 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) &#124;&#124; ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x0/4B / RW / integer | F0, F1 |
| S1 | G1 | 1 | yes | +0x0/4B / W | F2 |
| S2 | G2 | 1 | yes | +0x8/8B / R | F3 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| G2 | +0x0 / 4 bytes | `O13 (conditional_alias_tag / op14)` | partial alternatives | `O1 (conditional_alias_tag / op2)` = `O25 (conditional_alias_tag / V11)` / contexts C0 (`0x1`) / may / guard `(register:72:1 != 0 && value:v2[unique:slot1:4] == const:1:4)`<br>`O1 (conditional_alias_tag / op2)` = `O25 (conditional_alias_tag / V11)` / contexts C0 (`0x1`) / may / guard `(register:72:1 == 0 && value:v2[unique:slot1:4] == const:1:4)` | C11 / `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) &#124;&#124; ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | no |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O22 (conditional_alias_tag / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (conditional_alias_tag / op2)` |
| `O22 (conditional_alias_tag / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (conditional_alias_tag / op2)` |
| `O15 (conditional_alias_tag / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (conditional_alias_tag / op2)` |
| `O15 (conditional_alias_tag / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (conditional_alias_tag / op2)` |
| `O22 (conditional_alias_tag / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (conditional_alias_tag / op3)` |
| `O22 (conditional_alias_tag / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (conditional_alias_tag / op3)` |
| `O15 (conditional_alias_tag / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (conditional_alias_tag / op3)` |
| `O15 (conditional_alias_tag / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (conditional_alias_tag / op3)` |
| `O30 (conditional_alias_tag / V16)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) &#124;&#124; ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | `O11 (conditional_alias_tag / op12)` |
| `O30 (conditional_alias_tag / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) &#124;&#124; ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | `O11 (conditional_alias_tag / op12)` |
| `O19 (conditional_alias_tag / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) &#124;&#124; ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | `O11 (conditional_alias_tag / op12)` |
| `O19 (conditional_alias_tag / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) &#124;&#124; ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | `O11 (conditional_alias_tag / op12)` |
| `O33 (conditional_alias_tag / V19)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) &#124;&#124; ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | `O13 (conditional_alias_tag / op14)` |
| `O33 (conditional_alias_tag / V19)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) &#124;&#124; ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | `O13 (conditional_alias_tag / op14)` |
| `O20 (conditional_alias_tag / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) &#124;&#124; ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | `O13 (conditional_alias_tag / op14)` |
| `O20 (conditional_alias_tag / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) &#124;&#124; ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | `O13 (conditional_alias_tag / op14)` |
| `O17 (conditional_alias_tag / V3)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O3 (conditional_alias_tag / op4)` |
| `O16 (conditional_alias_tag / V2)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O3 (conditional_alias_tag / op4)` |
| `O17 (conditional_alias_tag / V3)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O4 (conditional_alias_tag / op5)` |
| `O28 (conditional_alias_tag / V14)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O6 (conditional_alias_tag / op7)` |
| `O15 (conditional_alias_tag / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (conditional_alias_tag / op2)` |
| `O15 (conditional_alias_tag / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (conditional_alias_tag / op3)` |
| `O19 (conditional_alias_tag / V5)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) &#124;&#124; ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | `O11 (conditional_alias_tag / op12)` |
| `O20 (conditional_alias_tag / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) &#124;&#124; ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | `O13 (conditional_alias_tag / op14)` |
| `O18 (conditional_alias_tag / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O8 (conditional_alias_tag / op9)` |
| `O22 (conditional_alias_tag / V8)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O1 (conditional_alias_tag / op2)` |
| `O22 (conditional_alias_tag / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (conditional_alias_tag / op2)` |
| `O30 (conditional_alias_tag / V16)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) &#124;&#124; ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | `O11 (conditional_alias_tag / op12)` |
| `O33 (conditional_alias_tag / V19)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) &#124;&#124; ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | `O13 (conditional_alias_tag / op14)` |
| `O19 (conditional_alias_tag / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C8 / `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) &#124;&#124; ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | `O10 (conditional_alias_tag / op11)` |
| `O30 (conditional_alias_tag / V16)` | data pointer | 64 bits | whole value | upper requirement | none | must | C8 / `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) &#124;&#124; ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | `O10 (conditional_alias_tag / op11)` |
| `O20 (conditional_alias_tag / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C10 / `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) &#124;&#124; ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | `O12 (conditional_alias_tag / op13)` |
| `O33 (conditional_alias_tag / V19)` | data pointer | 64 bits | whole value | upper requirement | none | must | C10 / `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) &#124;&#124; ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | `O12 (conditional_alias_tag / op13)` |
| `O30 (conditional_alias_tag / V16)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C8 / `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) &#124;&#124; ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | `O10 (conditional_alias_tag / op11)` |
| `O33 (conditional_alias_tag / V19)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C10 / `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) &#124;&#124; ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | `O12 (conditional_alias_tag / op13)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O25 (32) | O3 | may |
| C1 | 0 | yes | F0 | - | B3 | e5 | `== 0` | O28 (8) | - | - | may |
| C1 | 1 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O25 (32) | O3 | may |
| C1 | 1 | yes | F0 | - | B3 | e4 | `!= 0` | O28 (8) | - | - | may |
| C7 | 0 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O25 (32) | O3 | may |
| C7 | 0 | yes | F0 | - | B3 | e5 | `== 0` | O28 (8) | - | - | may |
| C7 | 1 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O25 (32) | O3 | may |
| C7 | 1 | yes | F0 | - | B3 | e4 | `!= 0` | O28 (8) | - | - | may |
| C8 | 0 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O25 (32) | O3 | may |
| C8 | 0 | yes | F0 | - | B3 | e5 | `== 0` | O28 (8) | - | - | may |
| C8 | 1 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O25 (32) | O3 | may |
| C8 | 1 | yes | F0 | - | B3 | e5 | `== 0` | O28 (8) | - | - | may |
| C8 | 1 | yes | F0 | - | B3 | e4 | `!= 0` | O28 (8) | - | - | may |
| C8 | 2 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O25 (32) | O3 | may |
| C8 | 2 | yes | F0 | - | B3 | e4 | `!= 0` | O28 (8) | - | - | may |
| C8 | 2 | yes | F0 | - | B3 | e5 | `== 0` | O28 (8) | - | - | may |
| C8 | 3 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O25 (32) | O3 | may |
| C8 | 3 | yes | F0 | - | B3 | e4 | `!= 0` | O28 (8) | - | - | may |
| C9 | 0 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O25 (32) | O3 | may |
| C9 | 0 | yes | F0 | - | B3 | e5 | `== 0` | O28 (8) | - | - | may |
| C9 | 1 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O25 (32) | O3 | may |
| C9 | 1 | yes | F0 | - | B3 | e4 | `!= 0` | O28 (8) | - | - | may |
| C10 | 0 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O25 (32) | O3 | may |
| C10 | 0 | yes | F0 | - | B3 | e5 | `== 0` | O28 (8) | - | - | may |
| C10 | 1 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O25 (32) | O3 | may |
| C10 | 1 | yes | F0 | - | B3 | e5 | `== 0` | O28 (8) | - | - | may |
| C10 | 1 | yes | F0 | - | B3 | e4 | `!= 0` | O28 (8) | - | - | may |
| C10 | 2 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O25 (32) | O3 | may |
| C10 | 2 | yes | F0 | - | B3 | e4 | `!= 0` | O28 (8) | - | - | may |
| C10 | 2 | yes | F0 | - | B3 | e5 | `== 0` | O28 (8) | - | - | may |
| C10 | 3 | yes | F0 | - | B1 | e2 | `==` | O16 (32) | O25 (32) | O3 | may |
| C10 | 3 | yes | F0 | - | B3 | e4 | `!= 0` | O28 (8) | - | - | may |
| C11 | 0 | yes | F0 | O33 | B1 | e2 | `==` | O16 (32) | O25 (32) | O3 | may |
| C11 | 0 | yes | F0 | O33 | B3 | e5 | `== 0` | O28 (8) | - | - | may |
| C11 | 1 | yes | F0 | O33 | B1 | e2 | `==` | O16 (32) | O25 (32) | O3 | may |
| C11 | 1 | yes | F0 | O33 | B3 | e4 | `!= 0` | O28 (8) | - | - | may |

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
  O30["F0 / V16"]
  O31["F0 / V17"]
  O33["F0 / V19"]
  O34["F0 / V20"]
  O22 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O15
  O22 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O15
  O30 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O19
  O33 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O13| O20
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O15
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O15
  O24 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2| O16
  O15 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2| O16
  O16 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O17
  O25 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O17
  O22 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O8| O18
  O30 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O19
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O19
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O20
  O34 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O12| O20
  O24 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O13| O21
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O13| O21
  O31 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c2 / boundary O30| O30
  O18 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c3 / boundary O30| O30
  O22 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c4 / boundary O33| O33
  O22 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c5 / boundary O33| O33
  O22 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O8| O18
  O33 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c1 / boundary O13| O20
  O22 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O15
  O30 -->|address expression / delta +0 bytes / address calculation / unspecified to unspecified / c8 / boundary O10| O19
  O33 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c10 / boundary O12| O20
  O33 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c10 / boundary O12| O20
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +0 bytes | address calculation | O22 | unspecified | O15 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +0 bytes | address calculation | O22 | unspecified | O15 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +0 bytes | address calculation | O30 | unspecified | O19 | unspecified | 1 | `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) || ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | must | 11 |
| address expression / delta +8 bytes | address calculation | O33 | unspecified | O20 | unspecified | 1 | `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) || ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | must | 13 |
| computed dependency | address calculation | O22 | unspecified | O15 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O23 | unspecified | O15 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O24 | unspecified | O16 | unspecified | - | `true` | may | 2 |
| computed dependency | memory load | O15 | unspecified | O16 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O16 | unspecified | O17 | unspecified | - | `true` | may | 3 |
| computed dependency | computed | O25 | unspecified | O17 | unspecified | - | `true` | may | 3 |
| exact bits | exact identity | O22 | [0,64) | O18 | [0,64) | - | `true` | must | 8 |
| computed dependency | address calculation | O30 | unspecified | O19 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O23 | unspecified | O19 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O33 | unspecified | O20 | unspecified | - | `true` | may | 12 |
| computed dependency | address calculation | O34 | unspecified | O20 | unspecified | - | `true` | may | 12 |
| computed dependency | memory load | O24 | unspecified | O21 | unspecified | - | `true` | may | 13 |
| computed dependency | memory load | O20 | unspecified | O21 | unspecified | - | `true` | may | 13 |
| PHI alternative | PHI alternative | O31 | unspecified | O30 | unspecified | 2 | `true` | may | 30 |
| PHI alternative | PHI alternative | O18 | unspecified | O30 | unspecified | 3 | `true` | may | 30 |
| PHI alternative | PHI alternative | O22 | unspecified | O33 | unspecified | 4 | `true` | may | 33 |
| PHI alternative | PHI alternative | O22 | unspecified | O33 | unspecified | 5 | `true` | may | 33 |
| same object | exact identity | O22 | [0,64) | O18 | [0,64) | - | `true` | must | 8 |
| subobject / delta +8 bytes | address calculation | O33 | unspecified | O20 | unspecified | 1 | `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) || ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | must | 13 |
| address expression / delta +0 bytes | address calculation | O22 | unspecified | O15 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +0 bytes | address calculation | O30 | unspecified | O19 | unspecified | 8 | `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) || ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | must | 10 |
| address expression / delta +8 bytes | address calculation | O33 | unspecified | O20 | unspecified | 10 | `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) || ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | must | 12 |
| subobject / delta +8 bytes | address calculation | O33 | unspecified | O20 | unspecified | 10 | `(((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 != 0) || ((true && value:v2[unique:slot1:4] == const:1:4) && register:72:1 == 0))` | must | 12 |

## Independent machine oracle

### MUST

- The prior p.kind value is retained only as a may alternative; the later q STORE is attached to an explicit may-alias Unknown route.

### MAY

- The payload at +0x08 remains a machine-backed field observation under the historical branch.

### MUST NOT

- The q.store is assumed disjoint from p without proof.
- The conditional q=p route is flattened into unconditional SameObject evidence.
- Either competing tag value is presented as the unique must-current state.

## Unresolved frontiers

- **may_alias_write** at `conditional_alias_tag/V19` / G2: Same-object discriminator and caller-context analysis returned an open frontier.
- **unknown_memory_endianness** at `conditional_alias_tag/O3` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **local_store_not_proven_reaching** at `conditional_alias_tag/O14` / G2 / context C11: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
