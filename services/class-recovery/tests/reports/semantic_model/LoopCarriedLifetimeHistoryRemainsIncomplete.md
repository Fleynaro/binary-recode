# LoopCarriedLifetimeHistoryRemainsIncomplete

The function entry contains a loop back edge and an unresolved deallocation call. A finite analysis must converge without counting dynamic iterations and must keep the shared static view explicitly incomplete.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `loop-lifetime-history-v1` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 1 / 11 / 18 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 2 / 2 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 1 |
| Relations / fields / type uses / frontiers | 24 / 2 / 17 / 6 |
| Source instructions / exact encodings / observed bytes | 2 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `loop_carried_lifetime_history` | 0 / 2 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `loop_carried_lifetime_history` at `ram:0xd53000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function loop_carried_lifetime_history

Entry: `ram:0xd53000`; graph revision: 1; operations: 11; values: 18.

### Independent source-model oracle

```c
struct ReusedAddress { unsigned int value; };
void repeated_lifetime(ReusedAddress *p) {
    do {
        unsigned int before = p->value;
        external_deallocate(p);
        unsigned int after = p->value;
    } while (repeat);
}

```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd53000 | 0 | COPY | unique:0xd53100:8 | register:0x8:8 |
| ram:0xd53000 | 1 | INT_ADD | unique:0xd53108:8 | unique:0xd53100:8, const:0x20:8 |
| ram:0xd53000 | 2 | LOAD | unique:0xd53110:4 | const:0x1:8, unique:0xd53108:8 |
| ram:0xd53000 | 3 | COPY | unique:0xd53114:4 | unique:0xd53110:4 |
| ram:0xd53000 | 4 | CALL | - | const:0xf13000:8, register:0x8:8 |
| ram:0xd53000 | 5 | INT_ADD | unique:0xd53118:8 | unique:0xd53100:8, const:0x20:8 |
| ram:0xd53000 | 6 | LOAD | unique:0xd53120:4 | const:0x1:8, unique:0xd53118:8 |
| ram:0xd53000 | 7 | COPY | register:0x0:4 | unique:0xd53120:4 |
| ram:0xd53000 | 8 | INT_NOTEQUAL | unique:0xd53124:1 | const:0x1:1, const:0x0:1 |
| ram:0xd53000 | 9 | CBRANCH | - | const:0xd53000:8, unique:0xd53124:1 |
| ram:0xd53001 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1 / loop header"]
  B_F0_2["block 2"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / guarded| B_F0_1
  B_F0_1 -->|e3 / guarded| B_F0_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 1 | `const:1:1 != const:0:1` | yes |
| 3 | 1 | 2 | `const:1:1 == const:0:1` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 3 | 4 bytes | read | 32 | no |
| 2 | 7 | 4 bytes | read | 32 | yes |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O12 (F0/V2), O20 (F0/V10) |
| 1 | O14 (F0/V4), O15 (F0/V5) |
| 2 | O17 (F0/V7), O18 (F0/V8) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O12, O20 | `copy.same-width.bits.v1` |
| 1 | O14, O15 | `copy.same-width.bits.v1` |
| 2 | O17, O18 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G0 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | no | +0x20/4B / R | F0, F1 |

## Object origin evidence

Origins identify the machine-supported storage region for each candidate view. An absolute address does not prove the extent or source name of an aggregate; an explicit TLS space describes a per-thread template; a stack-frame origin is scoped to one function activation and is not a heap object. Unknown origins remain explicit.

| Object view | Origin | Address | Function activation scope | Strength |
|---:|---|---|---|---|
| G0 | unknown origin | - | - | unknown |
| G1 | unknown origin | - | - | unknown |
| G2 | unknown origin | - | - | unknown |
| G3 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path is accounted for by its listed alternatives or by a proved common constant; each alternative preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation constraint. Lower alternatives follow value transfers; upper requirements flow backward to producers. Legacy rows retain their historical symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an observed read or write and its absence does not prove the opposite capability is forbidden. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Subject bit range | Bound | Pointee capability | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|---|---|---|
| `O20 (loop_carried_lifetime_history / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (loop_carried_lifetime_history / op3)` |
| `O20 (loop_carried_lifetime_history / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (loop_carried_lifetime_history / op3)` |
| `O13 (loop_carried_lifetime_history / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O2 (loop_carried_lifetime_history / op3)` |
| `O13 (loop_carried_lifetime_history / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (loop_carried_lifetime_history / op3)` |
| `O20 (loop_carried_lifetime_history / V10)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (loop_carried_lifetime_history / op7)` |
| `O20 (loop_carried_lifetime_history / V10)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (loop_carried_lifetime_history / op7)` |
| `O16 (loop_carried_lifetime_history / V6)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O6 (loop_carried_lifetime_history / op7)` |
| `O16 (loop_carried_lifetime_history / V6)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O6 (loop_carried_lifetime_history / op7)` |
| `O19 (loop_carried_lifetime_history / V9)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O8 (loop_carried_lifetime_history / op9)` |
| `O19 (loop_carried_lifetime_history / V9)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O9 (loop_carried_lifetime_history / op10)` |
| `O13 (loop_carried_lifetime_history / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (loop_carried_lifetime_history / op3)` |
| `O16 (loop_carried_lifetime_history / V6)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O6 (loop_carried_lifetime_history / op7)` |
| `O24 (loop_carried_lifetime_history / V14)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O4 (loop_carried_lifetime_history / op5)` |
| `O12 (loop_carried_lifetime_history / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O0 (loop_carried_lifetime_history / op1)` |
| `O12 (loop_carried_lifetime_history / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O2 (loop_carried_lifetime_history / op3)` |
| `O12 (loop_carried_lifetime_history / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O2 (loop_carried_lifetime_history / op3)` |
| `O20 (loop_carried_lifetime_history / V10)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O0 (loop_carried_lifetime_history / op1)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C0 | 0 | partial | F0 | - | - | - | No typed atoms | - | - | - | - |
| C0 | 1 | partial | F0 | - | B1 | e2 | `!=` | O25 (8) | O26 (8) | O8 | unknown |
| C1 | 0 | partial | F0 | O20 | - | - | No typed atoms | - | - | - | - |
| C2 | 0 | partial | F0 | O20 | B1 | e2 | `!=` | O25 (8) | O26 (8) | O8 | unknown |
| C3 | 0 | partial | F0 | - | - | - | No typed atoms | - | - | - | - |
| C3 | 1 | partial | F0 | - | B1 | e2 | `!=` | O25 (8) | O26 (8) | O8 | unknown |
| C4 | 0 | partial | F0 | - | - | - | No typed atoms | - | - | - | - |
| C4 | 1 | partial | F0 | - | B1 | e2 | `!=` | O25 (8) | O26 (8) | O8 | unknown |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| - | - | - | No conjunctive context references |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O11["F0 / V1"]
  O12["F0 / V2"]
  O13["F0 / V3"]
  O14["F0 / V4"]
  O15["F0 / V5"]
  O16["F0 / V6"]
  O17["F0 / V7"]
  O18["F0 / V8"]
  O19["F0 / V9"]
  O20["F0 / V10"]
  O21["F0 / V11"]
  O22["F0 / V12"]
  O23["F0 / V13"]
  O25["F0 / V15"]
  O26["F0 / V16"]
  O12 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O13
  O12 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O16
  O20 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O12
  O12 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O13
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O1| O13
  O23 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2| O14
  O13 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O2| O14
  O14 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O3| O15
  O12 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O16
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O5| O16
  O23 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O17
  O16 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O6| O17
  O17 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O7| O18
  O25 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O8| O19
  O26 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O8| O19
  O21 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c1 / boundary O20| O20
  O11 -.->|PHI alternative / PHI alternative / unspecified to unspecified / c2 / boundary O20| O20
  O20 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O0| O12
  O12 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O2| O13
  O12 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O16
  O12 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O13
  O12 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O16
  O12 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O13
  O12 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O5| O16
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O12 | unspecified | O13 | unspecified | 0 | `true` | must | 2 |
| address expression / delta +32 bytes | address calculation | O12 | unspecified | O16 | unspecified | 0 | `true` | must | 6 |
| exact bits | exact identity | O20 | [0,64) | O12 | [0,64) | - | `true` | must | 0 |
| computed dependency | address calculation | O12 | unspecified | O13 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O22 | unspecified | O13 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O23 | unspecified | O14 | unspecified | - | `true` | may | 2 |
| computed dependency | memory load | O13 | unspecified | O14 | unspecified | - | `true` | may | 2 |
| exact bits | exact identity | O14 | [0,32) | O15 | [0,32) | - | `true` | must | 3 |
| computed dependency | address calculation | O12 | unspecified | O16 | unspecified | - | `true` | may | 5 |
| computed dependency | address calculation | O22 | unspecified | O16 | unspecified | - | `true` | may | 5 |
| computed dependency | memory load | O23 | unspecified | O17 | unspecified | - | `true` | may | 6 |
| computed dependency | memory load | O16 | unspecified | O17 | unspecified | - | `true` | may | 6 |
| exact bits | exact identity | O17 | [0,32) | O18 | [0,32) | - | `true` | must | 7 |
| computed dependency | computed | O25 | unspecified | O19 | unspecified | - | `true` | may | 8 |
| computed dependency | computed | O26 | unspecified | O19 | unspecified | - | `true` | may | 8 |
| PHI alternative | PHI alternative | O21 | unspecified | O20 | unspecified | 1 | `true` | may | 20 |
| PHI alternative | PHI alternative | O11 | unspecified | O20 | unspecified | 2 | `const:1:1 != const:0:1` | may | 20 |
| same object | exact identity | O20 | [0,64) | O12 | [0,64) | - | `true` | must | 0 |
| subobject / delta +32 bytes | address calculation | O12 | unspecified | O13 | unspecified | 0 | `true` | must | 2 |
| subobject / delta +32 bytes | address calculation | O12 | unspecified | O16 | unspecified | 0 | `true` | must | 6 |
| address expression / delta +32 bytes | address calculation | O12 | unspecified | O13 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +32 bytes | address calculation | O12 | unspecified | O16 | unspecified | 0 | `true` | must | 5 |
| subobject / delta +32 bytes | address calculation | O12 | unspecified | O13 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +32 bytes | address calculation | O12 | unspecified | O16 | unspecified | 0 | `true` | must | 5 |

## Independent machine oracle

### MUST

- Both LOAD operations observe the exact +0x20 field displacement from one stable pointer temporary.
- The loop header is a real CFG cycle and the lifetime state reaches a finite fixed point.

### MAY

- The static boundary can execute more than once, so different dynamic object lifetimes may share this view.

### MUST NOT

- One static loop-body field group proves one exact dynamic object instance.

## Unresolved frontiers

- **lifetime_history_join_is_ambiguous** at `loop_carried_lifetime_history/O3` / G0 / context C0: The CFG merge combines paths with different possible lifetime-boundary histories. This field view keeps their observations queryable, but object-instance continuity is unknown.
- **call_target_unresolved** at `loop_carried_lifetime_history/O5`: The call has an unresolved target alternative; known targets remain indexed separately.
- **residual_unknown_call_target** at `loop_carried_lifetime_history/V1` / context C2: Callee return binding includes an unresolved target, clobber, or execution path.
- **unclassified_local_discriminator_guard** at `loop_carried_lifetime_history/V10` / G0 / bits [0,64): Same-object discriminator and caller-context analysis returned an open frontier.
- **unknown_call_or_memory_history** at `loop_carried_lifetime_history/O3` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
- **unknown_call_or_memory_history** at `loop_carried_lifetime_history/O7` / G0 / context C0: No proven set of local or interprocedural STORE fragments could be mapped exactly to the ordinary LOAD container.
