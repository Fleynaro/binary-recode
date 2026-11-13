# TwoDimensionalArrayElementTypeShapeAcrossIndices

Two Low P-code loads select the same scalar element type through independent two-dimensional address equations. The model may relate their element type uses by owner, base, width, and stride shape while keeping the row/column values as separate runtime indices.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `two-dimensional-array-element-type-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 1 / 9 / 17 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 23 / 2 / 16 / 0 |
| Source instructions / exact encodings / observed bytes | 9 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `read_two_dimensional_grid` | 0 / 9 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `read_two_dimensional_grid` at `ram:0x847000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function read_two_dimensional_grid

Entry: `ram:0x847000`; graph revision: 1; operations: 9; values: 17.

### Independent source-model oracle

```c
uint32_t grid[rows][columns];
void read_two_dimensional_grid(uint32_t grid[][columns], uint32_t row, uint32_t column) {
    uint32_t integer_use = grid[row][column];
    float floating_use = reinterpret_as_float(grid[column][row]);
    consume(integer_use, floating_use);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x847000 | 0 | PTRADD | unique:0x847100:8 | register:0x8:8, register:0x10:4, const:0x10:8 |
| ram:0x847001 | 0 | PTRADD | unique:0x847108:8 | unique:0x847100:8, register:0x40:4, const:0x4:8 |
| ram:0x847002 | 0 | LOAD | unique:0x847110:4 | const:0x1:8, unique:0x847108:8 |
| ram:0x847003 | 0 | INT_ADD | unique:0x847118:4 | unique:0x847110:4, const:0x1:4 |
| ram:0x847004 | 0 | PTRADD | unique:0x847120:8 | register:0x8:8, register:0x40:4, const:0x10:8 |
| ram:0x847005 | 0 | PTRADD | unique:0x847128:8 | unique:0x847120:8, register:0x10:4, const:0x4:8 |
| ram:0x847006 | 0 | LOAD | unique:0x847130:4 | const:0x1:8, unique:0x847128:8 |
| ram:0x847007 | 0 | FLOAT_ADD | unique:0x847138:4 | unique:0x847130:4, const:0x3f800000:4 |
| ram:0x847008 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 3 | 4 bytes | read | 0 | no |
| 2 | 7 | 4 bytes | read | 0 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O11, O12 | `integer.constant.quantity_update.v1` |
| 1 | O15, O16 | `float.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 0 | 4 bytes | whole access | O18 * 16 + O20 * 4 | read | floating point (32 bits, may)<br/>integer (32 bits, must) | `true` | must | machine observation |
| G0 | 0 | 4 bytes | whole access | O20 * 16 + O18 * 4 | read | floating point (32 bits, must)<br/>integer (32 bits, may) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x0/4B strides{4,16} / R / integer, floating point | F0, F1 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O17 (read_two_dimensional_grid / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (read_two_dimensional_grid / op3)` |
| `O17 (read_two_dimensional_grid / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (read_two_dimensional_grid / op3)` |
| `O10 (read_two_dimensional_grid / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (read_two_dimensional_grid / op3)` |
| `O10 (read_two_dimensional_grid / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (read_two_dimensional_grid / op3)` |
| `O17 (read_two_dimensional_grid / V9)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (read_two_dimensional_grid / op7)` |
| `O17 (read_two_dimensional_grid / V9)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (read_two_dimensional_grid / op7)` |
| `O14 (read_two_dimensional_grid / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (read_two_dimensional_grid / op7)` |
| `O14 (read_two_dimensional_grid / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (read_two_dimensional_grid / op7)` |
| `O12 (read_two_dimensional_grid / V4)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O3 (read_two_dimensional_grid / op4)` |
| `O11 (read_two_dimensional_grid / V3)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O3 (read_two_dimensional_grid / op4)` |
| `O16 (read_two_dimensional_grid / V8)` | floating point | 32 bits | whole value | lower alternative | none | must | - | `O7 (read_two_dimensional_grid / op8)` |
| `O15 (read_two_dimensional_grid / V7)` | floating point | 32 bits | whole value | upper requirement | none | must | - | `O7 (read_two_dimensional_grid / op8)` |
| `O10 (read_two_dimensional_grid / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (read_two_dimensional_grid / op3)` |
| `O14 (read_two_dimensional_grid / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O6 (read_two_dimensional_grid / op7)` |
| `O15 (read_two_dimensional_grid / V7)` | integer | 32 bits | whole value | upper requirement | none | may | - | `O2 (read_two_dimensional_grid / op3)` |
| `O11 (read_two_dimensional_grid / V3)` | floating point | 32 bits | whole value | upper requirement | none | may | - | `O2 (read_two_dimensional_grid / op3)` |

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
  O9["F0 / V1"]
  O10["F0 / V2"]
  O11["F0 / V3"]
  O12["F0 / V4"]
  O13["F0 / V5"]
  O14["F0 / V6"]
  O15["F0 / V7"]
  O16["F0 / V8"]
  O17["F0 / V9"]
  O18["F0 / V10"]
  O19["F0 / V11"]
  O20["F0 / V12"]
  O21["F0 / V13"]
  O22["F0 / V14"]
  O23["F0 / V15"]
  O24["F0 / V16"]
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O9
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O9
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O9
  O9 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O10
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O10
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O10
  O22 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2| O11
  O10 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2| O11
  O11 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O12
  O11 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O3| O12
  O23 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O3| O12
  O17 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O13
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O13
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O4| O13
  O13 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O14
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O14
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O14
  O22 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O15
  O14 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O15
  O15 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O7| O16
  O15 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O7| O16
  O24 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O7| O16
  O11 -.->|compatible type / unspecified / unspecified to unspecified / c- / boundary none| O15
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| computed dependency | address calculation | O17 | unspecified | O9 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O18 | unspecified | O9 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O19 | unspecified | O9 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O9 | unspecified | O10 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O20 | unspecified | O10 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O21 | unspecified | O10 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O22 | unspecified | O11 | unspecified | - | `true` | may | 2 |
| computed dependency | memory load | O10 | unspecified | O11 | unspecified | - | `true` | may | 2 |
| computed dependency | computed | O11 | unspecified | O12 | unspecified | - | `true` | may | 3 |
| semantic quantity | computed | O11 | unspecified | O12 | unspecified | - | `true` | hypothesis | 3 |
| computed dependency | computed | O23 | unspecified | O12 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O17 | unspecified | O13 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O20 | unspecified | O13 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O19 | unspecified | O13 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O13 | unspecified | O14 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O18 | unspecified | O14 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O21 | unspecified | O14 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O22 | unspecified | O15 | unspecified | - | `true` | may | 6 |
| computed dependency | memory load | O14 | unspecified | O15 | unspecified | - | `true` | may | 6 |
| computed dependency | computed | O15 | unspecified | O16 | unspecified | - | `true` | may | 7 |
| semantic quantity | computed | O15 | unspecified | O16 | unspecified | - | `true` | hypothesis | 7 |
| computed dependency | computed | O24 | unspecified | O16 | unspecified | - | `true` | may | 7 |
| compatible type | unspecified | O11 | unspecified | O15 | unspecified | - | `true` | may | - |

## Independent machine oracle

### MUST

- Both LOAD addresses contain independent row and column terms with byte strides 16 and 4.
- The model emits a MAY compatible-type relation between the loaded values and retains all index occurrences as provenance.
- The relation does not claim ExactBits, SameType, or SameObject.

### MAY

- The selected runtime element differs between the two formulas because row and column inputs are swapped.

### MUST NOT

- Stride-shape equality supports an element-type view only; it proves neither bounds nor a particular runtime array element.

## Unresolved frontiers

No unresolved frontiers were returned.
