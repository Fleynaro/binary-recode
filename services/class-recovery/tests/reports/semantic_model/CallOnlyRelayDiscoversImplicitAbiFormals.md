# CallOnlyRelayDiscoversImplicitAbiFormals

A leaf field read demands an ABI receiver through a relay whose body has no local register read. The semantic model must create the relay input port, bind both callsites, and project the leaf field into the outer caller.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `call-only-relay-abi-formal-v1` |
| Global DFG target epoch | 5 |
| Global DFG machine-data epoch | 0 |
| Completeness | complete |
| Functions / operations / values | 3 / 9 / 14 |
| Symbolic implicit-entry ports | 1 |
| Memory accesses / transparent queries | 2 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 0 |
| Relations / fields / type uses / frontiers | 26 / 4 / 25 / 0 |
| Source instructions / exact encodings / observed bytes | 9 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `shared_guard_projection_callee` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `call_only_relay_caller` | 0 / 4 | 0 B | partial | `unavailable` | 0 |
| `call_only_relay` | 0 / 2 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `shared_guard_projection_callee` at `ram:0x9ed000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `call_only_relay_caller` at `ram:0x9ef000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `call_only_relay` at `ram:0x9ee000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function shared_guard_projection_callee

Entry: `ram:0x9ed000`; graph revision: 1; operations: 3; values: 5.

### Independent source-model oracle

```c
unsigned int call_only_leaf_reader(Record *p) {
    return p->field_0x10;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9ed000 | 0 | INT_ADD | unique:0x9ed100:8 | register:0x8:8, const:0x10:8 |
| ram:0x9ed001 | 0 | LOAD | unique:0x9ed108:4 | const:0x1:8, unique:0x9ed100:8 |
| ram:0x9ed002 | 0 | RETURN | - | unique:0x9ed108:4 |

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
| 1 | 2 | 4 bytes | read | 16 | no |

## Function call_only_relay

Entry: `ram:0x9ee000`; graph revision: 2; operations: 2; values: 2.

### Independent source-model oracle

```c
void call_only_relay(Record *p) {
    (void)call_only_leaf_reader(p);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9ee000 | 0 | CALL | - | const:0x9ed000:8 |
| ram:0x9ee001 | 0 | RETURN | - | const:0x0:8 |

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

## Function call_only_relay_caller

Entry: `ram:0x9ef000`; graph revision: 3; operations: 4; values: 7.

### Independent source-model oracle

```c
void call_only_relay_caller(Record *p) {
    (void)p->marker;
    call_only_relay(p);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9ef000 | 0 | INT_ADD | unique:0x9ef100:8 | register:0x8:8, const:0x20:8 |
| ram:0x9ef001 | 0 | LOAD | unique:0x9ef108:4 | const:0x1:8, unique:0x9ef100:8 |
| ram:0x9ef002 | 0 | CALL | - | const:0x9ee000:8 |
| ram:0x9ef003 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  B_F2_2["block 2"]
  ENTRY_F2 -->|entry e1| B_F2_1
  B_F2_1 -->|e2 / unconditional| B_F2_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 2 | 4 bytes | read | 32 | no |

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
| G0 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G1 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #2 / original machine field #0 / source guard context C0 `true` via call O3 / actual O3 / delta 0 |
| G1 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G4 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O1 / actual O9223372036854775831 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G4 | 1 | yes | +0x10/4B / R | F0, F2 |
| S1 | G1 | 2 | yes | +0x10/4B / R<br>+0x20/4B / R | F1, F3 |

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
| `O5 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (shared_guard_projection_callee / op2)` |
| `O5 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (shared_guard_projection_callee / op2)` |
| `O3 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O1 (shared_guard_projection_callee / op2)` |
| `O3 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O1 (shared_guard_projection_callee / op2)` |
| `O14 (call_only_relay_caller / V3)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O9 (call_only_relay_caller / op2)` |
| `O14 (call_only_relay_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O9 (call_only_relay_caller / op2)` |
| `O12 (call_only_relay_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C1 / `true` | `O9 (call_only_relay_caller / op2)` |
| `O12 (call_only_relay_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C1 / `true` | `O9 (call_only_relay_caller / op2)` |
| `O3 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (shared_guard_projection_callee / op2)` |
| `O12 (call_only_relay_caller / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O9 (call_only_relay_caller / op2)` |
| `O17 (call_only_relay_caller / V6)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O10 (call_only_relay_caller / op3)` |
| `O21 (call_only_relay / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O19 (call_only_relay / op1)` |
| `O23 (call_only_relay / V9223372036854775831)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-94c1aed94ee9b536b369e5aa95dbdf78de22177136e63e9509ef2eb95b748563,op=1) && (true)` | `O19 (call_only_relay / op1)` |
| `O23 (call_only_relay / V9223372036854775831)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-497397bf9b49fecd39ddb2736a7b6e8b536387d4384153159faa4fcec7419515,op=3) && (true)` | `O10 (call_only_relay_caller / op3)` |
| `O5 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O1 (shared_guard_projection_callee / op2)` |
| `O14 (call_only_relay_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C1 / `true` | `O9 (call_only_relay_caller / op2)` |
| `O14 (call_only_relay_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C2 / `callsite(psm-function-sha256-v1-497397bf9b49fecd39ddb2736a7b6e8b536387d4384153159faa4fcec7419515,op=3) && (true)` | `O10 (call_only_relay_caller / op3)` |
| `O5 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-94c1aed94ee9b536b369e5aa95dbdf78de22177136e63e9509ef2eb95b748563,op=1) && (true)` | `O19 (call_only_relay / op1)` |
| `O23 (call_only_relay / V9223372036854775831)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-94c1aed94ee9b536b369e5aa95dbdf78de22177136e63e9509ef2eb95b748563,op=1) && (true)` | `O19 (call_only_relay / op1)` |
| `O3 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C0 / `true` | `O1 (shared_guard_projection_callee / op2)` |
| `O14 (call_only_relay_caller / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C2 / `callsite(psm-function-sha256-v1-497397bf9b49fecd39ddb2736a7b6e8b536387d4384153159faa4fcec7419515,op=3) && (true)` | `O10 (call_only_relay_caller / op3)` |
| `O3 (shared_guard_projection_callee / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C3 / `callsite(psm-function-sha256-v1-94c1aed94ee9b536b369e5aa95dbdf78de22177136e63e9509ef2eb95b748563,op=1) && (true)` | `O0 (shared_guard_projection_callee / op1)` |
| `O5 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | none | may | C3 / `callsite(psm-function-sha256-v1-94c1aed94ee9b536b369e5aa95dbdf78de22177136e63e9509ef2eb95b748563,op=1) && (true)` | `O0 (shared_guard_projection_callee / op1)` |
| `O12 (call_only_relay_caller / V1)` | data pointer | 64 bits | whole value | lower alternative | none | may | C2 / `callsite(psm-function-sha256-v1-497397bf9b49fecd39ddb2736a7b6e8b536387d4384153159faa4fcec7419515,op=3) && (true)` | `O8 (call_only_relay_caller / op1)` |
| `O5 (shared_guard_projection_callee / V3)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C3 / `callsite(psm-function-sha256-v1-94c1aed94ee9b536b369e5aa95dbdf78de22177136e63e9509ef2eb95b748563,op=1) && (true)` | `O0 (shared_guard_projection_callee / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / shared_guard_projection_callee / G0 +0x10 / 4 bytes / operation shared_guard_projection_callee O2 / constant address / original guard C0 `true` | field #2 / call_only_relay / G4 +0x10 / 4 bytes (delta +0x0, may; constant address; context C6: true) | call_only_relay O9223372036854775831 -> shared_guard_projection_callee O3 | C3 / call_only_relay / `callsite(psm-function-sha256-v1-94c1aed94ee9b536b369e5aa95dbdf78de22177136e63e9509ef2eb95b748563,op=1) && (true)` |
| field #2 / immediate parent #0 / call_only_relay / G4 +0x10 / 4 bytes / operation shared_guard_projection_callee O2 / constant address / original guard C0 `true` | field #3 / call_only_relay_caller / G1 +0x10 / 4 bytes (delta +0x0, may; constant address; context C7: true) | call_only_relay_caller O3 -> call_only_relay O9223372036854775831 | C2 / call_only_relay_caller / `callsite(psm-function-sha256-v1-497397bf9b49fecd39ddb2736a7b6e8b536387d4384153159faa4fcec7419515,op=3) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C2 | 0 | yes | F1 | O23 | - | - | No typed atoms | - | - | - | - |
| C3 | 0 | yes | F2 | O5 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C6 | C0 | shared_guard_projection_callee / F0 | `true` |
| C6 | C3 | call_only_relay / F2 | `callsite(psm-function-sha256-v1-94c1aed94ee9b536b369e5aa95dbdf78de22177136e63e9509ef2eb95b748563,op=1) && (true)` |
| C7 | C2 | call_only_relay_caller / F1 | `callsite(psm-function-sha256-v1-497397bf9b49fecd39ddb2736a7b6e8b536387d4384153159faa4fcec7419515,op=3) && (true)` |
| C7 | C6 | function-neutral | `projected F2 AND(context#3, context#0)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O23 | F2 | `register:0x8:8` |
```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O5["F0 / V3"]
  O6["F0 / V4"]
  O7["F0 / V5"]
  O12["F1 / V1"]
  O13["F1 / V2"]
  O14["F1 / V3"]
  O15["F1 / V4"]
  O16["F1 / V5"]
  O23["F2 / implicit input register:0x8:8"]
  O5 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O14 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O12
  O5 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O6 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O0| O3
  O7 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O4
  O3 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O1| O4
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O12
  O15 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O8| O12
  O16 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O13
  O12 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O9| O13
  O14 -.->|call argument / call argument transfer / 0..64 to 0..64 / c2 / boundary O10| O23
  O14 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c2 / boundary O10| O23
  O23 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O19| O5
  O23 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O19| O5
  O14 -.->|same object / call argument transfer / 0..64 to 0..64 / c2 / boundary O10| O23
  O23 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O19| O5
  O5 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O1| O3
  O14 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O9| O12
  O5 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O5 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O3
  O14 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O12
  O14 -.->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O8| O12
  O5 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O0| O3
  O5 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O0| O3
  O14 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c1 / boundary O8| O12
  O14 -.->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c2 / boundary O8| O12
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| address expression / delta +32 bytes | address calculation | O14 | unspecified | O12 | unspecified | 1 | `true` | must | 9 |
| computed dependency | address calculation | O5 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | address calculation | O6 | unspecified | O3 | unspecified | - | `true` | may | 0 |
| computed dependency | memory load | O7 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| computed dependency | memory load | O3 | unspecified | O4 | unspecified | - | `true` | may | 1 |
| computed dependency | address calculation | O14 | unspecified | O12 | unspecified | - | `true` | may | 8 |
| computed dependency | address calculation | O15 | unspecified | O12 | unspecified | - | `true` | may | 8 |
| computed dependency | memory load | O16 | unspecified | O13 | unspecified | - | `true` | may | 9 |
| computed dependency | memory load | O12 | unspecified | O13 | unspecified | - | `true` | may | 9 |
| call argument | call argument transfer | O14 | [0,64) | O23 | [0,64) | 2 | `true` | may | 10 |
| exact bits | call argument transfer | O14 | [0,64) | O23 | [0,64) | 2 | `true` | may | 10 |
| call argument | call argument transfer | O23 | [0,64) | O5 | [0,64) | 3 | `true` | may | 19 |
| exact bits | call argument transfer | O23 | [0,64) | O5 | [0,64) | 3 | `true` | may | 19 |
| same object | call argument transfer | O14 | [0,64) | O23 | [0,64) | 2 | `true` | may | 10 |
| same object | call argument transfer | O23 | [0,64) | O5 | [0,64) | 3 | `true` | may | 19 |
| subobject / delta +16 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 1 |
| subobject / delta +32 bytes | address calculation | O14 | unspecified | O12 | unspecified | 1 | `true` | must | 9 |
| address expression / delta +16 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| address expression / delta +16 bytes | address calculation | O5 | unspecified | O3 | unspecified | 3 | `callsite(psm-function-sha256-v1-94c1aed94ee9b536b369e5aa95dbdf78de22177136e63e9509ef2eb95b748563,op=1) && (true)` | may | 0 |
| address expression / delta +32 bytes | address calculation | O14 | unspecified | O12 | unspecified | 1 | `true` | must | 8 |
| address expression / delta +32 bytes | address calculation | O14 | unspecified | O12 | unspecified | 2 | `callsite(psm-function-sha256-v1-497397bf9b49fecd39ddb2736a7b6e8b536387d4384153159faa4fcec7419515,op=3) && (true)` | may | 8 |
| subobject / delta +16 bytes | address calculation | O5 | unspecified | O3 | unspecified | 0 | `true` | must | 0 |
| subobject / delta +16 bytes | address calculation | O5 | unspecified | O3 | unspecified | 3 | `callsite(psm-function-sha256-v1-94c1aed94ee9b536b369e5aa95dbdf78de22177136e63e9509ef2eb95b748563,op=1) && (true)` | may | 0 |
| subobject / delta +32 bytes | address calculation | O14 | unspecified | O12 | unspecified | 1 | `true` | must | 8 |
| subobject / delta +32 bytes | address calculation | O14 | unspecified | O12 | unspecified | 2 | `callsite(psm-function-sha256-v1-497397bf9b49fecd39ddb2736a7b6e8b536387d4384153159faa4fcec7419515,op=3) && (true)` | may | 8 |

## Independent machine oracle

### MUST

- The call-only relay has no local input reads yet receives an exact symbolic RCX formal.

### MAY

- Both call_argument rows and both field projection hops preserve their matching callsite provenance.

### MUST NOT

- The relay's RCX formal is inferred from an unrelated local instruction or loses the leaf field route.

## Unresolved frontiers

No unresolved frontiers were returned.
