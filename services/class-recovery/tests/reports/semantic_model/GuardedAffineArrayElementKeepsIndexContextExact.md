# GuardedAffineArrayElementKeepsIndexContextExact

The Low P-code reads Element[i].type, branches on type == 1, then reads payload at both i and j. Only the same-element reads may share a guarded type view; equal stride does not transfer the discriminator guard to the distinct runtime element j.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `guarded-affine-array-element-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 1 / 19 / 27 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 4 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 56 / 4 / 47 / 0 |
| Source instructions / exact encodings / observed bytes | 3 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `guarded_affine_array_element` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `guarded_affine_array_element` at `ram:0x848000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function guarded_affine_array_element

Entry: `ram:0x848000`; graph revision: 1; operations: 19; values: 27.

### Independent source-model oracle

```c
struct Element { unsigned int type; unsigned int payload; };
unsigned int inspect(Element *items, unsigned int i, unsigned int j) {
    if (items[i].type != 1) return 0;
    unsigned int integer_use = items[i].payload;
    float floating_use = as_float(items[i].payload);
    unsigned int other = items[j].payload;
    return integer_use + floating_use + other;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x848000 | 0 | PTRADD | unique:0x848100:8 | register:0x8:8, register:0x10:4, const:0x20:8 |
| ram:0x848000 | 1 | INT_ADD | unique:0x848108:8 | unique:0x848100:8, const:0x8:8 |
| ram:0x848000 | 2 | LOAD | unique:0x848110:4 | const:0x1:8, unique:0x848108:8 |
| ram:0x848000 | 3 | INT_EQUAL | unique:0x848118:1 | unique:0x848110:4, const:0x1:4 |
| ram:0x848000 | 4 | CBRANCH | - | const:0x848004:8, unique:0x848118:1 |
| ram:0x848001 | 0 | RETURN | - | const:0x0:8 |
| ram:0x848004 | 0 | PTRADD | unique:0x848120:8 | register:0x8:8, register:0x10:4, const:0x20:8 |
| ram:0x848004 | 1 | INT_ADD | unique:0x848128:8 | unique:0x848120:8, const:0x10:8 |
| ram:0x848004 | 2 | LOAD | unique:0x848130:4 | const:0x1:8, unique:0x848128:8 |
| ram:0x848004 | 3 | INT_ADD | unique:0x848138:4 | unique:0x848130:4, const:0x1:4 |
| ram:0x848004 | 4 | PTRADD | unique:0x848140:8 | register:0x8:8, register:0x10:4, const:0x20:8 |
| ram:0x848004 | 5 | INT_ADD | unique:0x848148:8 | unique:0x848140:8, const:0x10:8 |
| ram:0x848004 | 6 | LOAD | unique:0x848150:4 | const:0x1:8, unique:0x848148:8 |
| ram:0x848004 | 7 | FLOAT_ADD | unique:0x848158:4 | unique:0x848150:4, const:0x3f800000:4 |
| ram:0x848004 | 8 | PTRADD | unique:0x848160:8 | register:0x8:8, register:0x40:4, const:0x20:8 |
| ram:0x848004 | 9 | INT_ADD | unique:0x848168:8 | unique:0x848160:8, const:0x10:8 |
| ram:0x848004 | 10 | LOAD | unique:0x848170:4 | const:0x1:8, unique:0x848168:8 |
| ram:0x848004 | 11 | INT_ADD | unique:0x848178:4 | unique:0x848170:4, const:0x1:4 |
| ram:0x848004 | 12 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_3
  B_F0_1 -->|e3 / guarded| B_F0_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `value:v3[unique:8683792:4] == const:1:4` | no |
| 3 | 1 | 2 | `value:v3[unique:8683792:4] != const:1:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 4 bytes | read | 8 | no |
| 2 | 9 | 4 bytes | read | 16 | no |
| 3 | 13 | 4 bytes | read | 16 | no |
| 4 | 17 | 4 bytes | read | 16 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O25, O26 | `integer.constant.quantity_update.v1` |
| 1 | O29, O30 | `float.constant.quantity_update.v1` |
| 2 | O33, O34 | `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access | O36 * 32 | read | integer (32 bits, must) | `true` | must | machine observation |
| G0 | 16 | 4 bytes | whole access | O36 * 32 | read | floating point (32 bits, may, C1: (true && value:v3[unique:slot2:4] == const:1:4))<br/>integer (32 bits, may, C1: (true && value:v3[unique:slot2:4] == const:1:4))<br/>integer (32 bits, must) | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | machine observation |
| G0 | 16 | 4 bytes | whole access | O36 * 32 | read | floating point (32 bits, may, C1: (true && value:v3[unique:slot2:4] == const:1:4))<br/>floating point (32 bits, must)<br/>integer (32 bits, may, C1: (true && value:v3[unique:slot2:4] == const:1:4)) | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | machine observation |
| G0 | 16 | 4 bytes | whole access | O45 * 32 | read | integer (32 bits, must) | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 2 | yes | +0x8/4B strides{32} / R / integer<br>+0x10/4B strides{32} / R / integer, floating point | F0, F1, F2, F3 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O35 (guarded_affine_array_element / V17)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (guarded_affine_array_element / op3)` |
| `O35 (guarded_affine_array_element / V17)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (guarded_affine_array_element / op3)` |
| `O20 (guarded_affine_array_element / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (guarded_affine_array_element / op3)` |
| `O20 (guarded_affine_array_element / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (guarded_affine_array_element / op3)` |
| `O35 (guarded_affine_array_element / V17)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O8 (guarded_affine_array_element / op9)` |
| `O35 (guarded_affine_array_element / V17)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O8 (guarded_affine_array_element / op9)` |
| `O24 (guarded_affine_array_element / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O8 (guarded_affine_array_element / op9)` |
| `O24 (guarded_affine_array_element / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O8 (guarded_affine_array_element / op9)` |
| `O35 (guarded_affine_array_element / V17)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O12 (guarded_affine_array_element / op13)` |
| `O35 (guarded_affine_array_element / V17)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O12 (guarded_affine_array_element / op13)` |
| `O28 (guarded_affine_array_element / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O12 (guarded_affine_array_element / op13)` |
| `O28 (guarded_affine_array_element / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O12 (guarded_affine_array_element / op13)` |
| `O35 (guarded_affine_array_element / V17)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O16 (guarded_affine_array_element / op17)` |
| `O35 (guarded_affine_array_element / V17)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O16 (guarded_affine_array_element / op17)` |
| `O32 (guarded_affine_array_element / V14)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O16 (guarded_affine_array_element / op17)` |
| `O32 (guarded_affine_array_element / V14)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O16 (guarded_affine_array_element / op17)` |
| `O22 (guarded_affine_array_element / V4)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O3 (guarded_affine_array_element / op4)` |
| `O21 (guarded_affine_array_element / V3)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O3 (guarded_affine_array_element / op4)` |
| `O22 (guarded_affine_array_element / V4)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O4 (guarded_affine_array_element / op5)` |
| `O26 (guarded_affine_array_element / V8)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O9 (guarded_affine_array_element / op10)` |
| `O25 (guarded_affine_array_element / V7)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O9 (guarded_affine_array_element / op10)` |
| `O30 (guarded_affine_array_element / V12)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O13 (guarded_affine_array_element / op14)` |
| `O29 (guarded_affine_array_element / V11)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O13 (guarded_affine_array_element / op14)` |
| `O34 (guarded_affine_array_element / V16)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O17 (guarded_affine_array_element / op18)` |
| `O33 (guarded_affine_array_element / V15)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O17 (guarded_affine_array_element / op18)` |
| `O20 (guarded_affine_array_element / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (guarded_affine_array_element / op3)` |
| `O24 (guarded_affine_array_element / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O8 (guarded_affine_array_element / op9)` |
| `O28 (guarded_affine_array_element / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O12 (guarded_affine_array_element / op13)` |
| `O32 (guarded_affine_array_element / V14)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O16 (guarded_affine_array_element / op17)` |
| `O19 (guarded_affine_array_element / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (guarded_affine_array_element / op3)` |
| `O23 (guarded_affine_array_element / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O8 (guarded_affine_array_element / op9)` |
| `O27 (guarded_affine_array_element / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O12 (guarded_affine_array_element / op13)` |
| `O31 (guarded_affine_array_element / V13)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O16 (guarded_affine_array_element / op17)` |
| `O19 (guarded_affine_array_element / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (guarded_affine_array_element / op3)` |
| `O23 (guarded_affine_array_element / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O8 (guarded_affine_array_element / op9)` |
| `O27 (guarded_affine_array_element / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O12 (guarded_affine_array_element / op13)` |
| `O31 (guarded_affine_array_element / V13)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O16 (guarded_affine_array_element / op17)` |
| `O23 (guarded_affine_array_element / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O7 (guarded_affine_array_element / op8)` |
| `O27 (guarded_affine_array_element / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C6 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O11 (guarded_affine_array_element / op12)` |
| `O31 (guarded_affine_array_element / V13)` | data pointer | 64 bits | whole value | upper requirement | none | must | C8 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O15 (guarded_affine_array_element / op16)` |
| `O23 (guarded_affine_array_element / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O7 (guarded_affine_array_element / op8)` |
| `O27 (guarded_affine_array_element / V9)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C6 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O11 (guarded_affine_array_element / op12)` |
| `O31 (guarded_affine_array_element / V13)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C8 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O15 (guarded_affine_array_element / op16)` |
| `O29 (guarded_affine_array_element / V11)` | integer | 32 bits | whole value | upper requirement | none | may | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O8 (guarded_affine_array_element / op9)` |
| `O25 (guarded_affine_array_element / V7)` | floating point | 32 bits | whole value | upper requirement | none | may | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O8 (guarded_affine_array_element / op9)` |
| `O25 (guarded_affine_array_element / V7)` | integer | 32 bits | whole value | upper requirement | none | may | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O8 (guarded_affine_array_element / op9)` |
| `O29 (guarded_affine_array_element / V11)` | floating point | 32 bits | whole value | upper requirement | none | may | C1 / `(true && value:v3[unique:slot2:4] == const:1:4)` | `O8 (guarded_affine_array_element / op9)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | - | B1 | e2 | `==` | O21 (32) | O40 (32) | O3 | may |
| C3 | 0 | yes | F0 | - | B1 | e2 | `==` | O21 (32) | O40 (32) | O3 | may |
| C4 | 0 | yes | F0 | - | B1 | e2 | `==` | O21 (32) | O40 (32) | O3 | may |
| C5 | 0 | yes | F0 | - | B1 | e2 | `==` | O21 (32) | O40 (32) | O3 | may |
| C6 | 0 | yes | F0 | - | B1 | e2 | `==` | O21 (32) | O40 (32) | O3 | may |
| C7 | 0 | yes | F0 | - | B1 | e2 | `==` | O21 (32) | O40 (32) | O3 | may |
| C8 | 0 | yes | F0 | - | B1 | e2 | `==` | O21 (32) | O40 (32) | O3 | may |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O19["F0 / V1"]
  O20["F0 / V2"]
  O21["F0 / V3"]
  O22["F0 / V4"]
  O23["F0 / V5"]
  O24["F0 / V6"]
  O25["F0 / V7"]
  O26["F0 / V8"]
  O27["F0 / V9"]
  O28["F0 / V10"]
  O29["F0 / V11"]
  O30["F0 / V12"]
  O31["F0 / V13"]
  O32["F0 / V14"]
  O33["F0 / V15"]
  O34["F0 / V16"]
  O35["F0 / V17"]
  O36["F0 / V18"]
  O37["F0 / V19"]
  O38["F0 / V20"]
  O39["F0 / V21"]
  O40["F0 / V22"]
  O43["F0 / V25"]
  O44["F0 / V26"]
  O45["F0 / V27"]
  O19 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O20
  O23 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O24
  O27 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O28
  O31 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O16| O32
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O19
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O19
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O19
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O20
  O38 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O20
  O39 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2| O21
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2| O21
  O21 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O22
  O40 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O22
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O23
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O23
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O23
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O24
  O43 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O24
  O39 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O25
  O24 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O25
  O25 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O26
  O25 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O9| O26
  O40 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O9| O26
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O27
  O36 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O27
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O27
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O28
  O43 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O28
  O39 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O29
  O28 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O29
  O29 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O13| O30
  O29 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O13| O30
  O44 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O13| O30
  O35 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O31
  O45 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O31
  O37 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O14| O31
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O32
  O43 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O32
  O39 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O16| O33
  O32 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O16| O33
  O33 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O17| O34
  O33 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O17| O34
  O40 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O17| O34
  O19 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O20
  O23 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O24
  O27 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O28
  O31 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O16| O32
  O19 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O20
  O23 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O7| O24
  O27 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c6 / boundary O11| O28
  O31 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c8 / boundary O15| O32
  O19 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O20
  O23 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O7| O24
  O27 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c6 / boundary O11| O28
  O31 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c8 / boundary O15| O32
  O25 -.->|compatible type / unspecified / unspecified to unspecified / c1 / boundary none| O29
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O20 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +16 bytes | address calculation | O23 | unspecified | O24 | unspecified | 1 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 8 |
| address expression / delta +16 bytes | address calculation | O27 | unspecified | O28 | unspecified | 1 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 12 |
| address expression / delta +16 bytes | address calculation | O31 | unspecified | O32 | unspecified | 1 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 16 |
| computed dependency | address calculation | O35 | unspecified | O19 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O36 | unspecified | O19 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O37 | unspecified | O19 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O19 | unspecified | O20 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O38 | unspecified | O20 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O39 | unspecified | O21 | unspecified | - | `true` | may | 2 |
| computed dependency | memory load | O20 | unspecified | O21 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O21 | unspecified | O22 | unspecified | - | `true` | may | 3 |
| computed dependency | computed | O40 | unspecified | O22 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O35 | unspecified | O23 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O36 | unspecified | O23 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O37 | unspecified | O23 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O23 | unspecified | O24 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O43 | unspecified | O24 | unspecified | - | `true` | may | 7 |
| computed dependency | memory load | O39 | unspecified | O25 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O24 | unspecified | O25 | unspecified | - | `true` | may | 8 |
| computed dependency | computed | O25 | unspecified | O26 | unspecified | - | `true` | may | 9 |
| semantic quantity | computed | O25 | unspecified | O26 | unspecified | - | `true` | hypothesis | 9 |
| computed dependency | computed | O40 | unspecified | O26 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O35 | unspecified | O27 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O36 | unspecified | O27 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O37 | unspecified | O27 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O27 | unspecified | O28 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O43 | unspecified | O28 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O39 | unspecified | O29 | unspecified | - | `true` | may | 12 |
| computed dependency | memory load | O28 | unspecified | O29 | unspecified | - | `true` | may | 12 |
| computed dependency | computed | O29 | unspecified | O30 | unspecified | - | `true` | may | 13 |
| semantic quantity | computed | O29 | unspecified | O30 | unspecified | - | `true` | hypothesis | 13 |
| computed dependency | computed | O44 | unspecified | O30 | unspecified | - | `true` | may | 13 |
| computed dependency | address calculation | O35 | unspecified | O31 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O45 | unspecified | O31 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O37 | unspecified | O31 | unspecified | - | `true` | may | 14 |
| computed dependency | address calculation | O31 | unspecified | O32 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O43 | unspecified | O32 | unspecified | - | `true` | may | 15 |
| computed dependency | memory load | O39 | unspecified | O33 | unspecified | - | `true` | may | 16 |
| computed dependency | memory load | O32 | unspecified | O33 | unspecified | - | `true` | may | 16 |
| computed dependency | computed | O33 | unspecified | O34 | unspecified | - | `true` | may | 17 |
| semantic quantity | computed | O33 | unspecified | O34 | unspecified | - | `true` | hypothesis | 17 |
| computed dependency | computed | O40 | unspecified | O34 | unspecified | - | `true` | may | 17 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O20 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +16 bytes | address calculation | O23 | unspecified | O24 | unspecified | 1 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 8 |
| subobject / delta +16 bytes | address calculation | O27 | unspecified | O28 | unspecified | 1 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 12 |
| subobject / delta +16 bytes | address calculation | O31 | unspecified | O32 | unspecified | 1 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 16 |
| address expression / delta +8 bytes | address calculation | O19 | unspecified | O20 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O23 | unspecified | O24 | unspecified | 4 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 7 |
| address expression / delta +16 bytes | address calculation | O27 | unspecified | O28 | unspecified | 6 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 11 |
| address expression / delta +16 bytes | address calculation | O31 | unspecified | O32 | unspecified | 8 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 15 |
| subobject / delta +8 bytes | address calculation | O19 | unspecified | O20 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +16 bytes | address calculation | O23 | unspecified | O24 | unspecified | 4 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 7 |
| subobject / delta +16 bytes | address calculation | O27 | unspecified | O28 | unspecified | 6 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 11 |
| subobject / delta +16 bytes | address calculation | O31 | unspecified | O32 | unspecified | 8 | `(true && value:v3[unique:slot2:4] == const:1:4)` | must | 15 |
| compatible type | unspecified | O25 | unspecified | O29 | unspecified | 1 | `(true && value:v3[unique:slot2:4] == const:1:4)` | may | - |

## Independent machine oracle

### MUST

- The discriminator LOAD is indexed by i and its typed guard is preserved on the taken CFG edge.
- The two payload LOADs indexed by i share a MAY type-compatibility relation under that guard.
- The payload LOAD indexed by j remains in field evidence but is rejected from the i-qualified relation.

### MAY

- The fixture does not establish array bounds or prove that i and j are unequal at runtime.

### MUST NOT

- The result concerns guarded type compatibility only; it does not assert value equality, exact bits, or nominal type identity.

## Unresolved frontiers

No unresolved frontiers were returned.
