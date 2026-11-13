# PhiEdgeAlternativesDoNotMergeObjects

A branch-selected pointer from two distinct register arguments reaches one common field access. Exact incoming-edge provenance is required, while object and type equality remain unproven.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `stress-phi-owner-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 1 / 9 / 15 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 1 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 14 / 1 / 12 / 0 |
| Source instructions / exact encodings / observed bytes | 4 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `phi_owner` | 0 / 4 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `phi_owner` at `ram:0x930000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function phi_owner

Entry: `ram:0x930000`; graph revision: 1; operations: 9; values: 15.

### Independent source-model oracle

```c
struct FxAlpha { unsigned long long common; unsigned int alpha_only; };
struct FxBeta { unsigned long long common; unsigned int beta_only; };
void inspect_one(FxAlpha *a, FxBeta *b, unsigned int choose) {
    void *p = choose == 1 ? (void *)a : (void *)b;
    observe32(read32((unsigned long long)p + 0x08));
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x930000 | 0 | INT_EQUAL | unique:0x930108:1 | register:0x40:4, const:0x1:4 |
| ram:0x930000 | 1 | CBRANCH | - | const:0x930002:8, unique:0x930108:1 |
| ram:0x930001 | 0 | COPY | unique:0x930100:8 | register:0x8:8 |
| ram:0x930001 | 1 | BRANCH | - | const:0x930003:8 |
| ram:0x930002 | 0 | COPY | unique:0x930100:8 | register:0x10:8 |
| ram:0x930002 | 1 | BRANCH | - | const:0x930003:8 |
| ram:0x930003 | 0 | INT_ADD | unique:0x930110:8 | unique:0x930100:8, const:0x8:8 |
| ram:0x930003 | 1 | LOAD | unique:0x930118:4 | const:0x1:8, unique:0x930110:8 |
| ram:0x930003 | 2 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  B_F0_4["block 4"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_3
  B_F0_1 -->|e3 / guarded| B_F0_2
  B_F0_2 -->|e4 / unconditional| B_F0_4
  B_F0_3 -->|e5 / unconditional| B_F0_4
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `register:64:4 == const:1:4` | no |
| 3 | 1 | 2 | `register:64:4 != const:1:4` | no |
| 4 | 2 | 4 | `true` | no |
| 5 | 3 | 4 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 8 | 4 bytes | read | 8 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O10 (F0/V2), O17 (F0/V9) |
| 1 | O11 (F0/V3), O19 (F0/V11) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O10, O17 | `copy.same-width.bits.v1` |
| 1 | O11, O19 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 4 bytes | whole access |  | read | unknown (no typed use) | `((true && register:64:4 != const:1:4) &#124;&#124; (true && register:64:4 == const:1:4))` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x8/4B / R | F0 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O20 (phi_owner / V12)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `((true && register:64:4 != const:1:4) &#124;&#124; (true && register:64:4 == const:1:4))` | `O7 (phi_owner / op8)` |
| `O20 (phi_owner / V12)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `((true && register:64:4 != const:1:4) &#124;&#124; (true && register:64:4 == const:1:4))` | `O7 (phi_owner / op8)` |
| `O12 (phi_owner / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `((true && register:64:4 != const:1:4) &#124;&#124; (true && register:64:4 == const:1:4))` | `O7 (phi_owner / op8)` |
| `O12 (phi_owner / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `((true && register:64:4 != const:1:4) &#124;&#124; (true && register:64:4 == const:1:4))` | `O7 (phi_owner / op8)` |
| `O9 (phi_owner / V1)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O0 (phi_owner / op1)` |
| `O14 (phi_owner / V6)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O0 (phi_owner / op1)` |
| `O9 (phi_owner / V1)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O1 (phi_owner / op2)` |
| `O12 (phi_owner / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `((true && register:64:4 != const:1:4) &#124;&#124; (true && register:64:4 == const:1:4))` | `O7 (phi_owner / op8)` |
| `O20 (phi_owner / V12)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `((true && register:64:4 != const:1:4) &#124;&#124; (true && register:64:4 == const:1:4))` | `O7 (phi_owner / op8)` |
| `O12 (phi_owner / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C4 / `((true && register:64:4 != const:1:4) &#124;&#124; (true && register:64:4 == const:1:4))` | `O6 (phi_owner / op7)` |
| `O20 (phi_owner / V12)` | data pointer | 64 bits | whole value | upper requirement | none | must | C4 / `((true && register:64:4 != const:1:4) &#124;&#124; (true && register:64:4 == const:1:4))` | `O6 (phi_owner / op7)` |
| `O20 (phi_owner / V12)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C4 / `((true && register:64:4 != const:1:4) &#124;&#124; (true && register:64:4 == const:1:4))` | `O6 (phi_owner / op7)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C0 | 0 | yes | F0 | - | B1 | e3 | `!=` | O14 (32) | O15 (32) | O0 | may |
| C0 | 1 | yes | F0 | - | B1 | e2 | `==` | O14 (32) | O15 (32) | O0 | may |
| C3 | 0 | yes | F0 | - | B1 | e3 | `!=` | O14 (32) | O15 (32) | O0 | may |
| C3 | 1 | yes | F0 | - | B1 | e2 | `==` | O14 (32) | O15 (32) | O0 | may |
| C4 | 0 | yes | F0 | - | B1 | e3 | `!=` | O14 (32) | O15 (32) | O0 | may |
| C4 | 1 | yes | F0 | - | B1 | e3 | `!=` | O14 (32) | O15 (32) | O0 | may |
| C4 | 1 | yes | F0 | - | B1 | e2 | `==` | O14 (32) | O15 (32) | O0 | may |
| C4 | 2 | yes | F0 | - | B1 | e2 | `==` | O14 (32) | O15 (32) | O0 | may |
| C4 | 2 | yes | F0 | - | B1 | e3 | `!=` | O14 (32) | O15 (32) | O0 | may |
| C4 | 3 | yes | F0 | - | B1 | e2 | `==` | O14 (32) | O15 (32) | O0 | may |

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
  O17["F0 / V9"]
  O19["F0 / V11"]
  O20["F0 / V12"]
  O21["F0 / V13"]
  O22["F0 / V14"]
  O20 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O7| O12
  O14 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O0| O9
  O15 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O0| O9
  O17 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O2| O10
  O19 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O4| O11
  O20 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O12
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O12
  O22 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O7| O13
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O7| O13
  O10 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c1 / boundary O20| O20
  O11 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c2 / boundary O20| O20
  O20 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O7| O12
  O20 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O6| O12
  O20 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c4 / boundary O6| O12
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O20 | unspecified | O12 | unspecified | 0 | `((true && register:64:4 != const:1:4) || (true && register:64:4 == const:1:4))` | must | 7 |
| computed dependency | computed | O14 | unspecified | O9 | unspecified | - | `true` | may | 0 |
| computed dependency | computed | O15 | unspecified | O9 | unspecified | - | `true` | may | 0 |
| exact bits | exact identity | O17 | [0,64) | O10 | [0,64) | - | `true` | must | 2 |
| exact bits | exact identity | O19 | [0,64) | O11 | [0,64) | - | `true` | must | 4 |
| computed dependency | address calculation | O20 | unspecified | O12 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O21 | unspecified | O12 | unspecified | - | `true` | may | 6 |
| computed dependency | memory load | O22 | unspecified | O13 | unspecified | - | `true` | may | 7 |
| computed dependency | memory load | O12 | unspecified | O13 | unspecified | - | `true` | may | 7 |
| PHI alternative | PHI alternative | O10 | unspecified | O20 | unspecified | 1 | `true` | may | 20 |
| PHI alternative | PHI alternative | O11 | unspecified | O20 | unspecified | 2 | `true` | may | 20 |
| subobject / delta +8 bytes | address calculation | O20 | unspecified | O12 | unspecified | 0 | `((true && register:64:4 != const:1:4) || (true && register:64:4 == const:1:4))` | must | 7 |
| address expression / delta +8 bytes | address calculation | O20 | unspecified | O12 | unspecified | 4 | `((true && register:64:4 != const:1:4) || (true && register:64:4 == const:1:4))` | must | 6 |
| subobject / delta +8 bytes | address calculation | O20 | unspecified | O12 | unspecified | 4 | `((true && register:64:4 != const:1:4) || (true && register:64:4 == const:1:4))` | must | 6 |

## Independent machine oracle

### MUST

- Global DFG materializes two incoming edges for the joined pointer.
- The common field access retains its exact +0x08 byte offset and width.
- Both PHI inputs remain separately queryable sources.

### MAY

- The two owners may share a compatible prefix layout.

### MUST NOT

- The two source pointers are not proven to denote one allocation.
- A shared field offset does not prove the source types are equal.

## Unresolved frontiers

No unresolved frontiers were returned.
