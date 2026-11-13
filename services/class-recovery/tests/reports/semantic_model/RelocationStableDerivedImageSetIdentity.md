# RelocationStableDerivedImageSetIdentity

Derive a load-base-independent identity for two complete modules using every known loader relocation formula.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `relocation-stable-image-set-v1` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 1 |
| Completeness | complete |
| Functions / operations / values | 1 / 3 / 5 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 0 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 5 / 0 / 4 / 0 |
| Source instructions / exact encodings / observed bytes | 1 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Provider-supplied source image mapping

This section records only source metadata explicitly supplied to the build. Load bases describe the current image mapping; function anchors use module-relative entries when available. A whole image-set identity is withheld unless the provider also attests that this module list is exhaustive.

| Target architecture | Image-set content ID |
|---|---|
| `x86_64-windows-msvc-v1` | `sha256:provider-image-set-v1` |

| Module inventory completeness | Provider attested complete |
|---|---|
| yes |

| Module identity | Image content ID | Current load base | Mapped size |
|---|---|---:|---:|
| `image-a` | `sha256:provider-module-a` | `ram:0x120000` | 64 B |
| `image-b` | `sha256:provider-module-b` | `ram:0x230000` | 32 B |

| Function entity | Module identity | Entry RVA |
|---|---|---:|
| `counter_update` | `image-a` | `0x30` |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `counter_update` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Derived source-data identity

Global DFG publishes a digest-only inventory of every mapped machine-data region and loader relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only relocation slots and include their formulas separately. A complete module digest is reported only when mapped ranges cover the entire provider-declared image extent without gaps and its relocation equations have stable mapped coordinates. A whole image-set digest also requires a known target architecture and stable identities for every module. No source bytes are copied into this PSM manifest.

| Inventory fact | Value |
|---|---|
| Global DFG inventory identity | `gdf-machine-data-inventory-sha256-v3-103bb948ba1c1391...` |
| Exact known source-data identity | `psm-source-data-exact-sha256-v1-8064f7df775c874e...` |
| Relocation-normalized identity | `psm-source-data-normalized-sha256-v1-4238c8c661fb407c...` |
| Derived complete image-set identity | `psm-derived-image-set-sha256-v2-22a9c06a22287444...` |
| Known mapped bytes / regions / relocations | 96 B / 2 / 5 |
| All provider-mapped modules fully covered | yes |

### Module coverage and derived image identities

Coverage counts only exact mapped regions. Partial rows retain their known-byte inventory identity, but do not claim a whole-image digest.

| Module | Known bytes / image size | Regions | Relocations | Coverage | Derived normalized image ID | Identity stability |
|---|---:|---:|---:|---|---|---|
| `image-a` | 64 / 64 B | 1 | 3 | complete | `psm-derived-module-image-sha256-v1-cc94fd06d4181198...` | module-relative |
| `image-b` | 32 / 32 B | 1 | 2 | complete | `psm-derived-module-image-sha256-v1-e552b617ac274319...` | module-relative |

### Mapped source-data ranges

| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |
|---|---:|---|---|---|---|---|
| `image-a+0x0` | 64 B | `gdf-machine-data-region-sha256-v1-5ac8744c4f1e4980...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-1126cf9401340907...` | read-only, non-executable | little-endian | module-relative |
| `image-b+0x0` | 32 B | `gdf-machine-data-region-sha256-v1-b830ef98d4c64103...` | `gdf-machine-data-region-relocation-normalized-sha256-v1-d0746e67d9a0fd57...` | read-only, non-executable | little-endian | module-relative |

### Loader relocation facts

| Place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `image-a+0x0` | 8 B | absolute | `image-b+0x10` | 0 |
| `image-a+0x8` | 4 B | relative-to-place | `image-a+0x30` | 3 |
| `image-a+0xc` | 4 B | image-relative | `image-a+0x28` | -1 |
| `image-b+0x0` | 8 B | absolute | `image-a+0x20` | 0 |
| `image-b+0x8` | 4 B | relative-to-place | `image-b+0x1c` | -2 |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Machine-image fixture inputs

