# MultidimensionalGridAndSoaUseIndependentAffinePaths

A two-dimensional array access carries independent row and column strides before a scalar field offset; two unsigned comparisons guard the access. Three SOA pointer fields each lead to a separately rooted indexed read, and equal element strides are not treated as common object identity.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `s1-11-grid-and-soa-v1` |
| Model identity | `psm-model-sha256-v14-2a19efd00bcc737f00aa8df8f47f4e78032efebc2d496906131e1cc724432abb` |
| Rule set | `program-semantic-model.rules.v15` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 2 / 27 / 41 |
| Memory accesses / transparent queries | 7 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 58 / 7 / 24 / 0 |
| Source instructions / exact encodings / observed bytes | 6 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `struct_of_arrays_reader` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `two_dimensional_grid_reader` | 0 / 5 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `struct_of_arrays_reader` at `ram:0x933100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `two_dimensional_grid_reader` at `ram:0x933000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function two_dimensional_grid_reader

Entry: `ram:0x933000`; graph revision: 1; operations: 13; values: 20.

### Independent source-model oracle

```c
struct Particle { float x; float y; float z; unsigned int flags; };
struct Grid { Particle cells[4][8]; };
void read_grid_y(Grid *g, unsigned int row, unsigned int column) { if (row < 4 && column < 8) (void)g->cells[row][column].y; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x933000 | 0 | INT_LESS | unique:0x933130:1 | register:0x10:4, const:0x4:4 |
| ram:0x933000 | 1 | CBRANCH | - | const:0x933003:8, unique:0x933130:1 |
| ram:0x933001 | 0 | RETURN | - | const:0x0:8 |
| ram:0x933003 | 0 | INT_LESS | unique:0x933138:1 | register:0x40:4, const:0x8:4 |
| ram:0x933003 | 1 | CBRANCH | - | const:0x933007:8, unique:0x933138:1 |
| ram:0x933005 | 0 | RETURN | - | const:0x0:8 |
| ram:0x933007 | 0 | INT_MULT | unique:0x933100:8 | register:0x10:4, const:0x80:8 |
| ram:0x933007 | 1 | INT_MULT | unique:0x933108:8 | register:0x40:4, const:0x10:8 |
| ram:0x933007 | 2 | INT_ADD | unique:0x933110:8 | register:0x8:8, unique:0x933100:8 |
| ram:0x933007 | 3 | INT_ADD | unique:0x933118:8 | unique:0x933110:8, unique:0x933108:8 |
| ram:0x933007 | 4 | INT_ADD | unique:0x933120:8 | unique:0x933118:8, const:0x4:8 |
| ram:0x933007 | 5 | LOAD | unique:0x933128:4 | const:0x1:8, unique:0x933120:8 |
| ram:0x933007 | 6 | RETURN | - | const:0x0:8 |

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
| 2 | 1 | 3 | `register:16:4 <u const:4:4` | no |
| 3 | 1 | 2 | `register:16:4 >=u const:4:4` | no |
| 4 | 3 | 5 | `register:64:4 <u const:8:4` | no |
| 5 | 3 | 4 | `register:64:4 >=u const:8:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 12 | 4 bytes | read | unknown | no |

## Function struct_of_arrays_reader

Entry: `ram:0x933100`; graph revision: 2; operations: 14; values: 21.

### Independent source-model oracle

