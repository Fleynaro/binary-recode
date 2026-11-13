# M14InterproceduralAdjustorDeltaMinus0x10

An adjustor thunk subtracts 0x10 from its RCX receiver, passes the adjusted pointer to a separate base method, and the callee reads +0x20. The report must expose the contextual route whose net caller-relative field address is +0x10.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `m14-interprocedural-adjustor-v1` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 2 / 7 / 12 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 1 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 1 / 0 |
| Relations / fields / type uses / frontiers | 19 / 2 / 13 / 0 |
| Source instructions / exact encodings / observed bytes | 2 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `m14_adjusted_base_method` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `m14_adjustor_thunk` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `m14_adjusted_base_method` at `ram:0x81f100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `m14_adjustor_thunk` at `ram:0x81f000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function m14_adjustor_thunk

Entry: `ram:0x81f000`; graph revision: 2; operations: 4; values: 6.

### Independent source-model oracle

```c
void adjustor(unsigned char *complete) {
    unsigned char *secondary = complete - 0x10;
    base_method(secondary);
}

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x81f000 | 0 | INT_ADD | unique:0x81f100:8 | register:0x8:8, const:0xfffffffffffffff0:8 |
| ram:0x81f000 | 1 | COPY | register:0x8:8 | unique:0x81f100:8 |
| ram:0x81f000 | 2 | CALL | - | const:0x81f100:8 |
| ram:0x81f000 | 3 | RETURN | - | const:0x0:8 |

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

## Function m14_adjusted_base_method

Entry: `ram:0x81f100`; graph revision: 1; operations: 3; values: 6.

### Independent source-model oracle

```c
unsigned int base_method(unsigned char *secondary) {
    return *(unsigned int *)(secondary + 0x20);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x81f100 | 0 | INT_ADD | unique:0x81f200:8 | register:0x8:8, const:0x20:8 |
| ram:0x81f100 | 1 | LOAD | unique:0x81f208:4 | const:0x1:8, unique:0x81f200:8 |
| ram:0x81f100 | 2 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | read | 32 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O13 (F1/V1), O14 (F1/V2) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O13, O14 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G4 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O3 / actual O2 / delta -16 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x20/4B / R | F0 |
| S1 | G4 | 1 | yes | +0x10/4B / R | F1 |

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
| `O5 (m14_adjusted_base_method / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (m14_adjusted_base_method / op2)` |
| `O5 (m14_adjusted_base_method / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (m14_adjusted_base_method / op2)` |
| `O3 (m14_adjusted_base_method / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (m14_adjusted_base_method / op2)` |
| `O3 (m14_adjusted_base_method / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (m14_adjusted_base_method / op2)` |
| `O3 (m14_adjusted_base_method / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (m14_adjusted_base_method / op2)` |
| `O17 (m14_adjustor_thunk / V5)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O11 (m14_adjustor_thunk / op3)` |
| `O14 (m14_adjustor_thunk / V2)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `callsite(psm-function-sha256-v1-b03dad009f07204b862661d7143b2d8ec108a55a91407e5bf34ec6f8327638d1,op=3) && (true)` | `O11 (m14_adjustor_thunk / op3)` |
| `O5 (m14_adjusted_base_method / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (m14_adjusted_base_method / op2)` |
| `O13 (m14_adjustor_thunk / V1)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `callsite(psm-function-sha256-v1-b03dad009f07204b862661d7143b2d8ec108a55a91407e5bf34ec6f8327638d1,op=3) && (true)` | `O10 (m14_adjustor_thunk / op2)` |
| `O14 (m14_adjustor_thunk / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `callsite(psm-function-sha256-v1-b03dad009f07204b862661d7143b2d8ec108a55a91407e5bf34ec6f8327638d1,op=3) && (true)` | `O11 (m14_adjustor_thunk / op3)` |
| `O15 (m14_adjustor_thunk / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `callsite(psm-function-sha256-v1-b03dad009f07204b862661d7143b2d8ec108a55a91407e5bf34ec6f8327638d1,op=3) && (true)` | `O11 (m14_adjustor_thunk / op3)` |
| `O13 (m14_adjustor_thunk / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `callsite(psm-function-sha256-v1-b03dad009f07204b862661d7143b2d8ec108a55a91407e5bf34ec6f8327638d1,op=3) && (true)` | `O10 (m14_adjustor_thunk / op2)` |
| `O15 (m14_adjustor_thunk / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `callsite(psm-function-sha256-v1-b03dad009f07204b862661d7143b2d8ec108a55a91407e5bf34ec6f8327638d1,op=3) && (true)` | `O11 (m14_adjustor_thunk / op3)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / m14_adjusted_base_method / G0 +0x20 / 4 bytes / operation m14_adjusted_base_method O2 / constant address / original guard C0 `true` | field #1 / m14_adjustor_thunk / G4 +0x10 / 4 bytes (delta -0x10, may; constant address; context C4: true) | m14_adjustor_thunk O2 -> m14_adjusted_base_method O3 | C1 / m14_adjustor_thunk / `callsite(psm-function-sha256-v1-b03dad009f07204b862661d7143b2d8ec108a55a91407e5bf34ec6f8327638d1,op=3) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F1 | O5 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C4 | C0 | m14_adjusted_base_method / F0 | `true` |
| C4 | C1 | m14_adjustor_thunk / F1 | `callsite(psm-function-sha256-v1-b03dad009f07204b862661d7143b2d8ec108a55a91407e5bf34ec6f8327638d1,op=3) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O6["F0 / V4"]
  O7["F0 / V5"]
  O13["F1 / V1"]
  O14["F1 / V2"]
  O15["F1 / V3"]
  O16["F1 / V4"]
  O5 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O7 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O4
  O3 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O4
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O13
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O9| O13
  O13 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O10| O14
  O14 -.->|call argument / call argument transfer / 0..64 to 0..64 / c1 / boundary O11| O5
  O14 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c1 / boundary O11| O5
  O15 -.->|address expression / delta -16 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O13
  O13 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O10| O14
  O14 -.->|same object / call argument transfer / 0..64 to 0..64 / c1 / boundary O11| O5
  O5 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O13 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O11| O15
  O5 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O15 -.->|address expression / delta -16 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O13
  O5 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O13 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O15
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O6 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O7 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O3 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O15 | unspecified | O13 | unspecified | - | `true` | may | 9 |
| computed dependency | address calculation | O16 | unspecified | O13 | unspecified | - | `true` | may | 9 |
| exact bits | exact identity | O13 | [0,64) | O14 | [0,64) | - | `true` | must | 10 |
| call argument | call argument transfer | O14 | [0,64) | O5 | [0,64) | 1 | `true` | may | 11 |
| exact bits | call argument transfer | O14 | [0,64) | O5 | [0,64) | 1 | `true` | may | 11 |
| address expression / delta -16 bytes | address calculation | O15 | unspecified | O13 | unspecified | 1 | `true` | may | 11 |
| same object | exact identity | O13 | [0,64) | O14 | [0,64) | - | `true` | must | 10 |
| same object | call argument transfer | O14 | [0,64) | O5 | [0,64) | 1 | `true` | may | 11 |
| subobject / delta +32 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +16 bytes | address calculation | O13 | unspecified | O15 | unspecified | 1 | `true` | may | 11 |
| address expression / delta +32 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| address expression / delta -16 bytes | address calculation | O15 | unspecified | O13 | unspecified | 1 | `callsite(psm-function-sha256-v1-b03dad009f07204b862661d7143b2d8ec108a55a91407e5bf34ec6f8327638d1,op=3) && (true)` | may | 9 |
| subobject / delta +32 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +16 bytes | address calculation | O13 | unspecified | O15 | unspecified | 1 | `callsite(psm-function-sha256-v1-b03dad009f07204b862661d7143b2d8ec108a55a91407e5bf34ec6f8327638d1,op=3) && (true)` | may | 9 |

## Independent machine oracle

### MUST

- The thunk's -16 byte calculation and its RCX call binding share one callsite context.
- The callee independently records a +32 byte load address, so the route totals +16 bytes from the incoming complete-object pointer.

### MAY

- The callee row stays at +0x20; a provenance-linked caller view is materialized at +0x10.

### MUST NOT

- Address arithmetic is not an exact copy and does not prove source-language inheritance or type equality.

## Unresolved frontiers

No unresolved frontiers were returned.
