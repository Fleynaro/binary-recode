# InterproceduralUnknownPointerStoreKeepsMayAliasMemoryState

A direct writer stores 42 through its RCX pointer at +0x20. Its caller initializes p+0x20 to 10, passes a different unresolved pointer q, and reads p+0x20 after the call. Global DFG and Class Recovery must retain the historical 10 only as a MAY route beside an explicit unknown-store frontier.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `p4-interprocedural-may-alias-memory-state-v1` |
| Global DFG target epoch | 3 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 2 / 12 / 19 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 3 / 3 |
| Current memory-state facts | 1 |
| Call input / return queries | 1 / 0 |
| Relations / fields / type uses / frontiers | 27 / 4 / 27 / 2 |
| Source instructions / exact encodings / observed bytes | 12 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `interprocedural_unknown_alias_caller` | 0 / 9 | 0 B | partial | `unavailable` | 0 |
| `interprocedural_may_alias_writer` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `interprocedural_unknown_alias_caller` at `ram:0xa20e00` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `interprocedural_may_alias_writer` at `ram:0xa20d00` | little-endian | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function interprocedural_may_alias_writer

Entry: `ram:0xa20d00`; graph revision: 1; operations: 3; values: 6.

### Independent source-model oracle

```c
void interprocedural_may_alias_writer(uint32_t *object) {
    *(uint32_t *)((char *)object + 0x20) = 42;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20d00 | 0 | INT_ADD | unique:0xa20e00:8 | register:0x8:8, const:0x20:8 |
| ram:0xa20d01 | 0 | STORE | - | const:0x1:8, unique:0xa20e00:8, const:0x2a:4 |
| ram:0xa20d02 | 0 | RETURN | - | const:0x0:8 |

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
| 1 | 2 | 4 bytes | write | 32 | no |

## Function interprocedural_unknown_alias_caller

Entry: `ram:0xa20e00`; graph revision: 2; operations: 9; values: 13.

### Independent source-model oracle

```c
uint32_t interprocedural_unknown_alias_caller(uint32_t *p, uint32_t *q) {
    p[8] = 10;
    interprocedural_may_alias_writer(q);
    return p[8];
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20e00 | 0 | COPY | unique:0xa20f00:8 | register:0x8:8 |
| ram:0xa20e01 | 0 | INT_ADD | unique:0xa20f08:8 | unique:0xa20f00:8, const:0x20:8 |
| ram:0xa20e02 | 0 | STORE | - | const:0x1:8, unique:0xa20f08:8, const:0xa:4 |
| ram:0xa20e03 | 0 | COPY | register:0x8:8 | register:0x10:8 |
| ram:0xa20e04 | 0 | CALL | - | const:0xa20d00:8 |
| ram:0xa20e05 | 0 | INT_ADD | unique:0xa20f10:8 | unique:0xa20f00:8, const:0x20:8 |
| ram:0xa20e06 | 0 | LOAD | unique:0xa20f18:4 | const:0x1:8, unique:0xa20f10:8 |
| ram:0xa20e07 | 0 | COPY | register:0x0:8 | unique:0xa20f18:4 |
| ram:0xa20e08 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F1([function entry])
  B_F1_1["block 1"]
  B_F1_2["block 2"]
  ENTRY_F1 -->|entry e1| B_F1_1
  B_F1_1 -->|e2 / unconditional| B_F1_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 4 bytes | write | 32 | no |
| 2 | 7 | 4 bytes | read | 32 | yes |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O9 (F0/V1), O15 (F0/V7) |
| 1 | O11 (F0/V3), O19 (F0/V11) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O9, O15 | `copy.same-width.bits.v1` |
| 1 | O11, O19 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G0 | 32 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G1 | 32 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | must | machine observation |
| G6 | 32 | 4 bytes | whole access |  | write | unknown (no typed use) | `true` | may | prior row #2 / original machine field #2 / source guard context C1 `true` via call O5 / actual O3 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x20/4B / RW | F0, F1 |
| S1 | G1, G6 | 1 | yes | +0x20/4B / W | F2, F3 |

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

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| G0 | +0x20 / 4 bytes | `O6 (interprocedural_unknown_alias_caller / op7)` | partial alternatives | `O2 (interprocedural_unknown_alias_caller / op3)` = `O18 (interprocedural_unknown_alias_caller / V10)` / contexts C0 / source bits [0,32) &rarr; memory bits [0,32) (`0xa`) / may / guard `target(interprocedural_may_alias_writer@ram:10620160) && true` | C0 / `true` | no |

## Interprocedural current-memory routes

Each route starts at the field access and follows exact call-argument/address substitutions toward the STORE that established the current bytes. Caller guards remain attached to their own call hops. The caller-context column exposes the local CFG predicates and edge evidence for that call operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed predicate operand to a caller field only when the field owner's caller-side root has storage equal to the route's exact caller memory base. A materialized full-width ABI argument row is optional corroboration, because transit-only routes can retain the exact base substitution without such a row. Resolver value history remains in the adjacent guard cell. It stays distinct from the callee STORE and later access contexts. An incomplete row is a retained frontier, not an unconditional binding.

| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | Memory binding evidence | Hop complete | Route complete |
|---|---|---|---|---|---|---|---|---|
| `O6 (interprocedural_unknown_alias_caller / op7)` | `O2 (interprocedural_unknown_alias_caller / op3)` | `O4 (interprocedural_unknown_alias_caller / op5)` | `true` | C7 / `callsite(psm-function-sha256-v1-449c0f347f48af16445cc14b07c767bc8e9175fa86fdbb14e346f7efa28f56e3,op=5) && (true)` | - | no exact call-argument binding | no | no |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O15 (interprocedural_unknown_alias_caller / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (interprocedural_unknown_alias_caller / op3)` |
| `O15 (interprocedural_unknown_alias_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (interprocedural_unknown_alias_caller / op3)` |
| `O10 (interprocedural_unknown_alias_caller / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (interprocedural_unknown_alias_caller / op3)` |
| `O10 (interprocedural_unknown_alias_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (interprocedural_unknown_alias_caller / op3)` |
| `O15 (interprocedural_unknown_alias_caller / V7)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (interprocedural_unknown_alias_caller / op7)` |
| `O15 (interprocedural_unknown_alias_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (interprocedural_unknown_alias_caller / op7)` |
| `O12 (interprocedural_unknown_alias_caller / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (interprocedural_unknown_alias_caller / op7)` |
| `O12 (interprocedural_unknown_alias_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (interprocedural_unknown_alias_caller / op7)` |
| `O26 (interprocedural_may_alias_writer / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O23 (interprocedural_may_alias_writer / op2)` |
| `O26 (interprocedural_may_alias_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O23 (interprocedural_may_alias_writer / op2)` |
| `O25 (interprocedural_may_alias_writer / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O23 (interprocedural_may_alias_writer / op2)` |
| `O25 (interprocedural_may_alias_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O23 (interprocedural_may_alias_writer / op2)` |
| `O10 (interprocedural_unknown_alias_caller / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O2 (interprocedural_unknown_alias_caller / op3)` |
| `O12 (interprocedural_unknown_alias_caller / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O6 (interprocedural_unknown_alias_caller / op7)` |
| `O20 (interprocedural_unknown_alias_caller / V12)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O4 (interprocedural_unknown_alias_caller / op5)` |
| `O25 (interprocedural_may_alias_writer / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O23 (interprocedural_may_alias_writer / op2)` |
| `O9 (interprocedural_unknown_alias_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O0 (interprocedural_unknown_alias_caller / op1)` |
| `O9 (interprocedural_unknown_alias_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (interprocedural_unknown_alias_caller / op3)` |
| `O11 (interprocedural_unknown_alias_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-449c0f347f48af16445cc14b07c767bc8e9175fa86fdbb14e346f7efa28f56e3,op=5) && (true)` | `O4 (interprocedural_unknown_alias_caller / op5)` |
| `O9 (interprocedural_unknown_alias_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O2 (interprocedural_unknown_alias_caller / op3)` |
| `O9 (interprocedural_unknown_alias_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O6 (interprocedural_unknown_alias_caller / op7)` |
| `O26 (interprocedural_may_alias_writer / V2)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C1 / `true` | `O23 (interprocedural_may_alias_writer / op2)` |
| `O19 (interprocedural_unknown_alias_caller / V11)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-449c0f347f48af16445cc14b07c767bc8e9175fa86fdbb14e346f7efa28f56e3,op=5) && (true)` | `O3 (interprocedural_unknown_alias_caller / op4)` |
| `O15 (interprocedural_unknown_alias_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | write pointee | must | C0 / `true` | `O0 (interprocedural_unknown_alias_caller / op1)` |
| `O15 (interprocedural_unknown_alias_caller / V7)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O0 (interprocedural_unknown_alias_caller / op1)` |
| `O11 (interprocedural_unknown_alias_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-449c0f347f48af16445cc14b07c767bc8e9175fa86fdbb14e346f7efa28f56e3,op=5) && (true)` | `O4 (interprocedural_unknown_alias_caller / op5)` |
| `O19 (interprocedural_unknown_alias_caller / V11)` | data pointer | 64 bits | whole value | upper requirement | write pointee | may | C2 / `callsite(psm-function-sha256-v1-449c0f347f48af16445cc14b07c767bc8e9175fa86fdbb14e346f7efa28f56e3,op=5) && (true)` | `O3 (interprocedural_unknown_alias_caller / op4)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #2 / local observation / interprocedural_may_alias_writer / G1 +0x20 / 4 bytes / operation interprocedural_may_alias_writer O2 / constant address / original guard C1 `true` | field #3 / interprocedural_unknown_alias_caller / G6 +0x20 / 4 bytes (delta +0x0, may; constant address; context C6: true) | interprocedural_unknown_alias_caller O3 -> interprocedural_may_alias_writer O2 | C2 / interprocedural_unknown_alias_caller / `callsite(psm-function-sha256-v1-449c0f347f48af16445cc14b07c767bc8e9175fa86fdbb14e346f7efa28f56e3,op=5) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F0 | O26 | - | - | No typed atoms | - | - | - | - |
| C7 | 0 | yes | F0 | - | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C6 | C1 | interprocedural_may_alias_writer / F1 | `true` |
| C6 | C2 | interprocedural_unknown_alias_caller / F0 | `callsite(psm-function-sha256-v1-449c0f347f48af16445cc14b07c767bc8e9175fa86fdbb14e346f7efa28f56e3,op=5) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O9["F0 / V1"]
  O10["F0 / V2"]
  O11["F0 / V3"]
  O12["F0 / V4"]
  O13["F0 / V5"]
  O15["F0 / V7"]
  O16["F0 / V8"]
  O17["F0 / V9"]
  O19["F0 / V11"]
  O25["F1 / V1"]
  O26["F1 / V2"]
  O27["F1 / V3"]
  O9 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O10
  O9 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O12
  O26 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O23| O25
  O15 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O9
  O9 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O10
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O10
  O19 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O3| O11
  O9 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O12
  O16 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O12
  O17 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O13
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O13
  O26 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O25
  O27 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O22| O25
  O11 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O4| O26
  O11 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O4| O26
  O15 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O0| O9
  O19 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O3| O11
  O11 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O4| O26
  O9 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O10
  O9 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O12
  O26 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O23| O25
  O9 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O10
  O9 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O12
  O26 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O22| O25
  O9 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O10
  O9 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O12
  O26 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O22| O25
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O9 | unspecified | O10 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +32 bytes | address calculation | O9 | unspecified | O12 | unspecified | 0 | `true` | must | 6 |
| address expression / delta +32 bytes | address calculation | O26 | unspecified | O25 | unspecified | 1 | `true` | must | 23 |
| exact bits | exact identity | O15 | [0,64) | O9 | [0,64) | - | `true` | must | 0 |
| computed dependency | address calculation | O9 | unspecified | O10 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O16 | unspecified | O10 | unspecified | - | `true` | may | 1 |
| exact bits | exact identity | O19 | [0,64) | O11 | [0,64) | - | `true` | must | 3 |
| computed dependency | address calculation | O9 | unspecified | O12 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O16 | unspecified | O12 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O17 | unspecified | O13 | unspecified | - | `true` | may | 6 |
| computed dependency | memory load | O12 | unspecified | O13 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O26 | unspecified | O25 | unspecified | - | `true` | may | 22 |
| computed dependency | address calculation | O27 | unspecified | O25 | unspecified | - | `true` | may | 22 |
| call argument | call argument transfer | O11 | [0,64) | O26 | [0,64) | 2 | `true` | may | 4 |
| exact bits | call argument transfer | O11 | [0,64) | O26 | [0,64) | 2 | `true` | may | 4 |
| same object | exact identity | O15 | [0,64) | O9 | [0,64) | - | `true` | must | 0 |
| same object | exact identity | O19 | [0,64) | O11 | [0,64) | - | `true` | must | 3 |
| same object | call argument transfer | O11 | [0,64) | O26 | [0,64) | 2 | `true` | may | 4 |
| subobject / delta +32 bytes | address calculation | O9 | unspecified | O10 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +32 bytes | address calculation | O9 | unspecified | O12 | unspecified | 0 | `true` | must | 6 |
| subobject / delta +32 bytes | address calculation | O26 | unspecified | O25 | unspecified | 1 | `true` | must | 23 |
| address expression / delta +32 bytes | address calculation | O9 | unspecified | O10 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +32 bytes | address calculation | O9 | unspecified | O12 | unspecified | 0 | `true` | must | 5 |
| address expression / delta +32 bytes | address calculation | O26 | unspecified | O25 | unspecified | 1 | `true` | must | 22 |
| subobject / delta +32 bytes | address calculation | O9 | unspecified | O10 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +32 bytes | address calculation | O9 | unspecified | O12 | unspecified | 0 | `true` | must | 5 |
| subobject / delta +32 bytes | address calculation | O26 | unspecified | O25 | unspecified | 1 | `true` | must | 22 |

## Independent machine oracle

### MUST

- The callee STORE is a real four-byte Low P-code write through RCX+0x20.
- The caller's prior value 10 remains available only as a MAY alternative with STORE provenance.
- An unresolved callee pointer prevents a complete current-memory claim.

### MAY

- The original caller STORE is not discarded when a possible alias write is reported.

### MUST NOT

- The direct call is treated as a must-alias write to the field.
- The old value is reported as the complete current state after the call.
- An unresolved pointer is treated as disjoint from the queried field.

## Unresolved frontiers

- **unknown_call_or_memory_history** at `interprocedural_unknown_alias_caller/O7` / G0 / context C0: Some memory paths or STORE-to-container mappings remain unresolved; retained routes are exact only for the listed source bit intervals.
- **memory_state_invocation_binding_incomplete** at `interprocedural_unknown_alias_caller/O5` / G0 / context C2: A cross-function current-memory STORE route retained its call guard, but one or more exact caller-to-callee argument substitutions could not be rebound.
