# IndependentBodyMutationOrdersRemainCanonical

Two independent reader bodies are replaced in opposite orders. One replacement retains one of two +0x20 supports and adds +0x38; the other moves its sole access from +0x20 to +0x38. Both orders and a cold reconstruction converge to the same immutable semantic facts.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `independent-mutation-order-v1` |
| Global DFG target epoch | 4 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 2 / 8 / 15 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 24 / 3 / 17 / 0 |
| Source instructions / exact encodings / observed bytes | 2 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `unique_reader` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `support_reader` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `unique_reader` at `ram:0x92f100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `support_reader` at `ram:0x92f000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function support_reader

Entry: `ram:0x92f000`; graph revision: 3; operations: 5; values: 9.

### Independent source-model oracle

```c
struct SupportRecord { unsigned char prefix[0x20]; unsigned int retained; unsigned char gap[0x14]; unsigned int replacement; };
void read_support_record(SupportRecord *p) { read32((unsigned long long)p + 0x20); read32((unsigned long long)p + 0x38); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x92f000 | 0 | INT_ADD | unique:0x92f100:8 | register:0x8:8, const:0x20:8 |
| ram:0x92f000 | 1 | LOAD | unique:0x92f108:4 | const:0x1:8, unique:0x92f100:8 |
| ram:0x92f000 | 2 | INT_ADD | unique:0x92f110:8 | register:0x8:8, const:0x38:8 |
| ram:0x92f000 | 3 | LOAD | unique:0x92f118:4 | const:0x1:8, unique:0x92f110:8 |
| ram:0x92f000 | 4 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 32 | no |
| 2 | 4 | 4 bytes | read | 56 | no |

## Function unique_reader

Entry: `ram:0x92f100`; graph revision: 4; operations: 3; values: 6.

### Independent source-model oracle

```c
struct UniqueRecord { unsigned char prefix[0x38]; unsigned int replacement; };
void read_unique_record(UniqueRecord *p) { read32((unsigned long long)p + 0x38); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x92f100 | 0 | INT_ADD | unique:0x92f200:8 | register:0x8:8, const:0x38:8 |
| ram:0x92f100 | 1 | LOAD | unique:0x92f208:4 | const:0x1:8, unique:0x92f200:8 |
| ram:0x92f100 | 2 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 56 | no |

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
| G0 | 56 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 56 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x38/4B / R | F0 |
| S1 | G1 | 2 | yes | +0x20/4B / R<br>+0x38/4B / R | F1, F2 |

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
| `O5 (unique_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (unique_reader / op2)` |
| `O5 (unique_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (unique_reader / op2)` |
| `O3 (unique_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (unique_reader / op2)` |
| `O3 (unique_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (unique_reader / op2)` |
| `O18 (support_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O10 (support_reader / op2)` |
| `O18 (support_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O10 (support_reader / op2)` |
| `O14 (support_reader / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O10 (support_reader / op2)` |
| `O14 (support_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O10 (support_reader / op2)` |
| `O18 (support_reader / V5)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (support_reader / op4)` |
| `O18 (support_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (support_reader / op4)` |
| `O16 (support_reader / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O12 (support_reader / op4)` |
| `O16 (support_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O12 (support_reader / op4)` |
| `O3 (unique_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (unique_reader / op2)` |
| `O14 (support_reader / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O10 (support_reader / op2)` |
| `O16 (support_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O12 (support_reader / op4)` |
| `O5 (unique_reader / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (unique_reader / op2)` |
| `O18 (support_reader / V5)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O10 (support_reader / op2)` |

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
  O14["F1 / V1"]
  O15["F1 / V2"]
  O16["F1 / V3"]
  O17["F1 / V4"]
  O18["F1 / V5"]
  O19["F1 / V6"]
  O20["F1 / V7"]
  O21["F1 / V8"]
  O5 -->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O18 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O14
  O18 -->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O16
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O7 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O4
  O3 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O4
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O14
  O19 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O14
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O10| O15
  O14 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O10| O15
  O18 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O16
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O11| O16
  O20 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O17
  O16 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O12| O17
  O5 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O18 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O10| O14
  O18 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O12| O16
  O5 -->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O18 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O14
  O18 -->|address expression / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O16
  O5 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O18 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O14
  O18 -->|subobject / delta +56 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O16
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +56 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +32 bytes | address calculation | O18 | unspecified | O14 | unspecified | 1 | `true` | must | 10 |
| address expression / delta +56 bytes | address calculation | O18 | unspecified | O16 | unspecified | 1 | `true` | must | 12 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O6 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O7 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O3 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O18 | unspecified | O14 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O19 | unspecified | O14 | unspecified | - | `true` | may | 9 |
| computed dependency | memory load | O20 | unspecified | O15 | unspecified | - | `true` | may | 10 |
| computed dependency | memory load | O14 | unspecified | O15 | unspecified | - | `true` | may | 10 |
| computed dependency | address calculation | O18 | unspecified | O16 | unspecified | - | `true` | may | 11 |
| computed dependency | address calculation | O21 | unspecified | O16 | unspecified | - | `true` | may | 11 |
| computed dependency | memory load | O20 | unspecified | O17 | unspecified | - | `true` | may | 12 |
| computed dependency | memory load | O16 | unspecified | O17 | unspecified | - | `true` | may | 12 |
| subobject / delta +56 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +32 bytes | address calculation | O18 | unspecified | O14 | unspecified | 1 | `true` | must | 10 |
| subobject / delta +56 bytes | address calculation | O18 | unspecified | O16 | unspecified | 1 | `true` | must | 12 |
| address expression / delta +56 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +32 bytes | address calculation | O18 | unspecified | O14 | unspecified | 1 | `true` | must | 9 |
| address expression / delta +56 bytes | address calculation | O18 | unspecified | O16 | unspecified | 1 | `true` | must | 11 |
| subobject / delta +56 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +32 bytes | address calculation | O18 | unspecified | O14 | unspecified | 1 | `true` | must | 9 |
| subobject / delta +56 bytes | address calculation | O18 | unspecified | O16 | unspecified | 1 | `true` | must | 11 |

## Independent machine oracle

### MUST

- The support reader retains one +0x20 observation and gains one +0x38 observation.
- The unique reader retracts its old +0x20 observation and contributes one +0x38 observation.
- Reversing body-replacement order produces the same canonical model id.

### MAY

- The two functions have compatible machine field layouts.

### MUST NOT

- The removed +0x20 LOAD remains in the final model.
- The mutation order changes the final canonical model identity.

## Unresolved frontiers

No unresolved frontiers were returned.