```c
struct ParticleSoA { unsigned int count; float *xs; float *ys; float *zs; };
void read_soa_lanes(ParticleSoA *p, unsigned int i) { (void)p->xs[i]; (void)p->ys[i]; (void)p->zs[i]; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x933100 | 0 | INT_MULT | unique:0x933200:8 | register:0x10:4, const:0x4:8 |
| ram:0x933100 | 1 | INT_ADD | unique:0x933220:8 | register:0x8:8, const:0x8:8 |
| ram:0x933100 | 2 | LOAD | unique:0x933228:8 | const:0x1:8, unique:0x933220:8 |
| ram:0x933100 | 3 | INT_ADD | unique:0x933230:8 | unique:0x933228:8, unique:0x933200:8 |
| ram:0x933100 | 4 | LOAD | unique:0x933238:4 | const:0x1:8, unique:0x933230:8 |
| ram:0x933100 | 5 | INT_ADD | unique:0x933250:8 | register:0x8:8, const:0x10:8 |
| ram:0x933100 | 6 | LOAD | unique:0x933258:8 | const:0x1:8, unique:0x933250:8 |
| ram:0x933100 | 7 | INT_ADD | unique:0x933260:8 | unique:0x933258:8, unique:0x933200:8 |
| ram:0x933100 | 8 | LOAD | unique:0x933268:4 | const:0x1:8, unique:0x933260:8 |
| ram:0x933100 | 9 | INT_ADD | unique:0x933280:8 | register:0x8:8, const:0x18:8 |
| ram:0x933100 | 10 | LOAD | unique:0x933288:8 | const:0x1:8, unique:0x933280:8 |
| ram:0x933100 | 11 | INT_ADD | unique:0x933290:8 | unique:0x933288:8, unique:0x933200:8 |
| ram:0x933100 | 12 | LOAD | unique:0x933298:4 | const:0x1:8, unique:0x933290:8 |
| ram:0x933100 | 13 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F1([function entry])
  B_F1_1["block 1"]
  ENTRY_F1 -->|entry e1| B_F1_1
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 8 bytes | read | 8 | no |
| 2 | 5 | 4 bytes | read | unknown | no |
| 3 | 7 | 8 bytes | read | 16 | no |
| 4 | 9 | 4 bytes | read | unknown | no |
| 5 | 11 | 8 bytes | read | 24 | no |
| 6 | 13 | 4 bytes | read | unknown | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Logical bits | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G0 | 16 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G0 | 24 | 8 bytes | whole access |  | read | data pointer (64 bits, must, C0: true)<br/>data pointer (unspecified width, must, C0: true) | `true` | must | machine observation |
| G1 | 0 | 4 bytes | whole access | O27 * 4 | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 0 | 4 bytes | whole access | O27 * 4 | read | unknown (no typed use) | `true` | must | machine observation |
| G3 | 0 | 4 bytes | whole access | O27 * 4 | read | unknown (no typed use) | `true` | must | machine observation |
| G4 | 4 | 4 bytes | whole access | O56 * 128 + O60 * 16 | read | unknown (no typed use) | `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 3 | yes | +0x8/8B / R / data pointer<br>+0x10/8B / R / data pointer<br>+0x18/8B / R / data pointer | F0, F2, F4 |
| S1 | G1, G2, G3 | 1 | yes | +0x0/4B strides{4} / R | F1, F3, F5 |
| S2 | G4 | 1 | yes | +0x4/4B strides{16,128} / R | F6 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path agreed on the current value, while each alternative still preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation use. Pointer rows constrain the address value; they do not claim a pointee type. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|
| `O29 (struct_of_arrays_reader / V16)` | data pointer | 64 bits | must | C0 / `true` | `O2 (struct_of_arrays_reader / op3)` |
| `O15 (struct_of_arrays_reader / V2)` | data pointer | 64 bits | must | C0 / `true` | `O2 (struct_of_arrays_reader / op3)` |
| `O16 (struct_of_arrays_reader / V3)` | data pointer | 64 bits | must | C0 / `true` | `O4 (struct_of_arrays_reader / op5)` |
| `O17 (struct_of_arrays_reader / V4)` | data pointer | 64 bits | must | C0 / `true` | `O4 (struct_of_arrays_reader / op5)` |
| `O29 (struct_of_arrays_reader / V16)` | data pointer | 64 bits | must | C0 / `true` | `O6 (struct_of_arrays_reader / op7)` |
| `O19 (struct_of_arrays_reader / V6)` | data pointer | 64 bits | must | C0 / `true` | `O6 (struct_of_arrays_reader / op7)` |
| `O20 (struct_of_arrays_reader / V7)` | data pointer | 64 bits | must | C0 / `true` | `O8 (struct_of_arrays_reader / op9)` |
| `O21 (struct_of_arrays_reader / V8)` | data pointer | 64 bits | must | C0 / `true` | `O8 (struct_of_arrays_reader / op9)` |
| `O29 (struct_of_arrays_reader / V16)` | data pointer | 64 bits | must | C0 / `true` | `O10 (struct_of_arrays_reader / op11)` |
| `O23 (struct_of_arrays_reader / V10)` | data pointer | 64 bits | must | C0 / `true` | `O10 (struct_of_arrays_reader / op11)` |
| `O24 (struct_of_arrays_reader / V11)` | data pointer | 64 bits | must | C0 / `true` | `O12 (struct_of_arrays_reader / op13)` |
| `O25 (struct_of_arrays_reader / V12)` | data pointer | 64 bits | must | C0 / `true` | `O12 (struct_of_arrays_reader / op13)` |
| `O65 (two_dimensional_grid_reader / V18)` | data pointer | 64 bits | must | C1 / `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | `O46 (two_dimensional_grid_reader / op12)` |
| `O54 (two_dimensional_grid_reader / V7)` | data pointer | 64 bits | must | C1 / `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | `O46 (two_dimensional_grid_reader / op12)` |
| `O48 (two_dimensional_grid_reader / V1)` | boolean | 8 bits | must | - | `O35 (two_dimensional_grid_reader / op1)` |
| `O48 (two_dimensional_grid_reader / V1)` | boolean | 8 bits | must | - | `O36 (two_dimensional_grid_reader / op2)` |
| `O49 (two_dimensional_grid_reader / V2)` | boolean | 8 bits | must | - | `O38 (two_dimensional_grid_reader / op4)` |
| `O49 (two_dimensional_grid_reader / V2)` | boolean | 8 bits | must | - | `O39 (two_dimensional_grid_reader / op5)` |
| `O53 (two_dimensional_grid_reader / V6)` | data pointer | 64 bits | must | C1 / `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | `O46 (two_dimensional_grid_reader / op12)` |
| `O53 (two_dimensional_grid_reader / V6)` | data pointer | 64 bits | must | C6 / `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | `O45 (two_dimensional_grid_reader / op11)` |
| `O54 (two_dimensional_grid_reader / V7)` | data pointer | 64 bits | must | C6 / `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | `O45 (two_dimensional_grid_reader / op11)` |
| `O16 (struct_of_arrays_reader / V3)` | data pointer | unspecified | must | C0 / `true` | `O2 (struct_of_arrays_reader / op3)` |
| `O20 (struct_of_arrays_reader / V7)` | data pointer | unspecified | must | C0 / `true` | `O6 (struct_of_arrays_reader / op7)` |
| `O24 (struct_of_arrays_reader / V11)` | data pointer | unspecified | must | C0 / `true` | `O10 (struct_of_arrays_reader / op11)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F1 | - | B1 | e2 | `< unsigned` | O56 (32) | O57 (32) | O35 | may |
| C1 | 0 | yes | F1 | - | B3 | e4 | `< unsigned` | O60 (32) | O61 (32) | O38 | may |
| C5 | 0 | yes | F1 | - | B1 | e2 | `< unsigned` | O56 (32) | O57 (32) | O35 | may |
| C5 | 0 | yes | F1 | - | B3 | e4 | `< unsigned` | O60 (32) | O61 (32) | O38 | may |
| C6 | 0 | yes | F1 | - | B1 | e2 | `< unsigned` | O56 (32) | O57 (32) | O35 | may |
| C6 | 0 | yes | F1 | - | B3 | e4 | `< unsigned` | O60 (32) | O61 (32) | O38 | may |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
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
  O60["F1 / V13"]
  O61["F1 / V14"]
  O63["F1 / V16"]
  O64["F1 / V17"]
  O65["F1 / V18"]
  O66["F1 / V19"]
  O67["F1 / V20"]
  O29 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O15
  O29 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O19
  O29 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O23
  O53 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O46| O54
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O14
  O28 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O14
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O15
  O30 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O15
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O16
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O2| O16
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O17
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O3| O17
  O31 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O18
  O17 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O4| O18
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O19
  O32 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O19
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O20
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O20
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O21
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O7| O21
  O31 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O22
  O21 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O8| O22
  O29 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O23
  O33 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O23
  O31 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O24
  O23 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O10| O24
  O24 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O25
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O25
  O31 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O26
  O25 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O26
  O56 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O35| O48
  O57 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O35| O48
  O60 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O38| O49
  O61 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O38| O49
  O56 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O41| O50
  O63 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O41| O50
  O60 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O42| O51
  O64 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O42| O51
  O65 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O43| O52
  O50 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O43| O52
  O52 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O44| O53
  O51 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O44| O53
  O53 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O45| O54
  O66 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O45| O54
  O67 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O46| O55
  O54 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O46| O55
  O29 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O15
  O29 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O19
  O29 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O10| O23
  O53 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c1 / boundary O46| O54
  O29 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O15
  O29 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O19
  O29 -->|address expression / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O9| O23
  O53 -->|address expression / delta +4 bytes / address calculation / unspecified to unspecified / c6 / boundary O45| O54
  O29 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O15
  O29 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O19
  O29 -->|subobject / delta +24 bytes / address calculation / unspecified to unspecified / c0 / boundary O9| O23
  O53 -->|subobject / delta +4 bytes / address calculation / unspecified to unspecified / c6 / boundary O45| O54
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O29 | unspecified | O15 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +16 bytes | address calculation | O29 | unspecified | O19 | unspecified | 0 | `true` | must | 6 |
| address expression / delta +24 bytes | address calculation | O29 | unspecified | O23 | unspecified | 0 | `true` | must | 10 |
| address expression / delta +4 bytes | address calculation | O53 | unspecified | O54 | unspecified | 1 | `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | must | 46 |
| computed dependency | address calculation | O27 | unspecified | O14 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O28 | unspecified | O14 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O29 | unspecified | O15 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O30 | unspecified | O15 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O31 | unspecified | O16 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O15 | unspecified | O16 | unspecified | - | `true` | may | 2 |
| computed dependency | address calculation | O16 | unspecified | O17 | unspecified | - | `true` | may | 3 |
| computed dependency | address calculation | O14 | unspecified | O17 | unspecified | - | `true` | may | 3 |
| computed dependency | memory load | O31 | unspecified | O18 | unspecified | - | `true` | may | 4 |
| computed dependency | memory load | O17 | unspecified | O18 | unspecified | - | `true` | may | 4 |
| computed dependency | address calculation | O29 | unspecified | O19 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O32 | unspecified | O19 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O31 | unspecified | O20 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O19 | unspecified | O20 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O20 | unspecified | O21 | unspecified | - | `true` | may | 7 |
| computed dependency | address calculation | O14 | unspecified | O21 | unspecified | - | `true` | may | 7 |
| computed dependency | memory load | O31 | unspecified | O22 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O21 | unspecified | O22 | unspecified | - | `true` | may | 8 |
| computed dependency | address calculation | O29 | unspecified | O23 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O33 | unspecified | O23 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O31 | unspecified | O24 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O23 | unspecified | O24 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O24 | unspecified | O25 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O14 | unspecified | O25 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O31 | unspecified | O26 | unspecified | - | `true` | may | 12 |
| computed dependency | memory load | O25 | unspecified | O26 | unspecified | - | `true` | may | 12 |
| computed dependency | computed | O56 | unspecified | O48 | unspecified | - | `true` | may | 35 |
| computed dependency | computed | O57 | unspecified | O48 | unspecified | - | `true` | may | 35 |
| computed dependency | computed | O60 | unspecified | O49 | unspecified | - | `true` | may | 38 |
| computed dependency | computed | O61 | unspecified | O49 | unspecified | - | `true` | may | 38 |
| computed dependency | address calculation | O56 | unspecified | O50 | unspecified | - | `true` | may | 41 |
| computed dependency | address calculation | O63 | unspecified | O50 | unspecified | - | `true` | may | 41 |
| computed dependency | address calculation | O60 | unspecified | O51 | unspecified | - | `true` | may | 42 |
| computed dependency | address calculation | O64 | unspecified | O51 | unspecified | - | `true` | may | 42 |
| computed dependency | address calculation | O65 | unspecified | O52 | unspecified | - | `true` | may | 43 |
| computed dependency | address calculation | O50 | unspecified | O52 | unspecified | - | `true` | may | 43 |
| computed dependency | address calculation | O52 | unspecified | O53 | unspecified | - | `true` | may | 44 |
| computed dependency | address calculation | O51 | unspecified | O53 | unspecified | - | `true` | may | 44 |
| computed dependency | address calculation | O53 | unspecified | O54 | unspecified | - | `true` | may | 45 |
| computed dependency | address calculation | O66 | unspecified | O54 | unspecified | - | `true` | may | 45 |
| computed dependency | memory load | O67 | unspecified | O55 | unspecified | - | `true` | may | 46 |
| computed dependency | memory load | O54 | unspecified | O55 | unspecified | - | `true` | may | 46 |
| subobject / delta +8 bytes | address calculation | O29 | unspecified | O15 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +16 bytes | address calculation | O29 | unspecified | O19 | unspecified | 0 | `true` | must | 6 |
| subobject / delta +24 bytes | address calculation | O29 | unspecified | O23 | unspecified | 0 | `true` | must | 10 |
| subobject / delta +4 bytes | address calculation | O53 | unspecified | O54 | unspecified | 1 | `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | must | 46 |
| address expression / delta +8 bytes | address calculation | O29 | unspecified | O15 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +16 bytes | address calculation | O29 | unspecified | O19 | unspecified | 0 | `true` | must | 5 |
| address expression / delta +24 bytes | address calculation | O29 | unspecified | O23 | unspecified | 0 | `true` | must | 9 |
| address expression / delta +4 bytes | address calculation | O53 | unspecified | O54 | unspecified | 6 | `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | must | 45 |
| subobject / delta +8 bytes | address calculation | O29 | unspecified | O15 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +16 bytes | address calculation | O29 | unspecified | O19 | unspecified | 0 | `true` | must | 5 |
| subobject / delta +24 bytes | address calculation | O29 | unspecified | O23 | unspecified | 0 | `true` | must | 9 |
| subobject / delta +4 bytes | address calculation | O53 | unspecified | O54 | unspecified | 6 | `((true && register:16:4 <u const:4:4) && register:64:4 <u const:8:4)` | must | 45 |

## Independent machine oracle

### MUST

- The grid field is at byte displacement +4 with independent strides 128 and 16.
- The SOA object exposes pointer slots at +8, +16, and +24.
- Three four-byte indexed reads use stride 4 while retaining distinct candidate owner groups.

### MAY

- The row and column predicates bound the observed grid access on this machine path.

### MUST NOT

- The row or column comparisons are dropped from the guarded field context.
- The three SOA array pointers are asserted to name one allocation because their strides match.

## Unresolved frontiers

No unresolved frontiers were returned.