These bytes and relocation formulas were installed in the shared Global DFG image snapshot. They are machine evidence used by checked LOAD evaluation; the source sketch does not provide their values.

| Fixture owner | Start | Size | Bytes | Permissions | Byte order |
|---|---|---:|---|---|---|
| counter_update | `ram:0x120000` | 64 | `10002300000000002b41414127414141414141414141414141414141414141414141414141414141414141414141414141414141414141414141414141414141` | read-only, non-executable | little-endian |
| counter_update | `ram:0x230000` | 32 | `2000120000000000125252525252525252525252525252525252525252525252` | read-only, non-executable | little-endian |

| Fixture owner | Relocation place | Width | Formula | Target | Addend |
|---|---|---:|---|---|---:|
| counter_update | `ram:0x120000` | 8 bytes | absolute | `ram:0x230010` | 0 |
| counter_update | `ram:0x120008` | 4 bytes | relative-to-place | `ram:0x120030` | 3 |
| counter_update | `ram:0x12000c` | 4 bytes | image-relative | `ram:0x120028` | -1 |
| counter_update | `ram:0x230000` | 8 bytes | absolute | `ram:0x120020` | 0 |
| counter_update | `ram:0x230008` | 4 bytes | relative-to-place | `ram:0x23001c` | -2 |

## Function counter_update

Entry: `ram:0x120030`; graph revision: 1; operations: 3; values: 5.

### Independent source-model oracle

```c
void inspect_relocated_modules(void) { /* source image identity fixture */ }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x120030 | 0 | COPY | unique:0x120130:4 | register:0x10:4 |
| ram:0x120030 | 1 | INT_ADD | unique:0x120134:4 | unique:0x120130:4, const:0x1:4 |
| ram:0x120030 | 2 | COPY | register:0x0:4 | unique:0x120134:4 |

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

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O3 (F0/V1), O6 (F0/V4) |
| 1 | O4 (F0/V2), O5 (F0/V3) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O3, O4, O5, O6 | `copy.same-width.bits.v1`, `integer.constant.quantity_update.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| - | No observed-layout signatures | 0 | - | - | - |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| - | No candidate object views | - | - | - |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O4 (counter_update / V2)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O1 (counter_update / op2)` |
| `O3 (counter_update / V1)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O1 (counter_update / op2)` |
| `O6 (counter_update / V4)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O0 (counter_update / op1)` |
| `O5 (counter_update / V3)` | integer | 32 bits | whole value | lower alternative | none | must | - | `O2 (counter_update / op3)` |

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
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O6["F0 / V4"]
  O7["F0 / V5"]
  O6 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O0| O3
  O3 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O1| O4
  O3 -.->|semantic quantity / computed / unspecified to unspecified / c- / boundary O1| O4
  O7 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O1| O4
  O4 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O2| O5
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| exact bits | exact identity | O6 | [0,32) | O3 | [0,32) | - | `true` | must | 0 |
| computed dependency | computed | O3 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| semantic quantity | computed | O3 | unspecified | O4 | unspecified | - | `true` | hypothesis | 1 |
| computed dependency | computed | O7 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| exact bits | exact identity | O4 | [0,32) | O5 | [0,32) | - | `true` | must | 2 |

## Independent machine oracle

### MUST

- Both module byte ranges fully cover their declared image sizes.
- Absolute, place-relative, and image-relative relocations have mapped endpoints.
- The derived whole-image-set identity remains equal after both modules move.

### MAY

- Exact loaded-byte identity changes when absolute relocation slots rebase.

### MUST NOT

- Unresolved relocation equations do not contribute a derived image-set identity.

## Unresolved frontiers

No unresolved frontiers were returned.
