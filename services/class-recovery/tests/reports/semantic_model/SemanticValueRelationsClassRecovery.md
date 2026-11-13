# SemanticValueRelationsClassRecovery

Automatic discovery indexes an exact copied input and its computed increment as related quantity evidence while keeping their bit identities distinct.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `automatic-value-fixture-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 1 / 3 / 5 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 0 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 5 / 0 / 4 / 0 |
| Source instructions / exact encodings / observed bytes | 1 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `counter_update` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function counter_update

Entry: `ram:0x810000`; graph revision: 1; operations: 3; values: 5.

### Independent source-model oracle

```c
struct Counter { unsigned int value; };
unsigned int update(Counter *p) { return p->value + 1; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x810000 | 0 | COPY | unique:0x810100:4 | register:0x10:4 |
| ram:0x810000 | 1 | INT_ADD | unique:0x810104:4 | unique:0x810100:4, const:0x1:4 |
| ram:0x810000 | 2 | COPY | register:0x0:4 | unique:0x810104:4 |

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

- The read register bits reach the first COPY with exact identity.
- The increment result has a computed-dependency relation and a policy-qualified quantity-domain relation.

### MAY

- A client may propagate a Counter tag through the quantity domain after explicitly enabling non-MUST quantity propagation.

### MUST NOT

- The arithmetic result is not an exact bit copy of the original input.
- The analyzer receives no source declaration or nominated root.

## Unresolved frontiers

No unresolved frontiers were returned.
